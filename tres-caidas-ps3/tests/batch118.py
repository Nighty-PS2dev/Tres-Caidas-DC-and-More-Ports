from pathlib import Path
import subprocess as sp,re
gpu=Path('src/gpu.cpp').read_text()
Path('build/queue118.inc').write_text(gpu[gpu.index('static bool fightWide'):gpu.index('void gpu_scene')])
sources=re.search(r'HOST_SRCS := (.+)',Path('Makefile').read_text())[1].split()+['src/compat.cpp']
for rev,root in [(118,Path('.')),(117,Path('build/base118'))]:
    files=[root/p for p in sources]
    flags=['-DTEST_NATIVE'] if rev==118 else []
    if rev==117:
        i=sources.index('src/render.cpp')
        old=files[i].read_text().replace('#if defined(__PS3__) && !defined(RSX_COMPAT)','#if 1')
        files[i]=Path('build/batch117.cpp')
        files[i].write_text(old)
    exe=f'build/batch{rev}.exe'
    sp.run(['g++','-std=gnu++11','-O1','-static','-pthread','-DTEST_SIMD','-Ibuild','-I'+str(root/'src'),*flags,'tests/batch118.cpp',*files,'-o',exe],check=True)
    print(rev,flush=True)
    sp.run([exe],check=True)
    if rev==118:
        print("118 SIMD",flush=True)
        sp.run([exe,"visibility"],check=True)
