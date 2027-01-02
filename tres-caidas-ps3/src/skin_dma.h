#pragma once
namespace skin {
struct Point {float x,y,z;unsigned bone;};
struct Screen {float x,y,z;unsigned edges;};
struct __attribute__((aligned(128))) Job {
    float clip[19][16];
    unsigned source,count;
};
static_assert(sizeof(Job)==1280 && sizeof(Point)==16 && sizeof(Screen)==16,"projection ABI");
inline unsigned edge(float x,unsigned limit){
    float v=x-.5f;
    if(v<=0)return 0;
    if(v>=limit)return limit;
    unsigned i=unsigned(v);
    return i+(v>i);
}
inline Screen project(const Point &v,const float *a){
    typedef float Quad __attribute__((vector_size(16)));
    Quad x={a[0],a[4],a[8],a[12]},y={a[1],a[5],a[9],a[13]};
    Quad z={a[2],a[6],a[10],a[14]},t={a[3],a[7],a[11],a[15]};
    Quad c=x*v.x+y*v.y+z*v.z+t;
    if(!(c[3]>=.12f && c[3]<=60))return Screen{};
    float inv=1.f/c[3],sx=320+320*c[0]*inv,sy=240-240*c[1]*inv;
    return Screen{sx,sy,64*inv,(edge(sy,480)<<16)|edge(sx,640)};
}
}
