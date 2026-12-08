# First Visual Reconstruction Target — Main Gameplay Screen

Status: source-backed specification only. No claim of 90% visual parity yet.

## Why this screen is first

The main gameplay/menu screen is the best first reconstruction target because the disassembly identifies the exact resource blocks, drawing sequence, menu string table, five-item selection loop, and player-info overlay. It can be recreated as a fixed 2D composition before any simulation rules are implemented.

## Primary source functions

| Function | ROM address | What it proves |
|---|---:|---|
| RunGameMenu | $016F9E | Main in-turn menu composition and loop |
| ShowPlayerInfo | $01C43C | Player information overlay and its tile/text placement |
| SelectMenuItem | $017366 (called PC-relative) | Five-item menu selection |
| RunMainMenu | $01B91A | Player map/menu display setup |
| RenderDisplayBuffer | $01CB82 | Main world-map background, player markers and date |
| DisplayMenuOption | $01BA1C | Menu option tile highlighting |

## Exact composition evidence recovered

### Main in-turn menu (RunGameMenu)

- Load background/display descriptor at ROM $04C976.
- Draw a full-width menu panel from ROM block $04C996, dimensions 32 tiles wide × 28 tiles high, origin tile (0,0).
- Decompress logo/portrait graphics from $04D096.
- Upload 0x104 tiles to VRAM.
- The menu title and item text comes from ROM string table $047A5E.
- Exactly 5 menu items are shown.
- The selection loop initially highlights item index 4 (the last item); the selection cursor position is updated from the returned item index.
- Selection dispatches to a five-entry function table. This is a real menu/command flow, not a modern tab bar.
- The player index is read from RAM $FF0016 and passed to the menu title/dialog.

### Player information overlay (ShowPlayerInfo)

- Player records begin at RAM $FF0018, stride $24 bytes.
- The player-specific portrait/graphic lookup is based on table $076520.
- A compressed player information graphic at ROM $04975E is decompressed to $FF1804.
- A tile block is drawn at screen tile origin (9,8) with dimensions 22 × 8 tiles, palette/mode argument 1.
- A second player-specific information block from $049706 is drawn at (9,1) with dimensions 22 × 9 tiles.
- Player display values are printed at text cursor positions (10,25) and (19,25) from player record offsets.

### Main world-map display (RenderDisplayBuffer)

- The map layout descriptor starts at ROM $04A5B8.
- A 16-byte layout parameter block is copied from descriptor offset +$12.
- The map background tiles are LZ-compressed at descriptor offset +$82, decompressed to RAM $FF1804, and loaded into VRAM beginning at tile $25 for $330 words.
- A map tile strip descriptor at offset +$22 is drawn 21 tiles wide × 8 tiles high, palette 6.
- The screen overlays player markers according to visibility bitfields at RAM $FFA6A0 and player positions at $FF0118.
- Date/year-quarter text is rendered after the map layer.

### Menu option selection (DisplayMenuOption)

- Menu option screen positions are read from ROM table $05E9FA.
- Selected/unselected state changes tile palette/highlight rendering.
- The renderer iterates up to 5 slots and uses tile IDs including $0766.

## Implementation order for this screen

1. Parse the actual tile/palette/map resource blocks referenced above; do not substitute an invented world map.
2. Rebuild the background and panel composition at the original 32×28 tile grid.
3. Rebuild the player info blocks at their exact tile coordinates.
4. Rebuild menu text from the original string table, then use the verified Traditional Chinese ROM's translated strings and glyph assets for the Chinese version.
5. Implement the five-item cursor/highlight and menu navigation only; use static sample values.
6. Capture the modern renderer at the same viewport as an emulator capture of the corresponding ROM state.
7. Compare overlay, geometry, pixel difference and manual alignment. Do not mark complete until visual review confirms at least 90% similarity.

## Critical caution

The disassembly gives drawing calls and resource pointers, but graphics helpers and compressed resource formats must be decoded correctly. Tile-only contact sheets are not screen references. The previous raw tile-bank grayscale sheet is diagnostic only; it is not acceptable as the recreated game screen.

## Deferred until visual milestone

No route economics, aircraft pricing, airline AI, market-share logic, or quarterly simulation balancing in this phase. Use static player/route/date values in their original screen locations.