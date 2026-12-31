"""Compare web captures from cards.py --dom and native host frames from session.py."""
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
import sys
out=Path(sys.argv[1])
out.mkdir(exist_ok=True,parents=True)
size=(912,684)
def compare(name,web,port):
    assert web.size==port.size==size
    pair=Image.new('RGB',(1824,684))
    pair.paste(web,(0,0))
    pair.paste(port,(912,0))
    pair.save(out/(name+'.png'))
    diff=ImageChops.difference(web,port)
    print(name,'MAE RGB 0-255',round(sum(ImageStat.Stat(diff).mean)/3,3))
    if name.startswith('Lobby'):
        for k,box in [('bar',(0,0,912,59)),('roster',(19,537,211,666)),('level',(16,178,177,226)),('star',(691,95,905,205))]:
            print(k, round(sum(ImageStat.Stat(diff.crop(box)).mean)/3,3))
for name,key,tick in [('Lobby','',3),('Tienda','-tienda',4),('Pase','-pase',7),('Vestidor','-ropero',11)]:
    web=Image.open('build/web'+key+'.png').convert('RGB')
    # shot11 remains the legacy character-editor regression capture. The
    # explicit 01.08 Vestidor has its own deterministic native capture.
    port='build/shot-vestidor.bgra' if name=='Vestidor' else 'build/shot%02d.bgra'%tick
    data=Path(port).read_bytes()
    native=Image.frombytes('RGBA',size,data,'raw','BGRA').convert('RGB')
    compare(name,web,native)
    if not key and len(sys.argv)>2:
        compare('Lobby-anterior',web,Image.open(sys.argv[2]).convert('RGB'))
