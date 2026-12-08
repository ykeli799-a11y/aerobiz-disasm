#!/usr/bin/env python3
"""Compare two native-resolution Aerobiz screen captures.

Example:
  python3 modern-game/tools/compare_rom_screens.py \
    --reference original-main-menu.png \
    --candidate rebuilt-main-menu.png \
    --diff build/main-menu-diff.png \
    --json build/main-menu-comparison.json \
    --tolerance 24 --minimum-similarity 0.90

Similarity is the share of pixels whose largest per-channel RGB difference is
at or below the selected tolerance. Exact pixel equality, mean absolute error,
and the changed-pixel bounding box are reported separately. This is a
repeatable screening metric, not a substitute for visual review.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
from typing import Any

from PIL import Image


def compare_images(
    reference_path: Path,
    candidate_path: Path,
    diff_path: Path | None,
    tolerance: int,
    minimum_similarity: float,
) -> dict[str, Any]:
    with Image.open(reference_path) as source:
        reference = source.convert("RGB")
    with Image.open(candidate_path) as source:
        candidate = source.convert("RGB")

    if reference.size != candidate.size:
        raise ValueError(
            f"image dimensions differ: reference={reference.size}, candidate={candidate.size}"
        )
    if reference.size != (256, 224):
        raise ValueError(
            f"expected native Mega Drive capture 256x224, got {reference.size}"
        )

    ref_pixels = list(reference.getdata())
    candidate_pixels = list(candidate.getdata())
    pixel_count = len(ref_pixels)
    exact_count = 0
    similar_count = 0
    absolute_error = 0
    changed_bounds: list[int] | None = None
    diff_pixels: list[tuple[int, int, int]] = []

    for index, (left, right) in enumerate(zip(ref_pixels, candidate_pixels)):
        channels = tuple(abs(a - b) for a, b in zip(left, right))
        max_delta = max(channels)
        absolute_error += sum(channels)
        if max_delta == 0:
            exact_count += 1
        if max_delta <= tolerance:
            similar_count += 1
            diff_pixels.append((0, 0, 0))
        else:
            x = index % 256
            y = index // 256
            if changed_bounds is None:
                changed_bounds = [x, y, x, y]
            else:
                changed_bounds[0] = min(changed_bounds[0], x)
                changed_bounds[1] = min(changed_bounds[1], y)
                changed_bounds[2] = max(changed_bounds[2], x)
                changed_bounds[3] = max(changed_bounds[3], y)
            strength = min(255, max_delta * 2)
            diff_pixels.append((strength, 0, 0))

    exact_ratio = exact_count / pixel_count
    similarity_ratio = similar_count / pixel_count
    mean_absolute_error = absolute_error / (pixel_count * 3)
    result: dict[str, Any] = {
        "width": 256,
        "height": 224,
        "tolerance_per_channel": tolerance,
        "minimum_similarity": minimum_similarity,
        "exact_pixel_ratio": exact_ratio,
        "similar_pixel_ratio": similarity_ratio,
        "mean_absolute_error_per_channel": mean_absolute_error,
        "changed_pixel_count": pixel_count - similar_count,
        "changed_pixel_bounds_xyxy": changed_bounds,
        "passes_similarity_target": similarity_ratio >= minimum_similarity,
    }

    if diff_path is not None:
        diff_path.parent.mkdir(parents=True, exist_ok=True)
        diff = Image.new("RGB", (256, 224))
        diff.putdata(diff_pixels)
        diff.save(diff_path)
        result["diff_image"] = str(diff_path)

    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reference", required=True, type=Path)
    parser.add_argument("--candidate", required=True, type=Path)
    parser.add_argument("--diff", type=Path)
    parser.add_argument("--json", type=Path)
    parser.add_argument("--tolerance", type=int, default=24)
    parser.add_argument("--minimum-similarity", type=float, default=0.90)
    args = parser.parse_args()

    if not 0 <= args.tolerance <= 255:
        parser.error("--tolerance must be between 0 and 255")
    if not 0.0 <= args.minimum_similarity <= 1.0:
        parser.error("--minimum-similarity must be between 0 and 1")

    try:
        result = compare_images(
            args.reference,
            args.candidate,
            args.diff,
            args.tolerance,
            args.minimum_similarity,
        )
    except (OSError, ValueError) as error:
        parser.error(str(error))

    output = json.dumps(result, ensure_ascii=False, indent=2)
    print(output)
    if args.json is not None:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(output + "\n", encoding="utf-8")
    return 0 if result["passes_similarity_target"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
