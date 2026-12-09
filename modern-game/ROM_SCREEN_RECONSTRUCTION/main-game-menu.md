# Main Gameplay Screen — ROM Evidence Record

Status: **source-backed layout record; pixel reconstruction not yet accepted**

This file is the evidence checklist for the first in-game screen. It deliberately does not invent pixel coordinates or substitute a generic airline dashboard. The original and verified Traditional Chinese ROMs remain read-only reference inputs.

## Verified inputs

| Input | Size | SHA-256 |
|---|---:|---|
| Original ROM `aerobiz(1).bin` | 1,048,576 | `144e743cb18319c9f4594ddb5ce41c7f45dccf9b128c1b214e8fe1feccee4964` |
| Verified Traditional Chinese ROM | 1,048,576 | `93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819` |

Both ROMs contain identical bytes in the main-game graphics descriptor and tileset ranges listed below. The Chinese ROM must be used to verify localized text rendering; the original ROM remains the English/layout comparison reference.

## Screen composition — confirmed from disassembly

### Entry renderer: `RunMainMenu` — ROM $01B91A-$01B99F

Source: [RunMainMenu.asm](../../disasm/modules/68k/game/RunMainMenu.asm)

The function performs these operations in order:

1. Calls `CmdSetBackground`.
2. Draws two horizontal tile rows with `GameCommand $1A`, using tile IDs `$077F` and `$077D`.
3. Calls `RenderDisplayBuffer(player_index, $FF9A1C)`.
4. Calls `ShowPlayerInfo(player_index)`.

This establishes the main in-game base screen. The two tile rows are structural frame elements, not evidence for a modern tab bar.

### World/map and route display: `RenderDisplayBuffer` — ROM $01CB82-$01CE3D

Source: [RenderDisplayBuffer.asm](../../disasm/modules/68k/graphics/RenderDisplayBuffer.asm)

Confirmed ROM resources and operations:

- Main display descriptor: `$04A5B8`.
- Descriptor layout parameters: 16 bytes copied from descriptor offset `+$12`.
- Background compressed tile resource: descriptor offset `+$82`, i.e. ROM `$04A63A`; decompressed through `LZ_Decompress` into work RAM `$FF1804`.
- Background VRAM upload: destination character `$0025`, transfer size `$0330` words.
- Map strip descriptor: descriptor offset `+$22`, i.e. ROM `$04A5DA`.
- Map strip draw call: `GameCommand $1B`, width `$15` (21 tiles), height `$08` tiles, palette `6`.
- Player visibility and positions are read from work-RAM tables; up to seven player markers are considered.
- Four route display slots are processed per player. Empty slots use tile `$0544`; active slots resolve city/route positions through ROM tables including `$05F088`.
- Year/quarter text is placed at text cursor column `1`, row `21`, using format string `$04116C` and quarter pointer table `$05F096`.

The map is not a generic SVG world map. It is a ROM-defined background and tile-strip composition with player/route markers layered over it.

### Player information panel: `ShowPlayerInfo` — ROM $01C43C-$01C54D

Source: [ShowPlayerInfo.asm](../../disasm/modules/68k/game/ShowPlayerInfo.asm)

Confirmed operations from the actual instructions:

- Selects the active player's RAM record at `$FF0018 + player_index * $24`.
- Loads player-indexed display data from ROM table `$076520` and calls `$005092` to apply it.
- Decompresses the player-panel resource at ROM `$04975E` into work RAM `$FF1804` using `LZ_Decompress`.
- Uploads the decoded panel data through `VRAMBulkLoad`; the call supplies tile base `$0008` and transfer size `$0328` words.
- Draws the panel frame/data using `GameCommand $1A` and `$1B`, with layout arguments including `$09`, `$19`, and `$16`.
- Opens a full-screen text window, positions the cursor at row `$19`, column `$0A`, and prints player/company text through format string `$041158`.
- Positions the cursor again at row `$19`, column `$13`, and prints the second player value through format string `$041152`.

These are ROM-level coordinates/arguments, not guessed modern UI dimensions. The exact pixel bounds and final displayed values still require the stable in-game reference PNG.

## Main-menu hierarchy and management destinations

The base screen above is not, by itself, the complete command menu. Keep these separate:

- `RunMainMenu`: base in-game map/player-information renderer.
- `ExecMenuCommand` — ROM `$01BBCC`: region/city map interaction, cursor movement, city hit-testing, character browser, and selection/cancel behavior.
- `RunAircraftPurchase` — ROM `$00BA7E`: aircraft-purchase screen.
- `RunRouteManagementUI` — ROM `$01325C`: route-management screen.
- `RunPlayerStatCompareUI` — ROM `$00E4AA`: player comparison screen.
- `RenderQuarterReport` — ROM `$026598` and `DrawQuarterResultsScreen` — ROM `$026CD8`: quarterly report screens.

Do not turn these into permanent browser tabs. Recreate the original command entry/exit flow and the dedicated destination screens.

## Required capture evidence before visual implementation is accepted

1. Capture the original ROM at the first stable main in-game frame after scenario/player setup.
2. Capture the same state from the verified Traditional Chinese ROM.
3. Keep both PNGs at the native 256×224 resolution; no scaling, cropping, or browser UI.
4. Record the emulator input sequence and frame number for each capture.
5. Identify the matching tilemap, palette, compressed tile data, player panel, and text overlays.
6. Compare the implementation to the reference at native resolution. A 90% similarity claim requires a reproducible image comparison and a human visual check.

## Explicitly unresolved

- The exact stable frame/input sequence for reaching the first main in-game frame is not yet verified by the current capture artifact.
- Exact screen pixel bounds for the player panel and each menu region still require the reference PNG.
- The main-menu command-list drawing function and its selected/unselected states still need to be traced from the main-loop call path.
- The compression format at `LZ_Decompress $003FEC` must be validated separately from `DecompressVDPTiles $004342`.

Until those items are resolved, this record is evidence-backed groundwork, not a claim that the screen has been recreated.


## Verified emulator capture evidence and input correction

The earlier `aerobiz-emulator-test` artifact from run `48126812336` was downloaded and inspected, not merely inferred from its JSON:

- It contains 4,800 frames at 256×224, with no emulator-reported failures.
- Its frame sequence shows the SEGA/KOEI boot logos, Chinese legal text, the animated cloud/aircraft title sequence, and the AEROBIZ SUPERSONIC title screen with PUSH START.
- The previous input script pressed Start at frame `3600+4`, but the title screen does not appear until approximately frame 3,840. That Start press was therefore too early; it did not establish that the title-to-menu transition worked.
- The old capture's final JSON reports picture hash `aadb354b`, program counter `0000073c`, and 4,800 frames. It never reached the main gameplay screen.

The capture workflow has now been corrected in commit `9030aab`:

- Named screenshots are written explicitly inside `reference-captures/`. PlumSG's `--out-dir` only applies to unnamed periodic screenshots; it does not prefix the filename passed to a scripted `screenshot FILE` command.
- Each run rebuilds the ROM from the `traditional-chinese-localization` branch rather than downloading a fixed, potentially stale artifact.
- The first Start input is moved to frame `4800+4`, after the title/PUSH START screen is visible.
- Four named screenshots are checked for exact 256×224 dimensions before the artifact is accepted.

The input sequence after the first Start is still exploratory. Screenshot filenames intentionally describe the input/frame rather than asserting that a particular screen (NEW GAME, scenario setup, or main game) has been reached. Do not label a capture as the main gameplay screen until its actual pixels and input sequence have been inspected.

## First playable map/HUD captured from the verified Traditional Chinese ROM

Status: **directly captured; first in-game map and command strip confirmed**

On 2026-12-09 the verified ROM (SHA-256
`93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819`)
was run directly in PlumSG v1.2.0. The first stable in-game screen was captured
at native 256x224 after completing player setup and dismissing the opening
route-selection prompt.

### Verified setup path

Starting from the Europe city-selection map:

1. Move the city cursor with the directional pad. A city that is not a major
   city is rejected with a localized warning (for example, Copenhagen or
   Brussels is too small).
2. The tested cursor movement to Paris was: Left 120 frames, Up 120, Left 60,
   Down 30, Right 12, Down 12; press C. The game asks `巴黎嗎?`.
3. Press C to confirm Paris as the home base.
4. On the airline setup screen, press C to accept the displayed defaults and
   answer the `全部好了嗎?` confirmation.
5. Advance the opening advisor messages with C. When the prompt says
   `從巴黎開闢新航線，請選到達城市`, press B to leave that initial
   route-selection prompt and reveal the main gameplay command screen.

The sequence above is an observed reproducible input path from saved menu
states; the exact global frame number depends on the saved-state chain.

### Captured evidence

- Native screenshot: `verified-main-gameplay.png`
- VDP memory dump: `verified-main-gameplay.vdp` (65,776 bytes)
- Work RAM dump: `verified-main-gameplay.ram` (65,536 bytes)
- Emulator JSON: `verified-main-gameplay.json`
- Screenshot SHA-256:
  `a7fd05e6c2afe01b2d4f6d69e796defa776236cda6b98b4a65aa5661e32b99de`
- VDP dump SHA-256:
  `27e57d3e5b74c6686723e30fbf8b4f40a3023aa2908b157ae8ba06ab510625d1`
- Emulator reports 256x224, one captured frame, no failures.

The screenshot shows the original world-map background, the player's Paris
home-base marker, the localized date at lower left, the command icon strip,
and the company/capital display at lower right. This is the first verified
gameplay HUD reference; it supersedes the previous statement that the playable
map had not yet been captured.

### Implementation implications

- Keep the 256x224 native composition and the original map/command-strip
  arrangement. Do not replace it with a generic airline dashboard.
- The initial route prompt is a setup/tutorial overlay, not the permanent HUD.
- Use the VDP dump as the source for tile, palette, plane, sprite and text-layer
  reconstruction. The pixel renderer still needs to be validated against this
  new main-game capture; previous exact-match claims apply only to the menu
  capture, not this screen.

### VDP state decoded from the gameplay capture

The 65,776-byte VDP1 dump was re-opened and its register block independently
checked against the capture metadata. The observed values (hex) are:

```text
R00=04 R01=64 R02=30 R03=3E R04=07 R05=7C R06=00 R07=00
R08=00 R09=00 R10=3F R11=00 R12=00 R13=3F R14=00 R15=02
R16=30 R17=00 R18=00 R19=00 R20=00 R21=45 R22=F9 R23=7F
```

Useful decoded addresses for this exact frame:

- Plane A name table: VRAM `0xC000` (R2 = `0x30`)
- Plane B name table: VRAM `0xE000` (R4 = `0x07`)
- Window table base: VRAM `0xF800` (R3 = `0x3E`)
- Sprite attribute table base: VRAM `0xF800` (R5 = `0x7C`)
- Horizontal scroll table base: VRAM `0xFC00` (R13 = `0x3F`)
- H32 display, 256x224, display enabled; no interlace mode 2.

The Work RAM dump SHA-256 is
`e95cbaa8346934d336fb5eed7e621dcd0c3ab657b6495a59e5e3e6cf228803e3`.
These values are evidence for the exact captured frame, not assumed constants
for every gameplay state. The renderer must read them from each VDP dump.

## Verified gameplay input overlays (same saved main-game state)

A controlled input experiment was run from the saved state immediately after
the opening route prompt was dismissed. Each test started from the same state,
held one button for 60 frames, then captured the resulting screen. These
results are confirmed on the verified Traditional Chinese ROM:

- **A (60 frames):** opens a small black information panel at the lower left
  identifying the currently selected home-base city, `巴黎`.
- **C (60 frames):** opens the advisor overlay:
  `從巴黎開闢新航線，請選到達城市。`
  with the advisor portrait on the right.
- **B (60 frames):** switches from the Europe regional view to the world-map
  overview, retaining the Paris marker and company/capital footer.
- **Up/Down/Left/Right (60 frames each):** no visible change from this exact
  state; do not assume these are map-pan controls here. They may be context
  dependent or require entering a selection mode first.
- **Start (60 frames):** returns to the game's intro/logo sequence in this
  test, so it is not the main-screen confirmation key.

Screenshots are preserved locally as `long-a.png`, `long-c.png`, and
`long-b.png`; they were not committed because they contain direct ROM-derived
graphics. These findings clarify that the advisor prompt and city information
panel are separate overlays, while B changes the map scope.


## Corrected main-screen navigation test (verified ROM)

A second controlled test started directly from
`verified-main-gameplay.state` (not from the route-advisor overlay state).
This corrects the earlier directional-pad note above: the previous test had
pressed directions while the advisor prompt was open, so those inputs only
dismissed that overlay and did not test the HUD navigation.

From the clean main-game state:

- **Left / Right:** move the hand-shaped selection pointer horizontally among
  the bottom command-strip icons.
- **Up / Down:** move the pointer between the two icon rows.
- The pointer is visibly drawn over the selected icon; the map itself does not
  pan in this test.
- **A:** still opens the Paris city-information panel; it does not yet prove
  activation of the highlighted command icon.
- **C:** still opens the route-advisor prompt
  (`從巴黎開闢新航線，請選到達城市。`).
- **B:** switches to the world-map overview.
- **Start:** opens a centered world/region selection overlay showing a world
  map thumbnail and the current selection `歐洲`; this is not a return to the
  title screen. The earlier Start-to-intro observation came from a different
  input/state sequence and should not be treated as a general rule.
- **X/Y/Z/Mode:** no material screen change was observed in the tested
  controller configuration.

The bottom strip is a two-row command palette. Its individual icon meanings
and the correct confirm/click input remain unverified; do not assign labels
based only on the tiny pictograms. Captures are local and ROM-derived, not
committed: `test3/baseline-controls.png`,
`test3/baseline_start.png`, and `test3/extra-controls.png`.


### Start region-overlay follow-up

The Start overlay was tested separately from the main HUD:

- **Down (60 frames):** changes the selected region from `歐洲` to
  `非洲`, and the highlighted area on the world thumbnail changes accordingly.
- **B (60 frames):** closes the overlay and returns to the world-map overview.
- **C (60 frames):** closes the overlay and returns to the Europe regional map
  and command-strip HUD.
- **Left/Right/Up/A (60 frames each):** no visible change in this particular
  overlay state.

This confirms that Start opens a region-selection overlay and Down changes
its region selection; it is not an exit-to-title action. The overlay capture
sheet is stored locally as `test3/start-overlay-controls.png`.


## Route-map selection control flow (disassembly cross-check)

The branch's original 68000 disassembly was inspected in
`disasm/modules/68k/game/ExecMenuCommand.asm` and
`disasm/modules/68k/game/SelectRouteDestination.asm`. This is source-level
evidence for the dedicated route-map selection mode, not yet a claim that the
mode was entered in the current emulator test state.

In `ExecMenuCommand`:

- D-pad direction bits (`$0F`) call `AdjustScrollPos` twice and redraw the
  map; `HitTestMapTile` identifies the city under the map cursor.
- **Start** on a city with no current selection sets that city as the first
  selection and highlights its menu row.
- **Start again on the same city** calls `UpdateCharRelation` to confirm the
  same-city selection / relationship action.
- **B** opens `CharacterBrowser` for the selected region.
- **C** clears an existing city selection; with no city selected it exits with
  cancel code `$19`.
- **A** exits with cancel code `$17` when no city is selected.

The dedicated route-destination picker is implemented separately in
`SelectRouteDestination.asm` and `DisplayRouteDestChoice.asm`. It presents
the destination dialog, then calls `BrowseCharList`; domestic route types
have up to six destination slots and international route types up to four.
The city/slot arrays are addressed at `$FF1704` (domestic) and
`$FF15A0` (international).

The main management menu dispatch is in `RunGameMenu.asm`: its five entries
are aircraft, routes, staff, finance, and end-turn. This gives us a reliable
mapping for the next screen-reconstruction phase, but the exact route icon
position and the button sequence from the current main HUD into this menu
still need an emulator-confirmed capture.


## HUD command-icon activation: business acquisition assignment screen

A fresh test was run from the clean main-game state after moving the pointer
one position to the right, then pressing C. This is distinct from the route
advisor prompt tested earlier.

Observed result:

- The HUD icon opens a character-assignment screen with five adviser portraits.
- The bottom prompt reads `派誰去購入事業?` (who should be sent to acquire a
  business).
- The highlighted portrait moves among the available advisers with the
  directional pad. In isolated tests, Up/Down/Left/Right each changed the
  portrait highlight as expected.
- A held for 60 frames did not visibly confirm the highlighted adviser.
- B and C returned to the map in the tested state. Start did not visibly
  confirm or dismiss the assignment screen.
- Therefore, the screen purpose and portrait navigation are confirmed, but
  the actual confirmation input and subsequent acquisition flow remain
  unresolved. Do not treat A as a confirmed action.

Local evidence (ROM-derived; intentionally not committed):
`test3/right_then_c_fresh.png`,
`test3/management-menu-activation-tests.png`,
`test3/purchase-menu-controls.png`.

This demonstrates that the small HUD icons are interactive command entry
points, separate from the five-item turn-management menu in
`RunGameMenu.asm`. Their individual mapping must be established by testing
each icon from the clean main-game state rather than assigning meanings from
icon artwork alone.


### Additional HUD icon prompt observations

Using independent directional-pointer states created from the same clean
main-game save, then pressing C:

- The pointer position reached with **Up** produced the route-advisor prompt:
  `從巴黎開闢新航線，請選到達城市。`
- The pointer position reached with **Down** produced the message:
  `歐洲是總公司所在，不需開分公司。`
  This is a headquarters/branch-office related action; its full workflow
  has not yet been tested.
- The pointer position reached with **Left** showed no distinct command
  screen in this test.
- The pointer position reached with **Right** opened the adviser assignment
  screen documented above, with prompt `派誰去購入事業?`.

These are observed prompt outcomes only. The exact command labels, any
additional submenus, and successful completion effects still require
controlled tests before being implemented.


## Reproduced boot-to-player-count path (verified Traditional Chinese ROM)

A clean power-on run was repeated locally on 2026-12-09 with PlumSG v1.2.0 and the verified Traditional Chinese ROM (SHA-256
`93d5cd2cc68bb9030470977eb6540aa84b1d948a7a66453e66b0cae14f20a819`).
This corrects the earlier exploratory input timing: Start at frame 4,800 is
too early and is ignored because the title prompt has not yet appeared. In
this repeat, the title screen is visible by frame 6,000 and Start at
`6600+4` opens the main menu.

Observed input path from power-on (frame numbers are emulator-global frames
for this clean run):

1. `6600+4 start` — title screen -> main menu.
2. `7500+4 c` — main menu option `新遊戲` -> era selection.
3. `9300+4 c` — accepts the currently highlighted first era, `噴射式時代`.
4. `11000+4 c` — accepts the displayed scenario/script confirmation
   (`這劇本好嗎?`, Yes selected) -> difficulty selection.
5. `13000+4 c` — accepts the default difficulty selection -> player-count
   selection.

The resulting screens are directly captured at native 256x224:
- `repro2/contact.png` — main menu and its transition context.
- `repro3/menu_c.png` — era-selection screen after choosing New Game.
- `repro4/f10500.png` — first-era scenario description and Yes/No prompt.
- `repro5/f12000.png` — difficulty list: 入門, 容易, 一般, 辛辣, 超難.
- `repro6/f14500.png` — player-count screen, with the first player slot
  selected and the prompt `多少人玩?`.

This confirms the first part of the game's real setup hierarchy using the
known-good Chinese ROM. The player-count selection and subsequent player,
airline, and home-city setup still need to be completed in this fresh run
before using it as a reproducible full path to the gameplay HUD. Captures
remain local; the verified ROM and its ROM-derived screenshots are not
uploaded to the public repository.


## Turn-management menu dispatch traced to ROM code

The complete available disassembly for `RunGameMenu.asm` was re-read on
2026-12-09. This adds a more precise source map for the five-item management
menu and separates its real dispatch from the small HUD icon strip.

### What the ROM code establishes

- Entry point: `RunGameMenu` at ROM `$016F9E`.
- It stores the current player index from RAM `$FF0016` into `$FFA792`
  for the menu dialog title.
- It loads the menu graphics resource, calls `PreLoopInit` at `$01E398`,
  initializes the display from descriptor/data at `$04C976` and
  `$04C996`, and decompresses the logo/portrait tile resource at
  `$04D096` into `$FF1804`.
- The menu text/dialog table is ROM `$047A5E`; it is displayed through
  `ShowDialog` at `$007912`, with the active player index as its title
  argument.
- The selector helper is called at ROM `$017366` with two arguments:
  current highlight index and item count `5`.
- The selection result is range-checked against indices 0–4 and dispatched
  through a five-entry jump table at `$0170E0`.

### Confirmed menu item order and destinations

| Index | Menu item | Dispatch |
|---:|---|---|
| 0 | 飛機 | aircraft sub-menu function through `(a4)`, followed by cleanup helper at PC+$039A |
| 1 | 航線 | routes sub-menu helper at PC+$070C |
| 2 | 員工 | shared sub-menu function through `(a4)`, followed by staff handler at PC+$0086 |
| 3 | 財務 | shared sub-menu function through `(a4)`, followed by finance handler at PC+$07BA |
| 4 | 結束回合 | end-turn validation helper at PC+$0A16, then end-turn dispatch through `(a2)` |

The initial highlighted item is index 4 (end-turn). When the selection
helper returns a valid item, the index is converted to the menu cursor value
`index * 2 + 4` for the next loop. A return value of `-1` exits the menu;
`$FF` leaves the previous cursor position unchanged.

### Exit and redraw behavior

When the end-turn path requests exit, the routine reloads the current game
screen through `LoadScreen` at `$006A2E`, then calls `ShowRelPanel` at
`$006B78` in mode 2. This is important for a modern reconstruction:
submenus return to the same turn menu until the end-turn flow succeeds, and
the original game then restores the gameplay screen and relation/status
panel. Do not model these five commands as five permanent dashboard tabs.

### Remaining evidence gap

This source file does not contain a decoded body for the selector helper
at `$017366`; its key behavior (button mapping, highlight movement,
confirmation/cancel) still needs direct source tracing or a ROM capture.
The exact graphics/text positions and the Chinese rendered labels must also
be captured from the verified ROM before pixel reconstruction. This record
therefore establishes command order and dispatch targets, not the final
pixel layout or an emulator-confirmed activation sequence.


## Menu-function identity cross-check (avoid conflating similarly named menus)

A directory-level cross-check of the `modern-game` disassembly found several
different menu routines. They must remain separate in the reconstruction:

- `RunGameMenu` at `$016F9E`: the five-entry turn menu (aircraft, routes,
  staff, finance, end turn) described above.
- `RunManagementMenu` at `$02FA28`: a separate four-entry management
  screen. Its dialog table is `$047B4C`; it dispatches to current game mode,
  alliance roster, statistics summary, and character management. This is
  not the five-entry turn menu and not the two-row gameplay HUD.
- `SelectMenuItem` at `$009F4A`: despite its generic name, this particular
  routine maps a supplied index into a display-entry index and calls
  `MenuSelectEntry` at `$01D3AC`. It is not proven to be the selector
  helper called PC-relative from `RunGameMenu` at `$017366`.
- `MenuSelectEntry` at `$01D3AC`: updates the stored display selection
  at RAM `$FFBD52` and issues GameCommand calls `$13`, `$14`,
  `$12`, and `$15`; this is a display-selection helper, not evidence
  for the turn-menu's confirm/cancel key mapping.

The PC-relative selector call inside `RunGameMenu` resolves to ROM
`$017366`, while the separately labelled `SelectMenuItem` symbol is at
`$009F4A`. The current disassembly set does not yet establish that these
are the same routine. Therefore the turn-menu input behavior remains open
until the code at `$017366` is traced directly or reproduced in the
emulator. No button mapping is inferred from the similar function names.

This distinction is now part of the implementation checklist: preserve the
gameplay HUD, turn-management menu, and four-entry management screen as
three separate original interfaces.
