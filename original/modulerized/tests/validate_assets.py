#!/usr/bin/env python3
"""Static V3 phase-1 integrity checks; no browser or third-party packages."""
from __future__ import annotations

import base64
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote

ROOT = Path(__file__).resolve().parents[1]
EXPECTED_BASELINE_SHA256 = "00d626e36389593e8ab1f299dbfa94172ea9c0bb9e4e531298ec9acee92043b9"


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def decode_uri(uri: str) -> tuple[str, bytes]:
    header, payload = uri.split(",", 1)
    mime = header[5:].split(";", 1)[0]
    raw = base64.b64decode(payload) if header.endswith(";base64") else unquote(payload).encode()
    return mime, raw


def main() -> int:
    errors: list[str] = []
    baseline = (ROOT / "tres-caidas.html").read_bytes()
    baseline_hash = digest(baseline)
    if baseline_hash != EXPECTED_BASELINE_SHA256:
        errors.append(f"V2.9.3 baseline changed: {baseline_hash}")
    source = baseline.decode()
    art_match = re.search(r'<script id="bp-art-data" type="application/json">(.*?)</script>', source, re.S)
    if not art_match:
        errors.append("baseline art payload missing")
        original_art = {}
    else:
        original_art = json.loads(art_match.group(1))

    manifest_path = ROOT / "src/data/art-manifest.json"
    manifest = json.loads(manifest_path.read_text())
    if manifest.get("sourceSha256") != baseline_hash:
        errors.append("art manifest source hash does not match baseline")
    entries = [(section, key, entry) for section, values in manifest["sections"].items() for key, entry in values.items()]
    if len(entries) != 89:
        errors.append(f"expected 89 art entries, found {len(entries)}")
    original_entries = {(section, key) for section, values in original_art.items() for key in values}
    generated_entries = {(section, key) for section, key, _ in entries}
    if original_entries != generated_entries:
        errors.append("art keys differ from baseline")

    for section, key, entry in entries:
        path = (manifest_path.parent / entry["path"]).resolve()
        if not path.is_file():
            errors.append(f"missing art file: {path}")
            continue
        raw = path.read_bytes()
        if digest(raw) != entry["sha256"] or len(raw) != entry["bytes"]:
            errors.append(f"art hash/size mismatch: {section}:{key}")
        if (section, key) in original_entries:
            mime, original_raw = decode_uri(original_art[section][key])
            if mime != "image/webp" or raw != original_raw:
                errors.append(f"art bytes differ from baseline: {section}:{key}")

    # Every local URL in HTML and CSS must resolve to a real file.
    html_path = ROOT / "index.html"
    html = html_path.read_text()
    for attr, value in re.findall(r'\b(src|href)="([^"]+)"', html):
        if value.startswith(("http:", "https:", "data:", "#")):
            continue
        if not (html_path.parent / value).resolve().is_file():
            errors.append(f"missing HTML resource: {value}")
    for css_path in (ROOT / "src/styles").glob("*.css"):
        css = css_path.read_text()
        if css.count("{") != css.count("}"):
            errors.append(f"unbalanced CSS braces: {css_path.name}")
        if re.search(r"data:(?:font|image)/", css):
            errors.append(f"embedded font/image remains in {css_path.name}")
        for value in re.findall(r"url\([\"']?([^\)\"']+)", css):
            if value.startswith(("data:", "http:", "https:", "#")):
                continue
            if not (css_path.parent / value).resolve().is_file():
                errors.append(f"missing CSS resource: {css_path.name}: {value}")

    battle_pass = json.loads((ROOT / "src/data/battle-pass.json").read_text())
    if len(battle_pass["tiers"]) != 12 or len(battle_pass["quests"]) != 8:
        errors.append("Battle Pass data counts differ from V2.9.3")
    catalog = json.loads((ROOT / "src/data/catalog.json").read_text())
    expected_catalog_counts = {"suits": 11, "celebrations": 6, "fighters": 6}
    for key, expected in expected_catalog_counts.items():
        if len(catalog.get(key, [])) != expected:
            errors.append(f"Catalog count mismatch for {key}")
    if not catalog.get("package", {}).get("cast"):
        errors.append("Shop package data is incomplete")

    for script in ["src/main.js", "src/core/AssetManager.js", "src/runtime/legacy.js"]:
        result = subprocess.run(["node", "--check", str(ROOT / script)], capture_output=True, text=True)
        if result.returncode:
            errors.append(f"JavaScript syntax error in {script}: {result.stderr.strip()}")

    report = {
        "ok": not errors,
        "baselineSha256": baseline_hash,
        "artEntries": len(entries),
        "artFiles": len(list((ROOT / "src/assets/art").glob("*.webp"))),
        "fontFiles": len(list((ROOT / "src/assets/fonts").glob("*.woff2"))),
        "iconFiles": len(list((ROOT / "src/assets/icons").glob("*.svg"))),
        "battlePassTiers": len(battle_pass["tiers"]),
        "battlePassQuests": len(battle_pass["quests"]),
        "catalogSuits": len(catalog["suits"]),
        "catalogCelebrations": len(catalog["celebrations"]),
        "catalogFighters": len(catalog["fighters"]),
        "errors": errors,
    }
    print(json.dumps(report, ensure_ascii=False, indent=2))
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main())
