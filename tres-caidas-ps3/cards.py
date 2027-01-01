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
    if '--wide' in sys.argv:
        page.set_viewport_size(dict(width=1216,height=684))
        page.wait_for_selector("body[data-s=menu]")
        page.wait_for_timeout(4000)
        page.screenshot(path="build/lobby-reference.png")
        page.evaluate("""()=>{for(const c of cast)Object.defineProperty(c.group,"visible",{get(){return false},set(v){}})}""")
        page.add_style_tag(content="#bar>*,#lvl,#bp-mini,#star,#slots,#roster,#go,#lobby-title-tag{visibility:hidden!important}")
        page.wait_for_timeout(1800)
        page.screenshot(path='build/lobby-wide.png')
        from PIL import Image
        wide=Image.open('build/lobby-wide.png').convert('RGBA')
        assert wide.size==(1216,684)
        Path('assets/wide.argb').write_bytes(Image.merge('RGBA',tuple(wide.getchannel(c) for c in 'ARGB')).tobytes())
        browser.close()
        sys.exit(0)
    if '--dom' in sys.argv:
        page.set_viewport_size(dict(width=912,height=684))
        page.wait_for_selector("body[data-s=menu]")
        page.wait_for_timeout(3000)
        page.evaluate("document.fonts.ready.then(()=>true)")
        page.screenshot(path='build/web.png')
        page.add_style_tag(content="""html,body{background:transparent!important}
        body>*:not(#bar,#menu),#star,.logo,canvas:not(#roster canvas){visibility:hidden!important}
        *{animation:none!important;transition:none!important}""")
        def snap(name):
            page.screenshot(path='build/'+name+'.png',omit_background=True)
        snap('uiWeb')
        page.evaluate('''()=>{
            for(const q of ['.bp-pip','.bp-mc']){
                const badge=document.querySelector(q)
                for(let i=1;i<=32;i++){
                    const n=badge.cloneNode()
                    n.textContent=i
                    const c=getComputedStyle(badge)
                    for(const prop of c)n.style.setProperty(prop,c.getPropertyValue(prop))
                    Object.assign(n.style,{position:'fixed',left:(40*((i-1)%16))+'px',
                        top:(300+32*Math.floor((i-1)/16)+(q=='.bp-pip'?0:64))+'px',
                        width:'auto',right:'auto',margin:'0',transform:'none'})
                    n.className='count'
                    document.querySelector('#menu').append(n)
                }
            }
        }''')
        snap('counts')
        page.evaluate('''()=>{
            document.querySelectorAll('.count').forEach(e=>e.remove())
            document.querySelectorAll('.bp-pip,.bp-mc').forEach(e=>e.style.visibility='hidden')
        }''')
        page.evaluate("""()=>{
          document.querySelectorAll('.slot').forEach(s=>s.classList.remove('next'))
          document.querySelectorAll('.ks kbd').forEach((k,i)=>k.textContent=['L','X','O'][i%3])
          document.querySelectorAll('.nm b').forEach(b=>b.textContent='Entra con X')
          document.querySelector('#bStart kbd').textContent='START'
        }""")
        snap('pad')
        page.evaluate("""()=>{
          document.querySelectorAll('.slot').forEach(s=>s.classList.add('next'))
          document.querySelector('#bStart').setAttribute('aria-disabled','false')
          document.querySelector('#ready').style.visibility='hidden'
        }""")
        snap('active')
        page.evaluate('''()=>{
          document.querySelectorAll('.ks kbd').forEach((k,i)=>k.textContent=['L','O','X'][i%3])
          document.querySelectorAll('#purse b,#tabs i,#tabs sup,#lvl em,#bp-mini em,.nm').forEach(e=>e.style.visibility='hidden')
          document.querySelectorAll('.slot').forEach(e=>e.classList.remove('next'))

        }''')
        snap('blank')
        import json
        stars=[]
        for i,c in enumerate(json.loads(Path('build/palette.json').read_text())[:6]):
            for j,tag in enumerate(['small','b','span']):
                box=page.evaluate("""([c,tag])=>{
                    const el=document.querySelector('#star'),b=el.querySelector('b')
                    el.style.setProperty('--c',c.main)
                    b.dataset.t=b.textContent=c.name[0]+c.name.slice(1).toLowerCase()
                    el.querySelector('span').textContent=c.apodo
                    for(const child of el.children)child.style.visibility=child.matches(tag)?'visible':'hidden'
                    const {x,y,width,height}=el.querySelector(tag).getBoundingClientRect()
                    return [Math.floor(x)-8,Math.floor(y)-8,Math.ceil(x+width)+10,Math.ceil(y+height)+9]
                }""",[c,tag])
                stars.append(box)
                snap('star'+str(i*3+j))
        Path('build/stars.json').write_text(json.dumps(stars))
        page.reload()
        page.wait_for_selector('body[data-s=menu]')
        for section in ('tienda','pase','ropero'):
            page.locator('#tabs [data-t='+section+']').click(timeout=15000)
            page.wait_for_timeout(1700)
            page.screenshot(path='build/web-'+section+'.png')
        browser.close()
        sys.exit(0)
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
