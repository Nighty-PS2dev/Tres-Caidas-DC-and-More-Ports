#include "arena.h"
#include "tiles.h"
#include "sim.h"
#include <cassert>
#include <cstdio>
#include <cmath>
static Arena arena;
static int impact;
static void pluck(int side,float x,float z,float nx,float nz,float power){
    impact=side;
    arena_rope_impact(&arena,side,x,z,nx,nz,power);
}
int main(){
    Tiles ring={};
    tiles_build(&ring);
    tiles_reset(&ring);
    arena_build(&arena);
    assert(arena.nparts==205 && arena.nparts<=A_PART_COUNT);
    sim_rope_hook=pluck;
    for(int side=0;side<3;side++)for(int j=-2;j<=2;j++)for(int dash=0;dash<2;dash++){
        double a=-M_PI/2+side*2*M_PI/3;
        double x=cos(a),z=sin(a);
        Sim s;
        sim_reset(&s,x*7.7-z*j*2.2,z*7.7+x*j*2.2);
        s.vx=x*11;s.vz=z*11;
        s.dashT=dash*.1f;s.dashX=x;s.dashZ=z;
        impact=-1;
        sim_update(&s,1.f/120,&ring);
        assert(impact==side);
        printf("%.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n",s.x,s.z,s.vx,s.vz,s.knock,s.dashT,s.dashX,s.dashZ);
        for(int tick=0;tick<60;tick++){
            arena_update(&arena,.016f,tick>=30,tick*.016f);
            int start=arena.nparts-A_ROPES*A_SEGS+3*side*A_SEGS;
            for(int level=0;level<3;level++)for(int k=0;k<A_RP;k++){
                const float *m=arena.parts[start+level*A_SEGS+(k==A_SEGS?k-1:k)].local.m;
                float t=k==A_SEGS?2*(8.35/sqrt(3.)-.1)/A_SEGS:0;
                printf("%.9g %.9g %.9g ",m[3]-t*m[1],m[7],m[11]-t*m[9]);
            }
            puts("");
        }
    }
}
