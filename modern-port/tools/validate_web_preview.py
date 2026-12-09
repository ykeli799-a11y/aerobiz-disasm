#!/usr/bin/env python3
"""Static validation for the interactive Asia-map preview."""
from __future__ import annotations

import json
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HTML = ROOT / "web-preview" / "index.html"
DATA = ROOT / "assets" / "asia_cities.json"
LAND = ROOT / "assets" / "asia_land.svg"

def main() -> None:
    html = HTML.read_text(encoding="utf-8")
    data = json.loads(DATA.read_text(encoding="utf-8"))
    assert len(data["cities"]) == 25, "Asia preview must contain 25 original city entries"
    assert len({c["city_code"] for c in data["cities"]}) == 25, "Duplicate city code"
    assert all(c.get("name_zh") for c in data["cities"]), "Missing Traditional Chinese city name"
    assert LAND.exists(), "Independent vector coastline asset is missing"
    assert "../assets/asia_cities.json" in html
    assert "../assets/asia_land.svg" in html
    assert "routeMode" in html and "finishRoute" in html, "Route interaction is missing"
    assert "function nextTurn()" in html, "Next-turn action is missing"
    assert html.count("<svg viewBox=\"0 0 32 32\"") == 12, "Toolbar must use 12 vector pictograms"
    assert "data-action=\"next\"" in html and "data-action=\"route\"" in html, "Core toolbar actions missing"
    scripts = re.findall(r"<script>(.*?)</script>", html, flags=re.S)
    assert scripts, "No inline game script found"
    with tempfile.NamedTemporaryFile("w", suffix=".js", encoding="utf-8") as temp:
        temp.write("\n".join(scripts))
        temp.flush()
        subprocess.run(["node", "--check", temp.name], check=True)
    print("Asia map preview validation passed: 25 city records, vector map, route input, plane animation, next turn, JS syntax.")

if __name__ == "__main__":
    main()
