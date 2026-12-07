#!/usr/bin/env python3
"""Dump selected 68000 renderer routines from the assembled ROM."""
from pathlib import Path
from disasm_regions import Disassembler

rom = Path("build/aerobiz.bin").read_bytes()
for start, end, label in [
    (0x0B7550, 0x0B7700, "STRING POINTER WRAPPER"),
    (0x0B8000, 0x0B8130, "WIDE GLYPH HELPER"),
    (0x0FD000, 0x0FD606, "16x16 GLYPH RENDERER"),
]:
    print(f"\n===== {label} ${start:06X}-${end:06X} =====")
    d = Disassembler(rom)
    d.pc = start
    while d.pc < end:
        at = d.pc
        _, mnemonic, size = d.disassemble_one()
        raw = rom[at:at+size]
        print(f"${at:06X}: {raw.hex(' ').upper():<28} {mnemonic}")
