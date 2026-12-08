#!/usr/bin/env python3
"""Render the supplied 16x16 1bpp CJK font bank as a labelled PNG contact sheet.

Each glyph is 32 bytes stored as four 8x8 blocks in this order:
top-left, top-right, bottom-left, bottom-right.
"""
from __future__ import annotations

import argparse
from pathlib import Path


def decode_glyph(data: bytes) -> list[list[int]]:
    if len(data) != 32:
        raise ValueError("A 16x16 1bpp glyph must contain exactly 32 bytes")
    pixels = [[0] * 16 for _ in range(16)]
    offset = 0
    for x0, y0 in ((0, 0), (8, 0), (0, 8), (8, 8)):
        for y in range(8):
            value = data[offset]
            offset += 1
            for x in range(8):
                pixels[y0 + y][x0 + x] = (value >> (7 - x)) & 1
    return pixels


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--columns", type=int, default=12)
    parser.add_argument("--scale", type=int, default=3)
    parser.add_argument("--limit", type=int, default=0, help="0 means all glyphs")
    args = parser.parse_args()
    if args.columns < 1 or args.scale < 1:
        parser.error("columns and scale must be positive")
    data = args.font.read_bytes()
    if not data or len(data) % 32:
        parser.error("font bank must be a non-empty multiple of 32 bytes")
    try:
        from PIL import Image, ImageDraw
    except ImportError as exc:
        raise SystemExit("Pillow is required: python -m pip install pillow") from exc
    total = len(data) // 32
    count = min(total, args.limit) if args.limit else total
    rows = (count + args.columns - 1) // args.columns
    cell = 16 * args.scale
    label = max(12, args.scale * 3)
    image = Image.new('RGB', (args.columns * cell, rows * (cell + label)), (24, 24, 24))
    draw = ImageDraw.Draw(image)
    for index in range(count):
        glyph = decode_glyph(data[index * 32:(index + 1) * 32])
        x0 = (index % args.columns) * cell
        y0 = (index // args.columns) * (cell + label)
        for y in range(16):
            for x in range(16):
                shade = 245 if glyph[y][x] else 12
                draw.rectangle((x0 + x * args.scale, y0 + y * args.scale,
                                x0 + (x + 1) * args.scale - 1,
                                y0 + (y + 1) * args.scale - 1), fill=(shade, shade, shade))
        draw.text((x0 + 2, y0 + cell + 1), f'{index:03X}', fill=(255, 120, 120))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    image.save(args.output)
    print(f"Glyphs: {count}/{total}; format: 16x16 1bpp; bytes per glyph: 32")
    print(f"Output: {args.output}")


if __name__ == "__main__":
    main()