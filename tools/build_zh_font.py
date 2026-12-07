#!/usr/bin/env python3
"""Build a custom 16x16 1bpp font and code map for the Mega Drive renderer."""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

BIG5_LEADS = range(0xA1, 0xFA)
BIG5_TRAILS = [*range(0x40, 0x7F), *range(0xA1, 0xFF)]
BIG5_CODES = [lead * 256 + trail for lead in BIG5_LEADS for trail in BIG5_TRAILS]
BIG5_INDEX = {code: index for index, code in enumerate(BIG5_CODES)}


def translated_characters(csv_path: Path) -> list[str]:
    chars: set[str] = set()
    with csv_path.open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            for ch in row.get("traditional_chinese", ""):
                if ord(ch) > 0x7F:
                    chars.add(ch)
    return sorted(chars, key=lambda ch: ch.encode("big5"))


def render_glyph(character: str, font: ImageFont.FreeTypeFont) -> bytes:
    image = Image.new("L", (16, 16), 255)
    draw = ImageDraw.Draw(image)
    # The reference ROM's bitmap font uses sturdy strokes; a one-pixel outline
    # keeps thin CJK strokes legible after 1bpp conversion.
    bounds = draw.textbbox((0, 0), character, font=font, stroke_width=1)
    width = bounds[2] - bounds[0]
    height = bounds[3] - bounds[1]
    x = (16 - width) // 2 - bounds[0]
    y = (16 - height) // 2 - bounds[1]
    draw.text((x, y), character, font=font, fill=0, stroke_width=1, stroke_fill=0)
    pixels = image.load()

    # The reference ROM stores four 8x8 1bpp blocks per 16x16 glyph.
    # Required order: top-left, top-right, bottom-left, bottom-right.
    packed = bytearray()
    for x0, y0 in ((0, 0), (8, 0), (0, 8), (8, 8)):
        for y8 in range(8):
            mask = 0
            for x8 in range(8):
                if pixels[x0 + x8, y0 + y8] < 160:
                    mask |= 1 << (7 - x8)
            packed.append(mask)
    return bytes(packed)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    parser.add_argument("--font", required=True, help="CJK .ttf/.otf/.ttc font path")
    parser.add_argument("--tiles", default="build/zh_font_tiles.bin")
    parser.add_argument("--index", default="build/zh_font_index.csv")
    parser.add_argument("--lookup", default="build/zh_big5_lookup.bin")
    args = parser.parse_args()

    chars = translated_characters(Path(args.csv))
    if not chars:
        raise SystemExit("No translated Chinese characters found in the CSV.")
    if len(chars) > 0xFFFF:
        raise SystemExit("Too many glyphs for the 16-bit glyph index.")

    font = ImageFont.truetype(args.font, 16)
    tile_path, index_path, lookup_path = map(Path, (args.tiles, args.index, args.lookup))
    for path in (tile_path, index_path, lookup_path):
        path.parent.mkdir(parents=True, exist_ok=True)

    lookup = bytearray(b"\xFF\xFF" * len(BIG5_CODES))
    with tile_path.open("wb") as tile_file, index_path.open(
        "w", encoding="utf-8-sig", newline=""
    ) as index_file:
        # The reference renderer subtracts $8140 before indexing the font.
        # Its first usable CJK code is $8147, so reserve seven leading glyph slots.
        tile_file.write(bytes(7 * 32))
        writer = csv.writer(index_file)
        writer.writerow(["glyph_id", "unicode", "character", "big5_code", "renderer_code", "tile_offset"])
        for glyph_id, character in enumerate(chars):
            encoded = character.encode("big5")
            if len(encoded) != 2:
                raise SystemExit(f"Character is not a two-byte Big5 glyph: {character}")
            big5_code = (encoded[0] << 8) | encoded[1]
            if big5_code not in BIG5_INDEX:
                raise SystemExit(f"Big5 code outside supported ranges: {character} {big5_code:04X}")
            table_index = BIG5_INDEX[big5_code]
            lookup[table_index * 2:table_index * 2 + 2] = glyph_id.to_bytes(2, "big")
            tile_file.write(render_glyph(character, font))
            writer.writerow([
                glyph_id, f"U+{ord(character):04X}", character,
                f"{big5_code:04X}", f"0x{0x8147 + glyph_id:04X}", f"0x{(glyph_id + 7) * 32:06X}",
            ])

    lookup_path.write_bytes(lookup)
    print(f"Built {len(chars)} 16x16 1bpp glyphs; font={tile_path.stat().st_size} bytes; "
          f"Big5 lookup={len(lookup)} bytes.")


if __name__ == "__main__":
    main()
