#include "roster.h"
namespace roster {
Model models[6];
Pixel *stage,*names,*patterns;
Pixel paper[960*720];
int lastStar=-2;
}
using namespace roster;
namespace {
static Projected screen[32768];
static V3 localDir(const Mat4 &m,V3 d){
    const float *a=m.m;
    return v3_norm(v3(a[0]*d.x+a[4]*d.y+a[8]*d.z,a[1]*d.x+a[5]*d.y+a[9]*d.z,a[2]*d.x+a[6]*d.y+a[10]*d.z));
}
}

bool compat_init(){return loadRoster();}
void compat_begin(int star){
    composeStage(star);
    r_clear_depth();
    memset(r_fb(),0,640*480*4);
}

int compat_draw(const Fighter &f,float ghost,float rim,V3 eye){
    if(unsigned(f.idx)>=6 || unsigned(f.skin)>=11)return 0;
    Model &m=models[f.idx];
    dress(m,f.skin);
    bool far=m.lod && v3_len(v3_sub(eye,f.nodes[N_ROOT].pos))>10 && (ghost>.5f || rim==0);
    const uint16_t *index=far?m.lod:m.indices;
    unsigned count=far?m.lowCount:m.source->indices;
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
            if(facing<.5f && rim>0)c=blend_pixel(c,0xffffedc0,unsigned(rim*74*clampf((.5f-facing)*5.55f,0,1)));
            s.color=c;
        }
    }
    for(unsigned i=0;i<count;i+=3,index+=3){
        const Projected &p=screen[index[0]],&q=screen[index[1]],&r=screen[index[2]];
        if(!p.z || !q.z || !r.z)continue;
        if((q.x-p.x)*(r.y-p.y)>=(r.x-p.x)*(q.y-p.y))continue;
        // No pixel center in this interval. Match the rasterizer's half-open spans.
        if(ceilf(p.y-.5f)==ceilf(q.y-.5f) && ceilf(q.y-.5f)==ceilf(r.y-.5f))continue;
        r_rast_tri(p.x,p.y,p.z,p.color,q.x,q.y,q.z,q.color,r.x,r.y,r.z,r.color,0);
    }
    return count/3;
}

// Same 4:3 safe area as RSX. Sample both layers directly without an
// intermediate expanded frame or a second pass over the output.
void compat_safe(Pixel *out,bool lobby){
    static int ix[912],bx[912];
    static bool ready=false;
    if(!ready){
        for(int x=0;x<912;x++){
            ix[x]=(2*x+1)*640/1824;
            bx[x]=(2*x+1)*960/1824;
        }
        ready=true;
    }
    for(int y=0;y<684;y++){
        int sy=(2*y+1)*480/1368;
        // In gameplay 204 scanlines repeat. Lobby paper has its own sampling grid.
        if(!lobby && y && sy==(2*y-1)*480/1368){
            memcpy(out,out-912,912*sizeof(Pixel));
            out+=912;
            continue;
        }
        const Pixel *row=r_fb()+640*sy,*bg=paper+960*((2*y+1)*720/1368);
        for(int x=0;x<912;x++){
            int i=ix[x];
            Pixel c=row[i];
            if(lobby && !c){
                bool edge=(i && row[i-1]) || (i<639 && row[i+1]) ||
                          (sy && row[i-640]) || (sy<479 && row[i+640]);
                c=edge?0xff1d0b1f:bg[bx[x]];
            }
            *out++=c;
        }
    }
}
