#include "sight.h"
#include <cstdio>
int main(){
    sight::Job j={};
    sight::Row r={};
    auto &m=j.motion;
    for(unsigned i=0;i<10000;i++){
        int k=i%4;
        float x,z,speed,phase,size,angle,wave;
        if(scanf("%f%f%f%f%f%f%f%f%f",&m.time,&m.hype,&x,&z,&speed,&phase,&size,&angle,&wave)!=9)return 1;
        for(auto &v:m.rip)for(float &a:v)if(scanf("%f",&a)!=1)return 2;
        r.x[k]=x;r.z[k]=z;r.speed[k]=speed;r.phase[k]=phase;
        r.size[k]=size;r.angle[k]=angle;r.wave[k]=wave;
        printf("%.9g\n",sight::animate(j,r)[k]);
    }
}
