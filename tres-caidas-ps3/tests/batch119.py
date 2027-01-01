from pathlib import Path
import subprocess as sp,re
gpu=Path('src/gpu.cpp').read_text()
Path('build/queue119.inc').write_text(gpu[gpu.index('static bool fightWide'):gpu.index('void gpu_scene')])
sources=re.search(r'HOST_SRCS := (.+)',Path('Makefile').read_text())[1].split()+['src/compat.cpp']
files=[Path(p) for p in sources]
sp.run(['g++','-std=gnu++11','-O1','-static','-pthread','-DTEST_SIMD','-Ibuild','-Isrc','-DTEST_NATIVE','tests/batch119.cpp',*files,'-o','build/batch119.exe'],check=True)
for args in ([],["visibility"]):
    sp.run(["build/batch119.exe",*args],check=True)
