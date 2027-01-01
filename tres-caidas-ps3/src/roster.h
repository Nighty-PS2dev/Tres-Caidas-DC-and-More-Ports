#pragma once
#include "compat.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern const Mat4 &r_projection_view();
extern void r_clear_depth();
extern const unsigned char season[];
namespace roster {
using Pixel=uint32_t;
struct Bone {uint32_t count; V3 bind;};
struct Source {uint32_t vertices,indices; Bone joint[19];};
struct Vertex {V3 p,n,color;};
struct Dress {float mask[4],uv[4];};
struct Projected {float x,y,z;unsigned edges;};
struct Model {
    Source *source;
    Vertex *vertices;
    uint16_t *indices;
    uint16_t *lod;
    unsigned lowCount;
    Dress *dress;
    Pixel *colors;
    int skin;
    unsigned first[20];
};
extern Model models[6];
// Indices are absolute in the sorted vertex stream. Empty bones are valid.
struct BoneRanges {
    unsigned first[20];
    bool split(const Model &m,const uint16_t *indices,unsigned count){
        unsigned cursor=0;
        for(int j=0;j<19;j++){
            first[j]=cursor;
            while(cursor<count && indices[cursor]<m.first[j+1]){
                if(count-cursor<3)return false;
                for(int k=0;k<3;k++){
                    unsigned i=indices[cursor++];
                    if(i<m.first[j] || i>=m.first[j+1])return false;
                }
            }
        }
        first[19]=cursor;
        return cursor==count;
    }
};
struct WorldVertex { V3 p,n; };
struct PoseCache {
    const Model *model;
    float rows[19][12];
};
inline unsigned skinWorld(const Model &m,const Fighter &f,WorldVertex *out,PoseCache &cache){
    unsigned changed=0;
    for(int j=0;j<19;j++){
        const float *a=f.nodes[boneNode[j]].world.m;
        if(cache.model==&m && !memcmp(a,cache.rows[j],48))continue;
        memcpy(cache.rows[j],a,48);
        changed+=m.first[j+1]-m.first[j];
        unsigned i=m.first[j], end=m.first[j+1];
#if defined(__ALTIVEC__) || defined(TEST_SIMD)
        // Four independent vertices per VMX vector. Keep the 24-byte RSX layout.
        typedef float Quad __attribute__((vector_size(16)));
        const Vertex *v=m.vertices;
        for(;i+4<=end;i+=4){
            auto transform=[&](V3 Vertex::*field, bool point){
                Quad x={(v[i].*field).x,(v[i+1].*field).x,(v[i+2].*field).x,(v[i+3].*field).x};
                Quad y={(v[i].*field).y,(v[i+1].*field).y,(v[i+2].*field).y,(v[i+3].*field).y};
                Quad z={(v[i].*field).z,(v[i+1].*field).z,(v[i+2].*field).z,(v[i+3].*field).z};
                auto dot=[&](const float *r)->Quad{
                    Quad q=x*r[0]+y*r[1]+z*r[2];
                    return point?q+r[3]:q;
                };
                Quad u=dot(a), w=dot(a+4), h=dot(a+8);
                for(int k=0;k<4;k++){
                    V3 &dst=point?out[i+k].p:out[i+k].n;
                    dst=v3(u[k],w[k],h[k]);
                }
            };
            transform(&Vertex::p,true);
            transform(&Vertex::n,false);
        }
#endif
        for(;i<end;i++){
            const V3 &p=m.vertices[i].p,&n=m.vertices[i].n;
            out[i].p=v3(a[0]*p.x+a[1]*p.y+a[2]*p.z+a[3],
                        a[4]*p.x+a[5]*p.y+a[6]*p.z+a[7],
                        a[8]*p.x+a[9]*p.y+a[10]*p.z+a[11]);
            out[i].n=v3(a[0]*n.x+a[1]*n.y+a[2]*n.z,
                        a[4]*n.x+a[5]*n.y+a[6]*n.z,
                        a[8]*n.x+a[9]*n.y+a[10]*n.z);
        }
    }
    cache.model=&m;
    return changed;
}

extern Pixel *stage,*shopStage,*shopDetailStage,*names,*patterns;
extern Pixel paper[960*720];
extern int lastStar;

static void *readFile(const char *name,size_t size){
    char path[128];
#ifdef __PS3__
    snprintf(path,sizeof(path),"/dev_hdd0/game/TCPS30001/USRDIR/%s",name);
#else
    snprintf(path,sizeof(path),"build/fixtures/%s",name);
#endif
    FILE *fp=fopen(path,"rb");
    if(!fp)return nullptr;
    void *p=malloc(size);
    bool ok=p && fread(p,1,size,fp)==size;
    fclose(fp);
    if(!ok){ free(p);return nullptr; }
    return p;
}
static unsigned srgb(float x){
    float c=x<=.0031308f?12.92f*x:1.055f*powf(x,1/2.4f)-.055f;
    return unsigned(clampf(c,0,1)*255+.5f);
}
static void dress(Model &m,int skin){
    if(m.skin==skin)return;
    m.skin=skin;
    for(unsigned i=0;i<m.source->vertices;i++){
        const V3 &c=m.vertices[i].color;
        const Dress &d=m.dress[i];
        Pixel rgb=0xff000000|(srgb(c.x)<<16)|(srgb(c.y)<<8)|srgb(c.z);
        if(skin){
            for(int k=0;k<3;k++)if(d.mask[k])rgb=0xff000000|SKIN_C[skin][k];
            if(d.mask[0] || (d.mask[3] && SKIN_FULL[skin])){
                rgb=0xff000000|SKIN_C[skin][0];
                int j=(skin==3||skin==6)?2:0;
                int x=int(floorf(d.uv[j]*256))&255,y=int(floorf(d.uv[j+1]*256))&255;
                Pixel pat=0;
                if(skin<9)pat=patterns[skin*65536+y*256+x];
#ifdef __PS3__
                else memcpy(&pat,season+4*((skin-9)*65536+y*256+x),4);
#endif
                rgb=blend_pixel(rgb,pat,pat>>24);
            }
        }
        m.colors[i]=rgb;
    }
}
static inline bool loadRoster(){
    stage=(Pixel*)readFile("lobby.argb",960*720*4);
    shopStage=(Pixel*)readFile("shop-lobby.argb",960*720*4);
    shopDetailStage=(Pixel*)readFile("shop-detail.argb",640*480*4);
    names=(Pixel*)readFile("stars.argb",6*320*144*4);
    patterns=(Pixel*)readFile("patterns.argb",9*256*256*4);
    auto data=(unsigned char*)readFile("roster.bin",7721304);
    auto uv=(Dress*)readFile("dress.bin",5260864);
    if(!stage || !shopStage || !shopDetailStage || !names || !patterns || !data || !uv)return false;
    auto end=data+7721304;
    auto uvEnd=uv+5260864/sizeof(Dress);
    for(Model &m:models){
        if(end-data<(int)sizeof(Source))return false;
        m.source=(Source*)data;
        data+=sizeof(Source);
        unsigned n=m.source->vertices,count=m.source->indices;
        if(!n || !count || count%3 || n>32768 || count>300000 || uvEnd-uv<n ||
           size_t(end-data)<n*sizeof(Vertex)+((count*2+3)&~3u))return false;
        m.vertices=(Vertex*)data;
        m.dress=uv;uv+=n;
        data+=n*sizeof(Vertex);
        m.indices=(uint16_t*)data;
        data+=(count*2+3)&~3u;
        m.colors=(Pixel*)malloc(n*sizeof(Pixel));
        if(!m.colors)return false;
        m.skin=-1;
        // Three.js uses a single bone with unit weight per vertex.
        // Sort once by bone, retaining every triangle and its winding.
        Vertex *sorted=(Vertex*)malloc(sizeof(Vertex)*n);
        Dress *fabric=(Dress*)malloc(sizeof(Dress)*n);
        int *map=(int*)malloc(n*sizeof(int));
        if(!sorted || !fabric || !map)return false;
        std::fill_n(map,n,-1);
        unsigned w=0,idx=0;
        for(int j=0;j<19;j++){
            const Bone &b=m.source->joint[j];
            if(b.count%3 || b.count>count-idx)return false;
            m.first[j]=w;
            for(unsigned k=0;k<b.count;k++,idx++){
                unsigned old=m.indices[idx];
                if(old>=n)return false;
                if(map[old]<0){
                    sorted[w]=m.vertices[old];
                    sorted[w].p=v3_sub(sorted[w].p,b.bind);
                    fabric[w]=m.dress[old];
                    map[old]=w++;
                }
                if(unsigned(map[old])<m.first[j])return false;
                m.indices[idx]=map[old];
            }
        }
        m.first[19]=w;
        if(idx!=count || w!=n)return false;
        memcpy(m.vertices,sorted,n*sizeof(Vertex));
        memcpy(m.dress,fabric,n*sizeof(Dress));
        free(map);free(sorted);free(fabric);
        dress(m,0);
    }
    if(data!=end || uv!=uvEnd)return false;
    const size_t size=1587276;
    auto lod=(unsigned char*)readFile("lod.bin",size);
    if(!lod)return true; // Full geometry also works without the optional LOD.
    size_t off=0;
    for(Model &m:models){
        if(off+4>size)return false;
        memcpy(&m.lowCount,lod+off,4);off+=4;
        unsigned count=m.lowCount;
        if(!count || count%3 || count>m.source->indices || off+2*count>size)return false;
        m.lod=(uint16_t*)(lod+off);
        for(unsigned i=0;i<count;i++)if(m.lod[i]>=m.source->vertices)return false;
        off+=(2*count+3)&~3u;
    }
    return off==size;
}

static inline void composeStage(int star){
    if(star!=lastStar){
        memcpy(paper,star==-3?shopStage:stage,sizeof(paper));
        if(star>=0)for(int y=0;y<144;y++)for(int x=0;x<320;x++){
            Pixel c=names[(star*144+y)*320+x];
            Pixel &p=paper[(80+y)*960+640+x];
            p=blend_pixel(p,c,c>>24);
        }
        // Contact shadows anchored to the exported podium tops.
        const int cx[]={303,480,680},cy[]={519,500,500};
        for(int j=0;j<3;j++)for(int y=-10;y<=10;y++)for(int x=-74;x<=74;x++){
            float a=1-x*x/5476.f-y*y/100.f;
            if(a>0){
                Pixel &dst=paper[(cy[j]+y)*960+cx[j]+x];
                dst=blend_pixel(dst,0xff240c25,unsigned(135*a));
            }
        }
        lastStar=star;
    }
}
}
