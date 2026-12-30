"""Offline checks for the PS3 vertex layout, LOD and lobby alignment."""
import math
from pathlib import Path
import struct

assets = Path(__file__).resolve().parents[1] / "assets"
raw = (assets / "roster.bin").read_bytes()
lod = (assets / "lod.bin").read_bytes()
off = low = 0
for model in range(6):
    n, count = struct.unpack_from(">II", raw, off)
    counts = [struct.unpack_from(">I", raw, off+8+16*j)[0] for j in range(19)]
    off += 312 + n*36
    original = struct.unpack_from(f">{count}H", raw, off)
    off = (off+count*2+3)&~3
    size, = struct.unpack_from(">I", lod, low)
    reduced = struct.unpack_from(f">{size}H", lod, low+4)
    low = (low+4+size*2+3)&~3
    assert 0 < size < count and size%3 == 0 and max(reduced)<n
    mapping = {x:i for i,x in enumerate(dict.fromkeys(original))}
    assert len(mapping)==n and sum(counts)==count
    bone = [-1]*n
    groups = [[] for _ in counts]
    start = 0
    for j,length in enumerate(counts):
        for x in original[start:start+length]:
            k = mapping[x]
            assert bone[k] in (-1,j)
            bone[k] = j
            groups[j].append(k)
        start += length
    levels = [[] for _ in counts]
    for a,b,c in zip(*[iter(reduced)]*3):
        assert bone[a]==bone[b]==bone[c] and len({a,b,c})==3
        levels[bone[a]].extend((a,b,c))
    for j in [2,*range(7,17)]:
        assert groups[j]==levels[j]
    print(model, count//3, size//3)
assert off==len(raw) and low==len(lod)

for name, mask in (("model",15),("layer",9)):
    vp = (assets / (name+".vpo")).read_bytes()
    fp = (assets / (name+".fpo")).read_bytes()
    assert vp[:4]==fp[:4]==b"RSXS"
    assert struct.unpack_from(">I",vp,36)[0]==mask
    assert struct.unpack_from(">H",fp,40)[0]==0
    count, offset = struct.unpack_from(">HI", vp, 26)
    if name=="model":
        assert min(struct.unpack_from(">I", vp, offset+20*i)[0] for i in range(count))==64

# Project the root positions against the original 960 x 720 stage.
eye = (-.053372,1.25663,9.10809)
def unit(v):
    return [x/math.hypot(*v) for x in v]
def dot(a,b):
    return sum(x*y for x,y in zip(a,b))
forward = unit([-.00746-eye[0],1.196-eye[1],-eye[2]])
right = unit([-forward[2],0,forward[0]])
up = [-right[2]*forward[1],right[2]*forward[0]-right[0]*forward[2],right[0]*forward[1]]
for foot,center in [((-1.309477,.03,.35),(303,519)),((.000809,0,-1),(480,500)),((1.717523,0,-1),(680,500))]:
    v = [x-y for x,y in zip(foot,eye)]
    scale = 360/math.tan(math.radians(17))/dot(v,forward)
    screen = (480+scale*dot(v,right),360-scale*dot(v,up))
    print("podium",screen,center)
    assert math.dist(screen,center)<5
