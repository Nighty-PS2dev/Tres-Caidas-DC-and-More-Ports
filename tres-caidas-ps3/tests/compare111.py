from pathlib import Path
from PIL import Image
folder=Path("validation/0111")
folder.mkdir(exist_ok=True)
for i in range(4):
    data=Path(f"build/wide111-{i}.bgra").read_bytes()
    assert len(data)==1216*684*4
    frame=Image.frombytes("RGBA",(1216,684),data,"raw","BGRA").convert("RGB")
    assert frame.crop((0,0,152,64)).getcolors(100000)!=None
    assert len(frame.crop((0,0,152,64)).getcolors(100000))>4
    assert len(frame.crop((1064,0,1216,64)).getcolors(100000))>4
    frame.save(folder/f"vestidor-{i}.png")
