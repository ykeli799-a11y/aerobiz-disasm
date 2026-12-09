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

## First translated compatibility layer: arithmetic helpers

A standalone C++20 module now exists under `modern-game/port/`. It is deliberately separate from the old independently designed simulation engine.

| Original 68000 routine | Address | Modern function | Status |
|---|---:|---|---|
| `Multiply32` | `$03E05C` | `m68k::multiply32` | Translated; low 32-bit product |
| `UnsignedDivide` | `$03E0C6` | `m68k::unsigned_divide` | Translated observable quotient/remainder |
| `SignedDiv` | `$03E08A` | `m68k::signed_divide` | Translated signed quotient semantics |
| `SignedMod` | `$03E146` | `m68k::signed_modulo` | Translated remainder-sign semantics |

The helper API uses fixed-width integer types. Signed magnitude and negation are performed through unsigned 32-bit bit patterns so that the `$80000000` edge case does not invoke C++ signed-overflow undefined behavior. Division by zero is surfaced as a C++ `std::domain_error`; the original 68000 instruction path would raise a processor exception, so callers must not treat zero divisors as valid input.

Tests cover low-word multiplication, unsigned quotient/remainder, positive and negative signed division/modulo, and the 32-bit minimum-value edge case. GitHub Actions now builds and runs this standalone port test suite.

### Dependencies still outstanding for `RunAircraftPurchase`

The routine's call graph has now been traced one level further:

- `ComputeAircraftSpeedDisp` calls `SignedDiv` and `RandRange`.
- `RandRange` calls `GameCommand`, `Multiply32`, and `SignedMod`; it updates RNG state at `$FFA7E0`.
- `ComputeMonthlyAircraftCosts` uses `SignedMod`, `RandRange`, `CalcTypeDistance`, and memory copy/fill helpers.
- `SortAircraftByMetric` uses `MemFillByte` and `MemCopy`.
- `CalcTypeDistance` reads descriptors at `$FF1298` and category values at `$FF99A4`.
- `ComputeDividends` reads/writes 16 entries beginning at `$FFA6BA`, with a `$0C` byte stride.

The next porting layer must model the original RAM image and the random/game-command dependency. The aircraft initialization routine itself is not ready to port until these effects and referenced ROM tables are understood.
