# Aerobiz Supersonic — sega2asm ROM probe

This folder contains the reproducible extraction configuration for the verified Traditional Chinese reference ROM.

## Privacy / input

The ROM is intentionally **not stored in this repository**. The local test used the user's Library copy:

`AEROBIZ_SUPERSONIC_繁體中文_已驗證參考ROM.md`

Run from the repository root after building the tool and placing the ROM at the configured local path:

```sh
sega2asm reverse-engineering/sega2asm/aerobiz_zh_tw.yaml
```

## Actual local run — completed

The built Linux executable from GitHub Actions artifact `sega2asm-linux-amd64` was downloaded, unpacked, and run against the 1 MiB verified ROM.

Observed output:
- ROM recognized as SEGA GENESIS, size 1,048,576 bytes.
- Header read successfully: product code `GM- T-76136 -00`, copyright `(C)T-76 1994.DEC`, checksum `$4620`, region `U`.
- Domestic title bytes are displayed as garbled Japanese text by the default output encoding; this is an encoding/display issue, not evidence that the ROM is damaged.
- `detect` found KOEI LZSS signatures at `$0040D2` and `$00443A`.
- The `$003F72-$004828` range was disassembled into a 21,033-byte 68000 assembly file.
- The Asia map graphics pointer table at `$0B753C` was read directly and contains:
  `$0B1CAA`, `$0B22C8`, `$0B432C`, `$0B5A22`, `$0B64F0`.
- The 24 longwords at `$05E680` were extracted as pointers into the `$0E390C-$0E39B0` range.
- Output files were produced for the header, decompression routine range, graphics pointer table and city pointer table.

## Important interpretation

The tool successfully reads the ROM, detects compression signatures, disassembles code and extracts pointer tables. This is a real, successful use of the new tool on the user's ROM.

It does **not** mean the original map has already been decoded. A first attempt to feed the five map pointers directly to `gfxcomp/lzsskoei` failed with invalid back-reference errors. Those offsets are pointer targets, but the correct stream boundaries / decoding setup still need to be established from the original loader and decompressor call path. The emitted raw tile previews from that failed attempt are not valid map artwork and must not be used in the game.

## Next reverse-engineering step

Use the original map-loading routine `LoadMapGraphics` and decompression routine `LZ_Decompress` as the starting point. Trace the actual source pointers, destination buffers, expected decompressed lengths, and any wrapper/header handling in the **Traditional Chinese ROM**. Then decode tile graphics, palettes, tilemap/layout and overlay resources separately.

No ROM image is committed to this repository.
