#include "arena.h"
#include <string.h>
#include <math.h>

/* normales de cuerda (port de ca[]) */
static const float CA[3][2] = {
    {  0.0f, -1.0f },
    {  0.8660254038f,  0.5f },
    { -0.8660254038f,  0.5f }
};
#define US 8.35f
#define GL (US / 1.732050808f)
#define HALF (GL-.1f)
#define SEG_LEN (2*HALF/A_SEGS)
static const uint32_t colors[]={0xd8202f,0xf6ead0,0xffc213};

void arena_build(Arena *a){
    memset(a,0,sizeof(*a));
    auto part=[&](int node,Mesh *mesh,V3 pos,float yaw){
        Part &p=a->parts[a->nparts++];
        p.mesh=mesh;p.node=node;p.tint=0xffffff;
        mat4_compose(&p.local,pos,v3(0,yaw,0),v3(1,1,1));
    };
    rig_init(a->nodes,-1,v3(0,0,0));
    Mesh *floor=mesh_new();
    mesh_box(floor,18,.2f,18,0x120816);
    part(0,floor,v3(0,-9.6f,0),0);
    Mesh *post=mesh_new(),*cap=mesh_new(),*pad[3],*tube[3];
    mesh_taper(post,.15f,.19f,1.95f,10,0x0c6f7c,0,0);
    mesh_uv_sphere(cap,.24f,12,8,0xffc213);
    for(int i=0;i<3;i++){
        pad[i]=mesh_new();tube[i]=mesh_new();
        mesh_box(pad[i],.34f,.24f,.3f,colors[i]);
        mesh_taper(tube[i],.075f,.075f,SEG_LEN,7,colors[i],0,0);
    }
    for(int i=0;i<6;i++){
        float x=CA[i/2][0],z=CA[i/2][1],t=(i%2?1:-1)*HALF;
        rig_init(a->nodes+i+1,-1,v3(x*US-z*t,0,z*US+x*t));
        part(i+1,post,v3(0,1.695f,0),0);
        part(i+1,cap,v3(0,1.75f,0),0);
        for(int j=0;j<3;j++)part(i+1,pad[j],v3(-x*.12f,.42f*(1+j),-z*.12f),atan2f(-x,-z));
    }
    Mesh *totem = mesh_new();
    mesh_taper(totem, 0.17f, 0.22f, 2.3f, 8, 0x2a1030, 0, 0);
    Mesh *lamp = mesh_new();
    mesh_uv_sphere(lamp, 0.26f, 6, 4, 0xffd9a0);
    for (int k = 0; k < 6; k++) {
        float ang = (float)k * (float)M_PI / 3.0f;
        float px = cosf(ang) * 11.8f, pz = sinf(ang) * 11.8f;
        int nid = 7+k;
        rig_init(&a->nodes[nid], -1, v3(px, 0, pz));
        a->parts[a->nparts].mesh = totem; a->parts[a->nparts].node = nid;
        a->parts[a->nparts].tint = 0xffffff;
        mat4_compose(&a->parts[a->nparts++].local, v3(0, 2.3f, 0), v3(0, 0, 0), v3(1, 1, 1));
        a->parts[a->nparts].mesh = lamp; a->parts[a->nparts].node = nid;
        a->parts[a->nparts].tint = 0xffffff;
        mat4_compose(&a->parts[a->nparts++].local, v3(0, 2.42f, 0), v3(0, 0, 0), v3(1, 1, 1));
    }


    for(int r=0;r<A_ROPES;r++)
        for(int k=0;k<A_SEGS;k++)part(0,tube[r%3],v3(0,0,0),0);
    rig_update(a->nodes,A_NODE_COUNT);
    arena_update(a,0);
}

// scenarios.Dv. Cache the shader envelope at contact, shared by three heights.
void arena_rope_impact(Arena *a,int side,float x,float z,float nx,float nz,float speed){
    RopeWave &v=a->waves[side];
    v.age=0;
    v.amplitude=fminf(1.5f,.35f+.06f*speed);
    v.contact=(-x*nz+z*nx)/GL;
    float c=clampf(v.contact,-.85f,.85f);
    for(int k=0;k<A_RP;k++){
        float u=2.f*k/A_SEGS-1;
        v.weight[k]=sinf((u<c?(u+1)/(c+1):(1-u)/(1-c))*1.5708f);
    }
}
void arena_update(Arena *a,float dt,bool warning,float time){
    float decay=expf(-3.6f*dt);
    for(int side=0;side<3;side++){
        RopeWave &v=a->waves[side];
        float x=CA[side][0],z=CA[side][1];
        v.age+=dt;v.amplitude*=decay;
        if(warning && !v.weight[A_SEGS/2]){
            for(int k=0;k<A_RP;k++)v.weight[k]=sinf((1-fabsf(2.f*k/A_SEGS-1))*1.5708f);
        }
        float d=v.amplitude*cosf(24*v.age)+(warning?.05f*sinf(60*time+side):0);
        for(int k=0;k<A_SEGS;k++){
            float t=k*SEG_LEN-HALF,r=US+d*v.weight[k];
            float slope=d*(v.weight[k+1]-v.weight[k])/SEG_LEN;
            for(int j=0;j<3;j++){
                Part &p=a->parts[a->nparts-A_ROPES*A_SEGS+(side*3+j)*A_SEGS+k];
                // Shear the cylinder along -Y. Both adjoining rings share every vertex.
                p.local=Mat4{{0,z-x*slope,-x,x*r-z*t, 1,0,0,.42f*(1+j),
                               0,-x-z*slope,-z,z*r+x*t, 0,0,0,1}};
            }
        }
    }
}
