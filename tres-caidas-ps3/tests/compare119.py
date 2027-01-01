"""Compare the scripted software route, isolating the change in crowd.cpp."""
from pathlib import Path
import os,re,subprocess as sp,sys,zipfile

if "--saved" not in sys.argv:
    root=Path("build/base119")
    root.mkdir(parents=True,exist_ok=True)
    sp.run(["git","archive","--format=zip","-o",root/"src.zip","a9aebc0","src"],check=True)
    with zipfile.ZipFile(root/"src.zip") as z:z.extractall(root)
    for label,opts in [("old",["--base118"]),("new",[]),("isolate",["--crowd118"])]:
        with open(f"build/{label}119.txt","w") as out:
            sp.run([sys.executable,"tests/session.py",*opts],env=dict(os.environ,TC_COMPARE="1"),
                   stdout=out,check=True)
def read(name):
    s=Path("build/"+name+"119.txt").read_text()
    frames=re.findall("(?m)^frame (.+)",s)
    caps=re.findall("(?m)^capture (.+?) [0-9]+ (.+)",s)
    assert len(frames)==140 and len(caps)==96 and len(set(caps))==8 and "OK settings" in s
    return frames,caps

base,caps=read("old")
for label in ("new","isolate"):
    frames,images=read(label)
    assert caps==images
    print(label,"96 captures identical, changed game frames",sum(i!=j for i,j in zip(base,frames)))
    if label=="isolate":assert base==frames
