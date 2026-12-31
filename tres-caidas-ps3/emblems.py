"""Bake the small non-character rewards from the V3 emblem builder."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import base64,json,sys
src=Path(sys.argv[1])/'src'
bp=json.loads((src/'data/battle-pass.json').read_text(encoding='utf8'))
code=(src/'systems/battlePass.js').read_text(encoding='utf8')
fn=code[code.index('function bpEmblemSVG'):code.index('function _atlasImg')]
font=base64.b64encode(next(src.rglob('Titan*.woff2')).read_bytes()).decode()
out=Path('build/cards')
out.mkdir(parents=True,exist_ok=True)
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=sys.argv[2])
    page=browser.new_page(viewport={'width':960,'height':720},device_scale_factor=2)
    page.route('**/*',lambda r:r.abort())
    page.set_content("""<style>@font-face{font-family:Titan;src:url(data:font/woff2;base64,"""+font+""")}
    *{box-sizing:border-box;margin:0;--slab:Titan;--txt:sans-serif}
    main{width:88px;height:60px;display:grid;place-items:center}</style><main></main>""")
    page.add_script_tag(content=fn)
    for i,t in enumerate(t[track] for track in ('free','gold') for t in bp['tiers']):
        if t['k'] in ('coins','title','frame'):
            page.evaluate("t=>{document.querySelector('main').innerHTML=bpEmblemSVG(t);return document.fonts.ready}",t)
            page.locator('main').screenshot(path=str(out/f'prize{i}.png'),omit_background=True)
    browser.close()
