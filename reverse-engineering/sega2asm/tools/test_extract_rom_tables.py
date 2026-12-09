import struct
import json
import unittest
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from extract_rom_tables import extract

class RomTableTests(unittest.TestCase):
    def setUp(self):
        rom = bytearray(0x100000)
        rom[0x100:0x110] = b"SEGA GENESIS    "
        map_ptrs = [0x0B1CAA, 0x0B22C8, 0x0B432C, 0x0B5A22, 0x0B64F0]
        city_ptrs = [0x0E39B0 - i * 4 for i in range(24)]
        for i, pointer in enumerate(map_ptrs):
            struct.pack_into(">I", rom, 0x0B753C + i * 4, pointer)
        for i, pointer in enumerate(city_ptrs):
            struct.pack_into(">I", rom, 0x05E680 + i * 4, pointer)
        self.data = extract(bytes(rom))

    def test_map_graphics_pointers(self):
        actual = [int(item["rom_offset"], 16) for item in self.data["map_graphics_pointer_table"]["entries"]]
        self.assertEqual(actual, [0x0B1CAA, 0x0B22C8, 0x0B432C, 0x0B5A22, 0x0B64F0])

    def test_checked_in_map_asset_manifest(self):
        manifest_path = Path(__file__).parent.parent / "extracted" / "asia_map_asset_manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        assets = manifest["assets"]
        self.assertEqual([asset["rom_offset"] for asset in assets[:4]],
                         ["0x0B1CAA", "0x0B22C8", "0x0B432C", "0x0B5A22"])
        self.assertEqual([asset["decoded_bytes_expected_by_upload"] for asset in assets[:4]],
                         [32, 23552, 16384, 9216])
        self.assertEqual(assets[4]["decoded_tile_count_expected_by_upload"], 416)
        self.assertEqual(assets[4]["decoded_bytes_expected_by_upload"], 13312)

    def test_city_record_pointer_count_and_bounds(self):
        entries = self.data["city_record_pointer_table"]["entries"]
        self.assertEqual(len(entries), 24)
        self.assertTrue(all(0 <= int(item["rom_offset"], 16) < 0x100000 for item in entries))

if __name__ == "__main__":
    unittest.main()
