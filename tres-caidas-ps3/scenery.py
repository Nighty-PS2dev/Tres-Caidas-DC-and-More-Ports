"""Build spatial batches from the six Rv/Ev meshes. Preserve every triangle."""
import math, struct
from pathlib import Path

def batches(faces):
    if len(faces)<=140:
        yield faces
        return
    axis=max(range(3),key=lambda i:max(f[0][i] for f in faces)-min(f[0][i] for f in faces))
    faces.sort(key=lambda f:f[0][axis])
    mid=len(faces)//2
    yield from batches(faces[:mid])
    yield from batches(faces[mid:])

with open('build/cards/ev.bin','rb') as src,open('assets/scenery.bin','wb') as out:
    for expected in (0,12774,1873,4720,4560,17984,35308):
        count,=struct.unpack('>I',src.read(4))
        assert count==expected
        faces=[]
        for i in range(count):
            points=[struct.unpack('>fffI',src.read(16)) for j in range(3)]
            assert all(math.isfinite(x) for p in points for x in p)
            center=[sum(p[j] for p in points)/3 for j in range(3)]
            faces.append((center,points))
        groups=list(batches(faces)) if faces else []
        print(count,len(groups))
        out.write(struct.pack('>I',len(groups)))
        for group in groups:
            verts={}
            indices=[]
            for _,points in group:
                ids=[verts.setdefault(p[:3],len(verts)) for p in points]
                indices.append((*ids,points[0][3]))
            out.write(struct.pack('>II',len(verts),len(indices)))
            for pos in verts:out.write(struct.pack('>fff',*pos))
            for f in indices:out.write(struct.pack('>IIII',*f))
    assert not src.read(1)
