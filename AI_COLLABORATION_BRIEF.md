# AI Collaboration Brief — Aerobiz Supersonic Modern Reimplementation

## Project goal
Faithfully modernize the original *Aerobiz Supersonic* (Asia map / verified Traditional Chinese ROM) into maintainable modern code. This is a preservation/reimplementation project, not a new game inspired by it. Original behavior, map composition, UI, graphics, game rules, events, and flow are the acceptance baseline.

Repository: https://github.com/ykeli799-a11y/aerobiz-disasm
Working branch: modern-reimplementation

## Ground truth and access limits
- The verified Traditional Chinese ROM is the ground truth, MD5: 14dfc169fccc58666c89e27fe7702ce6.
- The ROM is intentionally NOT stored in this public repository.
- Therefore, an outside contributor/AI can currently inspect only the checked-in disassembly excerpts, manifests, notes, tests, and source code. Do not claim to have inspected or executed the ROM unless the owner explicitly supplies it in a permitted private environment.
- Existing map/decompressor notes are hypotheses/evidence records, not proof that the map has been decoded.
- Never substitute a generated/generic map for original game assets.

## Immediate independent task: audit the map decompressor
Review these files on branch `modern-reimplementation`:
- `reverse-engineering/sega2asm/extracted/map_decompressor_verified_notes.md`
- `reverse-engineering/sega2asm/extracted/map_decompressor_call_order_verified.md`
- `reverse-engineering/sega2asm/extracted/map_decoder_implementation_blockers.md`
- `reverse-engineering/sega2asm/extracted/asia_map_asset_manifest.json`
- `reverse-engineering/sega2asm/extracted/asia_map_loader_verified.asm`
- `reverse-engineering/sega2asm/extracted/map_loader_callers_verified.asm`
- `reverse-engineering/sega2asm/extracted/work_ram_clear_and_decoder_initial_state.md`

Deliver an independent technical audit answering:
1. Are the 68000 bit-reader operations (ROXL/ROXR/ROR, X flag, carry propagation) transcribed and emulated correctly?
2. Is the exact call order and initial state at each decompressor invocation proven by cited instruction addresses?
3. Are output buffer, history/dictionary bytes, overlap-copy semantics, end marker, and returned output length understood?
4. Which facts are proven, inferred, or still unknown? Cite exact ROM offsets / disassembly addresses and explain reasoning.
5. Propose a reproducible decoder test plan and implement a test or decoder only if the evidence is sufficient.

## Contribution rules
- Work on a separate branch and submit a pull request; do not force-push or overwrite the maintainer branch.
- Do not modify unrelated game systems or invent game rules/assets.
- Preserve raw evidence and record source offsets, instruction addresses, assumptions, and confidence.
- Do not label any output as the original Asia map until it has been decoded and visually/structurally validated against the original.
- Include tests and exact reproduction commands for any code contribution.
- If a conclusion depends on the ROM, explicitly state that the ROM was not available to you and request the needed byte range or private test fixture instead of guessing.

## Expected deliverable
A concise audit report plus, if justified, a tested implementation in a separate branch/PR. A negative finding (for example, proving a previous assumption wrong) is valuable and should be documented.
