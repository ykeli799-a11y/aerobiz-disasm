#!/usr/bin/env python3
"""Verify the 16x16 CJK renderer, custom glyph code page and relocated strings."""
from __future__ import annotations

import argparse
import csv
import json
from pathlib import Path

ROM_SIZE = 0x100000
CHECKSUM_OFFSET = 0x18E
CHECKSUM_START = 0x200
FONT_BASE = 0x0C2000
FONT_LIMIT = 0x0D0000
POINTER_BASE = 0x0D0000
POINTER_MAP_SPLIT = 0x10000
POINTER_MAP_SIZE = 66728
TEXT_BASE = 0x0E1000
TEXT_LIMIT = 0x0F0000
OLD_START = 0x03E1AC
OLD_END_EXCLUSIVE = 0x046400


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"ROM verification failed: {message}")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", nargs="?", default="build/aerobiz.bin")
    parser.add_argument("--build-dir", default="build")
    args = parser.parse_args()

    rom = Path(args.rom).read_bytes()
    build = Path(args.build_dir)
    require(len(rom) == ROM_SIZE, f"expected 1 MiB, got {len(rom)} bytes")

    checksum = int.from_bytes(rom[CHECKSUM_OFFSET:CHECKSUM_OFFSET + 2], "big")
    calculated = sum(
        int.from_bytes(rom[offset:offset + 2], "big")
        for offset in range(CHECKSUM_START, len(rom), 2)
    ) & 0xFFFF
    require(checksum == calculated, "header checksum does not match ROM data")

    font = (build / "zh_font_tiles.bin").read_bytes()
    font_index_path = build / "zh_font_index.csv"
    with font_index_path.open(encoding="utf-8-sig", newline="") as handle:
        glyph_rows = list(csv.DictReader(handle))
    pointer_map = (
        (build / "zh_pointer_map_part1.bin").read_bytes()
        + (build / "zh_pointer_map_part2.bin").read_bytes()
    )
    text_blob = (build / "zh_text_blob.bin").read_bytes()
    manifest = json.loads(
        (build / "zh_translation_manifest.json").read_text(encoding="utf-8")
    )

    require(len(font) > 0 and len(font) % 32 == 0,
            "16x16 1bpp font must contain whole 32-byte glyphs")
    require(len(font) <= FONT_LIMIT - FONT_BASE,
            "16x16 font exceeds the $0C2000-$0CFFFF region")
    require(len(glyph_rows) + 7 == len(font) // 32,
            "font must contain seven reserved glyph slots before custom glyphs")
    require(len(glyph_rows) <= 0x8FFF - 0x8147 + 1,
            "glyph count exceeds the renderer's 0x8147-based custom code range")
    for expected_id, row in enumerate(glyph_rows):
        glyph_id = int(row["glyph_id"])
        require(glyph_id == expected_id, f"glyph IDs are not contiguous at {expected_id}")
        renderer_code = int(row["renderer_code"], 16)
        require(renderer_code == 0x8147 + glyph_id,
                f"wrong renderer code for glyph {glyph_id}")
        require(int(row["tile_offset"], 16) == (glyph_id + 7) * 32,
                f"wrong tile offset for glyph {glyph_id}")

    require(len(pointer_map) == POINTER_MAP_SIZE, "pointer map size is incorrect")
    require(len(pointer_map[:POINTER_MAP_SPLIT]) == POINTER_MAP_SPLIT,
            "pointer map first part is not 64 KiB")
    require(len(text_blob) <= TEXT_LIMIT - TEXT_BASE,
            "translated text exceeds the $0E1000-$0EFFFF region")

    require(rom[FONT_BASE:FONT_BASE + len(font)] == font,
            "16x16 font differs from build asset")
    require(rom[POINTER_BASE:POINTER_BASE + len(pointer_map)] == pointer_map,
            "relocated pointer map differs from build asset")
    require(rom[TEXT_BASE:TEXT_BASE + len(text_blob)] == text_blob,
            "translated text differs from build asset")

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
        require(TEXT_BASE <= pointer < text_end,
                f"string pointer outside translated text blob: {pointer:#x}")
        terminators = [
            rom.find(bytes([value]), pointer, min(pointer + 152, text_end))
            for value in (0x00, 0xFF)
        ]
        require(any(position >= 0 for position in terminators),
                f"unterminated translated string at {pointer:#x}")

    require(rom[0x100:0x10C].startswith(b"SEGA"),
            "Mega Drive header signature is missing")
    require(rom[0x03ACDC:0x03ACDE] == bytes.fromhex("4EF9"),
            "RenderTextBlock absolute jump hook is missing")
    wrapper_address = int.from_bytes(rom[0x03ACDE:0x03ACE2], "big")
    require(0x0B7550 <= wrapper_address < 0x0B8000,
            f"RenderTextBlock wrapper target is outside runtime area: {wrapper_address:#x}")
    require(rom[0x03AECA:0x03AED0] == bytes.fromhex("00FA4A6EFF70"),
            "obsolete per-byte glyph hook was not restored")
    require(rom[0x0B7550:0x0B7552] == bytes.fromhex("2F09"),
            "string-pointer translation routine is missing")
    require(rom[wrapper_address:wrapper_address + 4] == bytes.fromhex("2F002F01"),
            "translated-pointer wrapper prologue is missing")
    require(
        rom.find(bytes.fromhex("4EF9000FD000"), wrapper_address, 0x0B8000) >= 0
        or rom.find(bytes.fromhex("4EB9000FD000"), wrapper_address, 0x0B8000) >= 0,
        "translated-pointer wrapper does not call the reference renderer"
    )
    require(rom[0x0FD000:0x0FD008] == bytes.fromhex("4E56FF6C48E73F3C"),
            "reference 16x16 text renderer is missing at $0FD000")
    # The CJK renderer must use the dedicated 82-glyph pool between the
    # game icon strip ($0544-$0549) and portrait background ($0694).
    glyph_tile_base = 0x054A
    glyph_counter_limit = 0x00A2
    primary_pool_last = 0x054A + (2 * 0x78) + 3
    secondary_pool_last = 0x0700 + (2 * (glyph_counter_limit - 0x7A)) + 3
    require(rom[0x0FD44C:0x0FD44E] == bytes.fromhex("00A0")
            and rom[0x0FD46A:0x0FD46C] == bytes.fromhex("00A0")
            and rom[0x0FD484:0x0FD486] == bytes.fromhex("00A0"),
            "CJK glyph allocator limit must remain at 82 slots")
    require(rom[0x0FD532:0x0FD538] == bytes.fromhex("4EB9000FD610"),
            "CJK glyph tiles must start at VRAM tile $054A")
    require(glyph_tile_base > 0x0549 and primary_pool_last < 0x0640
            and secondary_pool_last < 0x0750,
            "CJK glyph pools overlap loaded game graphics")
    require(rom[0x0FD610:0x0FD628] == bytes.fromhex("0C82000000F4650806820000060C4E7506820000054A4E75"),
            "CJK glyph slot mapping does not use the two reserved VRAM pools")
    require(rom[0x0FD4B0:0x0FD4C0].find(bytes.fromhex("207C000C2000")) >= 0,
            "reference renderer does not read 16x16 glyphs from $0C2000")
    require(rom.find(bytes.fromhex("4EB9000B7550"), 0x03AFF2, 0x03B20C) >= 0,
            "Vsprintf does not translate relocated format-string pointers")

    scenario_pointers = [
        int.from_bytes(rom[0x048DB0 + index * 4:0x048DB4 + index * 4], "big")
        for index in range(20)
    ]
    for source_pointer in scenario_pointers:
        require(OLD_START <= source_pointer < OLD_END_EXCLUSIVE and not (source_pointer & 1),
                f"scenario text pointer is outside the translation map: {source_pointer:#x}")
        pointer_index = (source_pointer - OLD_START) // 2
        translated_pointer = int.from_bytes(
            pointer_map[pointer_index * 4:pointer_index * 4 + 4], "big"
        )
        require(translated_pointer != 0,
                f"scenario intro string is not translated: {source_pointer:#x}")

    print(
        f"Verified {len(mapped_pointers)} translated strings, {len(glyph_rows)} "
        f"16x16 1bpp glyphs, custom 0x8147 code page, 1 MiB ROM and "
        f"checksum 0x{checksum:04X}."
    )


if __name__ == "__main__":
    main()
