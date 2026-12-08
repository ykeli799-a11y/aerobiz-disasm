#!/usr/bin/env python3
"""Locate and extract the supplied Traditional Chinese font bank from a ROM.

The font bank is treated as opaque bytes here. Its glyph packing and tile
ordering must be established from the game's renderer before decoding.
"""
from __future__ import annotations

import argparse
import hashlib
from pathlib import Path


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, type=Path, help="Verified Traditional Chinese ROM")
    parser.add_argument("--font", required=True, type=Path, help="Supplied original_font.bin")
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()

    rom = args.rom.read_bytes()
    font = args.font.read_bytes()
    if not font:
        parser.error("font file is empty")
    positions: list[int] = []
    start = 0
    while True:
        found = rom.find(font, start)
        if found < 0:
            break
        positions.append(found)
        start = found + 1
    if len(positions) != 1:
        parser.error(f"expected one exact font-bank match in ROM; found {len(positions)}")
    offset = positions[0]
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(rom[offset : offset + len(font)])
    print(f"ROM SHA256: {sha256(rom)}")
    print(f"Font SHA256: {sha256(font)}")
    print(f"Font bank offset: 0x{offset:06X}")
    print(f"Font bank length: 0x{len(font):X} ({len(font)} bytes)")
    print(f"Verified extraction: {args.output}")


if __name__ == "__main__":
    main()