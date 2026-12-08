#!/usr/bin/env python3
"""Render a Mega Drive screen from a PlumSG VDP1 memory dump.

The renderer reconstructs the screen from VRAM, CRAM, VSRAM and VDP registers;
it does not use the emulator screenshot as a background image.
"""
from __future__ import annotations

import argparse
import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from PIL import Image

from inspect_genesis_vdp_dump import parse_dump

PLANE_CELLS = (32, 64, 32, 128)


@dataclass
class Cell:
    color: int = 0
    priority: bool = False
    tile: int = 0


def color_rgb(word: int, shade: str = "normal") -> tuple[int, int, int]:
    components = [(word >> 1) & 7, (word >> 5) & 7, (word >> 9) & 7]
    if shade == "shadow":
        levels = components
    elif shade == "highlight":
        levels = [value + 7 for value in components]
    else:
        levels = [value * 2 for value in components]
    return tuple((value * 255) // 14 for value in levels)


def fetch_cell(
    vram: bytes,
    name_address: int,
    px: int,
    py: int,
    tile_rows: int,
    im2: bool,
) -> Cell:
    address = name_address & 0xFFFE
    entry = (vram[address] << 8) | vram[(address + 1) & 0xFFFF]
    tile = entry & 0x07FF
    tx = px & 7
    ty = py % tile_rows
    if entry & 0x0800:
        tx = 7 - tx
    if entry & 0x1000:
        ty = tile_rows - 1 - ty
    pattern = ((tile & 0x03FF) << 6) if im2 else (tile << 5)
    byte = vram[(pattern + ty * 4 + tx // 2) & 0xFFFF]
    index = (byte & 0x0F) if (tx & 1) else (byte >> 4)
    palette = (entry >> 13) & 3
    return Cell(color=palette * 16 + index, priority=bool(entry & 0x8000), tile=tile)


def draw_plane(
    line: int,
    plane_a: bool,
    vram: bytes,
    vsram: list[int],
    regs: list[int],
    width: int,
    im2: bool,
) -> tuple[list[Cell], list[bool]]:
    tile_rows = 16 if im2 else 8
    cells_w = PLANE_CELLS[regs[16] & 3]
    cells_h = PLANE_CELLS[(regs[16] >> 4) & 3]
    plane_w = cells_w * 8
    plane_h = cells_h * tile_rows
    base = ((regs[2] & 0x38) << 10) if plane_a else ((regs[4] & 0x07) << 13)

    hscroll_base = (regs[13] & 0x3F) << 10
    hscroll_mode = regs[11] & 3
    hscroll_offset = (
        0 if hscroll_mode == 0
        else (line & 7) * 4 if hscroll_mode == 1
        else (line & ~7) * 4 if hscroll_mode == 2
        else line * 4
    )
    hscroll_address = (hscroll_base + hscroll_offset + (0 if plane_a else 2)) & 0xFFFE
    hscroll = ((vram[hscroll_address] << 8) | vram[(hscroll_address + 1) & 0xFFFF]) & 0x03FF
    column_scroll = bool(regs[11] & 0x04)

    line_in_window = False
    window_left = 0
    window_right = 0
    window_base = 0
    window_cells = 0
    if plane_a:
        vpos = (regs[18] & 0x1F) * 8
        line_in_window = line >= vpos if (regs[18] & 0x80) else line < vpos
        hpos = (regs[17] & 0x1F) * 16
        if regs[17] & 0x80:
            window_left, window_right = hpos, width
        else:
            window_left, window_right = 0, hpos
        window_base = (regs[3] & (0x3C if (regs[12] & 1) else 0x3E)) << 10
        window_cells = 64 if (regs[12] & 1) else 32

    cells: list[Cell] = []
    is_window: list[bool] = []
    for x in range(width):
        wx = min(max(x, 0), width - 1)
        if plane_a and (line_in_window or (wx >= window_left and wx < window_right)):
            cell = (x >> 3) & (window_cells - 1)
            address = window_base + (((line // tile_rows) * window_cells + cell) * 2)
            cells.append(fetch_cell(vram, address, x, line, tile_rows, im2))
            is_window.append(True)
            continue

        column = min(max(x >> 4, 0), 19)
        if column_scroll:
            vs = vsram[column * 2 + (0 if plane_a else 1)]
        else:
            vs = vsram[0 if plane_a else 1]
        vs &= 0x07FF if im2 else 0x03FF
        py = (line + vs) & (plane_h - 1)
        px = (x - hscroll) & (plane_w - 1)
        address = base + (((py // tile_rows) * cells_w + px // 8) * 2)
        cells.append(fetch_cell(vram, address, px, py, tile_rows, im2))
        is_window.append(False)
    return cells, is_window


def draw_sprites(
    line: int,
    vram: bytes,
    regs: list[int],
    width: int,
    im2: bool,
) -> list[Cell]:
    wide = bool(regs[12] & 1)
    max_sprites = 80 if wide else 64
    tile_rows = 16 if im2 else 8
    sat_base = (regs[5] & (0x7E if wide else 0x7F)) << 9
    y_line = line * 2 + 256 if im2 else line + 128

    found: list[tuple[int, int, int, int, int, int]] = []
    link = 0
    for _ in range(max_sprites):
        entry = link if wide else (link & 63)
        address = (sat_base + entry * 8) & 0xFFFF
        sy = ((vram[address] << 8) | vram[(address + 1) & 0xFFFF]) & (0x03FF if im2 else 0x01FF)
        size = vram[(address + 2) & 0xFFFF]
        next_link = vram[(address + 3) & 0xFFFF] & 0x7F
        hcells = ((size >> 2) & 3) + 1
        vcells = (size & 3) + 1
        if sy <= y_line < sy + vcells * tile_rows:
            attr = (vram[(address + 4) & 0xFFFF] << 8) | vram[(address + 5) & 0xFFFF]
            sx = ((vram[(address + 6) & 0xFFFF] << 8) | vram[(address + 7) & 0xFFFF]) & 0x01FF
            found.append((entry, sx, sy, hcells, vcells, attr))
        if next_link == 0 or (wide and next_link >= max_sprites):
            break
        link = next_link

    output = [Cell() for _ in range(width)]
    for sprite_index, sx, sy, hcells, vcells, attr in found:
        hflip = bool(attr & 0x0800)
        vflip = bool(attr & 0x1000)
        sprite_height = vcells * tile_rows
        row = y_line - sy
        if vflip:
            row = sprite_height - 1 - row
        for cx in range(hcells):
            col = hcells - 1 - cx if hflip else cx
            tile = ((attr & 0x07FF) + col * vcells + row // tile_rows) & 0x07FF
            pattern = ((tile & 0x03FF) << 6) if im2 else (tile << 5)
            ty = row % tile_rows
            for pixel_x in range(8):
                x = sx - 128 + cx * 8 + pixel_x
                if not 0 <= x < width:
                    continue
                tx = 7 - pixel_x if hflip else pixel_x
                byte = vram[(pattern + ty * 4 + tx // 2) & 0xFFFF]
                index = (byte & 0x0F) if (tx & 1) else (byte >> 4)
                if index == 0 or (output[x].color & 15):
                    continue
                output[x] = Cell(
                    color=((attr >> 13) & 3) * 16 + index,
                    priority=bool(attr & 0x8000),
                    tile=tile,
                )
    return output


def render_vdp_dump(dump_path: Path) -> Image.Image:
    vram, cram, vsram, regs = parse_dump(dump_path)
    h40 = bool(regs[12] & 1)
    width = 320 if h40 else 256
    height = 240 if (regs[1] & 0x08) else 224
    im2 = (regs[12] & 0x06) == 0x06
    if im2:
        raise ValueError("interlace mode 2 is not yet supported by this renderer")

    backdrop_index = regs[7] & 0x3F
    shadow_highlight = bool(regs[12] & 0x08)
    image = Image.new("RGB", (width, height))
    pixels = image.load()

    for y in range(height):
        plane_b, _ = draw_plane(y, False, vram, vsram, regs, width, im2)
        plane_a, is_window = draw_plane(y, True, vram, vsram, regs, width, im2)
        sprites = draw_sprites(y, vram, regs, width, im2)
        for x in range(width):
            b = plane_b[x]
            a = plane_a[x]
            s = sprites[x]
            b_opaque = (b.color & 15) != 0
            a_opaque = (a.color & 15) != 0
            s_opaque = (s.color & 15) != 0
            shadowed = shadow_highlight and not b.priority and not a.priority
            sprite_operator = shadow_highlight and s_opaque and s.color in (0x3E, 0x3F)

            if s_opaque and s.priority:
                picked = "sprite"
            elif a_opaque and a.priority:
                picked = "a"
            elif b_opaque and b.priority:
                picked = "b"
            elif s_opaque:
                picked = "sprite"
            elif a_opaque:
                picked = "a"
            elif b_opaque:
                picked = "b"
            else:
                picked = "backdrop"

            shade = "shadow" if shadowed else "normal"
            if picked == "sprite":
                if sprite_operator:
                    if a_opaque and a.priority:
                        picked = "a"
                    elif b_opaque and b.priority:
                        picked = "b"
                    elif a_opaque:
                        picked = "a"
                    elif b_opaque:
                        picked = "b"
                    else:
                        picked = "backdrop"
                    shade = "shadow" if s.color == 0x3F else ("normal" if shadowed else "highlight")
                elif s.priority:
                    shade = "normal"

            if picked == "sprite":
                color_index = s.color
                shade = "normal" if (s.priority or not shadowed) else "shadow"
            elif picked == "a":
                color_index = a.color
            elif picked == "b":
                color_index = b.color
            else:
                color_index = backdrop_index
            if picked == "backdrop" and shadow_highlight and not b.priority and not a.priority:
                shade = "shadow"
            pixels[x, y] = color_rgb(cram[color_index], shade)

    return image


def compare_images(reference: Image.Image, candidate: Image.Image) -> dict[str, Any]:
    if reference.size != candidate.size:
        raise ValueError(f"image dimensions differ: reference={reference.size}, candidate={candidate.size}")
    ref = list(reference.convert("RGB").getdata())
    got = list(candidate.convert("RGB").getdata())
    changed = 0
    total_error = 0
    for left, right in zip(ref, got):
        deltas = [abs(a - b) for a, b in zip(left, right)]
        total_error += sum(deltas)
        if any(deltas):
            changed += 1
    count = len(ref)
    return {
        "width": reference.width,
        "height": reference.height,
        "exact_pixel_ratio": 1.0 - changed / count,
        "changed_pixel_count": changed,
        "mean_absolute_error_per_channel": total_error / (count * 3),
        "pixel_count": count,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dump", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--reference", type=Path)
    parser.add_argument("--json", type=Path)
    parser.add_argument("--require-exact", action="store_true")
    args = parser.parse_args()

    try:
        rendered = render_vdp_dump(args.dump)
        args.out.parent.mkdir(parents=True, exist_ok=True)
        rendered.save(args.out)
        result: dict[str, Any] = {"rendered_image": str(args.out)}
        if args.reference:
            with Image.open(args.reference) as reference:
                result.update(compare_images(reference, rendered))
        if args.json:
            args.json.parent.mkdir(parents=True, exist_ok=True)
            args.json.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(result, ensure_ascii=False, indent=2))
    except (OSError, ValueError) as error:
        parser.error(str(error))

    if args.require_exact and args.reference and result.get("changed_pixel_count") != 0:
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
