# Traditional Chinese ROM: map decompressor reverse-engineering

Source ROM is the 1 MiB file held privately in the user's Library. It is not committed here.

## Verified code locations

- Bitstream helper: `$003F72`
- Map graphics decompressor: `$003FEC`
- Mask table: `$004684C`
- Helper state:
  - `$FF1802`: number of buffered bits remaining
  - `$FFBD56`: 16-bit sliding bit register
  - `$FFBD54`: current 16-bit source word
- Decompressor arguments: output pointer at stack `$1C(a7)`, input pointer at `$20(a7)`
- Output buffer used by the map loader: `$FF1804`

## Confirmed format behavior from instruction trace

1. The decompressor clears the bit-count state and primes the sliding register by requesting 16 bits from the helper.
2. It reads one raw control byte, then processes eight tokens. The control byte is shifted left by adding its current value to itself; bit 7 selects literal versus match.
3. Literal tokens copy one source byte directly to the output.
4. Match tokens use a variable prefix to select a match-length class, then decode a backward distance and copy bytes from already-produced output.
5. The match copy loop copies `length_code + 1` bytes, allowing overlapping back-references. The source pointer is computed as `output - distance - 1`.
6. A reserved match-length code branches to the function's termination path, which returns the number of output bytes written.

## Important validation boundary

The five map pointers and output sizes in `asia_map_asset_manifest.json` are grounded in the original loader's VRAM upload counts. They are not proof that a software decoder has produced valid output. No decoded image is claimed until each stream reaches its expected output length and the resulting tiles/palettes are visually checked against the original game.

The disassembly executable was built by the repository's GitHub Actions workflow and run locally against the user's ROM. The ROM itself is not uploaded to GitHub.
