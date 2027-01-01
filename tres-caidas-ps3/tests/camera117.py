"""Compare displacement to Qi and the camera segment of jy in the supplied game."""
import subprocess,sys
from pathlib import Path
runtime=(Path(sys.argv[1])/'src/systems/runtime.js').read_text(encoding='utf8')
qi=runtime.split('Qi = n=>',1)[1].split(';',1)[0]
jy=runtime.split('Ca.lerp(Vs,t),Gr.lerp(ts,t),',1)[1].split(',He==="champ"',1)[0]
js='''
let $l=0,Ca={x:1,y:2,z:3},now=0,performance={now:()=>now};
let __dependencies={Ut:{position:{set:(...a)=>console.log(...a)}}};
let Qi=n=>'''+qi+''';
for(let j=0;j<180;j++){
    let e=1/60;
    now=j*17;
    __dependencies.di=j>=90;
    if(j%30===0)Qi(.8);
    if(j%30===1)Qi(1);
    '''+jy+''');
}
'''
src=Path('src/main.cpp').read_text(encoding='utf8')
cpp='''#include <cmath>
#include <cstdio>
struct Camera{struct {float x,y,z;} eye;};
float clampf(float x,float l,float h){return fminf(h,fmaxf(x,l));}
'''+src[src.index('static float impulse;'):src.index('static int stageIndex;')]+'''
int main(){
    for(int j=0;j<180;j++){
        float frame_dt=1.f/60;
        unsigned now=j*17;
        quietCamera=j>=90;
        if(j%30==0)cameraImpact(.8f);
        if(j%30==1)cameraImpact(1.f);
        Camera cam={{1,2,3}};
'''+src[src.index('            impulse=fmaxf'):src.index('            cam_yaw=atan2f')]+'''
        printf("%.9g %.9g %.9g\\n",cam.eye.x,cam.eye.y,cam.eye.z);
    }
}
'''
Path('build/camera117.cpp').write_text(cpp)
subprocess.run(['g++','-O2','build/camera117.cpp','-o','build/camera117.exe'],check=True)
def values(*args):
    return list(map(float,subprocess.check_output(args,text=True).split()))
a=values('node','-e',js)
b=values('build/camera117.exe')
assert len(a)==len(b)==540
error=max(abs(x-y) for x,y in zip(a,b))
print('180 camera samples, max absolute error',error)
assert error<1e-6
