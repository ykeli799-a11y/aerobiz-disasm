# Aerobiz Supersonic — sega2asm ROM probe

This folder contains a reproducible local extraction configuration for the verified Traditional Chinese reference ROM.

## Privacy / input

The ROM is intentionally **not stored in this repository**. Place the user's verified local ROM at:

`roms/AEROBIZ_SUPERSONIC_繁體中文_已驗證參考ROM.md`

Run from the repository root with a built `sega2asm` executable:

```sh
sega2asm reverse-engineering/sega2asm/aerobiz_zh_tw.yaml
```

## Confirmed by the first local run

- The tool recognizes the file as a 1 MiB Mega Drive / Genesis ROM and reads its header.
- Compression routine signatures named `lzsskoei` are detected at ROM offsets `$0040D2` and `$00443A`.
- The range `$003F72-$004828` can be disassembled as 68000 code (the local output was 21,063 bytes).
- The Asia map graphics pointer table at `$0B753C` contains five longword pointers: `$0B1CAA`, `$0B22C8`, `$0B432C`, `$0B5A22`, and `$0B64F0`.
- The city-record pointer table at `$05E680` contains 24 longword pointers.

## Known limitation — graphics are not decoded yet

An initial `gfxcomp/lzsskoei` attempt at those five pointer ranges failed with invalid back-reference errors. The tool still emitted raw tile previews, but those previews are not valid map artwork and must not be used in the game.

The next reverse-engineering step is to trace the original 68000 decompression call setup and establish the exact source stream boundaries / decoder variant before importing any map graphics. No placeholder or AI-redrawn map is accepted as the final Asia map.
