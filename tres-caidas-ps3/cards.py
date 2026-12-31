"""Render only modular G3 canvases and vector assets, entirely offline."""
from pathlib import Path
import base64, sys, mimetypes
from playwright.sync_api import sync_playwright

root = Path(sys.argv[1]).resolve()
out = Path('build/cards')
out.mkdir(exist_ok=True, parents=True)

def serve(route):
    prefix = 'https://game.invalid/'
    url = route.request.url
    if not url.startswith(prefix):
        return route.abort()
    path = (root / url[len(prefix):]).resolve()
    if not path.is_relative_to(root) or not path.is_file():
        return route.abort()
    body = path.read_bytes()
    if path.name == 'scenarios.js':
        body=body.replace(b'i[o.id]=u}',b'i[o.id]=u;(window.scenery??={})[o.id]=h}')
    if path.name == 'portraits.js':
        body=body.replace(b'function G3(){',b'function G3(){window.photo=__dependencies.photos.Fg;window.cast=__dependencies.En;')
    if path.name == 'app.js':
        body = body.replace(b'v_ = __dependencies.portraits.G3();',
                            b'window.cards = v_ = __dependencies.portraits.G3(); window.maps=__dependencies.scenarios.Ln;')
    route.fulfill(body=body, content_type='text/javascript' if path.suffix=='.js' else mimetypes.guess_type(path)[0])

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=sys.argv[2],args=['--enable-unsafe-swiftshader','--mute-audio'])
    page = browser.new_page(viewport={'width':960,'height':720})
    page.route('**/*',serve)
    page.on('pageerror',lambda e:print(e))
    page.goto('https://game.invalid/index.html')
    page.wait_for_function('window.cards?.length===7',timeout=120000)
    print(page.evaluate('maps.map(m=>m.card)'))
    print(page.evaluate('Object.entries(scenery).map(([k,v])=>[k,v.index?.count,v.attributes.position.count,Object.keys(v.attributes)])'))
    if '--scenery' in sys.argv:
        import struct
        with (out/'ev.bin').open('wb') as f:
            for i in range(7):
                blob=page.evaluate('''i=>{
                    const g=scenery[maps[i].id]; if(!g)return '';
                    const {position:p,color:c}=g.attributes,n=g.index?.count||p.count;
                    const bytes=new Uint8Array(n*16),view=new DataView(bytes.buffer);
                    const srgb=x=>Math.round(255*Math.min(1,Math.max(0,x<=.0031308?12.92*x:1.055*x**(1/2.4)-.055)));
                    for(let j=0;j<n;j++){
                        const k=g.index?g.index.getX(j):j;
                        view.setFloat32(16*j,p.getX(k));view.setFloat32(16*j+4,p.getY(k));view.setFloat32(16*j+8,p.getZ(k));
                        view.setUint32(16*j+12,(srgb(c.getX(k))<<16)|(srgb(c.getY(k))<<8)|srgb(c.getZ(k)));
                    }
                    let result='';
                    for(let j=0;j<bytes.length;j+=16384)result+=String.fromCharCode(...bytes.subarray(j,j+16384));
                    return btoa(result)
                }''',i)
                data=base64.b64decode(blob)
                f.write(struct.pack('>I',len(data)//48)+data)
        browser.close()
        sys.exit(0)
    for i in range(6):
        data=page.evaluate("""i=>{const c=document.createElement('canvas'); c.width=c.height=132;
            photo(c,[{c:i,t:'rayo',yaw:.2,d:5.3,y:1.6}]);return c.toDataURL()}""",i)
        (out/f'rayo{i}.png').write_bytes(base64.b64decode(data.split(',')[1]))
    if '--portraits' in sys.argv:
        browser.close()
        sys.exit(0)
    for i in range(7):
        data = page.evaluate('i=>cards[i].toDataURL()',i)
        (out/f'map{i}.png').write_bytes(base64.b64decode(data.split(',')[1]))
    for i,f in enumerate(sorted((root/'src').rglob('*.svg'))):
        data = page.evaluate("""async ([src,w,h])=>{
            const img=new Image(); img.src=src; await img.decode();
            const c=document.createElement('canvas'); c.width=w;c.height=h;
            c.getContext('2d').drawImage(img,0,0,w,h);return c.toDataURL()
        }""",['data:image/svg+xml;base64,'+base64.b64encode(f.read_bytes()).decode(),*([(32,32)]*2+[(250,22)])[i]])
        (out/f'icon{i}.png').write_bytes(base64.b64decode(data.split(',')[1]))
    page.wait_for_selector("body[data-s=menu]")
    page.evaluate("""()=>{for(const c of cast)Object.defineProperty(c.group,"visible",{get(){return false},set(v){}})}""")
    page.add_style_tag(content="#bar>*,#lvl,#bp-mini,#star,#slots,#roster,#go,#lobby-title-tag{visibility:hidden!important}")
    page.wait_for_timeout(3200)
    page.screenshot(path=str(out/'stage.png'))
    for i,svg in enumerate(page.locator('#bar svg').all()):
        data=svg.evaluate("""async el=>{
            const copy=el.cloneNode(true);copy.setAttribute('xmlns','http://www.w3.org/2000/svg');
            copy.setAttribute('width',32);copy.setAttribute('height',32);
            for(const key of ['fill','stroke','stroke-width','stroke-linecap','stroke-linejoin','color'])
                copy.style[key]=getComputedStyle(el)[key];
            const img=new Image(); img.src='data:image/svg+xml,'+encodeURIComponent(copy.outerHTML); await img.decode();
            const c=document.createElement('canvas'); c.width=c.height=32;
            c.getContext('2d').drawImage(img,0,0);return c.toDataURL()
        }""")
        (out/f'nav{i}.png').write_bytes(base64.b64decode(data.split(',')[1]))
    import json
    (out/'maps.json').write_text(json.dumps(page.evaluate('maps.map(({card,rule})=>[card,rule])')))
    browser.close()
