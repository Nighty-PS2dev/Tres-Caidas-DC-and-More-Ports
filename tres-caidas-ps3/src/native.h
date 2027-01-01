#pragma once
#include "render.h"
#include <vector>
namespace native {
struct Vertex {V3 p,n,rgb;};
struct Puppet {V3 p;float arm;V3 normal;float accent;};
struct Seat {float x,y,z,fog,speed,phase,size,tone,angle,wave,cs,sn,r,g,b,pad;};
struct Show {float clock[4],ripple[3][4],palette[3][4];};
static_assert(sizeof(Vertex)==36 && sizeof(Puppet)==32 && sizeof(Seat)==64 && sizeof(Show)==112,"RSX ABI");
template<class Emit> void triangles(const Mesh &m,Emit emit){
    auto point=[&](int i){const MVert &v=m.v[i];return v3(v.x,v.y,v.z);};
    for(int j=0;j<m.nf;j++){
        const MFace &f=m.f[j];
        int idx[]={f.i0,f.i1,f.n==4?f.i3:f.i2,f.i1,f.i2,f.i3};
        V3 a=point(f.i0);
        V3 n=v3_norm(v3_cross(v3_sub(point(f.i1),a),v3_sub(point(f.i2),a)));
        for(int k=0;k<(f.n==4?6:3);k++)emit(point(idx[k]),n,f.rgb);
    }
}
inline V3 rgb(unsigned c){return v3(((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f);}
inline void pack(std::vector<Vertex> &out,const Mesh &m){
    triangles(m,[&](V3 p,V3 n,unsigned c){out.push_back({p,n,rgb(c)});});
}
inline void puppet(std::vector<Puppet> &out,Part *parts,const Mat4 *limbs){
    for(int i=0;i<4;i++){
        Mat4 transform=i<2?parts[i].local:limbs[i-2];
        if(i>=2)transform.m[7]=1.35f+.425f*__builtin_cosf(.25f);
        triangles(*parts[i].mesh,[&](V3 p,V3 n,unsigned){
            V3 a,b;float w;
            mat4_point(&transform,p.x,p.y,p.z,&a.x,&a.y,&a.z,&w);
            mat4_dir(&transform,n,&b);
            out.push_back({a,i>=2?1.f:0.f,b,i?.4f:0.f});
        });
    }
}
bool rigid(Mesh &m,const Mat4 &world,unsigned tint,Part *group=nullptr,int count=0);
bool audience(int map,const std::vector<Puppet>&,const std::vector<Seat>&,const Show&);
}
