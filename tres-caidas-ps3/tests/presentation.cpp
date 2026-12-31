#include "presentation.h"
#include "fighter.h"
#include <cstdio>
#include <cassert>

int main(int argc,char **){
    if(argc>1){
        for(int direct=0;direct<2;direct++)for(int overshoot=0;overshoot<2;overshoot++){
            if(direct && overshoot)continue;
            Draw d={};
            d.start(0,direct);
            d.turns=20;
            d.overshoot=overshoot?.44f:0;
            d.reveal=overshoot?5.55f:5.1f;
            for(int j=0;j<(direct?70:175);j++){
                d.advance(.05f);
                float delta=20-d.position(d.t);
                delta-=7*floorf((delta+3.5f)/7);
                printf("%.9g %.9g %.9g %.9g\n",d.t,d.scale(),Draw::slide(delta),d.stripOffset(delta));
            }
        }
        return 0;
    }
    for(int i=0;i<6;i++)for(int action=0;action<=6;action++){
        Fighter f;
        fighter_build(&f,i);
        for(int k=0;k<180;k++){
            float dt=k%9==0?.045f:.017f;
            if(action==6){
                Sim s={};
                s.scale=1;s.vx=4;s.vz=2;s.vy=k%2?-3:3;
                switch(k%9){
                    case 0:s.grounded=1;break;
                    case 1:s.dashT=.1f;break;
                    case 2:s.slam=1;break;
                    case 3:s.stun=.2f;break;
                    case 4:s.flat=.08f;break;
                    case 5:s.out=1;break;
                    case 6:s.power=Power::Silla;break;
                }
                fighter_animate(&f,&s,dt);
            }else fighter_party(&f,dt,action,0);
            printf("%.9g",f.t);
            for(float a:f.cur)printf(" %.9g",a);
            printf(" %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n",f.hipCur,f.sq,f.eyeCur,f.eyeRight,f.browCur,f.jawCur,f.nodes[N_TAIL].rot.z);
        }
    }
    for(int bits=0;bits<32;bits++){
        Subject p[]={{-12,6,bool(bits&1),true},{8,-14,bool(bits&2),false},{3,2,bool(bits&4),true}};
        Camera c=frameRing(p,3,bits&8,bits&16?.75f:-1);
        printf("%g %g %g %g %g %g\n",c.eye.x,c.eye.y,c.eye.z,c.center.x,c.center.y,c.center.z);
    }
    Draw d={};
    for(int i=0;i<70;i++){
        d.start(i%7,false);
        assert(d.order[d.turns%7]==i%7);
        int mask=0;
        for(int j:d.order)mask|=1<<j;
        assert(mask==127);
    }
    for(int n=18;n<=22;n++)for(int r=0;r<2;r++){
        d.turns=n;d.overshoot=r?.44f:0;
        for(int i=0;i<=120;i++)printf("%.9g\n",d.position(i*.05f));
    }
}
