# Original Game Port — Status

## Target

Modernize the original Aerobiz Supersonic 68000 program into maintainable modern source code while preserving the same game behavior and the verified Traditional Chinese ROM's content and presentation.

This is not a redesign. No gameplay rule may be added merely because it seems plausible.

## Evidence rules

- **Confirmed:** directly visible in the disassembly or verified by a repeatable ROM/emulator observation.
- **Inferred:** likely interpretation, but dependent routines/data have not yet been traced.
- **Unknown:** insufficient evidence; do not implement an assumption as fact.

## First routine under investigation: `RunAircraftPurchase`

- Source: `disasm/modules/68k/game/RunAircraftPurchase.asm`
- Address range in source header: `$00BA7E-$00BC83`
- Source size in header: 518 bytes.
- Current status: **analysis only; not yet ported**.

### What the routine visibly does

The disassembly itself shows that this routine performs a broad player/game initialization pass; its name must not be interpreted as proof that it is the interactive aircraft-purchase screen.

Confirmed from the instructions:

- Saves/restores `d2-d6/a2-a5`.
- Uses player records based at `$00FF0018`, advancing by `$24` bytes for each of four player slots.
- Uses a per-player/stat record base at `$00FF1298`, with 4-byte entries.
- Initializes player record flags/fields and writes a starting-money-like value at offset `$06`.
- Clears several 32-bit accumulators at player-record offsets `$0A` through `$1E`.
- Writes `$64` at player-record offset `$22`.
- Builds/updates records based at `$00FF0120`.
- Calls `ComputeAircraftSpeedDisp` once per each of four player slots.
- Calls `SortAircraftByMetric` and `ComputeMonthlyAircraftCosts`.
- Builds a 4-by-89 byte table at `$00FF05C4`, using `CalcTypeDistance`.
- Calls `ComputeDividends` before returning.

### Call/dependency list visible in this routine

- `CountActivePlayers`
- `Multiply32`
- `SignedDiv`
- `ComputeAircraftSpeedDisp`
- `SortAircraftByMetric`
- `ComputeMonthlyAircraftCosts`
- `CalcTypeDistance`
- `ComputeDividends`

These dependencies must be traced before translating calculations that rely on them. In particular, the arithmetic helpers' operand widths, signedness, overflow behavior, and memory side effects must be reproduced rather than replaced with assumed ordinary C++ arithmetic.

### Important memory references visible

| Address / base | Observed use |
|---|---|
| `$00FF0018` | Player records; stride `$24` |
| `$00FF0120` | Per-player derived/stat record area |
| `$00FF1298` | Four-byte player/stat entries |
| `$00FF05C4` | Calculated type-distance table |
| `$00FF0002`, `$00FF0004` | Arithmetic helper result/work locations |
| `$00FF999C`, `$00FFBA68`, `$00FF1288` | Weighted values read while calculating a derived stat |

The meaning of each field/address is not fully established yet. Do not assign business meanings based only on the disassembly comments.

## Previous independent prototype

The existing `modern-game/engine/` contains independently authored demand, route, aircraft assignment, and quarterly settlement formulas. These are not established as original Aerobiz behavior. They are retained as historical prototype code and are excluded from the behavior-preserving port until each behavior is independently proven against the original source.

## Next required work

1. Trace the helper routines listed above and the data tables they access.
2. Identify the exact source of all constants and memory fields used by `RunAircraftPurchase`.
3. Create a typed compatibility representation for the original memory structures and arithmetic semantics.
4. Port one routine only after its dependencies are understood.
5. Compare outputs/state changes against the original ROM/emulator before marking it equivalent.
