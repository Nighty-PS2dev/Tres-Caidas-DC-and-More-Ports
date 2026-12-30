#include "compat.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern const Mat4 &r_projection_view();
extern void r_clear_depth();
namespace {
using Pixel=uint32_t;
struct Bone {uint32_t count; V3 bind;};
struct Source {uint32_t vertices,indices; Bone joint[19];};
struct Vertex {V3 p,n,color;};
struct Dress {float mask[4],uv[4];};
struct Projected {float x,y,z;Pixel color;};
struct Model {
    Source *source;
    Vertex *vertices;
    uint16_t *indices;
    Dress *dress;
    Pixel *colors;
    int skin;
    unsigned first[20];
};
static Model models[6];
static Projected screen[32768];
static Pixel *stage,*names,*patterns;
static Pixel paper[960*720];
static int lastStar=-2;

static void *readFile(const char *name,size_t size){
    char path[128];
    snprintf(path,sizeof(path),"/dev_hdd0/game/TCPS30001/USRDIR/%s",name);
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
                Pixel pat=patterns[skin*65536+y*256+x];
                rgb=blend_pixel(rgb,pat,pat>>24);
            }
        }
        m.colors[i]=rgb;
    }
}
static V3 localDir(const Mat4 &m,V3 d){
    const float *a=m.m;
    return v3_norm(v3(a[0]*d.x+a[4]*d.y+a[8]*d.z,a[1]*d.x+a[5]*d.y+a[9]*d.z,a[2]*d.x+a[6]*d.y+a[10]*d.z));
}
}

bool compat_init(){
    stage=(Pixel*)readFile("lobby.argb",960*720*4);
    names=(Pixel*)readFile("stars.argb",6*320*144*4);
    patterns=(Pixel*)readFile("patterns.argb",9*256*256*4);
    auto data=(unsigned char*)readFile("roster.bin",7721304);
    auto uv=(Dress*)readFile("dress.bin",5260864);
    if(!stage || !names || !patterns || !data || !uv)return false;
    auto end=data+7721304;
    auto uvEnd=uv+5260864/sizeof(Dress);
    for(Model &m:models){
        if(end-data<(int)sizeof(Source))return false;
        m.source=(Source*)data;
        data+=sizeof(Source);
        unsigned n=m.source->vertices,count=m.source->indices;
        if(n>32768 || count>300000 || uvEnd-uv<n ||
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
    return data==end && uv==uvEnd;
}

void compat_begin(int star){
    if(star!=lastStar){
        memcpy(paper,stage,sizeof(paper));
        if(star>=0)for(int y=0;y<144;y++)for(int x=0;x<320;x++){
            Pixel c=names[(star*144+y)*320+x];
            Pixel &p=paper[(80+y)*960+640+x];
            p=blend_pixel(p,c,c>>24);
        }
        lastStar=star;
    }
    r_clear_depth();
    memset(r_fb(),0,640*480*4);
}

int compat_draw(const Fighter &f,float ghost,float rim,V3 eye){
    Model &m=models[f.idx];
    dress(m,f.skin);
    const uint16_t *index=m.indices;
    unsigned shade=unsigned(ghost*150);
    for(int j=0;j<19;j++){
        const Bone &b=m.source->joint[j];
        if(!b.count)continue;
        const Mat4 &world=f.nodes[boneNode[j]].world;
        V3 light=localDir(world,v3(5,19,11.5f));
        V3 view=localDir(world,v3_sub(eye,v3(world.m[3],world.m[7],world.m[11])));
        Mat4 clip;
        mat4_mul(&clip,&r_projection_view(),&world);
        const float *a=clip.m;
        for(unsigned i=m.first[j];i<m.first[j+1];i++){
            const Vertex &v=m.vertices[i];
            Projected &s=screen[i];
            float x=v.p.x,y=v.p.y,z=v.p.z;
            float w=a[12]*x+a[13]*y+a[14]*z+a[15];
            if(w<.12f){s.z=0;continue;}
            float inv=1/w;
            s.x=320+320*(a[0]*x+a[1]*y+a[2]*z+a[3])*inv;
            s.y=240-240*(a[4]*x+a[5]*y+a[6]*z+a[7])*inv;
            s.z=64*inv;
            float l=clampf(v3_dot(v.n,light),0,1),facing=v3_dot(v.n,view);
            unsigned k=unsigned(157+98*l);
            Pixel c=m.colors[i];
            c=0xff000000|((((c&0xff00ff)*k)>>8)&0xff00ff)|((((c&0xff00)*k)>>8)&0xff00);
            if(shade)c=blend_pixel(c,0xff2a0a2c,shade);
            if(facing<.5f && rim>0)c=blend_pixel(c,0xffffedc0,unsigned(rim*230*clampf((.5f-facing)*5.55f,0,1)));
            s.color=c;
        }
        for(unsigned i=0;i<b.count;i+=3,index+=3){
            const Projected &p=screen[index[0]],&q=screen[index[1]],&r=screen[index[2]];
            if(!p.z || !q.z || !r.z)continue;
            if((q.x-p.x)*(r.y-p.y)>=(r.x-p.x)*(q.y-p.y))continue;
            if(int(p.y+.5f)==int(q.y+.5f) && int(q.y+.5f)==int(r.y+.5f))continue;
            r_rast_tri(p.x,p.y,p.z,p.color,q.x,q.y,q.z,q.color,r.x,r.y,r.z,r.color,0);
        }
    }
    return m.source->indices/3;
}

void compat_present(Pixel *out,bool lobby){
    const Pixel *src=r_fb();
    for(int y=0;y<720;y++){
        int row=(y*2/3)*640;
        for(int x=0;x<960;x++){
            int i=row+x*2/3;
            Pixel c=src[i];
            if(lobby && !c){
                bool edge=(i>=640 && src[i-640]) || (i<640*479 && src[i+640]) ||
                          (i>0 && src[i-1]) || (i<640*480-1 && src[i+1]);
                c=edge?0xff1d0b1f:paper[y*960+x];
            }
            out[y*960+x]=c;
        }
    }
}
