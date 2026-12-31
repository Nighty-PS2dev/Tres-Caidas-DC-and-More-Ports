#!/usr/bin/env python3
"""Optional Playwright smoke test for the playable V3 phase-1 entrypoint.

Run a static server first, then:
  python3 tests/browser_smoke.py
  python3 tests/browser_smoke.py --full
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

try:
    from playwright.sync_api import sync_playwright
except ImportError:
    print("Playwright is required only for this browser test: python3 -m pip install playwright", file=sys.stderr)
    raise SystemExit(2)

ROOT = Path(__file__).resolve().parents[1]
READY_GRID = r"""() => {
  const buttons=[...document.querySelectorAll('#grid button')];
  if(!buttons.length) return false;
  return buttons.slice(0,3).every(button=>{
    const cv=button.querySelector('canvas:not(.mu)');
    if(!cv||cv.width<8||cv.height<8) return false;
    const d=cv.getContext('2d').getImageData(0,0,cv.width,cv.height).data;
    let n=0; for(let i=3;i<d.length;i+=64) if(d[i]>20) n++;
    return n>2;
  });
}"""


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--url", default="http://127.0.0.1:8000/index.html#dev")
    parser.add_argument("--full", action="store_true", help="decode all 89 images and exercise Vestidor readiness")
    args = parser.parse_args()
    errors: list[str] = []
    failed_requests: list[str] = []
    results: dict = {"url": args.url, "full": args.full}

    with sync_playwright() as p:
        browser = p.chromium.launch(headless=True, args=[
            "--no-sandbox", "--disable-dev-shm-usage", "--use-gl=angle",
            "--use-angle=swiftshader", "--enable-unsafe-swiftshader", "--ignore-gpu-blocklist",
        ])
        try:
            context = browser.new_context(viewport={"width": 1200, "height": 700}, reduced_motion="reduce")
            page = context.new_page()
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.on("requestfailed", lambda request: failed_requests.append(request.url))
            page.goto(args.url, wait_until="domcontentloaded", timeout=90000)
            page.wait_for_function("window.G", timeout=90000)
            results["phase"] = page.evaluate("document.documentElement.dataset.tresCaidas")
            results["initial"] = page.evaluate("()=>({state:G.st,tab:document.body.dataset.tab,assets:globalThis.__TRES_CAIDAS_ASSETS__.stats()})")

            for tab in ["ropero", "tienda", "pase", "ajustes", "lobby"]:
                page.evaluate("tab=>G.setTab(tab)", tab)
                page.wait_for_timeout(300)
                if page.evaluate("document.body.dataset.tab") != tab:
                    errors.append(f"navigation did not reach {tab}")

            if args.full:
                page.evaluate("()=>G.setTab('ropero')")
                page.wait_for_timeout(300)
                page.click('#ropero .cat[data-k="t"]')
                page.wait_for_function(READY_GRID, timeout=90000)
                # Only owned suits are clicked; unowned items open the purchase preview.
                for index in [1, 0, 1, 0]:
                    page.locator("#grid button").nth(index).click()
                    page.wait_for_timeout(400)
                for _ in range(2):
                    page.evaluate("()=>G.setTab('pase')")
                    page.wait_for_timeout(250)
                    page.evaluate("()=>G.setTab('lobby')")
                    page.wait_for_timeout(250)
                    page.evaluate("()=>G.setTab('ropero')")
                    page.wait_for_timeout(350)
                roster = page.evaluate("[...document.querySelectorAll('#roster img')].map(img=>img.complete&&img.naturalWidth>0)")
                if len(roster) != 6 or not all(roster):
                    errors.append(f"roster images not decoded: {roster}")

                atlas_keys = page.evaluate("()=>Object.keys(globalThis.__TRES_CAIDAS_ART__.s)")
                atlas_results = []
                for key in atlas_keys:
                    record = page.evaluate("async key=>{const r=await globalThis.__TRES_CAIDAS_ASSETS__.load(key);return {key,ok:r.ok,bad:r.bad,width:r.im.naturalWidth}}", key)
                    atlas_results.append(record)
                    if record["bad"] or not record["width"]:
                        errors.append(f"atlas decode failed: {record}")
                results["atlas"] = atlas_results

                manifest = page.evaluate("async()=>{const r=await fetch('./src/data/art-manifest.json');return r.json()}")
                decoded = 0
                for section, values in manifest["sections"].items():
                    for key, entry in values.items():
                        width = page.evaluate("""async({section,key,entry})=>{
                          const image=new Image();
                          image.src=new URL(entry.path,new URL('./src/data/art-manifest.json',location.href)).href;
                          try { await image.decode(); return image.naturalWidth; } finally { image.src=''; }
                        }""", {"section": section, "key": key, "entry": entry})
                        if not width:
                            errors.append(f"image decode failed: {section}:{key}")
                        else:
                            decoded += 1
                results["decodedManifestImages"] = decoded
            results["finalAssets"] = page.evaluate("()=>globalThis.__TRES_CAIDAS_ASSETS__.stats()")
            context.close()
        finally:
            browser.close()

    results["pageErrors"] = errors
    results["failedRequests"] = failed_requests
    results["ok"] = not errors and not failed_requests
    print(json.dumps(results, ensure_ascii=False, indent=2))
    return 0 if results["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
