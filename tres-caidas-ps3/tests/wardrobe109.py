"""Check PS3 packing and every character / suit / pose index used by vestCard."""
import hashlib
import math
from pathlib import Path
import struct
from PIL import Image

root = Path(__file__).resolve().parents[1]
data = (root/"assets/vest.bin").read_bytes()
import zlib
print(len(data), 'bytes')
mesh = 25344*16
for x,y,z,argb in struct.iter_unpack(">3fI",data[:mesh]):
    assert math.isfinite(x+y+z) and argb>>24 == 255
start = mesh + 512*864*4
prints = Image.frombytes("RGBA",(512,864),data[mesh:start],"raw","ARGB")
assert prints.tobytes() == Image.open(root/"assets/vest/prints.png").tobytes()
for i in range(3):
    assert prints.crop((128*i,736,128*i+128,864)).getchannel("A").getextrema()==(0,255)
offsets = struct.unpack_from(">529I", data, start)
assert offsets[0]==start+529*4 and offsets[-1]==len(data)
assert all(0<b-a<=73728 for a,b in zip(offsets,offsets[1:]))
data=data[:start]+b"".join(zlib.decompress(data[a:b]) for a,b in zip(offsets,offsets[1:]))
assert len(data)==40951296
size = 153*120*4
for suit in range(11):
    sheet = Image.open(root/f"assets/vest/suit-{suit}.png")
    for ch in range(6):
        seen = set()
        for pose in range(8):
            ofs = start+((suit*6+ch)*8+pose)*size
            card = Image.frombytes("RGBA",(153,120),data[ofs:ofs+size],"raw","ARGB")
            x,y = pose*153,ch*120
            assert card.tobytes()==sheet.crop((x,y,x+153,y+120)).tobytes()
            seen.add(hashlib.sha256(card.tobytes()).digest())
        assert len(seen)==8, (suit,ch,len(seen))
print("OK 8448 furniture triangles, prints, 528 cards with distinct poses per suit and character")
