"""Run after bench118.py --compile. Two 30-frame runs per revision and scene."""
from pathlib import Path
from statistics import median
import re,subprocess as sp,sys
sources=re.search(r"HOST_SRCS := (.+)",Path("Makefile").read_text())[1].split()
sources.extend("src/compat.cpp src/account.cpp src/profile.cpp src/canvas.cpp src/shop.cpp src/ui.cpp".split())
for rev,folder in [(117,Path('build/base118')),(118,Path('.'))]:
    if "--run" in sys.argv:continue
    sp.run(["g++","-O2","-std=gnu++11","-DTEST_SIMD","-pthread","-static","-DSCENES111","-DPAIR112","-DSHADOW113",
            "-I"+str(folder/'src'),"-Isrc","tests/view110.cpp",
            *(folder/p for p in sources),"-o",f"build/scenes{rev}.exe"],check=True)
samples={}
reference=None
for rev in ([118,117,117,118] if "--reverse" in sys.argv else [117,118,118,117]):
    lines=sp.check_output([f'build/scenes{rev}.exe'],text=True).splitlines()
    for row in lines[:-1]:
        name,*values=row.split()
        samples.setdefault((rev,name),[]).append(list(map(int,values)))
    frames=[p.read_bytes() for p in sorted(Path('build').glob('pair112-*.raw'))]
    assert len(frames)==4 and all(len(f)==640*480*4 for f in frames)
    if reference is None:reference=frames
    assert reference==frames
for key,rows in samples.items():
    print(*key,*map(median,zip(*rows)))
