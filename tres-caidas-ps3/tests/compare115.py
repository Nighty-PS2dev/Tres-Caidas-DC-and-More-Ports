"""Run after bench115.py --compile and session.py with/without --base114."""
import os, subprocess, sys
from statistics import median
ref=None
data={}
for rev in (114,115,115,114):
    args=[sys.executable,"tests/session.py","--run"]
    if rev==114:args.append("--base114")
    lines=subprocess.check_output(args,text=True,env=dict(os.environ,TC_COMPARE="1")).splitlines()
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
