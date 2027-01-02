#include "roster.h"
#include "timing.h"
#include <algorithm>
#include <new>
#ifdef __PS3__
#include <sys/sem.h>
#include "skin_dma.h"
extern bool cell_skin_enabled();
extern bool cell_project(const skin::Point*,unsigned,const skin::Job&,void*);
#include <unistd.h>
#include <sys/thread.h>
#elif !defined(SERIAL_INK)
#include <future>
#endif
static int drawBody(const Fighter &,float,float,V3,bool);
namespace roster {
Model models[6];
Pixel *stage,*shopStage,*shopDetailStage,*names,*patterns;
Pixel paper[960*720];
int lastStar=-2;
}
using namespace roster;
namespace {
struct ScreenCache {
    Mat4 clip[19];
    bool valid[19];
    bool shellReady;
    V3 shell[32768];
    Projected screen[32768];
};
alignas(128) static ScreenCache caches[6];
static V3 localDir(const Mat4 &m,V3 d){
    const float *a=m.m;
    return v3_norm(v3(a[0]*d.x+a[4]*d.y+a[8]*d.z,a[1]*d.x+a[5]*d.y+a[9]*d.z,a[2]*d.x+a[6]*d.y+a[10]*d.z));
}
}

alignas(128) uint32_t safePaper[912*684];
void (*lobbyLayer)(uint32_t *);
unsigned lobbyRevision,lobbyBase;
static bool solidPaper;
void preparePaper(int star){
    solidPaper=star==-5 && !lobbyLayer;
    static int cached=-2;
    static unsigned revision=~0u;
    if(cached==star && revision==lobbyRevision)return;
    if(lobbyLayer)lobbyLayer(safePaper);
    else if(star==-5){
        std::fill_n(safePaper,912*684,0xff166a71u);
    }else if(star==-4){
        // The detail plate is already native 640x480. Sample it directly
        // onto the safe-output grid instead of expanding it to 960x720 and
        // resampling it a second time.
        for(int y=0;y<684;y++){
            const Pixel *row=shopDetailStage+640*((2*y+1)*480/1368);
            for(int x=0;x<912;x++)safePaper[y*912+x]=row[(2*x+1)*640/1824];
        }
    }else{
        composeStage(star==-3?-3:(lobbyLayer?-1:star));
        for(int y=0;y<684;y++){
            const Pixel *row=paper+960*((2*y+1)*720/1368);
            for(int x=0;x<912;x++)safePaper[y*912+x]=row[(2*x+1)*960/1824];
        }
    }
    cached=star;
    revision=lobbyRevision;
}
namespace {
// One outstanding job across all six models.
alignas(128) static Projected shellScreen[32768];
struct InkJob {
    const Fighter &f;
    const Model &m;
    ScreenCache &cache;
    const uint16_t *index;
    unsigned count;
#if !defined(__PS3__) && !defined(SERIAL_INK)
    std::future<void> result;
#endif
    bool actor;
    V3 eye;
    int faces;
    bool combat;
    unsigned workerUs;
    void start();
    void wait();
    void run(){
        if(actor){
            unsigned start=combat?timing::meter().now():0;
            r_actor_begin();
            faces=combat?drawBody(f,0,0,eye,true):drawBody(f,.74f,.885f,eye,true);
            if(combat)workerUs=timing::meter().now()-start;
            return;
        }
        r_ink_begin();
        for(int j=0;j<19;j++){
            Mat4 clip;
            mat4_mul(&clip,&r_projection_view(),&f.nodes[boneNode[j]].world);
            const float *a=clip.m;
            for(unsigned i=m.first[j];i<m.first[j+1];i++){
                // geometry.wi: expand in model space before bone transforms.
                const V3 &shell=cache.shell[i];
                float cw=a[12]*shell.x+a[13]*shell.y+a[14]*shell.z+a[15];
                Projected &ink=shellScreen[i];
                if(cw<.12f || cw>60)ink.z=0;
                else{
                    float k=1/cw;
                    ink.x=320+320*(a[0]*shell.x+a[1]*shell.y+a[2]*shell.z+a[3])*k;
                    ink.y=240-240*(a[4]*shell.x+a[5]*shell.y+a[6]*shell.z+a[7])*k;
                    ink.z=64*k;
                    ink.edges=(pixelEdge(ink.y,480)<<16)|pixelEdge(ink.x,640);
                }
            }
        }
        for(unsigned i=0;i<count;i+=3){
            const Projected &a=shellScreen[index[i]],&b=shellScreen[index[i+1]],&c=shellScreen[index[i+2]];
            if(!a.z || !b.z || !c.z)continue;
            if((b.x-a.x)*(c.y-a.y)<=(c.x-a.x)*(b.y-a.y))continue;
            unsigned span=(a.edges^b.edges)|(a.edges^c.edges);
            if(!(span>>16) || !(span&65535))continue;
            r_ink_tri(a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z);
        }
    }
};
#ifdef __PS3__
static sys_sem_t ready,done;
static sys_ppu_thread_t worker;
static InkJob *pending;
static bool online;
enum {Idle,Queued,Running,Complete};
static volatile unsigned state;
static void claimInk(){
    if(__sync_bool_compare_and_swap(&state,Queued,Running)){
        pending->run();
        __sync_synchronize();
        state=Complete;
    }
}
static void processInk(void*){
    for(;;){
        if(sysSemWait(ready,0))break;
        __sync_synchronize();
        if(!pending)break;
        claimInk();
        sysSemPost(done,1);
    }
    sysThreadExit(0);
}
static bool launch(){
    sys_sem_attr_t attr={};
    attr.attr_protocol=SYS_SEM_ATTR_PROTOCOL;
    attr.attr_pshared=SYS_SEM_ATTR_PSHARED;
    if(sysSemCreate(&ready,&attr,0,1))return false;
    if(!sysSemCreate(&done,&attr,0,1)){
        static char name[]="TC outline";
        if(!sysThreadCreate(&worker,processInk,nullptr,1000,65536,THREAD_JOINABLE,name))return true;
        sysSemDestroy(done);
    }
    sysSemDestroy(ready);
    return false;
}
#endif
void InkJob::start(){
#ifdef __PS3__
    static bool tried=false;
    if(!tried){online=launch();tried=true;}
    if(online){
        pending=this;
        __sync_synchronize();
        state=Queued;
        __sync_synchronize();
        if(sysSemPost(ready,1))claimInk();
        return;
    }
#elif !defined(SERIAL_INK)
    result=std::async(std::launch::async,&InkJob::run,this);
    return;
#endif
    run();
}
void InkJob::wait(){
#ifdef __PS3__
    if(online){
        while(state!=Complete){
            if(sysSemWait(done,50000)){
                claimInk(); // only reclaim a job that has not started
                if(state==Running)usleep(100);
            }
        }
        __sync_synchronize();
        state=Idle;
        __sync_synchronize();
    }
#elif !defined(SERIAL_INK)
    result.get();
#endif
}
}
void compat_shutdown(){
#ifdef __PS3__
    if(!online)return;
    pending=nullptr;
    __sync_synchronize();
    sysSemPost(ready,1);
    u64 status;
    sysThreadJoin(worker,&status);
    sysSemDestroy(done);
    sysSemDestroy(ready);
    online=false;
#endif
}
bool compat_init(){return loadRoster();}
void compat_begin(int star){
    preparePaper(star);
    if(star==-5)return; // r_dressing restores or clears both planes.
    r_clear_depth();
    memset(r_fb(),0,640*480*4);
}

static int drawBody(const Fighter &f,float ghost,float rim,V3 eye,bool isolated){
    if(unsigned(f.idx)>=6 || unsigned(f.skin)>=11)return 0;
    Model &m=models[f.idx];
    dress(m,f.skin);
    bool far=m.lod && v3_len(v3_sub(eye,f.nodes[N_ROOT].pos))>10 && (ghost>.5f || rim==0);
    const uint16_t *index=far?m.lod:m.indices;
    unsigned count=far?m.lowCount:m.source->indices;
    unsigned shade=unsigned(ghost*150);
    const bool preview=rim>0 && ghost==0;
    // qT specular response indexed by reflected view cosine. No powf
    // in the visible triangle loop. Shared by illuminated menu models.
    static unsigned char gloss[257];
    static unsigned gain[257][3];
    if(preview && !gloss[256]){
        for(int i=0;i<=256;i++){
            float t=clampf((powf(i/256.f,26.f)-.35f)/.25f,0,1);
            gloss[i]=unsigned(107*t*t*(3-2*t)+.5f);
            // GE mixes 74% smooth light with qT. Approximate the dot
            // screen by its mean coverage on the software triangle path.
            float u=i/256.f;
            float mix=.26f*u+.74f*(.22f+.78f*u*u*(3-2*u));
            const float shadeRGB[]={.42f,.25f,.44f};
            for(int channel=0;channel<3;channel++)
                gain[i][channel]=unsigned(256*powf(shadeRGB[channel]+(1-shadeRGB[channel])*mix,1/2.4f)+.5f);
        }
    }
    ScreenCache &cache=caches[f.idx];
    timing::Meter scratch={};
    auto &timer=isolated?scratch:timing::meter();
    unsigned prep=timer.now();
    if(ghost<.5f && !cache.shellReady){
        for(unsigned i=0;i<m.source->vertices;i++)
            cache.shell[i]=v3_add(m.vertices[i].p,v3_scale(v3_norm(m.vertices[i].n),.028f));
        cache.shellReady=true;
    }
    Projected *screen=cache.screen;
    static BoneRanges ranges[6][2];
    BoneRanges &range=ranges[f.idx][far];
    if(!range.first[19] && !range.split(m,index,count))return 0;
    // Submit before touching body projections. Ghost draws need no shell.
    const bool outline=ghost<.5f;
    InkJob job={f,m,cache,index,count};
    if(outline && !isolated)job.start();
#ifdef __PS3__
    // Only the main producer can dispatch. The other PPU context may already
    // be rasterizing ink or an independent actor. Keep sparse cache hits local.
    if(!isolated && cell_skin_enabled() && m.first[19]<=32768){
        static_assert(sizeof(Projected)==sizeof(skin::Screen),"screen ABI");
        alignas(128) static skin::Point bind[6][32768];
        static bool initialized[6];
        skin::Job request={};
        unsigned dirty=0;
        for(unsigned j=0;j<19;j++){
            Mat4 clip;
            mat4_mul(&clip,&r_projection_view(),&f.nodes[boneNode[j]].world);
            memcpy(request.clip[j],clip.m,64);
            if(!cache.valid[j] || memcmp(clip.m,cache.clip[j].m,64))
                dirty+=m.first[j+1]-m.first[j];
            if(!initialized[f.idx])for(unsigned i=m.first[j];i<m.first[j+1];i++){
                const V3 &v=m.vertices[i].p;
                bind[f.idx][i]={v.x,v.y,v.z,j};
            }
        }
        initialized[f.idx]=true;
        if(dirty>m.first[19]/2 && cell_project(bind[f.idx],m.first[19],request,screen)){
            for(int j=0;j<19;j++){
                memcpy(cache.clip[j].m,request.clip[j],64);
                cache.valid[j]=true;
            }
        }
    }
#endif
    timer.end(timing::Skin,prep);
    for(int j=0;j<19;j++){
        unsigned skinStart=timer.now();
        if(range.first[j]==range.first[j+1])continue;
        const Mat4 &world=f.nodes[boneNode[j]].world;
        Mat4 clip;
        mat4_mul(&clip,&r_projection_view(),&world);
        const float *a=clip.m;
        if(!cache.valid[j] || memcmp(a,cache.clip[j].m,sizeof(clip))){
            cache.clip[j]=clip;
            cache.valid[j]=true;
            for(unsigned i=m.first[j];i<m.first[j+1];i++){
                const V3 &v=m.vertices[i].p;
                Projected &p=screen[i];
                float w=a[12]*v.x+a[13]*v.y+a[14]*v.z+a[15];
                if(w<.12f || w>60){p.z=0;continue;}
                float inv=1/w;
                p.x=320+320*(a[0]*v.x+a[1]*v.y+a[2]*v.z+a[3])*inv;
                p.y=240-240*(a[4]*v.x+a[5]*v.y+a[6]*v.z+a[7])*inv;
                p.z=64*inv;
                p.edges=(pixelEdge(p.y,480)<<16)|pixelEdge(p.x,640);
            }
        }
        timer.end(timing::Skin,skinStart);
        unsigned rasterStart=timer.now();
        // Flat rasterization reads only the leading vertex. Delay all normal
        // and color work until a front face covers a possible pixel center.
        V3 light=localDir(world,v3(5,19,11.5f));
        V3 view=localDir(world,v3_sub(eye,v3(world.m[3],world.m[7],world.m[11])));
        const V3 up=localDir(world,v3(0,1,0)),side=localDir(world,v3(1,0,0));
        auto smooth=[](float t){
            t=clampf(t,0,1);
            return t*t*(3-2*t);
        };
        const float lightView=v3_dot(light,view);
        auto color=[&](unsigned i){
            V3 n=m.vertices[i].n;
            float l=clampf(v3_dot(n,light),0,1);
            float lit=clampf((l-.02f)/.6f,0,1);
            lit=lit*lit*(3-2*lit);
            Pixel c=m.colors[i];
            if(preview){
                const unsigned *g=gain[unsigned(lit*256)];
                c=0xff000000|((((c>>16)&255)*g[0]>>8)<<16)|
                  ((((c>>8)&255)*g[1]>>8)<<8)|((c&255)*g[2]>>8);
            }else{
                unsigned k=unsigned(157+98*l);
                c=0xff000000|((((c&0xff00ff)*k)>>8)&0xff00ff)|((((c&0xff00)*k)>>8)&0xff00);
            }
            if(shade)c=blend_pixel(c,0xff2a0a2c,shade);
            if(rim>0){
                float facing=v3_dot(n,view);
                // characters.js qT: shape the reflector in world space.
                float wy=v3_dot(n,up);
                if(preview){
                    float lift=.16f*smooth((wy-.35f)/.65f)*lit;
                    if(lift>0){
                        // Approximate the linear-light lift in the sRGB buffer.
                        unsigned gain=unsigned(256+128*lift);
                        auto channel=[&](unsigned v){return std::min(255u,((v&255)*gain)>>8);};
                        c=0xff000000|(channel(c>>16)<<16)|(channel(c>>8)<<8)|channel(c);
                    }
                    float cosine=2*l*facing-lightView;
                    if(cosine>.95f){
                        unsigned iSpec=unsigned(clampf(cosine,0,1)*256);
                        c=blend_pixel(c,0xfffffdf6,unsigned(gloss[iSpec]*lit));
                    }
                }
                if(facing<.5f){
                    float edge=smooth((.5f-facing)/.18f)*smooth((fabsf(v3_dot(n,side))-.12f)/.48f)
                              *smooth((wy+.75f)/.85f);
                    c=blend_pixel(c,0xffffedc0,unsigned(rim*255*edge));
                }
            }
            return c;
        };
        // Bounded working set; preserve triangle order including clipped faces.
        unsigned visible[256],used=0;
        Pixel colors[256];
        auto flush=[&](){
            if(!used)return;
            timer.end(timing::Raster,rasterStart);
            unsigned begin=timer.now();
            for(unsigned k=0;k<used;k++)colors[k]=color(index[visible[k]]);
            timer.end(timing::Light,begin);
            rasterStart=timer.now();
            for(unsigned k=0;k<used;k++){
                const uint16_t *ix=index+visible[k];
                const Projected &p=screen[ix[0]],&q=screen[ix[1]],&r=screen[ix[2]];
                if(isolated)r_actor_tri(p.x,p.y,p.z,colors[k],q.x,q.y,q.z,r.x,r.y,r.z);
                else r_rast_tri(p.x,p.y,p.z,colors[k],q.x,q.y,q.z,0,r.x,r.y,r.z,0,0);
            }
            used=0;
        };
        for(unsigned i=range.first[j];i<range.first[j+1];i+=3){
            const uint16_t *ix=index+i;
            const Projected &p=screen[ix[0]],&q=screen[ix[1]],&r=screen[ix[2]];
            if(!p.z || !q.z || !r.z){
                // Clipping targets the main framebuffer. Replay the whole
                // actor there after discarding any partial private spans.
                if(isolated)return -1;
                flush();
                float v[3][4];
                for(int k=0;k<3;k++){
                    V3 u=m.vertices[ix[k]].p;
                    mat4_point(&clip,u.x,u.y,u.z,v[k],v[k]+1,v[k]+2,v[k]+3);
                }
                r_clip_triangle(v[0],v[1],v[2],color(ix[0]),true);
                continue;
            }
            if((q.x-p.x)*(r.y-p.y)>=(r.x-p.x)*(q.y-p.y))continue;
            unsigned span=(p.edges^q.edges)|(p.edges^r.edges);
            if(!(span>>16) || !(span&65535))continue;
            visible[used++]=i;
            if(used==256)flush();
        }
        flush();
        timer.end(timing::Raster,rasterStart);
    }
    unsigned inkStart=timer.now();
    if(outline && isolated){
        // No nested submission to our single PPU worker. The shell remains
        // private until the room and the actor have both finished.
        job.run();
    }else if(outline){
        job.wait();
        r_ink_resolve();
    }
    timer.end(timing::Ink,inkStart);
    return count/3;
}

// 640:912 reduces to 40:57. Compile the offsets into load/store pairs.
template<int N> static inline __attribute__((always_inline))
void expandBlock(Pixel *dst,const Pixel *src){
    expandBlock<N-1>(dst,src);
    dst[N-1]=src[((2*N-1)*20)/57];
}
template<> inline void expandBlock<0>(Pixel*,const Pixel*){}

// Same 4:3 safe area as RSX. Sample both layers directly without an
// intermediate expanded frame or a second pass over the output.
void compat_safe(Pixel *out,bool lobby,const bool *dirty){
    static int ix[912];
    static bool ready=false;
    if(!ready){
        for(int x=0;x<912;x++){
            ix[x]=(2*x+1)*640/1824;
        }
        ready=true;
    }
    int limit=684;
#ifdef __PS3__
    if(!dirty && scale_submit(lobby))limit=456;
#endif
    auto rows=[&](int firstRow,int endRow){
        for(int y=firstRow;y<endRow;y++){
            int sy=(2*y+1)*480/1368;
            if(dirty && !dirty[sy]){out+=912;continue;}
            // In gameplay 204 scanlines repeat. Lobby paper has its own sampling grid.
            if((!lobby || solidPaper) && y && sy==(2*y-1)*480/1368){
                memcpy(out,out-912,912*sizeof(Pixel));
                out+=912;
                continue;
            }
            const Pixel *row=r_fb()+640*sy,*bg=safePaper+912*y;
            if(lobby){
                // Copy clear scanlines in bulk, including the outline neighbours.
                static const Pixel zero[640*3]={};
                if(!memcmp(row-(sy?640:0),zero,(sy && sy<479?3:2)*640*sizeof(Pixel))){
                    memcpy(out,bg,912*sizeof(Pixel));
                    out+=912;
                    continue;
                }
            }
            // Game rows are opaque by contract.
            // A fully covered row can skip alpha and neighbour reads.
            if(!lobby){
                for(int k=0;k<16;k++)expandBlock<57>(out+57*k,row+40*k);
                out+=912;
                continue;
            }
            for(int x=0;x<912;x++){
                int i=ix[x];
                Pixel c=row[i];
                if(c && (c>>24)<255){
                    c=blend_pixel(bg[x],c,c>>24);
                }else if(!c){
                    bool edge=(i && row[i-1]) || (i<639 && row[i+1]) ||
                              (sy && row[i-640]) || (sy<479 && row[i+640]);
                    c=edge?0xff1d0b1f:bg[x];
                }
                *out++=c;
            }
        }
    };
    rows(0,limit);
#ifdef __PS3__
    if(limit==456 && !scale_finish(out))rows(456,684);
#endif
}

int compat_draw(const Fighter &f,float ghost,float rim,V3 eye){
    return drawBody(f,ghost,rim,eye,false);
}

// The room reads the pose for shadows but never writes the pose or the
// model caches. Merge once, before the next actor, preserving depth ties.
namespace {
alignas(InkJob) unsigned char combatStorage[sizeof(InkJob)];
InkJob *combatJob;
}
bool compat_prepare_fighter(const Fighter &f,V3 eye){
    if(combatJob || unsigned(f.idx)>=6 || unsigned(f.skin)>=11)return false;
    combatJob=new(combatStorage) InkJob{f,models[f.idx],caches[f.idx],nullptr,0};
    combatJob->actor=combatJob->combat=true;
    combatJob->eye=eye;
    combatJob->start();
    return true;
}
int compat_commit_fighter(){
    InkJob &task=*combatJob;
    auto &timer=timing::meter();
    unsigned start=timer.now();
    task.wait();
    if(timer.active)timer.sum[timing::Worker]+=task.workerUs;
    r_actor_merge(task.faces>0);
    if(task.faces>0)r_ink_resolve();
    int count=task.faces;
    const Fighter &f=task.f;
    V3 eye=task.eye;
    task.~InkJob();
    combatJob=nullptr;
    timer.end(timing::Raster,start);
    return count<0?compat_draw(f,0,0,eye):count;
}

int compat_trio(const Fighter &a,const Fighter &b,const Fighter &c,int focus,V3 eye){
    const Fighter *actors[]={&a,&b,&c};
    auto draw=[&](int i){
        return compat_draw(*actors[i],i==focus?0:.74f,i==focus?.7f:.885f,eye);
    };
    // Each model owns its dress, projection cache and bone partitions.
    // Never submit overlapping writes when a roster entry repeats.
    if(a.idx==b.idx || b.idx==c.idx || a.idx==c.idx ||
       unsigned(a.idx)>=6 || unsigned(b.idx)>=6 || unsigned(c.idx)>=6){
        int total=0;
        for(int i=0;i<3;i++)total+=draw(i);
        return total;
    }
    int first=focus==0?1:0,last=focus==2?1:2;
    int total=focus==0?draw(0):0;
    const Fighter &other=*actors[last];
    InkJob task={other,models[other.idx],caches[other.idx],nullptr,0};
    task.actor=true;
    task.eye=eye;
    task.start();
    total+=draw(first);
    auto &timer=timing::meter();
    unsigned start=timer.now();
    task.wait();
    timer.end(timing::Ink,start);
    if(focus==1)total+=draw(1);
    start=timer.now();
    r_actor_merge(task.faces>=0);
    timer.end(timing::Raster,start);
    total+=task.faces<0?draw(last):task.faces;
    if(focus==2)total+=draw(2);
    return total;
}
