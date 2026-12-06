#!/usr/bin/env python3
"""Verify a built Traditional Chinese Mega Drive ROM and its embedded assets."""
from __future__ import annotations

import argparse
import json
from pathlib import Path

ROM_SIZE = 0x100000
CHECKSUM_OFFSET = 0x18E
CHECKSUM_START = 0x200
BIG5_BASE = 0x0B8000
FONT_BASE = 0x0C0000
POINTER_BASE = 0x0C8000
TEXT_BASE = 0x0E0000


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"ROM verification failed: {message}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", nargs="?", default="build/aerobiz.bin")
    parser.add_argument("--build-dir", default="build")
    args = parser.parse_args()

    rom_path = Path(args.rom)
    build = Path(args.build_dir)
    rom = rom_path.read_bytes()
    require(len(rom) == ROM_SIZE, f"expected 1 MiB, got {len(rom)} bytes")

    checksum = int.from_bytes(rom[CHECKSUM_OFFSET:CHECKSUM_OFFSET + 2], "big")
    calculated = sum(
        int.from_bytes(rom[offset:offset + 2], "big")
        for offset in range(CHECKSUM_START, len(rom), 2)
    ) & 0xFFFF
    require(checksum == calculated, "header checksum does not match ROM data")

    big5 = (build / "zh_big5_lookup.bin").read_bytes()
    font = (build / "zh_font_tiles.bin").read_bytes()
    pointer_map = (
        (build / "zh_pointer_map_part1.bin").read_bytes()
        + (build / "zh_pointer_map_part2.bin").read_bytes()
    )
    text_blob = (build / "zh_text_blob.bin").read_bytes()
    manifest = json.loads((build / "zh_translation_manifest.json").read_text(encoding="utf-8"))

    require(len(big5) == 27946, "Big5 lookup must be 27,946 bytes")
    require(len(font) % 32 == 0, "font tile data is not a whole number of 32-byte tiles")
    require(len(font) <= 0x8000, "font tiles exceed reserved ROM area")
    require(len(pointer_map) == 66728, "pointer map size is incorrect")
    require(len(text_blob) <= 0x10000, "translated text exceeds reserved ROM area")

    require(rom[BIG5_BASE:BIG5_BASE + len(big5)] == big5, "Big5 lookup differs from build asset")
    require(rom[FONT_BASE:FONT_BASE + len(font)] == font, "font tiles differ from build asset")
    require(rom[POINTER_BASE:POINTER_BASE + len(pointer_map)] == pointer_map,
            "pointer map differs from build asset")
    require(rom[TEXT_BASE:TEXT_BASE + len(text_blob)] == text_blob,
            "translated text differs from build asset")

    glyph_ids = [
        int.from_bytes(big5[offset:offset + 2], "big")
        for offset in range(0, len(big5), 2)
    ]
    mapped_glyphs = [glyph_id for glyph_id in glyph_ids if glyph_id != 0xFFFF]
    require(len(mapped_glyphs) == len(set(mapped_glyphs)), "duplicate glyph IDs in Big5 lookup")
    require(len(mapped_glyphs) == len(font) // 32, "Big5 glyph count does not match font tile count")

    pointers = [
        int.from_bytes(pointer_map[offset:offset + 4], "big")
        for offset in range(0, len(pointer_map), 4)
    ]
    mapped_pointers = [pointer for pointer in pointers if pointer]
    expected_strings = len(manifest["strings"])
    require(len(mapped_pointers) == expected_strings,
            f"pointer map has {len(mapped_pointers)} entries, expected {expected_strings}")
    text_end = TEXT_BASE + len(text_blob)
    for pointer in mapped_pointers:
        require(TEXT_BASE <= pointer < text_end, f"string pointer outside text blob: {pointer:#x}")
        terminator = rom.find(b"\x00", pointer, min(pointer + 152, text_end))
        require(terminator >= 0, f"unterminated translated string at {pointer:#x}")

    require(rom[0x100:0x10C].startswith(b"SEGA"), "Mega Drive header signature is missing")
    require(rom[0x0B7550:0x0B7560] != b"\xFF" * 16, "Chinese runtime code area is empty")
    require(rom[0x03AECA:0x03AED0] == bytes.fromhex("4EF9000B7586"),
            "RenderTextBlock does not branch to the Chinese text hook")
    direct_wrapper = int.from_bytes(rom[0x03ACDE:0x03ACE2], "big")
    require(rom[0x03ACDC:0x03ACDE] == bytes.fromhex("4EF9") and
            0x0B7550 <= direct_wrapper < 0x0B8000,
            "RenderTextBlock direct-string translation wrapper hook is missing")
    require(rom.find(bytes.fromhex("4EF90003ACEE"), 0x0B7550, 0x0B8000) >= 0,
            "direct-string wrapper does not resume the original RenderTextBlock body")
    direct_wrapper_signature = bytes.fromhex(
        "4E56FF6C48E73F3C246E0008204A4EB9000B75502448267C00FF128A4EF90003ACEE"
    )
    require(rom.find(direct_wrapper_signature, 0x0B7550, 0x0B8000) >= 0,
            "direct-string wrapper does not preserve the original text-renderer frame")
    scenario_pointers = [
        int.from_bytes(rom[0x048DB0 + index * 4:0x048DB4 + index * 4], "big")
        for index in range(20)
    ]
    for source_pointer in scenario_pointers:
        require(0x03E1AC <= source_pointer < 0x046400 and not (source_pointer & 1),
                f"scenario text pointer is outside the translation map: {source_pointer:#x}")
        pointer_index = (source_pointer - 0x03E1AC) // 2
        translated_pointer = int.from_bytes(pointer_map[pointer_index * 4:pointer_index * 4 + 4], "big")
        require(translated_pointer != 0,
                f"scenario intro string is not translated: {source_pointer:#x}")
    require(rom.find(bytes.fromhex("4EF90003AFC4"), 0x0B7586, 0x0B7800) >= 0,
            "Chinese renderer does not skip unsupported bytes through the original text loop")
    require(rom.count(bytes.fromhex("528A4EF90003AEB0"), 0x0B7586, 0x0B8000) >= 2,
            "Big5 glyph paths do not consume exactly one extra byte before the original one-byte advance")
    require(rom.find(bytes.fromhex("068300006000"), 0x0B7550, 0x0B8000) >= 0,
            "Chinese glyph cache VRAM DMA destination is not the relocated $6000 region")
    require(rom.find(bytes.fromhex("06410300"), 0x0B7550, 0x0B8000) >= 0,
            "Chinese glyph tile attributes do not reference the relocated $0300 cache")
    require(rom.find(bytes.fromhex("548A4EF90003AEB0"), 0x0B7586, 0x0B8000) < 0,
            "Big5 glyph path advances too far and skips the following character")
    require(rom.find(bytes.fromhex("2F042F002F01"), 0x0B7550, 0x0B8000) >= 0,
            "Chinese renderer does not preserve the caller D4 text-state register")
    require(rom.find(bytes.fromhex("221F201F281F"), 0x0B7550, 0x0B8000) >= 0,
            "Chinese renderer does not restore D4 on the unsupported-byte fallback")
    require(rom.count(bytes.fromhex("281F"), 0x0B7550, 0x0B8000) >= 3,
            "Chinese renderer does not restore D4 on all glyph output paths")
    require(rom[0x03AFC4:0x03AFC8] == bytes.fromhex("528A1612"),
            "Chinese renderer fallback target is not the original character-advance path")
    require(rom.find(bytes.fromhex("4EB9000B7550"), 0x03AFF2, 0x03B20C) >= 0,
            "Vsprintf does not redirect translated format-string pointers")

    print(
        f"Verified {len(mapped_pointers)} translated strings, "
        f"{len(mapped_glyphs)} glyphs, 64-slot VRAM cache assets, "
        f"1 MiB ROM and checksum 0x{checksum:04X}."
    )


if __name__ == "__main__":
    main()
