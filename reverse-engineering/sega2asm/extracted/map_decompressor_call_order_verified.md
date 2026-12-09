# Map decompressor call order — verified from the Traditional Chinese reference ROM

Branch: `modern-reimplementation`

## Why this matters

The stream at pointer-table entry `$0B753C` (compressed data begins at `$0B1CAA`) is **not the first decompressor invocation in the map-initialization path**. Treating its scratch state as a fresh decoder state is therefore incorrect.

## Verified execution order

The startup routine at `$0B903A` reaches `$03CA4E`. The routine at `$03CA4E` calls `$03BD52` before it calls `$03C1B8` (MapLoader):

1. `$03CA9E`: `bsr.w $03BD52`
2. `$03BD52` first invokes the decompressor `$003FEC` with source pointer loaded from `($0B7530).l`, output buffer `$FF1804`.
3. It next invokes `$003FEC` with `($0B7534).l`, again outputting to `$FF1804`.
4. It next invokes `$003FEC` with `($0B7538).l`, again outputting to `$FF1804`.
5. Only after `$03BD52` returns does `$03CA9E` call `$03C1B8` (MapLoader).
6. MapLoader then invokes `$003FEC` with `($0B753C).l` (the stream beginning at `$0B1CAA`), followed by `$0B7540`, `$0B7544`, and later additional map streams.

Evidence: disassembly of `$03CA4E-$03CC80` and `$03BD52-$03C1B8`, generated from the verified 1 MiB Traditional Chinese reference ROM.

## Consequence for the decoder investigation

- The three streams at `$0B7530`, `$0B7534`, and `$0B7538` must be traced before the stream at `$0B753C`.
- The decompressor clears `$FF1802` at entry, but does not explicitly clear `$FFBD56` or `$FFBD54` there.
- The bit-reader helper uses `ROXL.W`; the X flag and the contents of the scratch words remain relevant.
- This call order explains why an experiment that starts directly at `$0B753C` with guessed scratch state can produce an invalid initial back-reference. It does **not** yet prove what the first invocation's initial RAM/X state is.
- No decoded map image or successful decompression is claimed by this note.

## Next required verification

Establish the initial state for the first call at `$0B7530` from the reset/initialization path (including RAM contents and CCR.X), then emulate all four calls in order with exact 68000 rotate/extend semantics. Validate each decompressor return length and output before interpreting the tile uploads.
