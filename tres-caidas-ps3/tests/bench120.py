import sys
import subprocess as sp, re, zipfile, hashlib, statistics
from pathlib import Path
base=Path("build/base120")
base.mkdir(exist_ok=True)
sp.run(["git","archive","--format=zip","-o","build/base120/src.zip","e38a66d","src"],check=True)
with zipfile.ZipFile(base/"src.zip") as z: z.extractall(base)
sources=re.search(r"HOST_SRCS := (.+)",Path("Makefile").read_text())[1].split()
for rev,folder in [(119,base),(120,Path("."))]:
    if "--run" in sys.argv: continue
    sp.run(["g++","-std=gnu++11","-O3","-DTEST_SIMD","-static","-pthread","-I"+str(folder/"src"),
            "tests/room114.cpp",*(folder/p for p in sources+["src/compat.cpp"]),"-o",f"build/env{rev}.exe"],check=True)
if "--compile" in sys.argv: sys.exit()
samples={119:[],120:[]}
for rev in [119,120,120,119]*2:
    run=sp.run([f"build/env{rev}.exe"],capture_output=True,check=True)
    assert len(run.stdout)==28*640*480*4
    digest=hashlib.sha256(run.stdout).hexdigest()
    if rev==119: ref=digest
    else: assert digest==ref
    samples[rev].append([int(x) for x in run.stderr.split()])
print(digest)
for rev,rows in samples.items():
    print(rev,"map env_us crowd_us")
    med=list(map(statistics.median,zip(*rows)))
    for i in range(0,len(med),3): print(*med[i:i+3])
