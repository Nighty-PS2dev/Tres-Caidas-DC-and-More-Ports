#pragma once
namespace sight {
typedef float Four __attribute__((vector_size(16)));
typedef int Mask __attribute__((vector_size(16)));
struct Row {Four x,y,z;};
struct Plane {float x,y,z,w;};
struct __attribute__((aligned(128))) Job {
    Plane plane[6];
    unsigned source,rows,reserved[6];
};
static_assert(sizeof(Job)==128 && sizeof(Row)==48,"sight DMA");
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
