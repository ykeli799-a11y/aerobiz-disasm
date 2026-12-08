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


## Direct byte-for-byte comparison of the main-game graphics resources

The original ROM and verified Traditional Chinese ROM were independently materialized and compared locally. The following main-game screen resource ranges are byte-identical in both 1 MiB ROMs:

| ROM range (end exclusive) | Length | SHA-256 |
|---|---:|---|
| Player panel resource area `$04975E-$04A5B7` | 3,674 bytes | `e180de0097bd7dfc56d1c9c75335608d2e3932b7af7a5cbcfa06e3c6d491edb5` |
| Main display descriptor `$04A5B8-$04A639` | 130 bytes | `12341c4f82732842a025956ca0e7031f3745cf68f0aaa00bd42a668a9c345b4f` |
| Main map compressed asset region `$04A63A-$04FFFF` | 29,638 bytes | `9701ba1175ffc21a2610b3dc2de690110e033fc607255ed3793f9e4d6c47986b` |
| Combined main-screen resource region `$04975E-$04FFFF` | 26,786 bytes | `3d426474a6d2720f7e6d4774c23c2a34e4bd40ea0214429ba5313e5af7f7fa43` |

The portrait/digit/palette area `$048970-$0490A3` is **not** byte-identical: 103 bytes differ. Its original-ROM SHA-256 is `526878e966b83436fa0e7ea0e8577d57617893ad321b74167386d0ca5523704a`; its Traditional Chinese ROM SHA-256 is `fe054cf308f46328ec81d53b0d3c6ff583e8ba7751a39f365d944d8c457f1bae`. Therefore, do not describe every nearby portrait/digit/palette asset as unchanged. Use the original ROM for layout/portrait comparisons and the verified Chinese ROM to verify localized text and glyph rendering.

This comparison confirms that the exact player-panel and main-map resource bytes needed for the first in-game screen can be shared between the two ROM references without guessing or translating those graphics.


## Pre-game title-menu reference screenshot

The Library contains the original 256×224 title-menu reference image `frame_007800.png` (RGBA; SHA-256 `1d55c99a85bc29702f1a0e343b900251193791fc33b9a47d616007b986cf900f`). It shows the world-map background and the two-option bottom-center menu:

- `NEW GAME` on the first row.
- `CONTINUE` on the second row.
- Dark green menu interior with a double gold border, positioned across the lower part of the 256×224 screen.

This is the **pre-game title menu**, not the in-game `RunMainMenu` screen. The title-menu image is the reference for verifying the first Start-button transition and the NEW GAME path. The in-game `RunMainMenu` renderer is reached later, after scenario/player setup, and has its own world-map/player-information composition. Keep these two screens separate in captures, documentation, and implementation.


## Confirmed NEW GAME menu capture and next input

The latest successful reference run is GitHub Actions run `48187345957` (18,000 frames, 256×224, `failures=[]`). Its frame `frame_007800.png` is byte-for-byte identical to the saved title-menu reference image:

- SHA-256 for both images: `1d55c99a85bc29702f1a0e343b900251193791fc33b9a47d616007b986cf900f`.
- Pixel difference bounding box: none; all 57,344 pixels match exactly.
- Frame 7,200 is still the AEROBIZ SUPERSONIC title / PUSH START screen.
- Pressing Start at frame 7,204 leads to the NEW GAME / CONTINUE menu visible by frame 7,800.
- The menu remains unchanged through the rest of the captured run when the test sends A at frame 9,604. A is therefore not the correct confirm input for this title menu.

The next input is based on the actual disassembly, with one important ambiguity kept explicit:

- `WaitForStartButton` at `$03B940` tests bit `$80` and is called repeatedly by `RunIntroLoop` to skip the intro when Start is pressed.
- `DelayWithInputCheck` at `$03B994` also tests bit `$80` and is explicitly documented as checking Start.
- `GameSetup2` at `$03CA4E` polls `ReadInput` at `$01E1EC` and tests the same bit `$80` after `RenderMainMenu`.
- Some comments in `ExecMenuCommand` label bit `$80` as B, which conflicts with the two Start-wait routines. For the title flow, trust the dedicated Start-wait call sites and verify with captured frames rather than reusing that conflicting comment.
- The previous run sent B at frame `9600+4` and Start at `13200+4`; neither produced a visible change. The revised run sends Start at both frames `9600+4` and `13200+4`. This tests the possibility that the first press is consumed by the title-menu handler and the second satisfies the outer `GameSetup2` wait.

Neither Start transition has yet been visually verified after the title menu. Inspect the next artifact before naming the resulting screen as scenario setup or the in-game main screen.


## Three distinct menu/screen layers — disassembly correction

Do not collapse these three similarly named routines into one screen:

1. **Pre-game title menu — `RenderMainMenu`**, called by `GameSetup2` at `$03CA4E`. This is the world-map backdrop with `NEW GAME` and `CONTINUE`. It is the exact 256×224 screenshot verified above.
2. **In-game base screen — `RunMainMenu`** at `$01B91A`. It draws the two header/footer tile rows, calls `RenderDisplayBuffer` for the world/route map, and calls `ShowPlayerInfo` for the active company panel.
3. **In-game management command menu — `RunGameMenu`** at `$016F9E`. It loads its own background descriptor at `$04C976`, menu tile block at `$04C996`, decompresses logo/portrait tiles from `$04D096`, and shows the menu string table at `$047A5E`.

The `RunGameMenu` selection loop has five real destinations, dispatched by its jump table:

| Selection | Destination |
|---:|---|
| 0 | Aircraft |
| 1 | Routes |
| 2 | Staff / character relations |
| 3 | Finance |
| 4 | End turn |

The initial cursor is set to item 4 (End turn). The menu selection is read by `SelectMenuItem` and dispatched through the five-entry table at `$0170E0`. Dedicated screens are not permanent tabs; they are entered from this menu and return to the base game screen.

This establishes the visual reconstruction sequence after NEW GAME: capture the scenario/player setup, then the in-game base screen (`RunMainMenu`), then the management command menu (`RunGameMenu`) and its dedicated destinations. The first screenshot above is only the pre-game title menu.


## Title-menu renderer and ROM graphics source

The pre-game NEW GAME / CONTINUE screen is rendered by `RenderMainMenu` at `$03C942-$03CA4D` (`disasm/modules/68k/graphics/RenderMainMenu.asm`), not by the in-game `RunMainMenu` routine.

Confirmed renderer inputs and calls:

- Loads display descriptors at ROM `$07651E` and `$076FF6`.
- Reads the compressed title-menu background pointer from RAM table `$00B754C`, decompresses to `$00FF1804`, then places it at tile base `$0400` with `CmdPlaceTile` argument `$01A0`.
- Draws four additional tile blocks using ROM descriptors `$0760A6`, `$076246`, `$075F8E`, and `$076066` through `GameCommand $1B`.
- Calls `DelayWithInputCheck` at `$03B994` with delays of 1 and `$80` frames. That routine polls `ReadInput`, tests input bit `$80`, and sets the shared menu/intro flag `$FFA78E` when the bit is seen.

The title menu is therefore a ROM-composed tile screen: a compressed background plus four ROM-defined tile blocks and the original text/tile layout. It should be reconstructed from those resources, not replaced by an invented dashboard or a static screenshot background.

The input bit is deliberately described as **bit $80** here rather than assigned to a physical pad label: `WaitForStartButton` and `DelayWithInputCheck` treat it as Start, while some comments in `ExecMenuCommand` label the same bit as B. The capture workflow is resolving that naming conflict through repeatable emulator input tests.


## Title attract-loop behavior

The screen immediately before the NEW GAME / CONTINUE menu is the attract-loop title screen from `GameSetup1` at `$03B428`. Its input path is separate from the title-menu confirmation path:

- It displays the `PUSH START` graphic from ROM `$07394A`.
- It polls `ReadInput` every frame; any nonzero controller input exits the attract wait.
- With no input, it auto-restarts the attract sequence after `$01F4` (500) frames.
- After an input, it fades the screen and issues `GameCommand $1E` before control transfers to `GameSetup2`.

Therefore the first input that changes the PUSH START title screen to the NEW GAME / CONTINUE menu is only an **attract-loop exit**; it does not itself confirm NEW GAME.

After the menu renderer returns, `GameSetup2` has a separate release-then-press loop on bit `$80`. The current capture test uses two separated Start presses after the attract-loop exit to distinguish the menu-handler press from the outer setup confirmation. The next screen must be identified from the actual PNG, not inferred from the button label.


## Second title-menu input test (run 8)

GitHub Actions run `48188692681` completed successfully with 18,000 frames, native 256×224 output, and no emulator failures. The capture confirms:

- `title-screen-7200.png` is the PUSH START title screen.
- `new-game-menu-7800.png` is again byte-identical to the saved original menu reference (SHA-256 `1d55c99a85bc29702f1a0e343b900251193791fc33b9a47d616007b986cf900f`).
- The screen remains on NEW GAME / CONTINUE after the Start inputs at frames 9,600 and 13,200. This means the current scripted Start presses have not yet reproduced the NEW GAME transition.

The next test is a controlled button probe after frame 7,800: Up, Down, Left, Right, A, B, C, and Start are sent in separate windows with a screenshot after each. This will reveal whether the title menu requires directional selection, a different confirm button, or a different controller mapping. No screen transition will be claimed until it appears in the capture.


## Confirmed title-menu selection controls from the one-button probe

Run `48189264471` sent one control at a time after the exact title menu appeared:

- Up at frame 8,404: no pixel change.
- Down at frame 9,604: changed 4,221 pixels, confined to bounding box `(40, 160)-(215, 191)`, which is the menu panel. This is the selection-row change.
- Left, Right, A, and B: no additional visible change.
- C at frame 15,604: changed the whole screen by opening the save-slot screen. Its two slots display the Traditional Chinese message `沒有已儲存的遊戲` ("No saved game").

This proves the initial highlighted row is NEW GAME, Down moves the highlight to CONTINUE, and C confirms the selected row. The next run therefore presses C at frame 8,404 without first pressing Down. That is the actual NEW GAME path.


## Pixel-exact VDP reconstruction — title menu and NEW GAME scenario screen

The PlumSG `dump-vdp` action now exports the actual Mega Drive VDP state at a selected frame: 64 KB VRAM, 64 CRAM words, 40 VSRAM words, and all 24 VDP registers. The format is documented by `modern-game/tools/patch_plumsg_vdp_dump.py`.

The captured screens use these native VDP settings:

- Resolution: 256×224, H32 mode.
- Plane A base: `$C000`.
- Plane B base: `$E000`.
- Window base: `$F800`.
- Sprite table base: `$F800`.
- Horizontal-scroll table: `$FC00`.
- Plane dimensions from register 16: 32×128 tiles.
- Horizontal scroll mode: full-screen; VSRAM is zero for these two captures.

The actual renderer uses packed 4bpp Genesis tile bytes (two 4-bit pixels per byte), CRAM's 3-bit RGB components, plane priority, transparency, VSRAM/HScroll, window placement, and linked sprite-table entries. It does not use a screenshot as a background.

Two independent screen reconstructions have been checked locally against the original emulator captures:

| Screen | Source frame | Reconstructed image | Changed pixels | Mean RGB error |
|---|---:|---|---:|---:|
| NEW GAME / CONTINUE menu | 7,800 | Plane A + Plane B | 0 | 0 |
| NEW GAME scenario selection | 9,000 | Plane A + Plane B + visible sprite | 0 | 0 |

Both comparisons are exact at native 256×224 resolution. The scenario screen includes the Chinese scenario list and the character portrait/cursor sprite. The Python reference renderer is `modern-game/tools/render_genesis_vdp_dump.py`; the C++ engine implementation is `modern-game/engine/src/rom_video.cpp`, exposed through `aerobiz_vdp_render`.

The C++ engine has compiled and passed its framebuffer unit tests. The ROM capture workflow is now also checking the C++ renderer against the native title-menu screenshot. The screen renderer is a reusable implementation path for the upcoming player setup, in-game map, and management menu captures.
