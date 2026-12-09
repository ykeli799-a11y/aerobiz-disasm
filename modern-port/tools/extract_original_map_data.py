#!/usr/bin/env python3
"""Extract the original city-name and route-map coordinate tables from an Aerobiz ROM.

The ROM itself is never copied or modified. The output is a small JSON catalog
that the modern renderer can consume as independent city objects.
"""
from __future__ import annotations

import argparse
import json
import struct
from pathlib import Path
from typing import Any

CITY_COUNT = 89
CITY_NAME_POINTER_TABLE = 0x05E680
CITY_ROUTE_POSITION_TABLE = 0x05E948
ASIA_CITY_CODES = (
    9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
    64, 65, 66, 67, 68,
)


def read_c_string(rom: bytes, offset: int) -> str:
    if offset < 0 or offset >= len(rom):
        raise ValueError(f"City name pointer outside ROM: 0x{offset:X}")
    end = rom.find(b"\x00", offset)
    if end < 0:
        raise ValueError(f"Unterminated city name at ROM offset 0x{offset:X}")
    raw = rom[offset:end]
    if not raw:
        raise ValueError(f"Empty city name at ROM offset 0x{offset:X}")
    return raw.decode("ascii")


def extract_city_catalog(rom: bytes) -> dict[str, Any]:
    if len(rom) != 0x100000:
        raise ValueError(f"Expected a 1 MiB ROM, got {len(rom)} bytes")

    cities: list[dict[str, Any]] = []
    for city_code in range(CITY_COUNT):
        name_pointer = struct.unpack_from(
            ">I", rom, CITY_NAME_POINTER_TABLE + city_code * 4
        )[0]
        packed_position = struct.unpack_from(
            ">H", rom, CITY_ROUTE_POSITION_TABLE + city_code * 2
        )[0]
        name = read_c_string(rom, name_pointer)
        cities.append(
            {
                "city_code": city_code,
                "name": name,
                "x": (packed_position >> 8) & 0xFF,
                "y": packed_position & 0xFF,
                "packed_position": f"0x{packed_position:04X}",
                "name_pointer": f"0x{name_pointer:06X}",
            }
        )

    return {
        "source": "user-supplied Aerobiz Supersonic ROM",
        "city_count": CITY_COUNT,
        "city_name_pointer_table": f"0x{CITY_NAME_POINTER_TABLE:06X}",
        "city_route_position_table": f"0x{CITY_ROUTE_POSITION_TABLE:06X}",
        "asia_city_codes": list(ASIA_CITY_CODES),
        "cities": cities,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path, help="Path to the user's 1 MiB ROM")
    parser.add_argument("-o", "--output", type=Path, help="Output JSON path")
    args = parser.parse_args()

    catalog = extract_city_catalog(args.rom.read_bytes())
    rendered = json.dumps(catalog, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.write_text(rendered, encoding="utf-8")
    else:
        print(rendered, end="")


if __name__ == "__main__":
    main()
