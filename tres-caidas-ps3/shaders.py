from pathlib import Path
from subprocess import run
import sys
for src in Path('shaders').glob('*.*p'):
    run([sys.argv[1],'-nostdlib','-profile','rsx_'+src.suffix[1:],'-bin','-o','assets/'+src.name+'o',str(src)],check=True)
