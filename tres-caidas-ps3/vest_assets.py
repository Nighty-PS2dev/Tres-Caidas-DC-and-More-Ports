from pathlib import Path
from playwright.sync_api import sync_playwright
import sys
root=Path(sys.argv[1]).resolve()
def serve(route):
    if not route.request.url.startswith("http://local/"):return route.abort()
    name=route.request.url[len("http://local/"):].split("?")[0] or "index.html"
    f=root/name
    if root not in f.resolve().parents or not f.is_file():return route.abort()
    data=f.read_bytes()
    if name.endswith('presentation.js'):
        data=data.replace(b'e.add(u);let h=new',b'e.add(u);window.geom=u.geometry;window.poster=xE();window.flags109=ME().material.map.image;let h=new')
    if name.endswith('/photos.js'):data+=b'\nwindow.snap109=Fg;'
    if name.endswith('/ui.js'):
        data+=b'\nwindow.cast109=(...a)=>By(...a);window.bg109=(...a)=>ky(...a);window.dep=()=>__dependencies;'
    route.fulfill(body=data,content_type={'.js':'text/javascript','.css':'text/css','.html':'text/html'}.get(f.suffix,'application/octet-stream'))
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe',args=['--enable-unsafe-swiftshader'])
    p=b.new_page(viewport={'width':640,'height':480})
    p.route('**/*',serve)
    p.on('pageerror',lambda err:print(str(err)[:200]))
    p.goto('http://local/')
    p.wait_for_function('!!window.geom',timeout=90000)
    import io,base64,json
    from PIL import Image
    out=Path('build/vest-fit')
    out.mkdir(exist_ok=True)
    def decode(url):
        return Image.open(io.BytesIO(base64.b64decode(url.split(',')[1]))).convert('RGBA')
    g=p.evaluate('()=>Object.fromEntries(Object.entries(geom.attributes).map(([k,v])=>[k,Array.from(v.array)]))')
    print(len(g['position']),max(g['color']))
    (out/'mesh.json').write_text(json.dumps(g))
    decode(p.evaluate('poster.image.toDataURL()')).save(out/'poster.png')
    decode(p.evaluate('flags109.toDataURL()')).save(out/'flags.png')
    p.evaluate("""()=>{window.take109=(c,s,j)=>{
       const d=dep(),k=j===0?'l':j===1?'t':'f',item=j<2?d.characters.Fr[s]:d.characters.Or[j-2];
       d.progress.nt.wear.t[c]=d.characters.Fr[s].id;
       const cv=document.createElement('canvas');cv.width=168;cv.height=160;
       snap109(cv,cast109(k,item,c),'',true);
       const bg=document.createElement('canvas');bg.style='position:fixed;width:153px;height:120px;top:0;left:0';document.body.append(bg);
       bg109(bg,j===0?-1:item.r,item.id,c);bg.remove();
       return [cv.toDataURL(),bg.toDataURL()]
    }}""")
    print(p.evaluate('()=>[dep().characters.Fr.map(v=>v.id),dep().characters.Or.map(v=>v.id)]'))
    for s in range(11):
        for c in range(6):
            for j in range(8):
                dest=out/f'{s}-{c}-{j}.png'
                if dest.exists():continue
                a,bg=p.evaluate('([c,s,j])=>take109(c,s,j)',[c,s,j])
                im=decode(a)
                assert im.getbbox(),(s,c,j)
                decode(bg).save(out/f'bg-{s}-{c}-{j}.png')
                im.save(dest)
            print(s,c,flush=True)
# Save lossless source sheets separately from the generated PS3 stream.
from vest_pack import sheets, pack
sheets(out)
pack()
