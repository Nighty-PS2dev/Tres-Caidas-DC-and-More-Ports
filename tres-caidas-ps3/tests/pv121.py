"""Run the original Pv jump expressions as scalar C++ against sight::animate."""
from pathlib import Path
import subprocess
src=Path("../original/modulerized/src/systems/scenarios.js").read_text(encoding="utf8")
a=src.index("float jump = abs(sin(uTime")
expr=src[a:src.index("vec3 p = position",a)]
expr=expr.replace("distance(aOff.xz, uRip[i].xy)","hypotf(x-uRip[i].x,z-uRip[i].y)")
code=r"""
#include <cmath>
#include <cstdio>
#include <cassert>
#include "sight.h"
using namespace std;
struct Triplet {float x,y,z;};
int main(){
    float error=0;
    unsigned seed=121;
    auto random=[&](){seed=seed*1664525+1013904223;return (seed>>8)/16777216.f;};
    for(unsigned n=0;n<4096;n++){
        sight::Job job={};
        sight::Row row={};
        float uTime=job.motion.time=random()*60;
        float uHype=job.motion.hype=random();
        Triplet uRip[3]={{1,2,uTime-.1f},{3,4,uTime-1},{2,0,n%2?-99.f:uTime-2}};
        for(int j=0;j<3;j++){
            job.motion.rip[j][0]=uRip[j].x;job.motion.rip[j][1]=uRip[j].y;job.motion.rip[j][2]=uRip[j].z;
        }
        float expected[4];
        for(int k=0;k<4;k++){
            Triplet aR={random(),random(),random()};
            float ang=row.angle[k]=random()*6-3,d0=k==0?10.f:random()*46;
            float x=row.x[k]=cosf(ang)*d0,z=row.z[k]=sinf(ang)*d0;
            row.wave[k]=d0>=10?.9f:0.f;
            row.speed[k]=2.4f+aR.x*2.2f;row.phase[k]=aR.y*40;row.size[k]=aR.z;
            ORIGINAL
            expected[k]=jump;
        }
        auto actual=sight::animate(job,row);
        for(int k=0;k<4;k++){
            assert(isfinite(actual[k]));
            error=fmaxf(error,fabsf(actual[k]-expected[k]));
        }
    }
    printf("16384 Pv jumps, max abs error %.9g\n",error);
    assert(error<.0001f);
}
"""
path=Path("build/pv121.cpp")
path.write_text(code.replace("ORIGINAL",expr))
subprocess.run(["g++","-std=c++11","-Isrc","-O2",path,"-o","build/pv121.exe"],check=True)
subprocess.run(["build/pv121.exe"],check=True)
