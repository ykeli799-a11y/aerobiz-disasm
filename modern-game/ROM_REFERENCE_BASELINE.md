# ROM-First Reference Baseline

This document is the source of truth for the next implementation pass. The modern-game branch must be rebuilt against the actual Aerobiz Supersonic ROM, not against a newly invented airline dashboard.

## Verified source files in the user's project library

Two original ROM copies were inspected:
- `aerobiz(1).bin` — 1,048,576 bytes; SHA-256 `144e743cb18319c9f4594ddb5ce41c7f45dccf9b128c1b214e8fe1feccee4964`; MD5 `e6a7b5bf23a8efc11d16de3c7652e12e`.
- `aerobiz(2).bin` — 1,048,576 bytes; same SHA-256 as `aerobiz(1).bin`; byte-identical duplicate.
- `AEROBIZ_SUPERSONIC_繁體中文_已驗證參考ROM.md` — 1,048,576 bytes; this is a binary Mega Drive ROM despite its .md filename; SHA-256 `93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819`; MD5 `14dfc169fccc58666c89e27fe7702ce6`.
- `original_font.bin` — 27,840 bytes; SHA-256 `15cc97ed05023f8dd6b45841719261c344ef2b3e9cf8f0d6fa004a93ae012c1d`.

The original ROM header identifies the game as AEROBIZ SUPERSONIC, product code GM T-76136 -00, copyright (C)T-76 1994.DEC. The two original .bin copies match exactly. The verified Traditional Chinese ROM is a separate patched image.

## Verified original screen and interaction flow from existing disassembly notes

The reverse-engineering notes already identify these real game functions and should guide screen reconstruction:
- `GameEntry $00D5B6`: pre-game setup and scenario selection.
- `GameSetup1 $03B428` and `GameSetup2 $03CA4E`: scenario selection and post-selection setup.
- `MainLoop $00D608`: per-frame game loop.
- `RunMainMenu $01B91A`: player main menu.
- `ExecMenuCommand $01BBCC`: dispatches selected management command.
- `RunAircraftPurchase $00BA7E`: aircraft purchase flow.
- `RunRouteManagementUI $01325C`: route management flow.
- `RunPlayerStatCompareUI $00E4AA`: player comparison.
- `RenderQuarterReport $026598` and `DrawQuarterResultsScreen $026CD8`: quarter results.
- `HandleScenarioTurns $00A5E4`: turn sequence for up to four players, including human/AI turns.

The original game is not simply a free-form route dashboard. It uses scenario setup, a turn-based player sequence, a main-menu command dispatcher, dedicated management screens, AI turns, and quarter/year reporting. The new implementation must preserve that structure and recognizable screen hierarchy.

## Known ROM graphics and font regions from the existing data-table analysis

- Character portrait tiles: `$048970-$048D17`, Genesis 4bpp 8x8 tiles.
- Portrait tile sequences: `$048D30-$048DAF`.
- Digit font tiles: `$048E00-$048F5F`.
- Font palette and tilemap data: `$048F60-$0490A3`.
- Main sprite tile bank: `$0490A4-$04FFFF`; described in the existing analysis as aircraft, UI elements, and icons.
- Original font extraction file is available separately as `original_font.bin`.

Important: tile bytes alone are not a screenshot. Correct reconstruction also requires the original tilemap/layout data, palette selection, sprite attributes, and screen-state logic. Do not treat an unverified tile contact sheet as a complete game screen.

## Required implementation policy

1. Stop adding features to the generic `modern-game/web-preview` dashboard. It is a throwaway prototype and is not the visual foundation of the remake.
2. Use the ROM and the existing disassembly/data-table notes as primary references for screen order, panel geometry, menu labels, interaction sequence, and visual assets.
3. Recreate the original screen composition first. Use newly authored or extracted/decoded assets as legally appropriate; do not fabricate a different layout and call it faithful.
4. Reimplement simulation and game rules in modern code. Rules/data may be independently authored where the user has asked for new data, but screen structure and player flow must remain recognizably based on the original.
5. Every reconstructed screen must have a reference record: ROM address/data source, screen purpose, layout description, controls, and a test or screenshot proving the implementation.
6. Keep the original ROM and the verified Traditional Chinese ROM as read-only reference inputs. Never overwrite either.
7. Do not claim screenshot parity, playable completion, or Android readiness without a captured, tested build.

## First screen reconstruction order

1. Scenario/title setup (before the main loop).
2. Player turn header / active-player selection.
3. Main menu.
4. Individual menu destinations: aircraft purchase, route management, player comparison.
5. Quarter report and end-of-year summary.

The first acceptance criterion is not a new feature count. It is that the first recreated screen has the same information hierarchy, panel placement, menu structure, and interaction purpose as the corresponding original screen.

## Raw-byte verification correction

The older `analysis/ROM_MAP.md` labels the broad `$0B8000-$0EFFFF` area as padding. That label must not be used blindly: direct inspection of the supplied original ROM shows executable-looking 68000 bytes beginning at `$0B8000`, recognizable glyph-like data at `$0C0000`, and further non-padding structures later in the region. The old heatmap/range classification is therefore stale or too coarse and needs a byte-level re-audit before assets are extracted from those offsets.

A reusable Genesis 4bpp tile contact-sheet utility has now been added at `tools/extract_genesis_tiles.py`. It decodes raw 8x8 tile bytes to indexed grayscale and labels tile indices. This is an inspection aid only; it does not reconstruct a full screen because the matching palette, tilemap, sprite attributes, and screen-state setup still need to be identified.
