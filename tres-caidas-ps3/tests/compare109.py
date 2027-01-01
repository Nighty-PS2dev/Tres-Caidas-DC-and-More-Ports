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
    if name.endswith('/runtime.js'):data+=b'\nwindow.enter109=Na;window.runtime109=()=>__dependencies;'
    if name.endswith('/loop.js'):
        data=data.replace(b'function m_(n){',b'function m_(n){if(window.frozen109)return;')
        data+=b'\nwindow.loop109=()=>__dependencies;'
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
    p.wait_for_function('!!window.enter109 && !!window.loop109 && !!loop109().En?.length',timeout=60000)
    p.evaluate("()=>enter109('ropero')")
    p.wait_for_function('Array.from(document.querySelectorAll("#cats .mu")).every(c=>c.width===168 && c.height===160 && c.getContext("2d").getImageData(0,0,168,160).data.some(x=>x))',timeout=90000)
    p.locator('#cats button').first.focus()
    p.wait_for_timeout(600)
    state=p.evaluate("""()=>{
      window.frozen109=true;
      const d=loop109(),r=runtime109(),f=d.En[0],o=r.oi;
      const doll=document.querySelector('#doll').getBoundingClientRect();
      console.log(doll);
      o.fit(doll,640,480,2.62);o.stage(true);o.tint(0);o.update(0,true);
      d.Ut.fov=30;d.Ut.aspect=640/480;d.Ut.position.copy(o.cam.C);d.Ut.lookAt(o.cam.L);d.Ut.updateProjectionMatrix();
      d.En.forEach((m,i)=>m.group.visible=i===0);
      f.dress('original');f.fest='brazos';f.ghost(false);f.plain();f.fc.tb=99;f.fc.bl=0;
      f.cur.fill(0);f.tgt.fill(0);f.group.position.set(0,0,0);f.group.scale.setScalar(1);
      for(let i=0;i<26;i++)f.idle(.4,.06,'menu');
      f.group.rotation.set(0,.14,0);
      d.geometry.tt.uTime.value=0;
      d.Jt.render(d.$n,d.Ut);
      return [doll.toJSON(),o.cam.C.toArray(),o.cam.L.toArray(),f.traje,f.fest,document.body.dataset.tab,document.querySelector('#cats').innerText]
    }""")
    print(state)
    assert state[3:6]==['original','brazos','ropero']
    for actual,expected in zip(state[1]+state[2],[1.31569375,1.70046938,8.26479549,1.31569375,1.07338436,-.08065511]):
        assert abs(actual-expected)<.00001
    print(p.evaluate('()=>Array.from(document.querySelectorAll("#cats canvas"), c=>[c.width,c.height,c.clientWidth,c.clientHeight])'))
    p.screenshot(path='build/web109.png')
from PIL import Image,ImageChops,ImageStat
from pathlib import Path
out=Path(sys.argv[2] if len(sys.argv)>2 else 'validation/0109')
out.mkdir(exist_ok=True)
web=Image.open('build/web109.png').convert('RGB')
assert web.size==(640,480)
host=Image.frombytes('RGBA',(640,480),Path(sys.argv[3] if len(sys.argv)>3 else 'build/vest-640.bgra').read_bytes(),'raw','BGRA').convert('RGB')

diff=ImageChops.difference(web,host)
pair=Image.new('RGB',(1290,480),'#282032')
pair.paste(web);pair.paste(host,(650,0))
pair.save(out/'vestidor-web-ppu.png')
diff.save(out/'diferencia.png')
for name,crop in [('pantalla',(0,0,640,480)),('modelo y fondo',(80,95,285,371)),('categorias',(358,74,640,452))]:
    print(name,round(sum(ImageStat.Stat(diff.crop(crop)).mean)/3,2))
