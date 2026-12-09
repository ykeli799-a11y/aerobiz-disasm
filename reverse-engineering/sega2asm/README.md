# Aerobiz Supersonic — sega2asm ROM probe

The verified Traditional Chinese reference ROM is a local input and is intentionally not committed to this repository.

## Actual run

The built Linux executable was run against the user's 1 MiB ROM:
- Header recognized as SEGA GENESIS; product code `GM T-76136 -00`.
- 68000 code at `$003F72-$004828` was disassembled.
- Map graphics pointer table at `$0B753C` yields `$0B1CAA`, `$0B22C8`, `$0B432C`, `$0B5A22`, `$0B64F0`.
- City-record pointer table at `$05E680` yields 24 pointers in `$0E390C-$0E39B0`.

## Important correction

The earlier compression-signature scan reports KOEI LZSS-like byte patterns at `$0040D2` and `$00443A`, but those offsets are inside executable code. This must not be treated as proof that the map assets use the KOEI LZSS decoder.

The original map loader calls the game's own routine at `$003FEC`. That routine uses helper `$003F72`, reads source data through A1, writes decoded bytes through A0, and stops on its in-stream terminator. This is the decoder to reverse-engineer for the map assets. The five map pointers are verified, but stream lengths and decoded output have not yet been verified.

The pointer-table segments in the YAML now use explicit data hints with byte lengths (20 bytes for five longwords; 96 bytes for 24 longwords), rather than letting the disassembler misinterpret pointer bytes as 68000 instructions.

## Reproducible table extraction

Run:

```sh
python3 reverse-engineering/sega2asm/tools/extract_rom_tables.py /path/to/local/verified-rom.md --output build/rom_tables.json
python3 -m unittest reverse-engineering/sega2asm/tools/test_extract_rom_tables.py -v
```

The extractor emits the ROM SHA-256, table offsets, pointers and short byte prefixes. It deliberately does not invent compressed lengths or claim graphics have been decoded.
