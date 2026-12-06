#!/usr/bin/env python3
"""Validate the Traditional Chinese string catalog before ROM patching."""
from __future__ import annotations

import argparse
import csv
import re
from collections import Counter
from pathlib import Path

PLACEHOLDER = re.compile(r"%(?:[-+ #0]*)(?:\$\$?\d*|\d*)(?:\.\d+)?(?:l|L)?[diuxXscwW]", re.I)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--csv", default="localization/zh_TW/string_catalog.csv")
    args = parser.parse_args()

    addresses: set[str] = set()
    translated = 0
    errors: list[str] = []
    total = 0
    with Path(args.csv).open(encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            total += 1
            address = row["rom_address"]
            if address in addresses:
                errors.append(f"{address}: duplicate ROM address")
            addresses.add(address)
            try:
                original = bytes.fromhex(row["original_hex"])
            except ValueError:
                errors.append(f"{address}: invalid original_hex")
                continue
            if not original:
                errors.append(f"{address}: empty original string")
            chinese = row.get("traditional_chinese", "").strip()
            if not chinese:
                continue
            translated += 1
            source_tokens = Counter(PLACEHOLDER.findall(row["english"]))
            target_tokens = Counter(PLACEHOLDER.findall(chinese))
            if source_tokens != target_tokens:
                errors.append(
                    f"{address}: printf placeholders changed: "
                    f"{dict(source_tokens)} -> {dict(target_tokens)}"
                )
            if any(ord(ch) < 0x20 and ch not in "\n\r\t" for ch in chinese):
                errors.append(f"{address}: contains an unescaped control character")

    print(f"Catalog rows: {total}")
    print(f"Translated rows: {translated}")
    print(f"Coverage: {translated / total * 100:.1f}%" if total else "Coverage: 0%")
    if errors:
        for error in errors:
            print(f"ERROR: {error}")
        raise SystemExit(1)
    print("Catalog validation passed.")


if __name__ == "__main__":
    main()
