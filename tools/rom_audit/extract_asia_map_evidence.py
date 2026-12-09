#!/usr/bin/env python3
"""Generate a hash-only evidence manifest from a private Aerobiz ROM."""
from __future__ import annotations
import argparse, hashlib, json
from pathlib import Path

EXPECTED_SIZE = 1_048_576
EXPECTED_MD5 = "14dfc169fccc58666c89e27fe7702ce6"
PTR_TABLE = 0x0B753C
PRELOADER_CANDIDATES = (0x0AF194, 0x0B18B8, 0x0B19BA, 0x0B1CAA)
RANGES = {
    "map_decompressor": (0x003F72, 0x004240),
    "map_loader": (0x03C1B8, 0x03CA40),
    "bitmask_table": (0x04684C, 0x04686E),
}

def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()

def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("rom", type=Path)
    ap.add_argument("--output", type=Path, default=Path("asia_map_rom_evidence.json"))
    args = ap.parse_args()
    rom = args.rom.read_bytes()
    md5 = hashlib.md5(rom).hexdigest()
    if len(rom) != EXPECTED_SIZE or md5 != EXPECTED_MD5:
        raise SystemExit(f"ROM identity mismatch: size={len(rom)}, md5={md5}")
    pointers = [int.from_bytes(rom[PTR_TABLE+i*4:PTR_TABLE+i*4+4], "big") for i in range(5)]
    assets = []
    for i, offset in enumerate(pointers):
        assets.append({
            "index": i+1, "pointer_table_offset": f"0x{PTR_TABLE+i*4:06X}",
            "rom_offset": f"0x{offset:06X}", "window_bytes_hashed": 256,
            "window_sha256": sha(rom[offset:offset+256]),
        })
    code = {}
    for name, (start, end) in RANGES.items():
        code[name] = {"start": f"0x{start:06X}", "end_exclusive": f"0x{end:06X}",
                      "length": end-start, "sha256": sha(rom[start:end])}
    candidates = [{"rom_offset": f"0x{x:06X}", "window_bytes_hashed": 256,
                   "window_sha256": sha(rom[x:x+256]),
                   "status": "candidate only; complete stream boundary not established"}
                  for x in PRELOADER_CANDIDATES]
    result = {
        "format": "aerobiz-asia-map-rom-evidence-v1",
        "rom": {"size_bytes": len(rom), "md5": md5},
        "pointer_table": {"rom_offset": f"0x{PTR_TABLE:06X}", "entry_count": 5, "entries": assets},
        "code_ranges": code, "preloader_candidates": candidates,
        "limitations": ["Hashes and offsets only; no ROM bytes emitted.",
                        "256-byte windows are fingerprints, not complete stream boundaries.",
                        "No decompressed graphics, tilemap or palette is claimed."]
    }
    args.output.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(result, indent=2))

if __name__ == "__main__":
    main()
