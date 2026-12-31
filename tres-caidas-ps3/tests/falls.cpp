#include "falls.h"
#include <cstdio>
struct Player {int lives,wins,kos,pts;};
int main(){
    Tiles r={};tiles_build(&r);
    for(int mode=0;mode<5;mode++)for(int seed=1;seed<=48;seed++){
        sim_seed(seed);
        tiles_reset(&r);
        r.tiles[3].state=T_LS;r.tiles_left--;
        r.tiles[7].state=T_OA;r.tiles_left--;
        Sim all[3];
        Player p[3]={};
        int alive=3,holder=mode==3?seed%3:-1;
        FallStep step;
        for(int i=0;i<3;i++){
            sim_reset(all+i,i-1,0);all[i].i=i;all[i].y=-10;
            p[i].lives=mode==2?1:-1;
        }
        for(int j=0;j<1+seed%3;j++){
            int i=(seed/3+j)%3;
            Sim &s=all[i];
            s.lastHit=seed%2?(i+1)%3:-1;
            s.out=1;s.tomCd=1.4f;
            step.fall(i,mode,mode==1&&seed%4==1,alive,holder,r,all,p,3);
        }
        printf("%d %d %d %d %d %d %d ",alive,holder,step.won,r.tiles_left,r.tiles[3].state,r.tiles[7].state,step.used);
        for(int j=0;j<3;j++){
            Sim &s=all[j];
            printf("%d %d %d %d %d %.9g %.9g %.9g %.9g %.9g ",p[j].lives,p[j].wins,p[j].kos,p[j].pts,s.out,s.x,s.y,s.z,s.safe,s.tomCd);
        }
        for(int j=0;j<step.used;j++){
            auto &e=step.events[j];
            printf("%d %d %d %.9g %.9g %.9g %d ",int(e.kind),e.a,e.b,e.x,e.y,e.z,e.value);
        }
        puts("");
    }
}
