"""Bake Uv props and the two seasonal patterns from the supplied HTML."""
from pathlib import Path
import base64, io, os, struct
from PIL import Image
from playwright.sync_api import sync_playwright
root = Path(__file__).resolve().parent
src = root.parent / 'original/tres-caidas.html'
html = src.read_text('utf8').replace('vl[2]=e;', 'vl[2]=e;window.props=[...vl,QT,eE,nE,tE];')
html = html.replace('this.mesh.bind(p),', '(window.models??=[]).push(this),this.mesh.bind(p),')
html = html.replace('ui(on);on&&!geo&&init();','ui(on);if(!geo)init();window.skGeo=geo;')
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv("EDGE",r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),args=['--enable-unsafe-swiftshader'])
    page = browser.new_page()
    page.route("**/*",lambda r:r.fulfill(content_type="text/html",body=html) if r.request.url==src.as_uri() else r.abort())
    page.goto(src.as_uri())
    page.wait_for_function("window.props && window.skGeo && window.models?.length>=6",timeout=60000)
    data = bytearray()
    for name in ['cempasuchil','panteon']:
        url = page.evaluate("id=>{let m=models[0];m.dress(id);return m.u.uPat.value.image.toDataURL()}",name)
        im = Image.open(io.BytesIO(base64.b64decode(url.split(',')[1]))).convert('RGBA')
        assert im.size==(256,256)
        r,g,b,a = im.transpose(Image.Transpose.FLIP_TOP_BOTTOM).split()
        data.extend(Image.merge('RGBA',(a,r,g,b)).tobytes())
    page.evaluate("props.push(skGeo.torso,skGeo.head,skGeo.arm,skGeo.leg,skGeo.pan,skGeo.sugar,skGeo.tomb)")
    for idx in range(14):
        geom = page.evaluate("""i=>{let g=props[i],a=g.attributes;return [Array.from(a.position.array),Array.from(a.color.array),g.index?Array.from(g.index.array):null]}""",idx)
        vertices,colors,indices=geom
        indices=indices or list(range(len(vertices)//3))
        assert len(indices)<=24*420 and len(indices)%3==0
        print(idx,len(vertices)//3,len(indices)//3)
        data.extend(struct.pack('>I',len(indices)//3))
        for j in range(0,len(indices),3):
            for v in indices[j:j+3]:
                data.extend(struct.pack('>fff',*vertices[3*v:3*v+3]))
            rgb=0
            for c in colors[3*v:3*v+3]:
                c=12.92*c if c<=.0031308 else 1.055*c**(1/2.4)-.055
                rgb=rgb*256+round(max(0,min(1,c))*255)
            data.extend(struct.pack('>I',rgb))
    (root/'assets/season.bin').write_bytes(data)
    browser.close()
