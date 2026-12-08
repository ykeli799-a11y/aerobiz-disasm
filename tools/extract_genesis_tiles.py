#!/usr/bin/env python3
"""Extract Mega Drive / Genesis 4bpp tiles from an Aerobiz ROM range.

Example:
  python tools/extract_genesis_tiles.py --rom aerobiz.bin --offset 0x490A4 \
      --length 0x6F5C --output spritebank.png --columns 16 --scale 5

This produces a grayscale contact sheet with tile indices. Palette colours and
screen tilemaps are intentionally not guessed; they must be recovered separately.
"""
from __future__ import annotations

import argparse
from pathlib import Path


def decode_tile(data: bytes) -> list[int]:
    """Decode one 32-byte Genesis 8x8 4bpp tile into 64 palette indices."""
    if len(data) != 32:
        raise ValueError("A Genesis 8x8 4bpp tile must contain exactly 32 bytes")
    pixels: list[int] = []
    for y in range(8):
        row = data[y * 4 : y * 4 + 4]
        for x in range(8):
            bit = 7 - x
            value = 0
            for plane in range(4):
                value |= ((row[plane] >> bit) & 1) << plane
            pixels.append(value)
    return pixels


def write_png(tiles: list[list[int]], output: Path, columns: int, scale: int) -> None:
    try:
        from PIL import Image, ImageDraw
    except ImportError as exc:
        raise SystemExit("Pillow is required: python -m pip install pillow") from exc

    rows = (len(tiles) + columns - 1) // columns
    cell = 8 * scale
    label_height = max(12, scale * 3)
    image = Image.new("RGB", (columns * cell, rows * (cell + label_height)), (28, 28, 28))
    draw = ImageDraw.Draw(image)

    for index, pixels in enumerate(tiles):
        tile_x = (index % columns) * cell
        tile_y = (index // columns) * (cell + label_height)
        for y in range(8):
            for x in range(8):
                shade = pixels[y * 8 + x] * 17
                x0 = tile_x + x * scale
                y0 = tile_y + y * scale
                draw.rectangle((x0, y0, x0 + scale - 1, y0 + scale - 1),
                               fill=(shade, shade, shade))
        draw.text((tile_x + 2, tile_y + cell + 1), f"{index:04X}", fill=(255, 96, 96))

    output.parent.mkdir(parents=True, exist_ok=True)
    image.save(output)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rom", required=True, type=Path)
    parser.add_argument("--offset", required=True, type=lambda value: int(value, 0))
    parser.add_argument("--length", required=True, type=lambda value: int(value, 0))
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--columns", type=int, default=16)
    parser.add_argument("--scale", type=int, default=4)
    args = parser.parse_args()

    if args.offset < 0 or args.length <= 0 or args.columns <= 0 or args.scale <= 0:
        parser.error("offset must be nonnegative; length, columns, and scale must be positive")

    rom = args.rom.read_bytes()
    end = args.offset + args.length
    if end > len(rom):
        parser.error(f"requested ROM range ends at 0x{end:X}, beyond file size 0x{len(rom):X}")

    region = rom[args.offset:end]
    tile_bytes = len(region) // 32 * 32
    if tile_bytes == 0:
        parser.error("selected range contains no complete 32-byte tiles")
    remainder = len(region) - tile_bytes
    tiles = [decode_tile(region[pos : pos + 32]) for pos in range(0, tile_bytes, 32)]
    write_png(tiles, args.output, args.columns, args.scale)
    print(f"ROM: {args.rom}")
    print(f"Range: 0x{args.offset:06X}-0x{end - 1:06X}")
    print(f"Tiles: {len(tiles)} (8x8, 4bpp); ignored trailing bytes: {remainder}")
    print(f"Output: {args.output}")


if __name__ == "__main__":
    main()
