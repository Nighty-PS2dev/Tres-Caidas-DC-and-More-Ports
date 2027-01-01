"""Run after tests/fixtures.py. Same host, camera and pose sequence on both revisions."""
from pathlib import Path
import subprocess as sp
import re
import statistics
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
base=root/"build/bench110"
base.mkdir(exist_ok=True)
def run(*args):
    sp.run(args,cwd=root,check=True)

if "--run" not in sys.argv:
    run("git","archive","--format=zip","-o","build/bench110/src.zip","727e43d","src")
    with zipfile.ZipFile(base/"src.zip") as z:
        z.extractall(base)
    sources=re.search(r"HOST_SRCS := (.+)",(root/"Makefile").read_text())[1].split()
    sources.extend("src/compat.cpp src/account.cpp src/profile.cpp src/canvas.cpp src/shop.cpp src/ui.cpp".split())
    for rev in (110,111,112):
        folder=base/'src' if rev==110 else root/"src"
        run("g++","-O2","-std=gnu++11","-DTEST_SIMD","-pthread","-static",*(["-DSERIAL_INK"] if rev==112 else []),
            "-I"+str(folder),"-Isrc","tests/view110.cpp",
            *(folder/Path(p).name for p in sources),"-o",f"build/bench{rev}.exe")
samples={110:[],111:[],112:[]}
for rev in [110,111,112,112,111,110]*2:
    line=sp.check_output([root/f"build/bench{rev}.exe"],cwd=root,text=True)
    frame=(root/"build/wide110.bgra").read_bytes()
    if not any(samples.values()): reference=frame
    assert frame==reference
    print(rev,line.strip(),flush=True)
    samples[rev].append(list(map(int,re.findall(r"\d+",line))))
for rev,values in samples.items():
    print("serial" if rev==112 else rev,"median us (room skin light raster ink UI scale DMA body total)",
          *map(statistics.median,zip(*values)))
