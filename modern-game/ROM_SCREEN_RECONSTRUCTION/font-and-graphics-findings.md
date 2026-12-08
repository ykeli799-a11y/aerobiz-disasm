# ROM Asset Findings — Verified Traditional Chinese Font Bank

Status: binary inspection completed; font-bank location verified. Glyph decoding and screen rendering are still pending.

## Verified input files

| Input | Size | SHA-256 |
|---|---:|---|
| Original ROM | 1,048,576 bytes | `144e743cb18319c9f4594ddb5ce41c7f45dccf9b128c1b214e8fe1feccee4964` |
| Verified Traditional Chinese ROM | 1,048,576 bytes | `93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819` |
| `original_font.bin` | 27,840 bytes | `15cc97ed05023f8dd6b45841719261c344ef2b3e9cf8f0d6fa004a93ae012c1d` |

The Chinese ROM differs from the original ROM at 142,765 byte positions. The original ROM and Chinese ROM are not interchangeable test inputs; use the original for layout/graphics comparison and the verified Chinese ROM for localized glyph/string verification.

## Confirmed font-bank location

- `original_font.bin` is an exact byte-for-byte match to one contiguous region in the verified Traditional Chinese ROM.
- Start offset: `0x0C2000`.
- End offset (exclusive): `0x0C8CC0`.
- Length: `27,840` bytes (`0x6CC0`).
- The match is unique in the supplied Chinese ROM.
- The existing Chinese text renderer at `$0FD000` confirms the format: **16×16 pixels, 1bpp, 32 bytes per glyph**. Each glyph is stored as four 8×8 blocks in the order top-left, top-right, bottom-left, bottom-right. The renderer calculates a glyph offset from its character code relative to `$8140`, multiplied by 32. A 4bpp Genesis tile decoder is therefore the wrong decoder for this font bank.

## Reproducible extraction

The renderer and format are documented in `disasm/modules/68k/text/ChineseTextRenderer.asm` and `localization/zh_TW/FONT_AND_RENDERING_ANALYSIS.md`. The glyph sheet utility decodes the confirmed 16×16 1bpp quadrant order:

```bash
python tools/extract_zh_glyph_sheet.py --font /path/to/original_font.bin --output build/zh_glyphs.png --columns 12 --scale 3
```


Use the new utility:

```bash
python tools/extract_zh_font_bank.py \
  --rom /path/to/AEROBIZ_SUPERSONIC_繁體中文_已驗證參考ROM.md \
  --font /path/to/original_font.bin \
  --output build/assets/zh_font_bank.bin
```

The utility searches for the exact byte sequence, requires exactly one match, writes the extracted bytes, and prints hashes and offset. It does not modify either ROM.

## Rendering implementation clues from disassembly

- `DecompressVDPTiles` at `$004342` is a bitstream decoder that writes decoded bytes directly to the VDP data port. Its control-byte tokens distinguish literal bytes and back-references.
- `VRAMBulkLoad` at `$01D568` transfers uncompressed tile data to VRAM in chunks. Its tile base is converted to a byte offset by multiplying by 32.
- `TilePlacement` at `$01E044` constructs tilemap attributes from row/column, tile ID, palette/priority bits, and width/height before dispatching GameCommand `$0F`.
- `LoadScreenPalette` at `$0100F2` loads a 16-entry palette from ROM `$076ACE`, copies player marker positions, loads the map tileset from `$04A63A`, and draws the 21×8 map strip from `$04A5DA` using palette 6.
- `RenderDisplayBuffer` uses the map descriptor at `$04A5B8`, decompresses the background resource at descriptor offset `+$82`, loads it at VRAM tile `$25`, and draws the map strip descriptor at `+$22`.

Important distinction: `DecompressVDPTiles` is not automatically the same routine/format as the `LZ_Decompress` calls used by the map descriptor. Do not feed every compressed block to one decoder without checking its call site and output size.

## Next technical tasks

1. Trace the text drawing functions to identify the font-bank glyph layout and character-code lookup table.
2. Trace `LZ_Decompress` at `$003FEC` separately from `DecompressVDPTiles` and validate it against known resource blocks.
3. Decode the map background, tile strip, palette, and tilemap descriptor as a single coordinated asset set.
4. Render one exact in-game screen using original-resolution tile coordinates before attempting any 90% visual score.

No ROM binary or copyrighted game assets are committed by this change. The extractor consumes user-supplied local files.