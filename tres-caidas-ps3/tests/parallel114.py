"""Compare the same 140 scripted combat frames. Compile session.py first."""
import os,subprocess,sys,statistics
ref=None
results=[[],[]]
for serial in [1,0,0,1]:
    env=dict(os.environ,TC_COMPARE="1")
    if serial: env["TC_SERIAL"]="1"
    else: env.pop("TC_SERIAL",None)
    log=subprocess.check_output([sys.executable,"tests/session.py","--run"],env=env,text=True)
    frames=[line for line in log.splitlines() if line.startswith("frame ")]
    if ref is None: ref=frames
    assert len(frames)==140 and frames==ref
    rows=[list(map(int,line.split()[1:])) for line in log.splitlines() if line.startswith("combat ")]
    assert len(rows)==140
    results[serial].extend(rows)
for stage in range(7):
    print(stage,*[statistics.median(row[-1] for row in rows if row[0]==stage) for rows in results])
print("parallel / serial us",*[statistics.median(row[-1] for row in rows) for rows in results])
