#include "roster.h"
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
