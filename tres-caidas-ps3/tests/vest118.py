"""Longer replay of unchanged wardrobe captures, interleaved with controls."""
import subprocess as sp,sys,os,statistics
from collections import defaultdict
samples=defaultdict(list)
hashes={}
for rev in [117,118,118,117,118,117,117,118]:
    args=[sys.executable,"tests/session.py","--run"]
    if rev==117:args+=["--base117"]
    lines=sp.check_output(args,env=dict(os.environ,TC_COMPARE="1",TC_VEST_LONG="1"),text=True)
    row=defaultdict(list)
    for line in lines.splitlines():
        if not line.startswith("capture "):continue
        _,name,t,digest=line.split()
        assert hashes.setdefault(name,digest)==digest
        if "vestidor" in name:row[name].append(int(t))
    assert len(row)==2 and all(len(x)==80 for x in row.values())
    for name,times in row.items():
        samples[rev,name]+=times
        print(rev,name,len(times),statistics.median(times),flush=True)
for key,times in samples.items():print("total",*key,len(times),statistics.median(times))
