"""Extract dress textures, color masks, UVs and the embedded headline font."""
from pathlib import Path
import os,io,base64,re
from fontTools.ttLib import TTFont
from playwright.sync_api import sync_playwright
from PIL import Image
root=Path(__file__).resolve().parent
src=root.parent/'original/tres-caidas.html'
html=src.read_text('utf8')
assets=root/'assets'
font=re.search(r'font-family:"Titan One";.*?base64,([^)]*)',html)
face=TTFont(io.BytesIO(base64.b64decode(font.group(1))),recalcTimestamp=False)
face.flavor=None
face.save(assets/'font.ttf')
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv("EDGE",r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"),args=['--enable-unsafe-swiftshader'])
    p=b.new_page(viewport={'width':960,'height':720})
    html=html.replace('this.mesh.bind(p),','(window.models??=[]).push(this),this.mesh.bind(p),').replace('Jt.render($n,Ut)','(window.dresses=Fr,Jt.render($n,Ut))')
    p.route(src.as_uri(),lambda r:r.fulfill(content_type="text/html",body=html))
    p.goto(src.as_uri())
    p.wait_for_function('window.models?.length>=6 && window.dresses',timeout=120000)
    patterns=p.evaluate("""()=>dresses.slice(0,9).map(t=>{
       let m=models[0];m.dress(t.id);
       return [t.id,m.u.uPM.value,m.u.uFull.value,m.u.uPat.value.image.toDataURL()]
    })""")
    with (assets/'patterns.argb').open('wb') as out:
        for name,mode,full,url in patterns:
            print(name,mode,full)
            im=Image.open(io.BytesIO(base64.b64decode(url.split(',')[1]))).convert('RGBA')
            assert im.size==(256,256)
            r,g,b,a=im.transpose(Image.Transpose.FLIP_TOP_BOTTOM).split()
            out.write(Image.merge('RGBA',(a,r,g,b)).tobytes() if mode else bytes(256*256*4))
    with (assets/'dress.bin').open('wb') as out:
        for j in range(6):
            data=p.evaluate("""j=>{
                const m=models[j],a=m.mesh.geometry.attributes,buf=new ArrayBuffer(a.position.count*32);
                const dst=new DataView(buf);let off=0;
                function f(x){dst.setFloat32(off,x);off+=4}
                for(let i=0;i<a.position.count;i++){
                    const rgb=a.color.array.subarray(i*3,i*3+3);
                    for(const c of m.u.uFr.value)f(Math.hypot(c.r-rgb[0],c.g-rgb[1],c.b-rgb[2])<.004?1:0);
                    const bone=a.skinIndex.getX(i),head=bone==2||(bone>=8&&bone<=15);
                    const [x,h,z]=a.position.array.subarray(i*3,i*3+3),y=head?h-1.42:h;
                    const d=head?[x,y,z]:a.normal.array.subarray(i*3,i*3+3);
                    const [ax,ay,az]=Array.from(d,Math.abs);
                    let u,v;
                    if(az>=ax&&az>=ay)[u,v]=head?[x*Math.sign(z)/az*.5,y/az*.5]:[x*1.15,y*1.15];
                    else if(ax>=ay)[u,v]=head?[-z*Math.sign(x)/ax*.5,y/ax*.5]:[z*1.15,y*1.15];
                    else [u,v]=head?[x/ay*.5,-z/ay*.5]:[x*1.15,z*1.15];
                    f(u+.5);f(v+.5);f(Math.atan2(x,z)*.6366+.5);f(h*1.06+.5)
                }
                let s='';for(let i=0;i<off;i+=8192)s+=String.fromCharCode(...new Uint8Array(buf,i,Math.min(8192,off-i)));
                return btoa(s)
            }""",j)
            out.write(base64.b64decode(data))
