#!/usr/bin/env python3
"""Inspect a PlumSG VDP1 dump and export Genesis tile/palette reference sheets."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

from PIL import Image, ImageDraw

HEADER_SIZE = 8
VRAM_SIZE = 0x10000
CRAM_WORDS = 64
VSRAM_WORDS = 40
REGISTER_COUNT = 24
EXPECTED_SIZE = HEADER_SIZE + VRAM_SIZE + CRAM_WORDS * 2 + VSRAM_WORDS * 2 + REGISTER_COUNT


def decode_color(word: int) -> tuple[int, int, int]:
    red = (word >> 1) & 7
    green = (word >> 5) & 7
    blue = (word >> 9) & 7

    def level(value: int) -> int:
        return (value * 2 * 255) // 14

    return level(red), level(green), level(blue)


def decode_tile(tile_data: bytes) -> list[int]:
    if len(tile_data) != 32:
        raise ValueError("a Genesis 4bpp tile must be exactly 32 bytes")
    pixels = [0] * 64
    for y in range(8):
        row = y * 4
        for x in range(8):
            bit = 7 - x
            value = 0
            for plane in range(4):
                value |= ((tile_data[row + plane] >> bit) & 1) << plane
            pixels[y * 8 + x] = value
    return pixels


def parse_dump(path: Path) -> tuple[bytes, list[int], list[int], list[int]]:
    data = path.read_bytes()
    if len(data) != EXPECTED_SIZE:
        raise ValueError(f"invalid VDP1 size: expected {EXPECTED_SIZE}, got {len(data)}")
    if data[:4] != b"VDP1" or data[4] != 1:
        raise ValueError("invalid VDP1 header or unsupported version")
    cursor = HEADER_SIZE
    vram = data[cursor:cursor + VRAM_SIZE]
    cursor += VRAM_SIZE
    cram = [int.from_bytes(data[cursor + i * 2:cursor + i * 2 + 2], "big") for i in range(CRAM_WORDS)]
    cursor += CRAM_WORDS * 2
    vsram = [int.from_bytes(data[cursor + i * 2:cursor + i * 2 + 2], "big") for i in range(VSRAM_WORDS)]
    cursor += VSRAM_WORDS * 2
    registers = list(data[cursor:cursor + REGISTER_COUNT])
    return vram, cram, vsram, registers


def plane_base(reg: int, mask: int, shift: int) -> int:
    return (reg & mask) << shift


def build_summary(vram: bytes, cram: list[int], vsram: list[int], regs: list[int]) -> dict[str, Any]:
    h40 = bool(regs[12] & 0x01)
    width = 320 if h40 else 256
    height = 240 if regs[1] & 0x08 else 224
    plane_width_code = regs[16] & 0x03
    plane_height_code = (regs[16] >> 4) & 0x03
    plane_dimensions = {0: 32, 1: 64, 2: 128, 3: None}
    plane_a = plane_base(regs[2], 0x38, 10)
    plane_b = plane_base(regs[4], 0x07, 13)
    window = plane_base(regs[3], 0x3E if h40 else 0x3C, 10)
    sprite = plane_base(regs[5], 0x7F if h40 else 0x7E, 9)
    hscroll = plane_base(regs[13], 0x3F, 10)
    return {
        "format": "VDP1",
        "vram_bytes": len(vram),
        "cram_words": len(cram),
        "vsram_words": len(vsram),
        "registers": [f"0x{value:02X}" for value in regs],
        "screen_width": width,
        "screen_height": height,
        "h40_mode": h40,
        "plane_width_tiles": plane_dimensions[plane_width_code],
        "plane_height_tiles": plane_dimensions[plane_height_code],
        "plane_a_base": f"0x{plane_a:04X}",
        "plane_b_base": f"0x{plane_b:04X}",
        "window_base": f"0x{window:04X}",
        "sprite_table_base": f"0x{sprite:04X}",
        "hscroll_table_base": f"0x{hscroll:04X}",
        "vsram": [f"0x{value:04X}" for value in vsram],
        "vram_sha256": __import__("hashlib").sha256(vram).hexdigest(),
    }


def export_palette(cram: list[int], output: Path) -> None:
    scale = 24
    image = Image.new("RGB", (16 * scale, 4 * scale), (24, 24, 24))
    draw = ImageDraw.Draw(image)
    for palette in range(4):
        for color in range(16):
            rgb = decode_color(cram[palette * 16 + color])
            x = color * scale
            y = palette * scale
            draw.rectangle((x, y, x + scale - 1, y + scale - 1), fill=rgb)
    image.save(output)


def export_tiles(vram: bytes, cram: list[int], output_dir: Path) -> None:
    tile_count = len(vram) // 32
    columns = 32
    scale = 2
    image_width = columns * 8 * scale
    rows = (tile_count + columns - 1) // columns
    image_height = rows * 8 * scale

    for palette in range(4):
        image = Image.new("RGB", (image_width, image_height), (0, 0, 0))
        pixels = image.load()
        colors = [decode_color(cram[palette * 16 + index]) for index in range(16)]
        for tile_index in range(tile_count):
            tile = decode_tile(vram[tile_index * 32:(tile_index + 1) * 32])
            tile_x = (tile_index % columns) * 8 * scale
            tile_y = (tile_index // columns) * 8 * scale
            for y in range(8):
                for x in range(8):
                    color = colors[tile[y * 8 + x]]
                    for dy in range(scale):
                        for dx in range(scale):
                            pixels[tile_x + x * scale + dx, tile_y + y * scale + dy] = color
        image.save(output_dir / f"tiles-palette-{palette}.png")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dump", required=True, type=Path)
    parser.add_argument("--out-dir", required=True, type=Path)
    args = parser.parse_args()

    try:
        vram, cram, vsram, regs = parse_dump(args.dump)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    args.out_dir.mkdir(parents=True, exist_ok=True)
    (args.out_dir / "vram.bin").write_bytes(vram)
    export_palette(cram, args.out_dir / "palette.png")
    export_tiles(vram, cram, args.out_dir)

    summary = build_summary(vram, cram, vsram, regs)
    summary["source_dump"] = str(args.dump)
    (args.out_dir / "summary.json").write_text(
        json.dumps(summary, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    print(json.dumps(summary, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
