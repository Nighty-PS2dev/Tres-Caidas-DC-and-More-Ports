"""Run after bench118.py --compile and session.py with/without --base117."""
import os, subprocess, sys
from statistics import median
ref={}
images={}
data={}
for rev in ([118,117,117,118] if "--reverse" in sys.argv else [117,118,118,117]):
    args=[sys.executable,"tests/session.py","--run"]
    if rev==117:args.append("--base117")
    lines=subprocess.check_output(args,text=True,env=dict(os.environ,TC_COMPARE="1")).splitlines()
    captures=[l.split() for l in lines if l.startswith("capture ")]
    hashes={name:h for _,name,t,h in captures}
    assert len(hashes)==8 and len(captures)==96
    assert images.setdefault(rev,hashes)==hashes
    assert all(hashes[name]==h for _,name,t,h in captures)
    for _,name,t,h in captures:data.setdefault((rev,name),[]).append([int(t)])
    frames=[line for line in lines if line.startswith("frame ")]
    assert frames==ref.setdefault(rev,frames) and len(frames)==140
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
print("changed captures",[k for k in images[117] if images[117][k]!=images[118][k]])
print("changed combat frames",sum(a!=b for a,b in zip(ref[117],ref[118])))

assert images[117]==images[118] and ref[117]==ref[118]
