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

Confirmed operations:

- Loads player-indexed data from ROM table `$076520`.
- Decompresses player-panel resource at ROM `$04975E` into work RAM `$FF1804`.
- Uploads the panel tile data through `VRAMBulkLoad`.
- Draws the panel frame and data block using `GameCommand $1A` and `$1B`.
- Prints player/company text using format strings `$041158` and `$041152`.

The exact panel pixel bounds and all displayed fields must be confirmed against a captured original-ROM frame; do not infer them from argument comments alone.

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
