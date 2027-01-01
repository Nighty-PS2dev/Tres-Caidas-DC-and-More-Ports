#include "presentation.h"
#include "fighter.h"
#include <cstdio>
#include <cassert>
#include <cstdlib>
#include <initializer_list>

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
    // Supply the same random stream to the original face controller.
    srand(113);
    for(int j=0;j<512;j++)printf("%.9g ",float(rand())/RAND_MAX);
    puts("");
    srand(113);
    for(int i=0;i<6;i++){
        Fighter f;
        fighter_build(&f,i);
        for(int k=0;k<12*12*2;k++){
            int j=(k&1)?(k/2)%12:k/24;
            Sim s={};
            s.scale=1.25f;s.inv=.55f;s.yaw=j*.62f;
            s.vx=3;s.vz=4;s.vy=j==9?-3:3;
            s.grounded=j==0;
            if(j==1)s.dashT=.1f;
            if(j==2)s.slam=1;
            if(j==3)s.stun=.2f;
            if(j==4)s.flat=.08f;
            if(j==5)s.out=1;
            if(j==6)s.power=Power::Silla;
            if(j==7)s.knock=.06f;
            if(j==10)s.y=-.7f;
            if(j==11)s.flat=.18f;
            fighter_animate(&f,&s,k%3?.015625f:.0390625f);
            printf("%.9g",f.t);
            for(float a:f.cur)printf(" %.9g",a);
            for(float a:{f.hipCur,f.sq,f.yaw,f.nodes[N_ROOT].scl.y,f.blinkT,f.blinkV,
                f.nodes[N_EYEL].scl.y,f.nodes[N_EYER].scl.y,f.nodes[N_BROW].rot.x,
                f.nodes[N_JAW].scl.y,f.nodes[N_TAIL].rot.z})printf(" %.9g",a);
            puts("");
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
