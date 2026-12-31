#!/usr/bin/env python3
"""Extract the V2.9.3 single-file game into the V3 phase-1 project.

This is an intentional, repeatable migration tool. It does not minify, recompress,
or redesign anything. The original HTML remains the V2.9.3 baseline.
"""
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
SOURCE = ROOT / "tres-caidas.html"


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def slug(value: str) -> str:
    return re.sub(r"[^A-Za-z0-9_.-]+", "-", value).strip("-") or "resource"


def write_bytes(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)


def write_text(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def decode_data_uri(uri: str) -> tuple[str, bytes]:
    header, payload = uri.split(",", 1)
    mime = header[5:].split(";", 1)[0]
    if header.endswith(";base64"):
        return mime, base64.b64decode(payload)
    return mime, unquote(payload).encode("utf-8")


def evaluate_pure(literals: str, expression: str):
    """Evaluate a verified pure literal block and return its JSON value."""
    result = subprocess.run(
        ["node", "-e", literals + f"\n;console.log(JSON.stringify({expression}));"],
        check=True, capture_output=True, text=True,
    )
    return json.loads(result.stdout.strip().splitlines()[-1])


def extract_battle_pass(js: str) -> dict:
    """Evaluate only the two pure data declarations with Node, never game code."""
    start = js.index("const BP_MAX=")
    end = js.index("function bpDefaultState()", start)
    block = js[start:end]
    tier_start = block.index("const BP_TIERS=")
    quest_start = block.index("const BP_QUEST_DEFS=")
    # The declarations are pure object/array literals. Node is used only as a
    # standards-compliant JavaScript literal parser; no runtime function runs.
    literals = block[tier_start:] + "\n;console.log(JSON.stringify({tiers:BP_TIERS,quests:BP_QUEST_DEFS}));"
    result = subprocess.run(
        ["node", "-e", literals], check=True, capture_output=True, text=True
    )
    values = json.loads(result.stdout.strip().splitlines()[-1])
    constants = block.splitlines()[0]
    def number(name: str) -> int:
        match = re.search(rf"\b{name}=(\d+)", constants)
        if not match:
            raise ValueError(f"Missing Battle Pass constant {name}")
        return int(match.group(1))
    return {
        "max": number("BP_MAX"),
        "xpPer": number("BP_XP_PER"),
        "goldCost": number("BP_GOLD_COST"),
        "tierCost": number("BP_TIER_COST"),
        "tiers": values["tiers"],
        "quests": values["quests"],
    }


def extract_catalog(js: str) -> dict:
    """Extract only literal catalog records; executable game rules stay put."""
    start = js.index("var Fr=")
    end = js.index(",or=n=>", start)
    values = evaluate_pure(
        js[start:end],
        "{suits:Fr,celebrations:Or,rarityNames:pm,rarityColors:zr,package:Il}",
    )
    fighter_start = js.index("var gt=")
    fighter_array = js.index("_t=", fighter_start)
    fighter_end = js.index("];var _u=", fighter_array) + 2
    values["fighters"] = evaluate_pure(js[fighter_start:fighter_end], "_t")
    return values


def extract_art(source: str, js: str) -> tuple[dict, int]:
    match = re.search(
        r'<script id="bp-art-data" type="application/json">(.*?)</script>',
        source,
        re.S,
    )
    if not match:
        raise ValueError("bp-art-data was not found")
    embedded = json.loads(match.group(1))
    manifest = {
        "format": "tres-caidas-art-v1",
        "sourceSha256": sha256(source.encode("utf-8")),
        "sections": {},
    }
    by_hash: dict[str, str] = {}
    count = 0
    for section, values in embedded.items():
        manifest["sections"][section] = {}
        for key, uri in values.items():
            mime, raw = decode_data_uri(uri)
            if mime != "image/webp":
                raise ValueError(f"Unexpected art MIME {mime} for {section}:{key}")
            digest = sha256(raw)
            relative = by_hash.get(digest)
            if relative is None:
                filename = f"{slug(section)}-{slug(key)}-{digest[:12]}.webp"
                relative = f"../assets/art/{filename}"
                write_bytes(ROOT / "src" / relative.removeprefix("../"), raw)
                by_hash[digest] = relative
            manifest["sections"][section][key] = {
                "path": relative,
                "mime": mime,
                "bytes": len(raw),
                "sha256": digest,
            }
            count += 1
    # Keep a small machine-readable audit next to the manifest. It contains
    # metadata only, never a second copy of the image payloads.
    write_text(
        ROOT / "src/data/art-manifest.json",
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
    )
    return manifest, count


def extract_styles(source: str) -> list[str]:
    match = re.search(r"<style>(.*?)</style>", source, re.S)
    if not match:
        raise ValueError("style block was not found")
    css = match.group(1)

    # Fonts are independent files; their original @font-face rules and order
    # are retained in fonts.css.
    font_blocks = list(re.finditer(r"@font-face\{[^{}]*\}", css))
    font_css: list[str] = []
    for index, block_match in enumerate(font_blocks, 1):
        block = block_match.group(0)
        uri_match = re.search(r"url\((data:font/woff2;base64,[^)]+)\)", block)
        if not uri_match:
            raise ValueError("Font data URI was not found")
        uri = uri_match.group(1)
        mime, raw = decode_data_uri(uri)
        if mime != "font/woff2":
            raise ValueError(f"Unexpected font MIME {mime}")
        family = re.search(r'font-family:"([^"]+)"', block)
        weight = re.search(r"font-weight:([^;]+)", block)
        digest = sha256(raw)
        filename = f"{slug(family.group(1) if family else 'font')}-{slug(weight.group(1) if weight else index)}-{digest[:10]}.woff2"
        write_bytes(ROOT / "src/assets/fonts" / filename, raw)
        replacement = f'url("../assets/fonts/{filename}")'
        font_css.append(block.replace(uri_match.group(0), replacement))
    css = re.sub(r"@font-face\{[^{}]*\}", "", css)

    # SVG data URIs occur in CSS url(...) values. Decode them as text and use
    # content hashes to avoid duplicate icon files.
    svg_pattern = re.compile(r"url\((['\"])(data:image/svg\+xml.*?)\1\)", re.S)
    svg_hashes: dict[str, str] = {}
    def replace_svg(match: re.Match) -> str:
        uri = match.group(2)
        mime, raw = decode_data_uri(uri)
        if mime != "image/svg+xml":
            raise ValueError(f"Unexpected SVG MIME {mime}")
        digest = sha256(raw)
        filename = svg_hashes.get(digest)
        if filename is None:
            filename = f"icon-{digest[:12]}.svg"
            write_bytes(ROOT / "src/assets/icons" / filename, raw)
            svg_hashes[digest] = filename
        return f'url("../assets/icons/{filename}")'
    css = svg_pattern.sub(replace_svg, css)
    if "data:image/" in css or "data:font/" in css:
        raise ValueError("Un extracted data URI remains in CSS")

    write_text(ROOT / "src/styles/fonts.css", "\n".join(font_css) + "\n")

    # Split only at existing section comments. Concatenating these files in the
    # order below reproduces the original cascade, including responsive rules.
    markers = [
        ("base.css", None, "/* ---- marcador ---- */"),
        ("hud.css", "/* ---- marcador ---- */", "/* ---- lobby ---- */"),
        ("lobby.css", "/* ---- lobby ---- */", "/* ---- vestidor, tienda y ajustes ---- */"),
        ("vestidor-tienda.css", "/* ---- vestidor, tienda y ajustes ---- */", "/* ---- vista previa ---- */"),
        ("modes.css", "/* ---- vista previa ---- */", "/* ---- diálogo y pausa ---- */"),
        ("overlays.css", "/* ---- diálogo y pausa ---- */", "/* =====================================================================\n   BATTLE PASS"),
        ("battle-pass.css", "/* =====================================================================\n   BATTLE PASS", "/* =====================================================================\n   RESPONSIVE — DESKTOP"),
        ("responsive.css", "/* =====================================================================\n   RESPONSIVE — DESKTOP", None),
    ]
    positions: list[tuple[str, int, int | None]] = []
    for filename, start_marker, end_marker in markers:
        start = 0 if start_marker is None else css.index(start_marker)
        end = len(css) if end_marker is None else css.index(end_marker, start)
        positions.append((filename, start, end))
    # The first marker is the start of the next file, not a gap to discard.
    for index, (filename, start, end) in enumerate(positions):
        if index:
            start = positions[index - 1][2]
        write_text(ROOT / "src/styles" / filename, css[start:end].strip() + "\n")
    return [name for name, _, _ in positions]


def extract_runtime(js: str) -> str:
    # Replace only pure catalog/Battle Pass data declarations. All game logic
    # and all rendering optimizations remain in this legacy adapter.
    catalog_start = js.index("var Fr=")
    catalog_end = js.index(",or=n=>", catalog_start)
    catalog_replacement = """var Fr=globalThis.__TRES_CAIDAS_DATA__.catalog.suits,Or=globalThis.__TRES_CAIDAS_DATA__.catalog.celebrations,pm=globalThis.__TRES_CAIDAS_DATA__.catalog.rarityNames,zr=globalThis.__TRES_CAIDAS_DATA__.catalog.rarityColors,Il=globalThis.__TRES_CAIDAS_DATA__.catalog.package"""
    js = js[:catalog_start] + catalog_replacement + js[catalog_end:]

    fighter_start = js.index("var gt=")
    fighter_array = js.index("_t=", fighter_start)
    fighter_end = js.index("];var _u=", fighter_array) + 2
    js = js[:fighter_array] + "_t=globalThis.__TRES_CAIDAS_DATA__.catalog.fighters;" + js[fighter_end:]

    start = js.index("const BP_MAX=")
    end = js.index("function bpDefaultState()", start)
    replacement = """const BP_DATA=globalThis.__TRES_CAIDAS_DATA__.battlePass;
const BP_MAX=BP_DATA.max, BP_XP_PER=BP_DATA.xpPer, BP_GOLD_COST=BP_DATA.goldCost, BP_TIER_COST=BP_DATA.tierCost;
const BP_TIERS=BP_DATA.tiers;
const BP_QUEST_DEFS=BP_DATA.quests;

"""
    js = js[:start] + replacement + js[end:]

    old_get_art = """function bpGetArt(){
  if(_bpArt)return _bpArt;
  let el=document.getElementById(\"bp-art-data\");
  if(!el)return {m:{},b:{},c:{}};
  try{_bpArt=JSON.parse(el.textContent||\"{}\")}catch(e){_bpArt={m:{},b:{},c:{}}}
  el.textContent=\"\";
  return _bpArt;
}"""
    new_get_art = """function bpGetArt(){
  if(globalThis.__TRES_CAIDAS_ART__){_bpArt=globalThis.__TRES_CAIDAS_ART__;return _bpArt}
  if(_bpArt)return _bpArt;
  let el=document.getElementById(\"bp-art-data\");
  if(!el)return {m:{},b:{},c:{},s:{}};
  try{_bpArt=JSON.parse(el.textContent||\"{}\")}catch(e){_bpArt={m:{},b:{},c:{},s:{}}}
  el.textContent=\"\";
  return _bpArt;
}"""
    if old_get_art not in js:
        raise ValueError("Could not locate bpGetArt adapter point")
    js = js.replace(old_get_art, new_get_art, 1)

    old_atlas = """function _atlasImg(k){
  let e=_atlasCache[k];if(e)return e;"""
    new_atlas = """function _atlasImg(k){
  let manager=globalThis.__TRES_CAIDAS_ASSETS__;
  if(manager)return manager.getAtlasRecord(k);
  let e=_atlasCache[k];if(e)return e;"""
    if old_atlas not in js:
        raise ValueError("Could not locate atlas adapter point")
    js = js.replace(old_atlas, new_atlas, 1)

    old_ready = 'if(document.getElementById("bp-art-data")){v0(!1)}else{document.addEventListener("DOMContentLoaded",()=>v0(!1),{once:!0})}'
    new_ready = 'if(globalThis.__TRES_CAIDAS_ART__||document.getElementById("bp-art-data")){v0(!1)}else{document.addEventListener("DOMContentLoaded",()=>v0(!1),{once:!0})}'
    if old_ready not in js:
        raise ValueError("Could not locate startup adapter point")
    js = js.replace(old_ready, new_ready, 1)
    return "/* V3 phase 1: legacy runtime adapter. Do not treat this file as finished modularization. */\n" + js


def extract_html(source: str, style_files: list[str]) -> None:
    body_start = source.index("<body")
    module_start = source.index('<script type="module">')
    body = source[body_start:module_start].rstrip()
    links = "\n".join(f'<link rel="stylesheet" href="./src/styles/{name}">' for name in ["fonts.css", *style_files])
    html = f"""<!doctype html>
<html lang="es-MX">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover,user-scalable=no">
<title>Tres Caídas — lucha para tres</title>
<meta name="theme-color" content="#ffc213">
<!-- V3 phase 1: resources, data and styles are modular; runtime adapter remains. -->
{links}
</head>
{body}
<script type="module" src="./src/main.js"></script>
</body>
</html>
"""
    write_text(ROOT / "index.html", html)


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    module_match = re.search(r'<script type="module">(.*?)</script>', source, re.S)
    if not module_match:
        raise ValueError("module script was not found")
    js = module_match.group(1)
    battle_pass = extract_battle_pass(js)
    catalog = extract_catalog(js)
    write_text(ROOT / "src/data/battle-pass.json", json.dumps(battle_pass, ensure_ascii=False, indent=2) + "\n")
    write_text(ROOT / "src/data/catalog.json", json.dumps(catalog, ensure_ascii=False, indent=2) + "\n")
    _, art_count = extract_art(source, js)
    style_files = extract_styles(source)
    write_text(ROOT / "src/runtime/legacy.js", extract_runtime(js))
    extract_html(source, style_files)
    print(json.dumps({
        "source": str(SOURCE),
        "sourceSha256": sha256(source.encode("utf-8")),
        "artUris": art_count,
        "styleFiles": style_files,
        "battlePassTiers": len(battle_pass["tiers"]),
        "battlePassQuests": len(battle_pass["quests"]),
        "catalogSuits": len(catalog["suits"]),
        "catalogCelebrations": len(catalog["celebrations"]),
        "catalogFighters": len(catalog["fighters"]),
    }, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"extraction failed: {exc}", file=sys.stderr)
        raise
