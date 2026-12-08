#!/usr/bin/env python3
"""Patch PlumSG v1.2.0 headless runner with a per-frame Mega Drive VDP dump action.

The dump format is:
  4 bytes  magic "VDP1"
  4 bytes  version/reserved: 01 00 00 00
  65536    VRAM bytes
  128      CRAM words, big-endian
  80       VSRAM words, big-endian
  24       VDP registers

Run from the repository root:
  python3 modern-game/tools/patch_plumsg_vdp_dump.py plumsg
"""
from __future__ import annotations

import sys
from pathlib import Path


def replace_once(source: str, old: str, new: str, label: str) -> str:
    count = source.count(old)
    if count == 0:
        if new in source:
            return source
        raise RuntimeError(f"could not find patch anchor for {label}")
    if count != 1:
        raise RuntimeError(f"expected one patch anchor for {label}, found {count}")
    return source.replace(old, new, 1)


def patch_vdp_header(path: Path) -> None:
    source = path.read_text(encoding="utf-8")
    source = replace_once(
        source,
        "    const std::array<uint16_t, 64>& cram() const { return cram_; }\n",
        "    const std::array<uint16_t, 64>& cram() const { return cram_; }\n"
        "    const std::array<uint16_t, 40>& vsram() const { return vsram_; }\n",
        "VSRAM accessor",
    )
    path.write_text(source, encoding="utf-8")


def patch_headless(path: Path) -> None:
    source = path.read_text(encoding="utf-8")
    source = replace_once(
        source,
        "  --dump-ram FILE       the 68000's work RAM (64 KB) after the last frame (a Master\n"
        "                        System game: its 8 KB of RAM)\n",
        "  --dump-ram FILE       the 68000's work RAM (64 KB) after the last frame (a Master\n"
        "                        System game: its 8 KB of RAM)\n"
        "headless usage text",
    )
    source = replace_once(
        source,
        "  FRAMES dump-ram FILE       work RAM after the frame\n"
        "  FRAMES hash                print the frame's hash\n",
        "  FRAMES dump-ram FILE       work RAM after the frame\n"
        "  FRAMES dump-vdp FILE       Mega Drive VRAM, CRAM, VSRAM and VDP registers\n"
        "  FRAMES hash                print the frame's hash\n",
        "script help text",
    )
    source = replace_once(
        source,
        "    enum Kind { Buttons, Screenshot, SaveState, LoadState, DumpRam, Hash, Reset, Power, Quit } kind = Buttons;\n",
        "    enum Kind { Buttons, Screenshot, SaveState, LoadState, DumpRam, DumpVdp, Hash, Reset, Power, Quit } kind = Buttons;\n",
        "command enum",
    )
    source = replace_once(
        source,
        '        {"dump-ram", Command::DumpRam},      {"hash", Command::Hash},           {"reset", Command::Reset},\n',
        '        {"dump-ram", Command::DumpRam},      {"dump-vdp", Command::DumpVdp},   {"hash", Command::Hash},\n'
        '        {"reset", Command::Reset},\n',
        "script verb map",
    )
    source = replace_once(
        source,
        "        const bool needsFile = c.kind == Command::SaveState || c.kind == Command::LoadState || c.kind == Command::DumpRam;\n",
        "        const bool needsFile = c.kind == Command::SaveState || c.kind == Command::LoadState ||\n"
        "                               c.kind == Command::DumpRam || c.kind == Command::DumpVdp;\n",
        "script file requirement",
    )
    source = replace_once(
        source,
        "    auto dumpRam = [&](const std::string& path) {\n"
        "        const bool ok = md.masterSystem() ? writeFile(path, md.z80Ram().data(), md.z80Ram().size())\n"
        "                                          : writeFile(path, md.workRam().data(), md.workRam().size());\n"
        "        if (ok) return true;\n"
        "        std::fprintf(stderr, \"cannot write %s\\n\", path.c_str());\n"
        "        return false;\n"
        "    };\n",
        "    auto dumpRam = [&](const std::string& path) {\n"
        "        const bool ok = md.masterSystem() ? writeFile(path, md.z80Ram().data(), md.z80Ram().size())\n"
        "                                          : writeFile(path, md.workRam().data(), md.workRam().size());\n"
        "        if (ok) return true;\n"
        "        std::fprintf(stderr, \"cannot write %s\\n\", path.c_str());\n"
        "        return false;\n"
        "    };\n"
        "    auto dumpVdp = [&](const std::string& path) {\n"
        "        if (md.masterSystem()) {\n"
        "            std::fprintf(stderr, \"dump-vdp requires a Mega Drive VDP\\n\");\n"
        "            return false;\n"
        "        }\n"
        "        std::vector<uint8_t> data;\n"
        "        data.reserve(4 + 4 + 0x10000 + 64 * 2 + 40 * 2 + 24);\n"
        "        data.insert(data.end(), {'V', 'D', 'P', '1'});\n"
        "        data.insert(data.end(), {1, 0, 0, 0});\n"
        "        const auto& vdp = md.vdp();\n"
        "        const auto& vram = vdp.vram();\n"
        "        data.insert(data.end(), vram.begin(), vram.end());\n"
        "        for (uint16_t value : vdp.cram()) {\n"
        "            data.push_back(static_cast<uint8_t>(value >> 8));\n"
        "            data.push_back(static_cast<uint8_t>(value & 0xFF));\n"
        "        }\n"
        "        for (uint16_t value : vdp.vsram()) {\n"
        "            data.push_back(static_cast<uint8_t>(value >> 8));\n"
        "            data.push_back(static_cast<uint8_t>(value & 0xFF));\n"
        "        }\n"
        "        for (int index = 0; index < 24; ++index) data.push_back(vdp.reg(index));\n"
        "        if (writeFile(path, data.data(), data.size())) return true;\n"
        "        std::fprintf(stderr, \"cannot write %s\\n\", path.c_str());\n"
        "        return false;\n"
        "    };\n",
        "VDP dump writer",
    )
    source = replace_once(
        source,
        "                case Command::DumpRam: if (!dumpRam(c.file)) ioError = true; break;\n",
        "                case Command::DumpRam: if (!dumpRam(c.file)) ioError = true; break;\n"
        "                case Command::DumpVdp: if (!dumpVdp(c.file)) ioError = true; break;\n",
        "script action dispatch",
    )
    path.write_text(source, encoding="utf-8")


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: patch_plumsg_vdp_dump.py PLUMSG_SOURCE_DIR", file=sys.stderr)
        return 2
    root = Path(sys.argv[1])
    header = root / "src/core/vdp_md.h"
    headless = root / "src/headless/main.cpp"
    if not header.is_file() or not headless.is_file():
        print(f"not a PlumSG source tree: {root}", file=sys.stderr)
        return 2
    patch_vdp_header(header)
    patch_headless(headless)
    print("Patched PlumSG with the dump-vdp script action.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
