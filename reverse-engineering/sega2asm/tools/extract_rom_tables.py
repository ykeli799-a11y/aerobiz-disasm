#!/usr/bin/env python3
"""Extract verified Aerobiz Supersonic ROM pointer tables as structured JSON.

This deliberately does not guess compressed stream lengths or decode graphics.
The ROM image is a local input and is never copied into the repository.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
from pathlib import Path

ROM_SIZE = 0x100000
MAP_POINTER_TABLE = 0x0B753C
MAP_POINTER_COUNT = 5
CITY_POINTER_TABLE = 0x05E680
CITY_POINTER_COUNT = 24


def read_u32_be(data: bytes, offset: int) -> int:
    return struct.unpack_from(">I", data, offset)[0]


def extract(rom: bytes) -> dict:
    if len(rom) != ROM_SIZE:
        raise ValueError(f"Expected a 1 MiB ROM, got {len(rom)} bytes")
    map_ptrs = [read_u32_be(rom, MAP_POINTER_TABLE + i * 4) for i in range(MAP_POINTER_COUNT)]
    city_ptrs = [read_u32_be(rom, CITY_POINTER_TABLE + i * 4) for i in range(CITY_POINTER_COUNT)]
    for label, ptrs in (("map graphics", map_ptrs), ("city records", city_ptrs)):
        for pointer in ptrs:
            if pointer >= len(rom):
                raise ValueError(f"{label} pointer outside ROM: 0x{pointer:06X}")
    map_assets = [{
        "index": i + 1,
        "pointer_table_offset": f"0x{MAP_POINTER_TABLE + i * 4:06X}",
        "rom_offset": f"0x{pointer:06X}",
        "prefix_16_bytes_hex": rom[pointer:pointer + 16].hex(" "),
        "decoded_length": None,
        "status": "pointer verified; compressed stream boundary and decoder not yet verified",
    } for i, pointer in enumerate(map_ptrs)]
    city_records = [{
        "index": i + 1,
        "pointer_table_offset": f"0x{CITY_POINTER_TABLE + i * 4:06X}",
        "rom_offset": f"0x{pointer:06X}",
        "prefix_16_bytes_hex": rom[pointer:pointer + 16].hex(" "),
        "record_length": None,
        "status": "pointer verified; record schema and length not yet verified",
    } for i, pointer in enumerate(city_ptrs)]
    return {
        "format": "Aerobiz Supersonic Mega Drive ROM table extraction",
        "rom_size_bytes": len(rom),
        "rom_sha256": hashlib.sha256(rom).hexdigest(),
        "rom_header": {
            "console": rom[0x100:0x110].decode("ascii", "replace").strip(),
            "domestic_title_raw_hex": rom[0x120:0x150].hex(" "),
            "product_code_raw": rom[0x180:0x18E].decode("ascii", "replace").strip(),
        },
        "map_graphics_pointer_table": {
            "rom_offset": f"0x{MAP_POINTER_TABLE:06X}",
            "entry_count": MAP_POINTER_COUNT,
            "entries": map_assets,
        },
        "city_record_pointer_table": {
            "rom_offset": f"0x{CITY_POINTER_TABLE:06X}",
            "entry_count": CITY_POINTER_COUNT,
            "entries": city_records,
        },
    }


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("rom", type=Path)
    parser.add_argument("--output", type=Path, default=Path("build/rom_tables.json"))
    args = parser.parse_args()
    result = extract(args.rom.read_bytes())
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {args.output}: {MAP_POINTER_COUNT} map pointers, {CITY_POINTER_COUNT} city pointers")
    print(f"ROM SHA-256: {result['rom_sha256']}")


if __name__ == "__main__":
    main()
