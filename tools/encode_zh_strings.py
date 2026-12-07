#!/usr/bin/env python3
"""Encode the translation CSV with Big5 and validate printf placeholders.

ASCII remains one byte. Traditional Chinese characters are encoded as standard
two-byte Big5 sequences; the 68000 renderer recognizes Big5 lead bytes.
"""
from __future__ import annotations

import argparse
import csv
import re
import json
from collections import Counter
from pathlib import Path

PLACEHOLDER = re.compile(r"%(?:[-+ #0]*)(?:\$\$?\d*|\d*)(?:\.\d+)?(?:l|L)?[diuxXscwW]", re.I)
ESCAPE = re.compile(r"\\x([0-9A-Fa-f]{2})")


def load_glyph_ids(index_path: Path) -> dict[str, int]:
    with index_path.open(encoding="utf-8-sig", newline="") as handle:
        return {row["character"]: int(row["glyph_id"]) for row in csv.DictReader(handle)}


def decode_visible(value: str, glyph_ids: dict[str, int]) -> bytes:
    output = bytearray()
    i = 0
    while i < len(value):
        if value.startswith(r"\n", i):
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
                    code = 0x8140 + glyph_ids[ch]
                    if code > 0x8FFF:
                        raise ValueError(f"Custom CJK code is outside renderer range: {ch} {code:04X}")
                    output.extend(code.to_bytes(2, "big"))
                i += 1
    return bytes(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    parser.add_argument("--output", default="build/encoded_strings.json")
    parser.add_argument("--index", default="build/zh_font_index.csv")
    args = parser.parse_args()

    glyph_ids = load_glyph_ids(Path(args.index))
    encoded_rows = []
    errors = []
    with Path(args.csv).open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            translated = row.get("traditional_chinese", "")
            if translated == "":
                errors.append(f'{row["rom_address"]}: missing translation or keep-original value')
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
                payload = decode_visible(translated, glyph_ids)
            except (UnicodeEncodeError, ValueError) as error:
                errors.append(f'{row["rom_address"]}: {error}')
                continue
            original_length = len(bytes.fromhex(row["original_hex"]))
            encoded_rows.append({
                "pool": row["pool"],
                "rom_address": row["rom_address"],
                "terminator": row["terminator"],
                "encoded_hex": payload.hex(" ").upper(),
                "original_length": original_length,
                "encoded_length": len(payload),
            })

    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        json.dumps({"strings": encoded_rows, "errors": errors}, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    print(f"Encoded {len(encoded_rows)} strings; {len(errors)} validation errors.")
    if errors:
        for error in errors:
            print(error)
        raise SystemExit(1)


if __name__ == "__main__":
    main()
