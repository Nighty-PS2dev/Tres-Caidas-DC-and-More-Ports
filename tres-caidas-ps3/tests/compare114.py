"""Use the same modular pose from 01.13. Run make test and session.py first."""
from pathlib import Path
from PIL import Image,ImageChops,ImageStat

out=Path("build/vis114")
out.mkdir(exist_ok=True)
def native(name,size):
    return Image.frombytes("RGBA",size,Path("build/"+name+".bgra").read_bytes(),"raw","BGRA").convert("RGB")

previous=Image.open("validation/0113/vestidor-web-ppu.png").convert("RGB")
assert previous.size==(1290,480)
web=previous.crop((0,0,640,480))
host=native("view110",(640,480))
pair=previous.copy()
pair.paste(host,(650,0))
pair.save(out/"vestidor-web-ppu.png")
for label,box in [("screen",(0,0,640,480)),("model",(80,95,285,371)),("cards",(358,74,640,452))]:
    print(label,*[round(sum(ImageStat.Stat(ImageChops.difference(web,i).crop(box)).mean)/3,3)
                  for i in (previous.crop((650,0,1290,480)),host)])
for name,target in [("wide113","lobby"),("wide111-0","vestidor"),("wide111-2","trajes")]:
    native(name,(1216,684)).save(out/(target+".png"))
for name in ("lobby","vestidor","trajes"):
    a=Image.open("validation/0113/"+name+".png").convert("RGB")
    b=Image.open(out/(name+".png")).convert("RGB")
    assert a.size==b.size==(1216,684)
    diff=ImageChops.difference(a,b)
    print(name,"changed pixels",sum(1 for p in (diff.get_flattened_data() if hasattr(diff,"get_flattened_data") else diff.getdata()) if any(p)))
