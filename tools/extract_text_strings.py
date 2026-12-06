#!/usr/bin/env python3
"""Extract printable text strings from the known Aerobiz Supersonic text pools.

The disassembly stores bytes as big-endian dc.w words with a ROM-address comment.
This tool inventories the original ASCII strings without changing the ROM source.
"""
from __future__ import annotations

import argparse
import csv
import re
from pathlib import Path

WORD_LINE = re.compile(r"^\s*dc\.w\s+(.*?)\s*;\s*\$([0-9A-Fa-f]{6})\s*$")
WORD = re.compile(r"\$([0-9A-Fa-f]{4})")
DEFAULT_RANGES = (
    (0x040000, 0x04554F, "GameStatusText"),
    (0x045550, 0x0463FF, "NameStringPools"),
)


def read_addressed_bytes(source: Path) -> dict[int, int]:
    memory: dict[int, int] = {}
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
            if not (0x20 <= value <= 0x7E):
                break
            data.append(value)
            address += 1
        if data and address in memory and memory[address] in (0x00, 0xFF):
            terminator = memory[address]
            yield {
                "pool": pool,
                "rom_address": f"${first:06X}",
                "terminator": f"${terminator:02X}",
                "original_hex": data.hex(" ").upper(),
                "english": data.decode("ascii"),
                "traditional_chinese": "",
                "notes": "",
            }
            address += 1
        else:
            address = max(address, first + 1)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("section", nargs="?", default="disasm/sections/section_040000.asm")
    parser.add_argument("-o", "--output", default="localization/zh_TW/string_catalog.csv")
    args = parser.parse_args()

    source = Path(args.section)
    output = Path(args.output)
    memory = read_addressed_bytes(source)
    rows = []
    for start, end, pool in DEFAULT_RANGES:
        rows.extend(extract(memory, start, end, pool))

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
    print(f"Extracted {len(rows)} strings to {output}")


if __name__ == "__main__":
    main()
