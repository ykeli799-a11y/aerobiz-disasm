# Modernized Original Game Port

This branch is for a behavior-preserving modernization of the original **Aerobiz Supersonic** game.

## Non-negotiable objective

The final program must remain the same game as the verified original Traditional Chinese ROM. This is a source-level modernization, not an Aerobiz-inspired remake.

- Treat the original 68000 disassembly and ROM behavior as the source of truth.
- Preserve original rules, formulas, data, events, screen flow, input behavior, and state transitions.
- Translate existing routines into maintainable modern code without redesigning them.
- Do not invent replacement economics, aircraft rules, route rules, or campaign behavior.
- Verify each translated routine against the original routine and, where possible, the verified ROM/emulator.
- Keep unresolved behavior explicitly marked as unresolved until evidence is found.

## Repository areas

- `disasm/`: original 68000 disassembly; authoritative implementation reference.
- `modern-game/port/`: behavior-preserving port notes, routine mappings, and modern implementation.
- `modern-game/engine/`: earlier independent simulation prototype. It is **not** the original game and must not be used as the source of game rules. Retain it only as historical prototype material until its replacement is validated.
- `modern-game/web-preview/`: disposable prototype; not the target game UI.

## Porting workflow

For every routine:

1. Identify its ROM address, source file, callers, callees, and relevant data/memory addresses.
2. Record register inputs/outputs, stack arguments, side effects, branch conditions, and return values.
3. Trace dependent routines and data tables before implementing.
4. Translate behavior into typed modern code, retaining original semantics (including signedness, widths, overflow, and fixed-point arithmetic).
5. Add tests from traced behavior and compare against original ROM/emulator observations.
6. Mark the routine complete only after behavioral equivalence is demonstrated.

See [PORTING_STATUS.md](port/PORTING_STATUS.md) for the active migration record.
