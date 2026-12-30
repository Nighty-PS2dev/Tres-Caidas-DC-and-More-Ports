"""Build conservative distant index buffers in the same first-use order as roster.h."""
from pathlib import Path
import struct
from math import dist

assets = Path(__file__).parent / 'assets'
data = (assets / 'roster.bin').read_bytes()
out = bytearray()
off = 0
for model in range(6):
    n, count = struct.unpack_from('>II', data, off)
    counts = [struct.unpack_from('>I', data, off+8+16*j)[0] for j in range(19)]
    off += 312
    v = list(struct.iter_unpack('>9f', data[off:off+n*36]))
    off += n*36
    idx = struct.unpack_from(f'>{count}H', data, off)
    off = (off+count*2+3)&~3
    order = {x:i for i,x in enumerate(dict.fromkeys(idx))}
    assert len(order)==n and sum(counts)==count
    result = []
    start = 0
    for j, size in enumerate(counts):
        tris = list(zip(*[iter(idx[start:start+size])]*3))
        start += size
        # Never simplify head, facial features, cape, ears or tail.
        if j in (0,1,3,4,5,6,17,18):
            links, faces = {}, {}
            for t in tris:
                for x in t:
                    links.setdefault(x,set()).update(set(t)-{x})
                    faces.setdefault(x,[]).append(t)
            locked = set()
            remap = {}
            def normal(t):
                a,b,c = (v[k] for k in t)
                x,y,z = (b[k]-a[k] for k in range(3))
                u,w,h = (c[k]-a[k] for k in range(3))
                return y*h-z*w,z*u-x*h,x*w-y*u
            def safe(x,y):
                if len(links[x]&links[y])!=2 or len(faces[x])!=len(links[x]):
                    return False
                for t in faces[x]:
                    if y in t:
                        continue
                    a,b = normal(t),normal([y if i==x else i for i in t])
                    if sum(i*k for i,k in zip(a,b))<=0:
                        return False
                return True
            edges = sorted((dist(v[x][:3],v[y][:3]),x,y) for x in links for y in links[x]
                           if x<y and v[x][6:]==v[y][6:] and dist(v[x][3:6],v[y][3:6])<.39)
            for length,x,y in edges:
                if length>.055:
                    break
                if x in locked or y in locked or not safe(x,y):
                    continue
                remap[x]=y
                locked.update(links[x]|{x})
            tris = [tuple(remap.get(x,x) for x in t) for t in tris]
        result.extend(order[x] for t in tris if len(set(t))==3 for x in t)
    print(model, count//3, len(result)//3)
    assert 0<len(result)<count
    out.extend(struct.pack(f'>I{len(result)}H',len(result),*result))
    out.extend(bytes(-len(out)%4))
assert off==len(data)
(assets/'lod.bin').write_bytes(out)
