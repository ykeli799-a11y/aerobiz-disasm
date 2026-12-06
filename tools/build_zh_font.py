#!/usr/bin/env python3
"""Build 8x8 Mega Drive 4bpp font tiles from translated CSV characters.

The source font is an external TrueType/OpenType CJK font. Glyphs are rendered
at 16x16 and reduced to 8x8 with stroke-preserving 2x2 pooling. Each output
tile is 32 bytes in Genesis planar-nibble pixel order.
"""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


def translated_characters(csv_path: Path) -> list[str]:
    chars: set[str] = set()
    with csv_path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            value = row.get("traditional_chinese", "")
            chars.update(ch for ch in value if ord(ch) > 0x7F)
    return sorted(chars, key=ord)


def render_glyph(character: str, font: ImageFont.FreeTypeFont) -> list[int]:
    image = Image.new("L", (16, 16), 255)
    draw = ImageDraw.Draw(image)
    bounds = draw.textbbox((0, 0), character, font=font)
    width = bounds[2] - bounds[0]
    height = bounds[3] - bounds[1]
    x = (16 - width) // 2 - bounds[0]
    y = (16 - height) // 2 - bounds[1]
    draw.text((x, y), character, font=font, fill=0)
    pixels = image.load()

    result: list[int] = []
    for tile_y in range(1):
        for tile_x in range(1):
            for row in range(8):
                for pair in range(4):
                    values = []
                    for dx in range(2):
                        px = tile_x * 8 + pair * 2 + dx
                        py = tile_y * 8 + row
                        block = [
                            pixels[px * 2 + sx, py * 2 + sy]
                            for sx in range(2) for sy in range(2)
                        ]
                        values.append(7 if min(block) < 160 else 0)
                    result.append((values[0] << 4) | values[1])
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    parser.add_argument("--font", required=True, help="CJK .ttf/.otf/.ttc font path")
    parser.add_argument("--tiles", default="build/zh_font_tiles.bin")
    parser.add_argument("--index", default="build/zh_font_index.csv")
    args = parser.parse_args()

    chars = translated_characters(Path(args.csv))
    if not chars:
        raise SystemExit("No translated Chinese characters found in the CSV.")

    font = ImageFont.truetype(args.font, 16)
    tile_path = Path(args.tiles)
    index_path = Path(args.index)
    tile_path.parent.mkdir(parents=True, exist_ok=True)
    index_path.parent.mkdir(parents=True, exist_ok=True)

    with tile_path.open("wb") as binary, index_path.open(
        "w", encoding="utf-8-sig", newline=""
    ) as index_file:
        writer = csv.writer(index_file)
        writer.writerow(["glyph_id", "unicode", "character", "tile_offset"])
        for glyph_id, character in enumerate(chars):
            tile_offset = glyph_id * 32
            binary.write(bytes(render_glyph(character, font)))
            writer.writerow([
                glyph_id,
                f"U+{ord(character):04X}",
                character,
                f"0x{tile_offset:06X}",
            ])

    print(f"Built {len(chars)} glyphs ({len(chars) * 32} bytes).")


if __name__ == "__main__":
    main()
