from pathlib import Path
from subprocess import run
import sys
for name, flags in [("fabric",[]),("fabric_game",["-DCOMBAT=1"])]:
    run([sys.argv[1],*flags,"-DFABRIC=1","-profile","rsx_fp","-bin",
         "-o","assets/"+name+".fpo","shaders/model.fp"],check=True)
run([sys.argv[1],'-DCOMBAT=1','-profile','rsx_fp','-bin','-o','assets/combat.fpo','shaders/model.fp'],check=True)
for src in Path('shaders').glob('*.*p'):
    run([sys.argv[1],*([] if src.name in ('model.fp','canvas.fp','dressing.fp') else ['-nostdlib']),'-profile','rsx_'+src.suffix[1:],'-bin','-o','assets/'+src.name+'o',str(src)],check=True)

run([sys.argv[1],'-nostdlib','-DWORLD_SPACE=1','-profile','rsx_vp','-bin',
     '-o','assets/world.vpo','shaders/model.vp'],check=True)
