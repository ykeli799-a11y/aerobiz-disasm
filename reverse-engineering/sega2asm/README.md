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


## Verified map-loader call path (Traditional Chinese ROM)

The local ROM was independently disassembled over `$03C1B8-$03C69C`. This is the map-loading routine itself, not an inferred USA-ROM address. It calls the game decompressor at `$003FEC`, which uses the bit-reader helper at `$003F72`, and stages output at `$FF1804`. The decoded tiles are uploaded by the routine at `$004668`.

The loader gives the expected decoded output sizes through its tile-upload counts (one tile = 32 bytes):
- pointer 1 `$0B1CAA`: 1 tile / 32 bytes, VRAM tile `$00BF`.
- pointer 2 `$0B22C8`: `$2E0` tiles / 23,552 bytes, VRAM base `$00C0`.
- pointer 3 `$0B432C`: `$200` tiles / 16,384 bytes, VRAM base `$0400`.
- pointer 4 `$0B5A22`: `$120` tiles / 9,216 bytes, VRAM base `$0400`.
- pointer 5 `$0B64F0`: the follow-up map code at `$03C6CE` and `$03C97A` decompresses it and uploads `$1A0` tiles / 13,312 bytes to VRAM base `$0400` on both paths.

The follow-up code also confirms pointer 5 `$0B64F0` is used twice, at `$03C6CE` and `$03C97A`; both paths call `$003FEC` and upload `$1A0` tiles to VRAM `$0400`. This resolves the fifth pointer's use in the map sequence. The same routine references map overlay data at `$07486E`, `$074AEE`, `$07586E`, `$07596E`, `$075A6E`, and palette strips at `$076F16`, `$076F36`, `$076F96`, `$076F76`, `$076F56`.

Artifacts:
- `extracted/asia_map_loader_verified.asm`: verified loader excerpt.
- `extracted/asia_map_asset_manifest.json`: all five pointer entries, expected upload sizes, and overlay/palette manifest.
- `extracted/asia_map_asset5_calls.asm`: the two verified fifth-asset call sites.
- `extracted/asia_map_graphics_pointers.asm`: five pointer values.

The output sizes above are upload expectations from the loader, not proof that the compressed streams have already been decoded. The decompressor still needs an exact implementation and byte-for-byte validation.
