#include "native.h"
#include "render.h"
#include <vector>
#include <cmath>
#ifdef __PS3__
#include "sight.h"
extern bool sight_submit(const sight::Row*,unsigned,const float*,const sight::Motion&);
extern const unsigned *sight_collect(unsigned);
#endif

// scenarios.Av and Pv. Keep a private visual seed independent of Si and audio.
namespace {
struct Fan { V3 base; float angle,dist,speed,phase,size,tone; Mat4 basis; unsigned body,head; };
struct Ripple {float x,z,t;};
std::vector<Fan> seats;
Ripple waves[3];
int current=-1,nextWave;
unsigned seed;
float random01(){
    seed=1664525u*seed+1013904223u;
    return (seed>>8)*(1.f/16777216);
}
const unsigned palette[][6]={
    {0xff7417,0x3a0b33,0x8c1150,0xc01a55,0x5b0f45,0xff9a2a},
    {0xffb08a,0x0b4a4a,0x0f6b5c,0xe0447c,0x12555f,0xffd27a},
    {0xb3202c,0x1d0716,0x3d0c22,0x5f1326,0x2a0a1e,0xff7a2a},
    {0xd5f1fc,0x1c3f7a,0x2f62a8,0xd8433f,0x274d8f,0xffffff},
    {0x4a35a0,0x8f8bc4,0xc9c6ea,0xf1efff,0xa9a5d8,0xffffff},
    {0xff8a70,0x2a1050,0x7a1f62,0xe0486a,0x46176a,0xffcf6b},
    {0x3a1a5c,0xff7a2a,0xffd24a,0xc23a7a,0x2a1048,0xf6ead0}
};
void populate(int map){
    static const float layout[][4]={{1.2f,1.72f,46,1},{29,2,46,1},{27,1.9f,48,1},
        {13,2.6f,44,.42f},{11,2.1f,44,.5f},{13,2.3f,40,.24f},{20,2.4f,46,.5f}};
    const float *p=layout[map];
    current=map;seed=map+1;seats.clear();
    int row=0;
    for(float d=p[0];d<p[2];d+=p[1],row++){
        int count=int(6.283f*d/1.8f);
        for(int k=0;k<count;k++){
            float a=(k+(row%2)*.5f)*6.2832f/count;
            float z=sinf(a)*d;
            if(z>=21 || random01()>=p[3])continue;
            float x=cosf(a)*d+(random01()-.5f)*.4f;
            z+=(random01()-.5f)*.4f;
            float y=map<3?-13.2f+fmaxf(0,d-13)*.36f:map==5?-13.1f:-13.f;
            seats.push_back({v3(x,y,z),atan2f(-x,-z),sqrtf(x*x+z*z),
                2.4f+random01()*2.2f,random01()*40,random01(),random01(),{},0,0});
            Fan &f=seats.back();
            float scale=.92f+f.size*.24f;
            mat4_compose(&f.basis,f.base,v3(0,f.angle,0),v3(scale,scale,scale));
            const unsigned *colors=palette[map];
            unsigned tone=colors[f.tone<.36f?1:f.tone<.62f?4:f.tone<.85f?2:3];
            float fog=clampf((f.dist-16)/30,0,1);
            f.body=blend_pixel(0xff000000|tone,colors[0],unsigned(255*fog*fog*(3-2*fog)));
            f.head=blend_pixel(f.body,colors[3],102);
        }
    }
}
}
void crowdMotion(float rip[][3]){
    for(int i=0;i<3;i++){
        rip[i][0]=waves[i].x;rip[i][1]=waves[i].z;rip[i][2]=waves[i].t;
    }
}
void crowdReset(){for(auto &w:waves)w.t=-99;}
void crowdRipple(float x,float z,float t){waves[nextWave++%3]={x,z,t};}
int drawCrowd(int map,float time,float hype){
    if(current!=map)populate(map);
    static Part parts[4]={};
    if(!parts[0].mesh){
        for(auto &p:parts)p.mesh=mesh_new();
        mesh_taper(parts[0].mesh,.5f,.34f,1.1f,6,0xffffff,0,0);
        mesh_uv_sphere(parts[1].mesh,.36f,6,5,0xffffff);
        for(int i=2;i<4;i++)mesh_taper(parts[i].mesh,.13f,.1f,.85f,4,0xffffff,0,0);
        mat4_compose(&parts[0].local,v3(0,1.1f,0),{},v3(1,1,1));
        mat4_compose(&parts[1].local,v3(0,1.42f,0),{},v3(1,1,1));
    }
    static Mat4 limbs[2][2];
    static bool ready;
    if(!ready){
        for(int ears=0;ears<2;ears++)for(int side=0;side<2;side++){
            float sign=side?1:-1;
            mat4_compose(&limbs[ears][side],v3(sign*(.5f+.425f*sinf(.25f))*(ears?.42f:1.f),0,0),
                         v3(0,0,-sign*.25f),v3(1,1,1));
        }
        ready=true;
    }
#if (defined(__PS3__) && !defined(RSX_COMPAT)) || defined(TEST_NATIVE)
    if(r_native()){
        static std::vector<native::Puppet> model;
        static std::vector<native::Seat> records[7];
        auto &data=records[map];
        if(model.empty())native::puppet(model,parts,limbs[0]);
        auto linear=[](unsigned c){
            auto decode=[](float v){return v<=.04045f?v/12.92f:powf((v+.055f)/1.055f,2.4f);};
            V3 v=native::rgb(c);
            return v3(decode(v.x),decode(v.y),decode(v.z));
        };
        if(data.empty())for(const Fan &f:seats){
            V3 c=linear(palette[map][f.tone<.36f?1:f.tone<.62f?4:f.tone<.85f?2:3]);
            float t=clampf((f.dist-16)/30,0,1);
            data.push_back({f.base.x,f.base.y,f.base.z,.82f*t*t*(3-2*t),
                f.speed,f.phase,f.size,f.tone,f.angle,f.dist>=10?.9f:0.f,
                cosf(f.angle),sinf(f.angle),c.x,c.y,c.z,0});
        }
        native::Show show={{time,hype,map==4?1.f:0.f,0},{},{}};
        const int colors[]={3,0,5};
        for(int i=0;i<3;i++){
            const Ripple &r=waves[i];
            float *p=show.ripple[i];
            p[0]=r.x;p[1]=r.z;p[2]=r.t;
            p[3]=r.t>=0 && time>r.t && time-r.t<5?1.f:0.f;
            V3 v=linear(palette[map][colors[i]]);
            p=show.palette[i];p[0]=v.x;p[1]=v.y;p[2]=v.z;
        }
        if(native::audience(map,model,data,show))return seats.size();
    }
#endif
    r_depth_begin();
    const unsigned *jumps=nullptr;
#ifdef __PS3__
    // No planes here: keep the software camera tests and draw order.
    alignas(128) static sight::Row rows[512];
    static int packed=-1;
    bool submitted=false;
    unsigned count=(seats.size()+3)/4;
    if(count<=512){
        if(packed!=map){
            for(unsigned i=0;i<seats.size();i++){
                auto &r=rows[i/4];unsigned k=i%4;
                const Fan &f=seats[i];
                r.x[k]=f.base.x;r.y[k]=f.base.y;r.z[k]=f.base.z;
                r.speed[k]=f.speed;r.phase[k]=f.phase;r.size[k]=f.size;
                r.angle[k]=f.angle;r.wave[k]=f.dist>=10?.9f:0.f;
            }
            packed=map;
        }
        sight::Motion motion={time,hype,{}};
        crowdMotion(motion.rip);
        for(auto &p:motion.rip)if(p[2]<0)p[2]=-99;
        submitted=sight_submit(rows,count,nullptr,motion);
    }
#endif
    // Do not touch depth while the SPU reads the opaque pass.
    struct Pose {const Fan *fan;float x,y,iz,jump;};
    static std::vector<Pose> visible;
    visible.clear();visible.reserve(seats.size());
    for(const Fan &f:seats){
        float x,y,iz;
        if(!r_project_ex(f.base.x,f.base.y+1.4f,f.base.z,&x,&y,&iz))continue;
        float margin=5000*iz;
        if(x<-margin||x>640+margin||y<-margin||y>480+margin)continue;
        visible.push_back({&f,x,y,iz,0});
    }
#ifdef __PS3__
    if(submitted)jumps=sight_collect(count);
#endif
    for(Pose &pose:visible){
        const Fan &f=*pose.fan;
        if(jumps){
            __builtin_memcpy(&pose.jump,jumps+(&f-seats.data()),4);
            continue;
        }
        float jump=fabsf(sinf(time*f.speed+f.phase))*(.1f+hype*(.5f+f.size));
        float wave=sinf(f.angle+1.1f*time);
        if(f.dist>=10 && wave>0){
            float a=wave*wave,b=a*a;
            jump+=a*b*b*b*.9f;
        }
        for(const auto &w:waves){
            float t=time-w.t;
            if(t<=0 || t>=5 || w.t<0)continue;
            float dx=f.base.x-w.x,dz=f.base.z-w.z;
            float d=sqrtf(dx*dx+dz*dz)-t*11;
            jump+=expf(-d*d*.22f-t*1.1f)*2.6f;
        }
        pose.jump=jump;
    }
    r_depth_collect();
    for(const Pose &p:visible){
        const Fan &f=*p.fan;
        float x=p.x,y=p.y,iz=p.iz,jump=p.jump;
        // Radius two encloses the arms, torso and lunar ears at maximum scale.
        if(!r_project_ex(f.base.x,f.base.y+jump+1.4f,f.base.z,&x,&y,&iz))continue;
        float nearW=1/iz-2;
        if(nearW>.12f && r_hidden(x,y,2*(790+fmaxf(fabsf(x-320),fabsf(y-240)))/nearW,64/nearW))continue;
        float scale=.92f+f.size*.24f;
        if(r_seat_hidden(v3(f.base.x,f.base.y+jump+1.31f*scale,f.base.z),scale))continue;
        float arms=clampf(jump*1.3f+(f.tone-.6f)*1.4f,0,1);
        for(int i=2;i<4;i++){

            bool ears=map==4;
            float h=ears?1:arms;
            float rest=1.35f+.425f*cosf(.25f);
            float top=ears?rest+.72f+.12f*arms:.62f+(rest-.62f)*arms;
            Mat4 &local=parts[i].local;
            local=limbs[ears][i-2];
            local.m[7]=top;
            if(ears){local.m[0]*=.42f;local.m[1]*=.42f;}
            local.m[5]*=h;
            local.m[4]*=h;
            local.m[6]*=h;
        }
        parts[0].tint=f.body;
        parts[1].tint=parts[2].tint=parts[3].tint=f.head;
        Node root;
        root.world=f.basis;
        root.world.m[7]+=jump;
        root.pos=f.base;
        r_draw_parts(&root,parts,4);
    }
    return seats.size();
}
