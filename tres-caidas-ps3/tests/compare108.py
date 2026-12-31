"""Compare Arena's retained web halves with the 01.08 host session."""
from pathlib import Path
from PIL import Image, ImageChops, ImageStat
root = Path(__file__).resolve().parents[1]
out = root/"validation/0108-native"
out.mkdir(exist_ok=True)
def shot(name):
    data=(root/"build"/("shot-"+name+".bgra")).read_bytes()
    return Image.frombytes("RGBA",(912,684),data,"raw","BGRA").convert("RGB").resize((640,480),Image.Resampling.LANCZOS)
def mae(a,b):
    return round(sum(ImageStat.Stat(ImageChops.difference(a,b)).mean)/3,2)
for name,key in [("misiones","misiones"),("pase-recompensas","free"),
                 ("vestidor-categorias","vestidor"),("vestidor-trajes","vestidor-trajes")]:
    pair=Image.open(root/"validation/0108-compare-640"/(name+"-web-vs-host.png")).convert("RGB")
    assert pair.size==(1290,480)
    web=pair.crop((0,0,640,480))
    host=shot(key)
    print(name,"MAE RGB",mae(web,host))
    pair.paste(host,(650,0))
    pair.save(out/(name+".png"))
for name in ["locked","gold","last","pase-recompensa"]:
    shot(name).save(out/(name+".png"))
