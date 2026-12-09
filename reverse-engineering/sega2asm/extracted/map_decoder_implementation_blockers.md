# Map decoder implementation blockers

This document records unresolved requirements before accepting a modern decoder as faithful to the original ROM routine.

## Confirmed from the disassembly

- The decompressor at `$003FEC` clears the bit-count word at `$FF1802`.
- It calls the helper at `$003F72` for 16 bits before reading the first control byte from `(a1)+`.
- The helper maintains a 16-bit sliding register at `$FFBD56`, a current source word at `$FFBD54`, and a remaining-bit count at `$FF1802`.
- The helper uses `ROXL.W` twice in its refill path. The extend (X) flag therefore participates in the exact bitstream state.
- The decompressor uses `ROR.L` in some prefix classes and `ROXR.L` in others. These operations are not interchangeable.
- The output pointer begins at the caller-supplied buffer, normally `$FF1804`.

## Exploratory emulation warning

A first Python emulation attempt is not accepted as a decoder. It did not produce a valid standalone stream and exposed two unresolved questions:

1. The initial contents of the sliding register and the incoming X flag can affect the initial bit state. The decompressor clears the bit count, but the visible routine does not clear the sliding register itself.
2. A preliminary trace of the first stream appears to produce a backward reference before the output pointer. This may indicate an initialized history/dictionary region, an incorrect initial CPU state, or an error in the exploratory bit-reader emulation. It must be resolved from the full game initialization path and a faithful 68000 flag model before decoding any asset.

## Acceptance criteria

Do not call the decoder complete until all of the following are demonstrated:

- Reproduce the 68000 helper's exact `ROXL`, `ROXR`, `ROR`, `ASR`, and X-flag behavior.
- Establish the initial values of `$FFBD56`, `$FFBD54`, `$FF1802`, and CCR.X at the real map-loader call.
- Establish whether the output buffer has a preset history region before `$FF1804`.
- Match the original routine's returned output length for each compressed stream.
- Reconstruct tile data and palette usage and compare the resulting map graphics with the original game.

No decoded map image is claimed by this investigation. The private source ROM remains outside GitHub.

## Verified call-order correction

The map graphics stream at `$0B1CAA` (pointer-table entry `$0B753C`) is not the first decompressor call in the map-initialization path. The startup path reaches `$03CA4E`, which calls `$03BD52` before `MapLoader` at `$03C1B8`. The preloader invokes `$003FEC` in this order:

1. Pointer table entry `$0B7530` → source `$0AF194`
2. Pointer table entry `$0B7534` → source `$0B18B8`
3. Pointer table entry `$0B7538` → source `$0B19BA`
4. Then MapLoader entry `$0B753C` → source `$0B1CAA`

Therefore, all four streams must be emulated in execution order before interpreting the state at the `$0B1CAA` call. This narrows the investigation but does not resolve the first call's initial RAM contents or CCR.X. Detailed call-order evidence: [map_decompressor_call_order_verified.md](map_decompressor_call_order_verified.md).
