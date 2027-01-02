#include "arena.h"
#include "world.h"
#include "presentation.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include <chrono>
static unsigned memory,indices,split,draws;
static SceneBatch scene;
#ifdef TEST_NATIVE
#include "native.h"
#include "sight.h"
extern const Mat4 &r_projection_view();
extern void crowdMotion(float (*)[3]);
static unsigned flags[2048];
static bool simulate;
bool sight_submit(const sight::Row *rows,unsigned n,const float *vp,const sight::Motion &motion){
    if(!simulate)return false;
    sight::Job job={};
    sight::planes(job,vp);job.motion=motion;
    for(unsigned i=0;i<n;i++){
        sight::Four mask=sight::animate(job,rows[i]);
        memcpy(flags+4*i,&mask,16);
    }
    return true;
}
const unsigned *sight_collect(unsigned){return flags;}
using u8=unsigned char;
static bool failed;
constexpr unsigned IndexOffset=8<<20,FrameBytes=IndexOffset+(1<<20);
alignas(128) static u8 frame[FrameBytes];
static unsigned frameAddress,gpu_draws;
static unsigned upload(const void*,unsigned size){
    unsigned base=memory+128;
    memory+=(size+127)&~127u;
    return base;
}
struct Program { void use(){} } flat,solid,stands;
struct Context {unsigned fifo[2],*current=fifo+2,*end=fifo+2;} context;
static Context *ctx=&context;
enum {GCM_FRONTFACE_CCW,GCM_CULL_BACK,GCM_TYPE_TRIANGLES,GCM_LOCATION_RSX,GCM_LOCATION_CELL,GCM_VERTEX_DATA_TYPE_F32};
void rsxSetFrontFace(Context*,int){}
void rsxSetCullFace(Context*,int){}
void rsxSetCullFaceEnable(Context*,int){}
void rsxLoadVertexProgramParameterBlock(Context*,int,int,const float*){}
static bool reject;
int rsxContextCallback(Context *c,unsigned n){
    assert(n==2);
    if(reject)return -1;
    c->current=c->fifo;
    return 0;
}
static unsigned freq[16],submitted;
void rsxBindVertexArrayAttrib(Context*,int slot,int rate,unsigned,int,int,int,int){freq[slot]=rate;}
void rsxDrawVertexArray(Context*,int,int,unsigned count){
    assert(freq[0] && freq[0]==freq[2] && freq[0]==freq[8] && freq[0]==freq[11]);
    assert(count%freq[0]==0 && count%3==0);
    assert(context.fifo[1]==13 || context.fifo[1]==5);
    submitted+=count;
}
#include "queue119.inc"
#else
static FlatVertex buffer[262144];
bool gpu_static_begin(int,const FlatVertex*,unsigned count){
    if(!memory)memory=(count*32+127)&~127u;
    split=scene.count;
    return true;
}
void gpu_static_face(const uint32_t*){indices+=3;}
#endif
int main(int argc,char**){
#ifdef TEST_NATIVE
    context.fifo[0]=17;context.fifo[1]=23;
    reject=true;
    assert(!native::divider(5) && failed);
    assert(context.fifo[0]==17 && context.fifo[1]==23);
    reject=failed=false;
    assert(native::divider(13) && context.fifo[0]==0x41fc0 && context.fifo[1]==13);
#endif
    r_init();assert(loadScenery());
    Arena arena;arena_build(&arena);
    Tiles ring;tiles_build(&ring);
    crowdReset();crowdRipple(0,0,0);
    puts("map fans added_VRAM cumulative_VRAM dynamic_B draws stream_vertices indices resident_vertices dropped");
    unsigned prior=0;
    for(int map=0;map<7;map++){
        tiles_reset(&ring,map);
        Camera cam=frameRing(nullptr,0,false);
        r_set_camera(&cam);
        unsigned warm=0;
        for(int pass=0;pass<2;pass++){
#ifdef TEST_NATIVE
            native::numBins=native::used=native::fanCount=native::skyEnd=0;
            scene={(FlatVertex*)frame,0,262144,0};
            simulate=argc>1 && pass;
            projection=r_projection_view();
            for(int i=0;i<4;i++)projection.m[i]*=.75f;
            native::startSight(map,1.2f,.7f);
            submitted=gpu_draws=0;
#else
            scene={buffer,0,262144,0};
            memory=indices=0;
#endif
            r_set_batch(&scene);
            r_budget_begin(90000);
            r_draw_sky(map);
            r_draw_parts(arena.nodes,arena.parts,arena.nparts);
            tiles_draw(&ring);drawScenery(map,1.2f);
            unsigned fans=drawCrowd(map,1.2f,.7f);
            unsigned dynamic=scene.count*32+indices*4,vertices=0;
#ifdef TEST_NATIVE
            native::stage();native::draw();
            assert(context.fifo[1]==0 && native::period==264 && native::fanCount==fans);
            assert(native::used && !scene.dropped && scene.count==native::skyEnd);
            vertices=submitted;
            unsigned expected=fans*264;
            for(unsigned k=0;k<native::numBins;k++)expected+=native::bins[k].count*native::bins[k].length;
            if(simulate){
                unsigned outside=0;
                for(unsigned i=0;i<fans;i++)outside+=flags[i]>>31;
                assert(vertices==expected-264*outside);
            }else assert(expected-264*(fans-native::packedFans)==vertices);
            dynamic+=native::used*64+64+64*native::packedFans;
            draws=gpu_draws+1;
            unsigned total=memory;
#else
            draws=indices?2+(scene.count>split):1;
            unsigned total=prior+memory;
#endif
            if(!pass){warm=total;continue;}
            assert(total==warm);
            printf("%d %u %u %u %u %u %u %u %u %u\n",map,fans,total-prior,total,dynamic,draws,scene.count,indices,vertices,scene.dropped);
            prior=total;
        }
    }
}
