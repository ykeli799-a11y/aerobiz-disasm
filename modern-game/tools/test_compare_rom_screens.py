from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

from PIL import Image

from compare_rom_screens import compare_images


class CompareRomScreensTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp_dir = tempfile.TemporaryDirectory()
        self.root = Path(self.temp_dir.name)
        self.reference = self.root / "reference.png"
        self.candidate = self.root / "candidate.png"
        Image.new("RGB", (256, 224), (20, 40, 60)).save(self.reference)

    def tearDown(self) -> None:
        self.temp_dir.cleanup()

    def test_identical_native_frames_pass(self) -> None:
        Image.open(self.reference).save(self.candidate)
        result = compare_images(self.reference, self.candidate, None, 24, 0.90)
        self.assertEqual(result["exact_pixel_ratio"], 1.0)
        self.assertEqual(result["similar_pixel_ratio"], 1.0)
        self.assertTrue(result["passes_similarity_target"])

    def test_one_changed_pixel_is_reported(self) -> None:
        image = Image.open(self.reference).convert("RGB")
        image.putpixel((12, 34), (255, 0, 0))
        image.save(self.candidate)
        result = compare_images(self.reference, self.candidate, None, 24, 0.90)
        self.assertEqual(result["changed_pixel_count"], 1)
        self.assertEqual(result["changed_pixel_bounds_xyxy"], [12, 34, 12, 34])
        self.assertTrue(result["passes_similarity_target"])

    def test_non_native_dimensions_are_rejected(self) -> None:
        Image.new("RGB", (320, 224)).save(self.candidate)
        with self.assertRaises(ValueError):
            compare_images(self.reference, self.candidate, None, 24, 0.90)


if __name__ == "__main__":
    unittest.main()
