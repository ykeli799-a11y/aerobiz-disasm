# Work RAM initialization and decoder scratch-state finding

Branch: `modern-reimplementation`

## Verified reset-time RAM clear

The reset entry at `$000200` contains a descending longword clear loop:

- `$000210`: loads the startup parameter table at `$00028E`.
- `$000218`: loads `d3-d7` from that table.
- `$000230-$000234`: sets `d0=0`, `a6=0`, and `USP=0`.
- `$000236`: sets `d1=23` for the following hardware-register initialization loop.
- `$00025C`: `move.l d0,-(a6)`.
- `$00025E`: `dbf d6,$00025C`.

The table at `$00028E` begins with `$8000,$3FFF,...`; the second word loads `d6=$3FFF`. The DBF loop therefore performs 16,384 longword writes while the address register descends from zero, wrapping through the 24-bit address space. The resulting cleared work-RAM range is `$FF0000-$FFFFFF` (64 KiB).

Consequently, at the end of the reset clear loop, `$FFBD56`, `$FFBD54`, and `$FF1802` are zero. No direct writes to `$FFBD56` or `$FFBD54` were found elsewhere in the currently disassembled initialization path before the first map-preload decompressor call. The first helper invocation is therefore expected to begin with zeroed scratch words, subject to confirming there are no indirect writes in the intervening routines.

## X flag is still a separate question

The decompressor entry at `$003FEC` executes `CLR.W ($FF1802).L`. On 68000, `CLR` updates N/Z/V/C but **does not modify X**. The bit-reader's first `ROXL.W` therefore receives the caller's X flag; it is not made zero by clearing the bit-count word.

For the first preload call, `$03BD52` invokes three `$005092` routines before calling `$003FEC` at `$03BDC8`. The final call's return-state must be traced to establish CCR.X. The intervening `LEA`, `MOVE.L`, `PEA`, and `JSR` instructions do not themselves change X, so the key unresolved source is the final `$005092` routine's exit state (or any earlier X-preserving path into it).

## Decoder acceptance status

- Reset-time work-RAM zeroing: verified from reset disassembly and the parameter word `$3FFF`.
- Initial `$FFBD56` / `$FFBD54` at first preload call: strongly constrained to zero; indirect writes in the intervening routines still need exclusion.
- Initial CCR.X at first preload call: unresolved; must be traced through `$005092`.
- No decompressed map asset or visual match is claimed.

Next: disassemble `$005092` and its callees, establish the outgoing X state at `$03BDC8`, then implement the helper with explicit 68000 X semantics and run the three preload streams in order.
## First-call X flag traced through the preload copy routine

The four setup calls in `$03BD6A-$03BDB2` are calls to `$005092` (not three). In each call, `$005092` forwards a 16-word count to `$01E16C`, which performs the copy with `SUBQ.W #1,D1` once per word. The copy count is 16, so the final decrement reaches zero without a borrow and sets X=0.

The preload routine sets `$FFA7DC=1` at `$03BC4A` before these calls. `$005092` tests this flag at `$0050C2`; because it is nonzero, it takes the path that skips the fallback `$004B6C` call. It then restores registers with `MOVEM` and returns; neither `TST`, `MOVEM`, nor `RTS` changes X.

Therefore the outgoing X flag from the fourth `$005092` call is zero. The instructions between that return and the first decompressor call at `$03BDC8` (`LEA`, `MOVE.L`, `PEA`, and `JSR`) preserve X. At `$003FEC`, the initial `CLR.W ($FF1802).L` also preserves X. The first `$003F72` helper invocation thus begins with X=0, assuming the traced branch condition `$FFA7DC=1` remains unchanged (the disassembly shows no intervening write).

This closes the initial X-flag uncertainty for the first preload stream. Subsequent streams must still be executed in order because each helper call updates the scratch words and the X flag.
## Preloader history bytes immediately before the output pointer

The four `$005092` calls before the first decompressor invocation copy 16 words (32 bytes) each through `$01E16C` into a staging/history table beginning at `$FF14BC`. The source pointers and destinations are:

| Call | Source | Destination | Bytes |
|---|---:|---:|---:|
| 1 | `$076D36` (pointer read from `$077016`) | `$FF14BC` | 32 |
| 2 | `$076DF6` (pointer read from `$07702E`) | `$FF14DC` | 32 |
| 3 | `$076EB6` (pointer read from `$077046`) | `$FF14FC` | 32 |
| 4 | `$076EF6` (direct source) | `$FF151C` | 32 |

The decompressor output starts at `$FF1804`, so back-references can reach into the initialized/zeroed RAM preceding that address. The valid emulation memory model must therefore include the full preceding work-RAM region, not just the four bytes `$FF1800-$FF1803`. The `$005092` setup writes 128 bytes at `$FF14BC-$FF153B`; the rest of the pre-output RAM starts from the reset-time clear unless an intervening routine is shown to write it.

## Verified upload argument interpretation

The callee `$004668` reads argument 1 as the source buffer, argument 2 as the VRAM tile destination, and argument 3 as the tile count. Therefore the three pre-map calls upload:

- `$0B7530` stream: `$037F` tiles at VRAM tile `$0001` (28,640 bytes).
- `$0B7534` stream: `$003C` tiles at VRAM tile `$03C0` (1,920 bytes).
- `$0B7538` stream: `$0078` tiles at VRAM tile `$0400` (3,840 bytes).

These are caller upload sizes, not proven decompressor return lengths. They must not be used as a substitute for the decompressor's end marker.

## Decoder implementation status correction

A local exploratory Python port now models the reset-cleared RAM plus the four 32-byte history copies and the first-call X=0 path. It still does not reach a verified end marker or match a proven output length, so its output is not accepted as decoded game art. No generated tile/map image is committed.