#!/usr/bin/env python3
"""Build custom-codepage text blob and old-ROM-address -> new-pointer map."""
from __future__ import annotations

import argparse
import csv
import json
import re
import struct
from pathlib import Path

OLD_START = 0x03E1AC
OLD_END_EXCLUSIVE = 0x046400
POINTER_MAP_BASE = 0x0D0000
TEXT_BLOB_BASE = 0x0E1000
POINTER_ENTRIES = (OLD_END_EXCLUSIVE - OLD_START) // 2
POINTER_MAP_SIZE = POINTER_ENTRIES * 4
POINTER_MAP_SPLIT = 0x10000
FORMAT_BUFFER_SIZE = 152
ESCAPE = re.compile(r"\\x([0-9A-Fa-f]{2})")


def load_glyph_ids(index_path: Path) -> dict[str, int]:
    with index_path.open(encoding="utf-8-sig", newline="") as handle:
        return {row["character"]: int(row["glyph_id"]) for row in csv.DictReader(handle)}


def encode_visible(value: str, glyph_ids: dict[str, int]) -> bytes:
    output = bytearray()
    i = 0
    # The stock text engine advances one 8px row per newline. CJK glyphs
    # are 16px tall, so translated multiline blocks need two row advances.
    has_cjk = any(ord(ch) > 0x7F for ch in value)
    while i < len(value):
        if value.startswith(r"\n", i):
            output.append(0x0A)
            if has_cjk:
                output.append(0x0A)
            i += 2
        elif value.startswith(r"\r", i):
            output.append(0x0D)
            i += 2
        elif value.startswith(r"\t", i):
            output.append(0x09)
            i += 2
        else:
            match = ESCAPE.match(value, i)
            if match:
                output.append(int(match.group(1), 16))
                i = match.end()
            else:
                ch = value[i]
                if ord(ch) <= 0x7F:
                    output.append(ord(ch))
                else:
                    if ch not in glyph_ids:
                        raise ValueError(f"Missing 16x16 font glyph: {ch}")
                    code = 0x8147 + glyph_ids[ch]
                    if code > 0x8FFF:
                        raise ValueError(f"Custom CJK code is outside renderer range: {ch} {code:04X}")
                    output.extend(code.to_bytes(2, "big"))
                i += 1
    return bytes(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    parser.add_argument("--out-dir", default="build")
    parser.add_argument("--font-index", default="build/zh_font_index.csv")
    args = parser.parse_args()

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    glyph_ids = load_glyph_ids(Path(args.font_index))
    pointer_map = bytearray(POINTER_MAP_SIZE)
    blob = bytearray()
    manifest_rows = []
    errors = []
    seen_addresses: set[int] = set()

    with Path(args.csv).open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            address = int(row["rom_address"].replace("$", "0x"), 16)
            if address & 1:
                errors.append(f"{row['rom_address']}: original address is not word-aligned")
                continue
            if not OLD_START <= address < OLD_END_EXCLUSIVE:
                errors.append(f"{row['rom_address']}: outside mapped string range")
                continue
            if address in seen_addresses:
                errors.append(f"{row['rom_address']}: duplicate source address")
                continue
            seen_addresses.add(address)

            translated = row.get("traditional_chinese", "")
            if translated == "":
                errors.append(f"{row['rom_address']}: missing translation/keep-original value")
                continue
            try:
                payload = encode_visible(translated, glyph_ids)
            except UnicodeEncodeError as error:
                errors.append(f"{row['rom_address']}: Big5 encoding failed: {error}")
                continue
            terminator = int(row["terminator"].replace("$", "0x"), 16)
            if terminator not in (0x00, 0xFF):
                errors.append(f"{row['rom_address']}: unsupported terminator {terminator:02X}")
                continue
            if len(payload) + 1 > FORMAT_BUFFER_SIZE:
                errors.append(
                    f"{row['rom_address']}: encoded text is {len(payload)} bytes; "
                    f"maximum including terminator is {FORMAT_BUFFER_SIZE}"
                )
                continue

            if len(blob) & 1:
                blob.append(0xFF)
            new_pointer = TEXT_BLOB_BASE + len(blob)
            index = (address - OLD_START) // 2
            pointer_map[index * 4:index * 4 + 4] = struct.pack(">I", new_pointer)
            blob.extend(payload)
            blob.append(terminator)
            manifest_rows.append({
                "old_address": f"${address:06X}",
                "new_address": f"${new_pointer:06X}",
                "encoded_length": len(payload),
                "terminator": f"${terminator:02X}",
            })

    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        raise SystemExit(1)

    if len(blob) > 0xF000:
        raise SystemExit(f"Text blob exceeds 60 KiB free region: {len(blob)} bytes")

    (out_dir / "zh_pointer_map_part1.bin").write_bytes(pointer_map[:POINTER_MAP_SPLIT])
    (out_dir / "zh_pointer_map_part2.bin").write_bytes(pointer_map[POINTER_MAP_SPLIT:])
    (out_dir / "zh_text_blob.bin").write_bytes(blob)
    manifest = {
        "source_range": [f"${OLD_START:06X}", f"${OLD_END_EXCLUSIVE:06X}"],
        "pointer_map_base": f"${POINTER_MAP_BASE:06X}",
        "pointer_map_size": len(pointer_map),
        "pointer_entries": POINTER_ENTRIES,
        "text_blob_base": f"${TEXT_BLOB_BASE:06X}",
        "text_blob_size": len(blob),
        "strings": manifest_rows,
    }
    (out_dir / "zh_translation_manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8"
    )
    print(
        f"Built {len(manifest_rows)} relocated strings; pointer map={len(pointer_map)} bytes; "
        f"text blob={len(blob)} bytes."
    )


if __name__ == "__main__":
    main()
