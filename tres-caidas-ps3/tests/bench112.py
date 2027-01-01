"""Run after tests/fixtures.py. Same host, camera and pose sequence on both revisions."""
from pathlib import Path
import subprocess as sp
import re
import statistics
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
base=root/"build/perf112"
base.mkdir(exist_ok=True)
def run(*args):
    sp.run(args,cwd=root,check=True)

if "--run" not in sys.argv:
    run("git","archive","--format=zip","-o","build/perf112/src.zip","cab52f2","src")
    with zipfile.ZipFile(base/"src.zip") as z:
        z.extractall(base)
    sources=re.search(r"HOST_SRCS := (.+)",(root/"Makefile").read_text())[1].split()
    sources.extend("src/compat.cpp src/account.cpp src/profile.cpp src/canvas.cpp src/shop.cpp src/ui.cpp".split())
    for rev in (111,112):
        folder=base/'src' if rev==111 else root/"src"
        run("g++","-O2","-std=gnu++11","-DTEST_SIMD","-pthread","-static","-DSCENES111",*(["-DPAIR112"] if rev==112 else []),
            "-I"+str(folder),"-Isrc","tests/view110.cpp",
            *(folder/Path(p).name for p in sources),"-o",f"build/pair{rev}.exe")
samples={111:[],112:[]}
scenes={}
for rev in [111,112,112,111]*2:
    line=sp.check_output([root/f"build/pair{rev}.exe"],cwd=root,text=True)
    *rows,line=line.splitlines()
    for row in rows:
        name,*values=row.split()
        scenes.setdefault((rev,name),[]).append(list(map(int,values)))
    frame=[f.read_bytes() for f in sorted((root/"build").glob("pair112-*.raw"))]
    assert len(frame)==4 and all(len(f)==640*480*4 for f in frame)
    if rev==111: baseline=frame
    else: assert frame==baseline
    print(rev,line.strip(),flush=True)
    samples[rev].append(list(map(int,re.findall(r"\d+",line))))
for rev,values in samples.items():
    print(rev,"median us (room skin light raster ink UI scale DMA body total)",
          *map(statistics.median,zip(*values)))
for (rev,name),values in scenes.items():
    print(rev,name,"triangles room skin light raster ink scale total",
          *map(statistics.median,zip(*values)))
