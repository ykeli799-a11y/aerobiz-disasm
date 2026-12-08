# Aerobiz Supersonic — ROM-Referenced Modern Reimplementation

## Direction (corrected)

This branch must recreate the original Aerobiz Supersonic experience using the original Mega Drive ROM as the primary visual and interaction reference. The previous generic airline-management web dashboard was not faithful to the requested project and is now considered a disposable prototype, not the foundation of the remake.

The project has two distinct responsibilities:
- **Faithful presentation and flow:** follow the original game's screen order, layout, menu hierarchy, labels, information density, city/route presentation, and player-turn sequence, using ROM graphics/font/tile data and the existing disassembly notes as evidence.
- **Modern implementation:** rewrite the game state and rules in maintainable modern code. The user has authorized independently authored game data/rules where needed; this does not authorize inventing a different UI or replacing the original's structure.

See [ROM_REFERENCE_BASELINE.md](ROM_REFERENCE_BASELINE.md) for verified ROM hashes, known graphics regions, real screen-flow functions, and acceptance rules.

## Non-negotiable rules

1. Do not invent a new dashboard, tab system, or navigation model when the original has a different structure.
2. Do not use generic AI-generated mockups as a substitute for examining the ROM.
3. Do not continue cosmetic or feature additions to the old `web-preview` prototype.
4. Reconstruct one original screen at a time, grounded in ROM data and disassembly references.
5. Keep screen-specific evidence: ROM offsets/functions, tile/palette/tilemap sources, controls, and captured comparison tests.
6. Keep both ROM images read-only. Do not patch or overwrite the source ROMs during modern-game development.
7. Clearly distinguish verified original behavior from newly designed rules/data.
8. Do not claim an original-like screen is complete until a real screenshot and interaction test have been captured.

## Technical direction

- Modern C++20 simulation/core, with SDL2 rendering/input as the intended native frontend.
- Use extracted ROM graphics/font data and recreated tilemap/sprite composition where appropriate.
- Data-driven tables for cities, aircraft, routes, airlines, events, and balancing.
- Deterministic tests for rules and reproducible screen-state fixtures.
- Android landscape packaging only after the native desktop presentation and game loop are stable.

## Rebuild sequence

1. **ROM evidence pass:** verify the original and Traditional Chinese ROMs, extract tile/palette/tilemap resources, and map the first screen's composition and controls.
2. **Scenario/title screen:** rebuild the first visible game screen to match the ROM's hierarchy and visual placement.
3. **Turn flow and main menu:** implement the original player-turn sequence and menu command structure.
4. **Management screens:** rebuild aircraft purchase, route management, player comparison, and reports in the original order.
5. **Modern simulation:** connect editable modern data/rules without changing the recognizable original flow.
6. **Native/Android:** SDL2 desktop first, then Android landscape.

## Current status

- Original ROMs and a verified Traditional Chinese ROM are available in the user's project library; see the baseline document for hashes.
- Existing reverse-engineering documentation contains real function addresses for scenario setup, main menu dispatch, aircraft purchase, route management, turn processing, and quarterly reports.
- The old browser prototype is not an accepted visual implementation.
- The pre-game NEW GAME / CONTINUE title menu is verified at 100% pixel equality against the saved original 256×224 reference. The NEW GAME confirmation path is still being traced. No in-game base or management screen has yet been reconstructed.


## First concrete screen target

The first screen reconstruction target is the **pre-game title menu** showing `NEW GAME` and `CONTINUE`. The exact native 256×224 screenshot is pixel-identical to the PlumSG capture at frame 7,800. Its renderer is `RenderMainMenu` at ROM `$03C942`, with the title background and four tile blocks identified in [ROM_REFERENCE_BASELINE.md](ROM_REFERENCE_BASELINE.md).

The next capture target is the screen reached by confirming `NEW GAME`. After scenario/player setup, rebuild the in-game base screen (`RunMainMenu` at `$01B91A`), then the separate five-item management command menu (`RunGameMenu` at `$016F9E`). The evidence checklist for the in-game map/player panel is [main-game-menu.md](ROM_SCREEN_RECONSTRUCTION/main-game-menu.md). Keep the three screens distinct; do not design a replacement UI.



## Verified Chinese font asset

The supplied `original_font.bin` is byte-for-byte present at ROM `$0C2000` in the verified Traditional Chinese reference ROM. Its actual 16×16 1bpp glyph layout and extraction tools are documented in [font-and-graphics-findings.md](ROM_SCREEN_RECONSTRUCTION/font-and-graphics-findings.md). Do not decode this bank as 4bpp Genesis tiles.

