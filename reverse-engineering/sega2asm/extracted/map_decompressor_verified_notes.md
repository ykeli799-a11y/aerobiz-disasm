# Traditional Chinese ROM: map decompressor reverse-engineering

Source ROM is the 1 MiB file held privately in the user's Library. It is not committed here.

## Verified code locations

- Map loader: `$03C1B8-$03CA40` (the main loader continues through its follow-up path)
- Bitstream helper: `$003F72`
- Map graphics decompressor: `$003FEC`
- Mask table: `$004684C`
- Helper state:
  - `$FF1802`: number of buffered bits remaining
  - `$FFBD56`: 16-bit sliding bit register
  - `$FFBD54`: current 16-bit source word
- Decompressor arguments: output pointer at stack `$1C(a7)`, input pointer at `$20(a7)`
- Output staging buffer used by the map loader: `$FF1804`
- VRAM upload routine: `$004668`

## Confirmed format behavior from instruction trace

1. The decompressor clears the bit-count state and primes the sliding register by requesting 16 bits from the helper.
2. It reads one raw control byte, then processes eight tokens. The control byte is shifted left by adding its current value to itself; bit 7 selects literal versus match.
3. Literal tokens copy one source byte directly to the output.
4. Match tokens use a variable prefix to select a copy-length code, then decode a backward distance and copy bytes from the output history.
5. The match copy loop copies `length_code + 1` bytes, allowing overlapping back-references. The source pointer is computed as `output - distance - 1`.
6. A reserved match-length code branches to the function's termination path, which returns the number of output bytes written.

## Loader call-site findings

The caller disassembly is preserved in `map_loader_callers_verified.asm`.

- At `$03C1D6-$03C1EE`, pointer-table entry 0 (`$0B753C`) is decompressed to `$FF1804`, then the caller uploads exactly one tile from that buffer to VRAM tile `$00BF`.
- At `$03C1F4-$03C1FC`, pointer-table entry 1 (`$0B7540`) is decompressed to the same staging buffer. The caller then uploads `$02E0` tiles in `$0080`-tile chunks to VRAM starting at `$00C0`.
- At `$03C268-$03C270`, pointer-table entry 2 (`$0B7544`) is decompressed; the caller uploads `$0200` tiles in `$0080`-tile chunks to VRAM starting at `$0400`.
- Later call sites decompress entries 3 and 4 and upload fixed tile ranges. Entry 4 is used at both `$03C6CE` and `$03C97A`.

**Important correction:** the tile counts and byte counts in `asia_map_asset_manifest.json` describe the amount the caller copies to VRAM. They are not verified decompressor output lengths. In particular, the first stream's caller ignores the decompressor's returned byte count and uploads only one tile. A decoder must use the actual decompressor termination return (or reproduce the caller's exact memory behavior); it must not stop merely because a VRAM upload count was reached.

## Validation boundary

ROM offsets, loader call sites, VRAM destinations, and upload amounts are verified from disassembly. No decoded image is claimed until a software decoder reproduces the original routine's output length and the resulting tiles/palettes are visually checked against the original game.

The disassembly executable was built by the repository's GitHub Actions workflow and run locally against the user's ROM. The ROM itself is not uploaded to GitHub.
