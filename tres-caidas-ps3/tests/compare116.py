"""Run after bench116.py --compile and session.py with/without --base115."""
import os, subprocess, sys
from statistics import median
ref=images=None
data={}
for rev in (115,116,116,115):
    args=[sys.executable,"tests/session.py","--run"]
    if rev==115:args.append("--base115")
    lines=subprocess.check_output(args,text=True,env=dict(os.environ,TC_COMPARE="1")).splitlines()
    captures=[l.split() for l in lines if l.startswith("capture ")]
    hashes={name:h for _,name,t,h in captures}
    assert len(hashes)==8
    if images is None:images=hashes
    assert images==hashes
    for _,name,t,h in captures:data.setdefault((rev,name),[]).append([int(t)])
    frames=[line for line in lines if line.startswith("frame ")]
    if ref is None:ref=frames
    assert frames==ref and len(frames)==140
    for line in lines:
        if line.startswith("combat "):
            stage,n,*values=map(int,line.split()[1:])
            data.setdefault((rev,stage),[]).append(values)
        if line.startswith("screen "):
            tick,mode,vest,us=map(int,line.split()[1:])
            if 66<=tick<78:data.setdefault((rev,"shop2D"),[]).append([us])
            if tick in (1,2,3):data.setdefault((rev,"lobby"),[]).append([us])
for key,rows in sorted(data.items(),key=lambda x:str(x[0])):
    print(*key,len(rows),*map(median,zip(*rows)))
