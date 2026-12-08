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

FONT_BASE = 0x0C2000
FONT_LIMIT = 0x0D0000
RESERVED_GLYPHS = 7
RENDERER_CODE_BASE = 0x8147
RENDERER_CODE_LIMIT = 0x8FFF
MAX_GLYPHS = min(
    (FONT_LIMIT - FONT_BASE) // 32 - RESERVED_GLYPHS,
    RENDERER_CODE_LIMIT - RENDERER_CODE_BASE + 1,
)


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
    if character == "、":
        # CJK enumeration comma is naturally tiny in many 16px fonts.
        # Rasterize larger, then fit it into a clear lower-right punctuation cell.
        large_font = ImageFont.truetype(font.path, 32)
        large = Image.new("L", (48, 48), 255)
        large_draw = ImageDraw.Draw(large)
        bounds = large_draw.textbbox((0, 0), character, font=large_font)
        large_draw.text((-bounds[0], -bounds[1]), character, font=large_font, fill=0)
        ink = large.crop((0, 0, bounds[2] - bounds[0], bounds[3] - bounds[1]))
        ink.thumbnail((7, 9), Image.Resampling.LANCZOS)
        image.paste(ink, (8, 6))
    else:
        # The original ROM uses thin 1bpp strokes. Do not add an outline:
        # a one-pixel stroke expansion more than doubles ink coverage at 16px.
        bounds = draw.textbbox((0, 0), character, font=font)
        width = bounds[2] - bounds[0]
        height = bounds[3] - bounds[1]
        x = (16 - width) // 2 - bounds[0]
        y = (16 - height) // 2 - bounds[1]
        draw.text((x, y), character, font=font, fill=0)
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
    if len(chars) > MAX_GLYPHS:
        raise SystemExit(
            f"Too many glyphs: {len(chars)}; maximum is {MAX_GLYPHS} "
            "for the $0C2000-$0CFFFF font area and $8147-$8FFF code range."
        )

    font = ImageFont.truetype(args.font, 16)
    tile_path, index_path, lookup_path = map(Path, (args.tiles, args.index, args.lookup))
    for path in (tile_path, index_path, lookup_path):
        path.parent.mkdir(parents=True, exist_ok=True)

    lookup = bytearray(b"\xFF\xFF" * len(BIG5_CODES))
    with tile_path.open("wb") as tile_file, index_path.open(
        "w", encoding="utf-8-sig", newline=""
    ) as index_file:
        # The renderer indexes from $8140, but custom CJK codes begin at $8147.
        # Keep the seven reserved slots so code $8147 maps to glyph slot 7.
        tile_file.write(bytes(RESERVED_GLYPHS * 32))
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
                f"{big5_code:04X}", f"0x{RENDERER_CODE_BASE + glyph_id:04X}", f"0x{(glyph_id + RESERVED_GLYPHS) * 32:06X}",
            ])

    lookup_path.write_bytes(lookup)
    print(f"Built {len(chars)} 16x16 1bpp glyphs; font={tile_path.stat().st_size} bytes; "
          f"Big5 lookup={len(lookup)} bytes.")


if __name__ == "__main__":
    main()
