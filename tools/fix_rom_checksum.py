#!/usr/bin/env python3
"""Recalculate the Sega Mega Drive / Genesis ROM header checksum."""
from __future__ import annotations

import argparse
from pathlib import Path

CHECKSUM_OFFSET = 0x18E
CHECKSUM_START = 0x200
EXPECTED_ROM_SIZE = 0x100000


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", help="ROM image to patch in place")
    args = parser.parse_args()

    path = Path(args.rom)
    data = bytearray(path.read_bytes())
    if len(data) != EXPECTED_ROM_SIZE:
        raise SystemExit(
            f"Expected a 1 MiB Mega Drive ROM, got {len(data)} bytes."
        )
    data[CHECKSUM_OFFSET:CHECKSUM_OFFSET + 2] = b"\x00\x00"
    checksum = sum(
        int.from_bytes(data[offset:offset + 2], "big")
        for offset in range(CHECKSUM_START, len(data), 2)
    ) & 0xFFFF
    data[CHECKSUM_OFFSET:CHECKSUM_OFFSET + 2] = checksum.to_bytes(2, "big")
    path.write_bytes(data)
    print(f"Genesis header checksum: 0x{checksum:04X}")


if __name__ == "__main__":
    main()
