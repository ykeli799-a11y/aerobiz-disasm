# Aerobiz Supersonic — ROM-First Visual Recreation

## Primary requirement

**The first milestone is at least 90% visual similarity to the original game.** This is a screen-reconstruction project first, not a game-rules or economy project.

The user has both:
- The original Aerobiz Supersonic ROM.
- A verified Traditional Chinese patched ROM.
- The existing open-source disassembly and analysis in this repository.

Use all three directly. Do not ask the user to provide screenshots that can be captured from the ROM. Run the original and Chinese-patched ROM in an emulator or inspect their graphics/screen composition from the ROM and disassembly. The Chinese ROM is especially useful for confirming translated strings, glyph rendering, and text layout.

## What is in scope now

1. Capture reference screenshots from the original ROM and the verified Traditional Chinese ROM for each target screen.
2. Decode/reuse the original tile graphics, palettes, fonts, sprites, and tilemaps where possible.
3. Use the open-source disassembly to map each screen's drawing functions, text positions, panel rectangles, menu selection states, and transitions.
4. Rebuild the same screen composition in the modern implementation: same screen hierarchy, panel geometry, information placement, menu order, visual assets, colors, typography, and navigation flow.
5. Compare the rebuilt screenshot against the ROM screenshot at the same aspect ratio and resolution. Track visual similarity with image overlays/difference metrics plus manual review.
6. Repeat screen by screen until the main screen set meets the 90% target.

## Explicitly deferred

Do not spend the current milestone implementing or balancing:
- Aircraft economics, pricing, or maintenance.
- Passenger demand or market-share simulation.
- Rival airline AI.
- Route profitability and quarter settlement.
- New events, scenarios, or new game rules.

For now, use static fixtures or placeholder values in the original screen positions. The goal is to prove the original presentation and interaction shell first. Data/rules come later.

## Screen-by-screen acceptance

A screen is not accepted because it looks generally similar or has the same theme. Compare:
- Overall composition and panel positions.
- Relative widths/heights and margins.
- Original tile/sprite artwork and color palette.
- Font style, glyph size, line spacing, and text alignment.
- Menu labels, ordering, highlight states, and cursor placement.
- Map and city marker positions, if present.
- Screen transitions and button behavior.

Target: at least 90% visual similarity for each reconstructed key screen, assessed against captured original-ROM reference images. Do not claim the target has been met without saving both the reference and rebuilt screenshots and comparing them.

## Source-backed screen inventory

Use the existing disassembly, not invented interface assumptions:
- Scenario/title setup: `GameEntry $00D5B6`, `GameSetup1 $03B428`, `GameSetup2 $03CA4E`.
- Main menu: `RunMainMenu $01B91A`, command dispatch `ExecMenuCommand $01BBCC`, option renderer `DisplayMenuOption $01BA1C`.
- Aircraft selection/purchase: `RunAircraftPurchase $00BA7E`, aircraft table UI `DisplayModelStats $00AD02`.
- Route destination selection: `DisplayRouteDestChoice $00DB72`; its disassembly documents domestic/international list sizes and tile coordinates.
- Player stats: `DisplayPlayerStatsScreen $025E44`; its disassembly documents the profit/loss panel and text positions.
- Turn flow: `HandleScenarioTurns $00A5E4`.
- Quarterly report: `RenderQuarterReport $026598`, `DrawQuarterResultsScreen $026CD8`.

## Technical approach

- Keep the modern C++20 core, but do not let its current generic dashboard dictate the UI.
- Build the presentation shell around original screen states and a tile/sprite renderer. A faithful 2D renderer is more appropriate for the first 90% visual target than a newly styled responsive dashboard.
- Use original ROM assets as reference/input where appropriate and permitted; keep both ROM files read-only.
- Keep the verified Chinese ROM available as the reference for Chinese text and glyph layout.
- Native desktop first; Android landscape after screen parity is established.

## Previous prototype status

`modern-game/web-preview` is a generic prototype and does not meet the 90% visual target. It must not be used as the visual basis of the remake. Do not add more generic tabs or airline-dashboard features to it.
