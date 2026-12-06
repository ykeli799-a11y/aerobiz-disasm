#!/usr/bin/env python3
"""Encode translated strings and validate format placeholders.

ASCII remains one byte. Each non-ASCII character is represented by:
    $1B $43 <glyph_id_hi> <glyph_id_lo>
This is a proposed extension token; the 68000 text renderer must be patched
to consume it before the resulting byte stream is usable in-game.
"""
from __future__ import annotations

import argparse
import csv
import json
import re
from collections import Counter
from pathlib import Path

PLACEHOLDER = re.compile(r"%(?:[-+ #0]*\d*(?:\.\d+)?\$?)(?:l|L)?[diuxXscwW]", re.I)


def decode_visible(value: str) -> str:
    return (
        value.replace(r"\n", "\n")
        .replace(r"\r", "\r")
        .replace(r"\t", "\t")
        .replace(r"\x1B", "\x1b")
    )


def load_glyphs(path: Path) -> dict[str, int]:
    result: dict[str, int] = {}
    with path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            result[row["character"]] = int(row["glyph_id"])
    return result


def encode(value: str, glyphs: dict[str, int]) -> bytes:
    output = bytearray()
    for character in decode_visible(value):
        codepoint = ord(character)
        if codepoint <= 0x7F:
            output.append(codepoint)
            continue
        if character not in glyphs:
            raise ValueError(f"Missing glyph U+{codepoint:04X} ({character})")
        glyph_id = glyphs[character]
        if not 0 <= glyph_id <= 0xFFFF:
            raise ValueError(f"Glyph ID out of range: {glyph_id}")
        output.extend((0x1B, 0x43, (glyph_id >> 8) & 0xFF, glyph_id & 0xFF))
    return bytes(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    parser.add_argument("--glyph-index", default="build/zh_font_index.csv")
    parser.add_argument("--output", default="build/encoded_strings.json")
    args = parser.parse_args()

    csv_path = Path(args.csv)
    glyphs = load_glyphs(Path(args.glyph_index))
    encoded_rows = []
    errors = []
    with csv_path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            translated = row.get("traditional_chinese", "").strip()
            if not translated:
                continue
            source_placeholders = Counter(PLACEHOLDER.findall(row["english"]))
            translated_placeholders = Counter(PLACEHOLDER.findall(translated))
            if source_placeholders != translated_placeholders:
                errors.append(
                    f'{row["rom_address"]}: placeholder mismatch '
                    f'{dict(source_placeholders)} != {dict(translated_placeholders)}'
                )
                continue
            try:
                payload = encode(translated, glyphs)
            except ValueError as error:
                errors.append(f'{row["rom_address"]}: {error}')
                continue
            encoded_rows.append({
                "pool": row["pool"],
                "rom_address": row["rom_address"],
                "terminator": row["terminator"],
                "english": row["english"],
                "traditional_chinese": translated,
                "encoded_hex": payload.hex(" ").upper(),
                "original_length": len(bytes.fromhex(row["original_hex"])),
                "encoded_length": len(payload),
                "fits_original_slot": len(payload) <= len(bytes.fromhex(row["original_hex"])),
            })

    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        json.dumps({"strings": encoded_rows, "errors": errors}, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    print(f"Encoded {len(encoded_rows)} translated strings; {len(errors)} validation errors.")
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
