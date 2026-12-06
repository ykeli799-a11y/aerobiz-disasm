#!/usr/bin/env python3
"""Extract Aerobiz Supersonic ASCII/control-code string pools into a CSV."""
from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path

WORD_LINE = re.compile(r"^\s*dc\.w\s+(.*?)\s*;\s*\$([0-9A-Fa-f]{6})\s*$")
WORD = re.compile(r"\$([0-9A-Fa-f]{4})")
DEFAULT_SOURCES = [
    "disasm/sections/section_030000.asm",
    "disasm/sections/section_040000.asm",
]
DEFAULT_RANGES = (
    (0x03E1AC, 0x03FFFF, "GameStrings"),
    (0x040000, 0x04554D, "GameStatusText"),
    (0x045550, 0x0463FF, "NameStringPools"),
)


def read_addressed_bytes(sources: list[Path]) -> dict[int, int]:
    memory: dict[int, int] = {}
    for source in sources:
        for line in source.read_text(encoding="utf-8").splitlines():
            match = WORD_LINE.match(line)
            if not match:
                continue
            address = int(match.group(2), 16)
            for word_match in WORD.finditer(match.group(1)):
                value = int(word_match.group(1), 16)
                memory[address] = (value >> 8) & 0xFF
                memory[address + 1] = value & 0xFF
                address += 2
    return memory


def visible_text(data: bytes) -> str:
    parts = []
    for value in data:
        if value == 0x0A:
            parts.append(r"\n")
        elif value == 0x0D:
            parts.append(r"\r")
        elif value == 0x09:
            parts.append(r"\t")
        elif value == 0x1B:
            parts.append(r"\x1B")
        elif 0x20 <= value <= 0x7E:
            parts.append(chr(value))
        else:
            parts.append(f"\\x{value:02X}")
    return "".join(parts)


def extract(memory: dict[int, int], start: int, end: int, pool: str):
    address = start
    while address <= end:
        if address not in memory:
            address += 1
            continue
        first = address
        data = bytearray()
        while address <= end and address in memory:
            value = memory[address]
            if value in (0x00, 0xFF):
                break
            data.append(value)
            address += 1
        if data and address in memory and memory[address] in (0x00, 0xFF):
            terminator = memory[address]
            if any(0x20 <= value <= 0x7E for value in data):
                yield {
                    "pool": pool,
                    "rom_address": f"${first:06X}",
                    "terminator": f"${terminator:02X}",
                    "original_hex": data.hex(" ").upper(),
                    "english": visible_text(bytes(data)),
                    "traditional_chinese": "",
                    "notes": "",
                }
            address += 1
        else:
            address = max(address, first + 1)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sources", nargs="*", help="section assembly files")
    parser.add_argument("-o", "--output", default="localization/zh_TW/string_catalog.csv")
    args = parser.parse_args()

    source_paths = [Path(p) for p in (args.sources or DEFAULT_SOURCES)]
    missing = [str(path) for path in source_paths if not path.is_file()]
    if missing:
        parser.error("missing source file(s): " + ", ".join(missing))

    memory = read_addressed_bytes(source_paths)
    rows = []
    seen = set()
    for start, end, pool in DEFAULT_RANGES:
        for row in extract(memory, start, end, pool):
            key = (row["rom_address"], row["original_hex"])
            if key not in seen:
                seen.add(key)
                rows.append(row)

    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.DictWriter(
            handle,
            fieldnames=[
                "pool", "rom_address", "terminator", "original_hex",
                "english", "traditional_chinese", "notes",
            ],
        )
        writer.writeheader()
        writer.writerows(rows)
    print(f"Extracted {len(rows)} strings from {len(source_paths)} section files to {output}")


if __name__ == "__main__":
    main()
