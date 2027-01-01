#pragma once
#include <math.h>
namespace sight {
typedef float Four __attribute__((vector_size(16)));
typedef int Mask __attribute__((vector_size(16)));
struct Row {Four x,y,z,speed,phase,size,angle,wave;};
struct Plane {float x,y,z,w;};
struct Motion {float time,hype;float rip[3][3];};
struct __attribute__((aligned(128))) Job {
    Plane plane[6];
    unsigned source,rows;
    Motion motion;
};
static_assert(sizeof(Job)==256 && sizeof(Row)==128,"sight DMA");
inline Four repeat(float x){Four f={x,x,x,x};return f;}
inline Mask test(const Job &job,const Row &r){
    Mask outside={0,0,0,0};
    for(int i=0;i<6;i++){
        const Plane &p=job.plane[i];
        Four d=r.x*repeat(p.x)+r.y*repeat(p.y)+r.z*repeat(p.z)+repeat(p.w);
        outside|=d<repeat(0);
    }
    return ~outside;
}
// Pv in scenarios.js. Negative results are invisible, zero is a valid pose.
inline Four animate(const Job &job,const Row &r){
    Mask mask=test(job,r);
    Four result={-1,-1,-1,-1};
    const Motion &m=job.motion;
    for(int k=0;k<4;k++){
        if(!mask[k])continue;
        float jump=fabsf(sinf(m.time*r.speed[k]+r.phase[k]))*(.1f+m.hype*(.5f+r.size[k]));
        float w=sinf(r.angle[k]+1.1f*m.time);
        if(w>0){
            float a=w*w,b=a*a;
            jump+=a*b*b*b*r.wave[k];
        }
        for(int i=0;i<3;i++){
            const float *p=m.rip[i];
            float t=m.time-p[2];
            if(p[2]<=-10 || t<=0 || t>=5)continue;
            float x=r.x[k]-p[0],z=r.z[k]-p[1];
            float d=sqrtf(x*x+z*z)-11*t;
            jump+=2.6f*expf(-.22f*d*d-1.1f*t);
        }
        result[k]=jump;
    }
    // Tighten the upper bound after evaluating the actual displacement.
    for(int i=0;i<6;i++){
        const Plane &p=job.plane[i];
        if(p.y<=0)continue;
        Four d=r.x*repeat(p.x)+(r.y+result)*repeat(p.y)+r.z*repeat(p.z)+repeat(p.w-10.8f*p.y);
        for(int k=0;k<4;k++)if(d[k]<0)result[k]=-1;
    }
    return result;
}
inline void planes(Job &job,const float *vp){
    // Inflate each plane by the support of the entire animation envelope.
    // 3 x 2.6 ripple + .9 wave + 1.6 jump + 2.7 x 1.16 < 14.
    for(int i=0;i<6;i++){
        const float *a=vp+4*(i/2),*w=vp+12;
        float s=(i&1)?-1.f:1.f;
        Plane &p=job.plane[i];
        p={w[0]+s*a[0],w[1]+s*a[1],w[2]+s*a[2],w[3]+s*a[3]};
        p.w+=.01f+1.5f*(__builtin_fabsf(p.x)+__builtin_fabsf(p.z))+
             (p.y>0?14.f:-.5f)*p.y;
    }
}
}
