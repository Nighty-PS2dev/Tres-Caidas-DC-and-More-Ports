"""Compare the scripted software route, holding the opening draw constant."""
from pathlib import Path
import os,re,subprocess as sp,sys,zipfile

if "--saved" not in sys.argv:
    root=Path("build/base121")
    root.mkdir(parents=True,exist_ok=True)
    sp.run(["git","archive","--format=zip","-o",root/"src.zip","48625cc","src"],check=True)
    with zipfile.ZipFile(root/"src.zip") as z:z.extractall(root)
    for label,opts in [("old",["--base120","--fixed-draw"]),("new",["--fixed-draw"]),("cell",["--fixed-draw","--cell121"])]:
        with open(f"build/{label}121.txt","w") as out:
            sp.run([sys.executable,"tests/session.py",*opts],env=dict(os.environ,TC_COMPARE="1"),
                   stdout=out,check=True)
def read(name):
    s=Path("build/"+name+"121.txt").read_text()
    frames=re.findall("(?m)^frame (.+)",s)
    caps=re.findall("(?m)^capture (.+?) [0-9]+ (.+)",s)
    assert len(frames)==140 and len(caps)==96 and len(set(caps))==8 and "OK settings" in s
    return frames,caps

base,caps=read("old")
frames,images=read("new")
assert caps==images and frames==base
assert read("cell")== (base,caps)
print("96 captures and 140 combat checksums identical with fixed opening draw")
