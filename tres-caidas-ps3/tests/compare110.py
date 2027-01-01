from PIL import Image,ImageChops,ImageStat
from pathlib import Path
out=Path('validation/0110')
out.mkdir(exist_ok=True)
web=Image.open('validation/0109/vestidor-web-ppu.png').crop((0,0,640,480)).convert('RGB')
assert web.size==(640,480)
host=Image.frombytes('RGBA',(640,480),Path('build/view110.bgra').read_bytes(),'raw','BGRA').convert('RGB')

base=Image.frombytes('RGBA',(640,480),Path('build/view109.bgra').read_bytes(),'raw','BGRA').convert('RGB')
both=Image.new('RGB',(1290,480),'#282032')
both.paste(base)
both.paste(host,(650,0))
both.save(out/'antes-despues.png')
diff=ImageChops.difference(web,host)
old=ImageChops.difference(web,base)
pair=Image.new('RGB',(1290,480),'#282032')
pair.paste(web);pair.paste(host,(650,0))
pair.save(out/'vestidor-web-ppu.png')
diff.save(out/'diferencia.png')
for name,crop in [('pantalla',(0,0,640,480)),('modelo y fondo',(80,95,285,371)),('categorias',(358,74,640,452))]:
    print(name,round(sum(ImageStat.Stat(old.crop(crop)).mean)/3,2),"->",round(sum(ImageStat.Stat(diff.crop(crop)).mean)/3,2))

wide=Image.frombytes('RGBA',(1216,684),Path('build/wide110.bgra').read_bytes(),'raw','BGRA')
wide.convert('RGB').save(out/'panorama.png')
