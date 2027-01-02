#include "gpu.h"
#include "native.h"
#include "sight.h"
extern bool sight_submit(const sight::Row*,unsigned,const float*,const sight::Motion&);
extern void crowdMotion(float (*)[3]);
extern const unsigned *sight_collect(unsigned);
#include "timing.h"
#include "vestdata.h"
#include "roster.h"
using namespace roster;
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#define ASSET(name,path) extern const u8 name[], name##_end[]; \
    __asm__(".section .rodata\n.balign 128\n.globl " #name "\n" #name ":\n.incbin \"assets/" path "\"\n.globl " #name "_end\n" #name "_end:\n.section .text\n")
ASSET(world_vp,"world.vpo");
ASSET(rigid_vp,"rigid.vpo");
ASSET(stands_vp,"stands.vpo");
ASSET(stands_fp,"stands.fpo");
ASSET(flat_vp,"flat.vpo");
ASSET(model_vp,"model.vpo");
ASSET(fabric_fp,"fabric.fpo");
ASSET(fabric_game_fp,"fabric_game.fpo");
ASSET(combat_fp,"combat.fpo");
ASSET(model_fp,"model.fpo");
ASSET(canvas_vp,"canvas.vpo");
ASSET(canvas_fp,"canvas.fpo");
ASSET(dressing_vp,"dressing.vpo");
ASSET(dressing_fp,"dressing.fpo");
ASSET(layer_fp,"layer.fpo");

extern const Mat4 &r_projection_view();
extern const int boneNode[19];
extern "C" s32 rsxContextCallback(gcmContextData*,u32);
static gcmContextData *ctx;
static u32 depth,roomGeometry,roomTexture;
static bool roomReady;
static bool failed;

static u32 upload(const void *src,u32 size) {
    void *p=rsxMemalign(128,size);
    u32 addr=0;
    if(!p || rsxAddressToOffset(p,&addr)!=0 || (addr&127)){failed=true;return 0;}
    if(src) memcpy(p,src,size);
    return addr;
}

// Adapt the big-endian RSXS container to the bundled cgcomp-era PSL1GHT.
struct Program {
    rsxVertexProgram vp;
    rsxFragmentProgram fp;
    const u32 *v;
    u32 frag;
    static bool valid(const u8 *p,unsigned length,unsigned type){
        if(length<64 || (u64(p)&3))return false;
        const u32 *h=(const u32*)p;
        if(h[0]!=0x52535853 || h[1]!=0x10000+type || h[2]!=length ||
           h[3]<64 || (h[3]&15) || h[3]>length || !h[4] ||
           (h[4]&15) || h[4]>length-h[3])return false;
        if(type==2)return p[46]>=2 && p[46]<=48;
        unsigned count=h[6]&65535;
        if(!p[52] || p[52]>32 || h[4]>512*16)return false;
        if(!count)return true;
        if(h[7]<h[3]+h[4] || (h[7]&3) || h[7]>length || count>(length-h[7])/20)return false;
        for(unsigned i=0;i<count;i++)if(h[h[7]/4+5*i]>=468)return false;
        return true;
    }
    void init(const u8 *vertex,unsigned vs,const u8 *fragment,unsigned fs) {
        if(failed || !valid(vertex,vs,1) || !valid(fragment,fs,2)){failed=true;return;}
        v=(const u32*)vertex;
        const u32 *f=(const u32*)fragment;
        vp.num_insn=v[4]/16;
        vp.num_regs=vertex[52];
        vp.input_mask=v[9];
        vp.output_mask=v[10];
        fp.num_insn=f[4]/16;
        fp.num_regs=fragment[46];
        fp.fp_control=0x40;
        fp.texcoords=f[10]>>16;
        fp.texcoord2D=f[10]&65535;
        frag=upload(fragment+f[3],f[4]);
    }
    void use() const {
        rsxLoadVertexProgramBlock(ctx,&vp,v+v[3]/4);
        const u32 *c=v+v[7]/4;
        for(u32 i=0;i<(v[6]&65535);i++,c+=5)
            rsxLoadVertexProgramParameterBlock(ctx,*c,1,(const float*)(c+1));
        rsxLoadFragmentProgramLocation(ctx,&fp,frag,GCM_LOCATION_RSX);
    }
};
static Program battle,fabric,fabricGame;
static Program solid,stands,model,world,flat,layer,dressingProgram;
static SceneBatch scene;
static bool cpuSkin;
// Fixed player slots keep unchanged joint ranges valid across flips.
static PoseCache poses[2][3];
static unsigned opaqueEnd,player,flipSlot;
static u8 *frame;
static u32 frameAddress;
static bool fightWide;
static Mat4 projection;
namespace native {
struct Instance {float row[12];V3 tint;float pad;};
struct Entry {Instance value;unsigned next;};
struct Bin {unsigned vb,length,first,last,count;};
static Entry items[2048];
static Bin bins[256];
static unsigned used,numBins,skyEnd,puppetVB,fanCount,period,packedFans;
static Show animation;
alignas(128) static sight::Row bounds[7][512];
static unsigned rowCount[7],inFlight;
static const unsigned *visible;
static const Seat *seats;
static int activeMap;
static sight::Motion motion;
static void startSight(int map,float time,float hype){
    motion.time=time;motion.hype=hype;
    crowdMotion(motion.rip);
    visible=nullptr;
    inFlight=0;
    if(unsigned(map)<7 && rowCount[map] && sight_submit(bounds[map],rowCount[map],projection.m,motion))
        inFlight=rowCount[map];
}
static_assert(sizeof(Instance)==64 && sizeof(items)<FrameBytes-IndexOffset-2*152*684*4,"flip storage");
bool rigid(Mesh &m,const Mat4 &world,unsigned tint,Part *group,int count){
    if(used==2048 || failed)return false;
    if(!m.localVB){
        std::vector<Vertex> data;
        if(group){
            unsigned faces=0;
            for(int i=0;i<count;i++)faces+=group[i].mesh->nf;
            data.reserve(faces*3);
            for(int i=0;i<count;i++)pack(data,*group[i].mesh);
        }else pack(data,m);
        if(data.empty())return false;
        m.localVB=upload(data.data(),data.size()*sizeof(Vertex));
        m.localCount=data.size();
        if(!m.localVB)return false;
    }
    if(!used)skyEnd=scene.count;
    unsigned k=0;
    while(k<numBins && bins[k].vb!=m.localVB)++k;
    if(k==numBins){
        if(k==256)return false;
        bins[numBins++]={m.localVB,m.localCount,used,used,0};
    }
    Bin &b=bins[k];
    if(b.count)items[b.last].next=used;
    b.last=used;
    ++b.count;
    Instance &v=items[used++].value;
    memcpy(v.row,world.m,48);
    v.tint=rgb(tint);
    return true;
}
bool audience(int map,const std::vector<Puppet> &model,const std::vector<Seat> &data,const Show &show){
    if(failed || model.empty() || data.empty())return false;
    if(!puppetVB)puppetVB=upload(model.data(),model.size()*sizeof(Puppet));
    if(data.size()>2048)return false;
    if(failed || !puppetVB)return false;
    if(!rowCount[map] && data.size()<=2048){
        for(unsigned i=0;i<data.size();i++){
            sight::Row &r=bounds[map][i/4];
            r.x[i%4]=data[i].x;r.y[i%4]=data[i].y;r.z[i%4]=data[i].z;
            r.speed[i%4]=data[i].speed;r.phase[i%4]=data[i].phase;
            r.size[i%4]=data[i].size;r.angle[i%4]=data[i].angle;r.wave[i%4]=data[i].wave;
        }
        rowCount[map]=(data.size()+3)/4;
    }
    activeMap=map;seats=data.data();period=model.size();fanCount=data.size();animation=show;
    return true;
}
// End of the UI allocation. Never overlaps the quad or the side strips.
constexpr unsigned FanOffset=IndexOffset-2048*sizeof(Seat);
static void stage(){
    packedFans=0;
    Instance *out=(Instance*)(frame+IndexOffset);
    for(unsigned k=0;k<numBins;k++){
        const Bin &b=bins[k];
        unsigned j=b.first;
        for(unsigned n=0;n<b.count;n++){
            *out++=items[j].value;
            j=items[j].next;
        }
    }
    if(inFlight)visible=sight_collect(inFlight);
    inFlight=0;
    if(fanCount){
        Seat *stream=(Seat*)(frame+FanOffset);
        sight::Job job={};
        sight::planes(job,projection.m);
        job.motion=motion;
        for(unsigned i=0;i<fanCount;i+=4){
            sight::Four jumps;
            if(visible)memcpy(&jumps,visible+i,16);
            else jumps=sight::animate(job,bounds[activeMap][i/4]);
            for(unsigned k=0;k<4 && i+k<fanCount;k++){
                if(jumps[k]<0)continue;
                Seat &s=stream[packedFans++];
                s=seats[i+k];
                s.speed=jumps[k];
            }
        }
    }
    if(fightWide)for(unsigned j=skyEnd;j<scene.count;j++)scene.data[j].x*=.75f;
}
// Older PSL1GHT exposes the frequency field but lacks the method wrapper.
// Reserve contiguous FIFO space through its normal refill callback.
static bool divider(unsigned mask){
    if(ctx->end-ctx->current<2 &&
       (rsxContextCallback(ctx,2)!=0 || ctx->end-ctx->current<2)){
        failed=true;
        return false;
    }
    ctx->current[0]=(1u<<18)|0x1fc0u;
    ctx->current[1]=mask;
    ctx->current+=2;
    return true;
}
static void attribute(unsigned slot,unsigned rate,unsigned vb,unsigned stride,unsigned width,u8 loc){
    rsxBindVertexArrayAttrib(ctx,slot,rate,vb,stride,width,GCM_VERTEX_DATA_TYPE_F32,loc);
}
static void instances(unsigned vb,unsigned rate,u8 loc){
    for(unsigned i=0;i<4;i++)attribute(8+i,rate,vb+16*i,64,4,loc);
}
static void draw(){
    rsxSetFrontFace(ctx,GCM_FRONTFACE_CCW);
    rsxSetCullFace(ctx,GCM_CULL_BACK);
    rsxSetCullFaceEnable(ctx,1);
    solid.use();
    rsxLoadVertexProgramParameterBlock(ctx,0,4,projection.m);
    unsigned src=frameAddress+IndexOffset;
    if(!divider(13))return; // ATTR0,2,3 modulo. ATTR8..11 divide.
    for(unsigned k=0;k<numBins;k++){
        const Bin &b=bins[k];
        for(unsigned j=0;j<b.length;j+=60000){
            unsigned len=b.length-j>60000?60000:b.length-j;
            unsigned vb=b.vb+j*sizeof(Vertex);
            attribute(0,len,vb,36,3,GCM_LOCATION_RSX);
            attribute(2,len,vb+12,36,3,GCM_LOCATION_RSX);
            attribute(3,len,vb+24,36,3,GCM_LOCATION_RSX);
            instances(src,len,GCM_LOCATION_CELL);
            rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLES,0,len*b.count);
            ++gpu_draws;
        }
        src+=64*b.count;
    }
    if(packedFans){
        stands.use();
        rsxLoadVertexProgramParameterBlock(ctx,0,4,projection.m);
        rsxLoadVertexProgramParameterBlock(ctx,4,1,animation.clock);
        rsxLoadVertexProgramParameterBlock(ctx,5,3,animation.palette[0]);
        if(!divider(5))return;
        attribute(0,period,puppetVB,32,4,GCM_LOCATION_RSX);
        attribute(2,period,puppetVB+16,32,4,GCM_LOCATION_RSX);
        // Limit each command stream to 256 blocks of 256 vertices.
        unsigned step=65535/period;
        for(unsigned i=0;i<packedFans;){
            unsigned end=i+step<packedFans?i+step:packedFans;
            instances(frameAddress+FanOffset+64*i,period,GCM_LOCATION_CELL);
            rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLES,0,period*(end-i));
            i=end;
            ++gpu_draws;
        }
    }
    if(!divider(0))return;
    for(unsigned i=8;i<12;i++)attribute(i,0,0,0,0,GCM_LOCATION_RSX);
    rsxSetCullFaceEnable(ctx,0);
    flat.use();
}
}
void gpu_scene(void *buffer,bool hybrid,int map,float time,float hype){
    native::numBins=native::used=native::fanCount=native::skyEnd=0;
    bool fight=map>=0;
    fightWide=fight;
    projection=r_projection_view();
    if(fight)for(int i=0;i<4;i++)projection.m[i]*=.75f;
    native::startSight(map,time,hype);
    frame=(u8*)buffer;
    cpuSkin=hybrid;
    player=0;
    scene={(FlatVertex*)buffer,0,SceneBytes/sizeof(FlatVertex),0};
    r_set_batch(&scene);
}
void gpu_transparent(){opaqueEnd=scene.count;}
static void bind(int attr,u32 addr,int stride,int count,u8 loc=GCM_LOCATION_RSX){
    rsxBindVertexArrayAttrib(ctx,attr,0,addr,stride,count,GCM_VERTEX_DATA_TYPE_F32,loc);
}


struct Packed {V3 p,normal;};
struct IndexStream {
    u32 address[19],count[19];
    bool init(const Model &m,const uint16_t *index,unsigned total){
        BoneRanges ranges;
        if(!ranges.split(m,index,total))return false;
        for(int j=0;j<19;j++){
            count[j]=ranges.first[j+1]-ranges.first[j];
            address[j]=count[j]?upload(index+ranges.first[j],2*count[j]):0;
        }
        return !failed;
    }
    void draw(const Fighter &f) const {
        for(int j=0;j<19;j++)if(count[j]){
            rsxLoadVertexProgramParameterBlock(ctx,0,3,f.nodes[boneNode[j]].world.m);
            rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,address[j],count[j],GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);
            gpu_draws++;
        }
    }
};
struct GpuMesh {IndexStream full,low;u32 vb,ib,lod,count,cloth,color[11];bool ready[11];};
static GpuMesh meshes[6];
static u32 textile[11];
struct Cloth {float uv[4],mask[2];};
static_assert(sizeof(Cloth)==24,"fabric stride");
static int currentStar[2]={-2,-2};
static const int W=912,H=684,X=(1280-W)/2,Y=(720-H)/2;
static bool lobbyScene;
unsigned gpu_draws,gpu_ui_lost;
unsigned gpu_dropped(){return scene.dropped;}

void gpu_reset_stage(){
    // failed is sticky: addresses from a partial VRAM upload cannot be reused.
    gpu_ui_lost=0;
    currentStar[0]=currentStar[1]=-2;
    for(auto &slot:poses)
        for(auto &pose:slot)pose.model=nullptr;

}
static unsigned revision[2],baseRevision[2];
static void cacheColors(int idx,int skin){
    GpuMesh &g=meshes[idx];
    if(g.ready[skin])return;
    Model &m=models[idx];
    // Keep CPU dress state intact. The RSX samples the pattern after interpolation.
    static float linear[256];
    if(!linear[255])for(int i=0;i<256;i++){
        float c=i/255.f;
        linear[i]=c<=.04045f?c/12.92f:powf((c+.055f)/1.055f,2.4f);
    }
    unsigned n=m.source->vertices;
    if(skin && !textile[skin]){
        static u32 texels[65536];
        const void *source=skin<9?(const void*)(patterns+skin*65536):
            (const void*)(season+(skin-9)*262144);
        memcpy(texels,source,sizeof(texels));
        for(auto &c:texels){
            auto channel=[&](int shift){return unsigned(255*linear[(c>>shift)&255]+.5f);};
            c=(c&0xff000000)|(channel(16)<<16)|(channel(8)<<8)|channel(0);
        }
        textile[skin]=upload(texels,sizeof(texels));
    }
    static V3 rgb[32768];
    for(unsigned i=0;i<n;i++){
        rgb[i]=m.vertices[i].color;
        if(!skin)continue;
        const Dress &d=m.dress[i];
        int part=-1;
        for(int j=0;j<3;j++)if(d.mask[j])part=j;
        if(d.mask[0] || (d.mask[3] && SKIN_FULL[skin]))part=0;
        if(part<0)continue;
        u32 c=SKIN_C[skin][part];
        rgb[i]=v3(linear[(c>>16)&255],linear[(c>>8)&255],linear[c&255]);
    }
    g.color[skin]=upload(rgb,n*sizeof(V3));
    __asm__ volatile("sync" ::: "memory");
    g.ready[skin]=!failed;
}

bool gpu_init(gcmContextData *context){
    ctx=context;
    static_assert(native::FanOffset>=SceneBytes+SkinBytes+640*480*4+64,"audience stream");
    static_assert(sizeof(Packed)==24 && sizeof(V3)==12,"RSX attribute layout");
    static_assert(3*32768*sizeof(WorldVertex)<=SkinBytes,"three player streams");
    static_assert(150000*sizeof(FlatVertex)<=SceneBytes,"scene budget");
    world.init(world_vp,u64(world_vp_end)-u64(world_vp),model_fp,u64(model_fp_end)-u64(model_fp));
    solid.init(rigid_vp,u64(rigid_vp_end)-u64(rigid_vp),layer_fp,u64(layer_fp_end)-u64(layer_fp));
    stands.init(stands_vp,u64(stands_vp_end)-u64(stands_vp),stands_fp,u64(stands_fp_end)-u64(stands_fp));
    flat.init(flat_vp,u64(flat_vp_end)-u64(flat_vp),layer_fp,u64(layer_fp_end)-u64(layer_fp));
    dressingProgram.init(dressing_vp,u64(dressing_vp_end)-u64(dressing_vp),dressing_fp,u64(dressing_fp_end)-u64(dressing_fp));
    fabric.init(model_vp,u64(model_vp_end)-u64(model_vp),fabric_fp,u64(fabric_fp_end)-u64(fabric_fp));
    fabricGame.init(model_vp,u64(model_vp_end)-u64(model_vp),fabric_game_fp,u64(fabric_game_fp_end)-u64(fabric_game_fp));
    battle.init(model_vp,u64(model_vp_end)-u64(model_vp),combat_fp,u64(combat_fp_end)-u64(combat_fp));
    model.init(model_vp,u64(model_vp_end)-u64(model_vp),model_fp,u64(model_fp_end)-u64(model_fp));
    layer.init(canvas_vp,u64(canvas_vp_end)-u64(canvas_vp),canvas_fp,u64(canvas_fp_end)-u64(canvas_fp));
    if(failed)return false;
    depth=upload(nullptr,1280*720*4);
    for(int k=0;k<6;k++){
        Model &m=models[k];
        GpuMesh &g=meshes[k];
        unsigned n=m.source->vertices;
        static Cloth cloth[32768];
        if(n>32768)return false;
        for(unsigned i=0;i<n;i++){
            const Dress &d=m.dress[i];
            memcpy(cloth[i].uv,d.uv,sizeof(d.uv));
            cloth[i].mask[0]=d.mask[0];
            cloth[i].mask[1]=d.mask[3]*(1-d.mask[0]);
        }
        g.cloth=upload(cloth,n*sizeof(Cloth));
        Packed *v=new Packed[n];
        for(int j=0;j<19;j++)
            for(unsigned i=m.first[j];i<m.first[j+1];i++)
                v[i]={m.vertices[i].p,m.vertices[i].n};
        g.vb=upload(v,n*sizeof(Packed));
        delete[] v;
        g.ib=upload(m.indices,m.source->indices*2);
        g.count=m.lod?m.lowCount:m.source->indices;
        g.lod=m.lod?upload(m.lod,g.count*2):g.ib;
        if(!g.full.init(m,m.indices,m.source->indices))return false;
        if(m.lod){
            if(!g.low.init(m,m.lod,m.lowCount))return false;
        }else g.low=g.full;
        cacheColors(k,0);
    }
    return !failed;
}

// Lobby pixels change only on selection. Each flip owns its DMA source.
void gpu_begin(u32 target,bool lobby,int star,int slot,u32 *pixels,u32 address){
    gpu_draws=0;
    lobbyScene=lobby;
    frameAddress=address;
    native::stage();
    flipSlot=slot;
    r_set_batch(nullptr);
    const bool room=lobby && star==-5;
    if(lobby && !room && (currentStar[slot]!=star || revision[slot]!=lobbyRevision)){
        preparePaper(star);
        if(lobbyLayer && currentStar[slot]>=0 && baseRevision[slot]==lobbyBase){
            for(int y=80;y<232;y++)
                memcpy(pixels+y*912+648,safePaper+y*912+648,264*4);
        }else memcpy(pixels,safePaper,sizeof(safePaper));
        baseRevision[slot]=lobbyBase;
        revision[slot]=lobbyRevision;
    }
    currentStar[slot]=lobby?star:-2;
    __asm__ volatile("sync" ::: "memory");
    unsigned dmaStart=timing::meter().now();
    if(lobby && !room)rsxSetTransferData(ctx,GCM_TRANSFER_MAIN_TO_LOCAL,target+(Y*1280+X)*4,1280*4,address,W*4,W*4,H);
    if(lobby && !room)timing::meter().end(timing::Dma,dmaStart);
    gcmSurface s={};
    s.colorFormat=GCM_SURFACE_X8R8G8B8;s.colorTarget=GCM_SURFACE_TARGET_0;
    s.colorOffset[0]=target;s.colorPitch[0]=1280*4;
    for(int i=1;i<4;i++)s.colorPitch[i]=64;
    s.depthFormat=GCM_SURFACE_ZETA_Z24S8;s.depthOffset=depth;s.depthPitch=1280*4;
    s.type=GCM_SURFACE_TYPE_LINEAR;s.antiAlias=GCM_SURFACE_CENTER_1;
    s.width=1280;s.height=720;
    rsxSetSurface(ctx,&s);
    rsxSetColorMask(ctx,GCM_COLOR_MASK_R|GCM_COLOR_MASK_G|GCM_COLOR_MASK_B|GCM_COLOR_MASK_A);
    rsxSetDepthWriteEnable(ctx,1);
    rsxSetScissor(ctx,0,0,1280,720);

    rsxSetClearDepthStencil(ctx,0xffffff00);
    rsxSetClearColor(ctx,0xff000000);
    rsxClearSurface(ctx,lobby && !room?GCM_CLEAR_Z:GCM_CLEAR_M);
    float scale[]={W*.5f,-H*.5f,.5f,0},bias[]={640,360,.5f,0};
    rsxSetViewport(ctx,X,Y,W,H,0,1,scale,bias);
    rsxSetScissor(ctx,X,Y,W,H);
    if(fightWide){
        float full[]={608,-H*.5f,.5f,0};
        rsxSetViewport(ctx,32,Y,1216,H,0,1,full,bias);
        rsxSetScissor(ctx,32,Y,1216,H);
    }
    rsxSetBlendEnable(ctx,0);
    rsxSetDepthTestEnable(ctx,1);
    rsxInvalidateVertexCache(ctx);
    if((!lobby || room) && opaqueEnd){
        rsxSetDepthFunc(ctx,GCM_LEQUAL);
        rsxSetCullFaceEnable(ctx,0);
        (room?dressingProgram:flat).use();
        if(room){
            if(!roomReady){
                const FlatVertex *mesh=r_furniture();
                const unsigned *atlas=r_wardrobe_texture();
                if(mesh && atlas && !failed){
                    roomGeometry=upload(mesh,vestdata::vertices*sizeof(FlatVertex));
                    roomTexture=upload(atlas,vestdata::atlasBytes);
                    __asm__ volatile("sync" ::: "memory");
                    roomReady=!failed;
                }
            }
            alignas(16) float sun[4];
            r_dressing_sun(sun);
            Mat4 wide=r_projection_view();
            for(int i=0;i<4;i++)wide.m[i]*=.75f;
            float full[]={608,-H*.5f,.5f,0};
            rsxSetViewport(ctx,32,Y,1216,H,0,1,full,bias);
            rsxSetScissor(ctx,32,Y,1216,H);
            rsxLoadVertexProgramParameterBlock(ctx,0,4,wide.m);
            rsxLoadVertexProgramParameterBlock(ctx,4,1,sun);
            if(roomReady){
                gcmTexture tex={};
                tex.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN|GCM_TEXTURE_FORMAT_NRM;
                tex.mipmap=1;tex.dimension=GCM_TEXTURE_DIMS_2D;tex.remap=0xaae4;
                tex.width=512;tex.height=864;tex.depth=1;tex.pitch=512*4;
                tex.location=GCM_LOCATION_RSX;tex.offset=roomTexture;
                rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
                rsxLoadTexture(ctx,1,&tex);
                rsxTextureControl(ctx,1,1,0,0,GCM_TEXTURE_MAX_ANISO_1);
                rsxTextureFilter(ctx,1,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);
                const u8 edge=GCM_TEXTURE_CLAMP_TO_EDGE;
                rsxTextureWrapMode(ctx,1,edge,edge,edge,0,GCM_TEXTURE_ZFUNC_NEVER,0);
                bind(0,roomGeometry,32,4);
                bind(3,roomGeometry+16,32,4);
                rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLES,0,vestdata::vertices);
                gpu_draws++;
            }
        }
        auto stream=[&](unsigned first,unsigned count){
            if(!count)return;
            bind(0,address,32,4,GCM_LOCATION_CELL);
            bind(3,address+16,32,4,GCM_LOCATION_CELL);
            rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLES,first,count);
            ++gpu_draws;
        };
        if(native::used || native::fanCount){
            stream(0,native::skyEnd);
            native::draw();
            stream(native::skyEnd,opaqueEnd-native::skyEnd);
        }else stream(0,opaqueEnd);
        if(room){
            rsxTextureControl(ctx,1,0,0,0,GCM_TEXTURE_MAX_ANISO_1);
            rsxSetViewport(ctx,X,Y,W,H,0,1,scale,bias);
            rsxSetScissor(ctx,X,Y,W,H);
        }
    }
    rsxSetDepthFunc(ctx,GCM_LESS);
    rsxSetFrontFace(ctx,GCM_FRONTFACE_CCW);
    rsxSetCullFaceEnable(ctx,1);
    (cpuSkin?world:model).use();

    rsxLoadVertexProgramParameterBlock(ctx,cpuSkin?0:3,4,projection.m);
}

void gpu_effects(){
    if(lobbyScene || scene.count==opaqueEnd)return;
    rsxSetDepthWriteEnable(ctx,0);
    rsxSetCullFaceEnable(ctx,0);
    rsxSetBlendEnable(ctx,1);
    rsxSetBlendFunc(ctx,GCM_SRC_ALPHA,GCM_ONE_MINUS_SRC_ALPHA,GCM_ONE,GCM_ZERO);
    flat.use();
    bind(0,frameAddress,32,4,GCM_LOCATION_CELL);
    bind(3,frameAddress+16,32,4,GCM_LOCATION_CELL);
    rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLES,opaqueEnd,scene.count-opaqueEnd);
    gpu_draws++;
}

int gpu_fighter(const Fighter &f,float ghost,float rim,V3 eye){
    if(unsigned(f.idx)>=6 || unsigned(f.skin)>=11)return 0;
    GpuMesh &g=meshes[f.idx];
    auto &timer=timing::meter();
    unsigned start=timer.now();
    cacheColors(f.idx,f.skin);
    timer.end(timing::Light,start);
    start=timer.now();
    if(cpuSkin){
        const Model &m=models[f.idx];
        if(player>=3)return 0;
        const unsigned skinCursor=SceneBytes+player*MB;
        if(skinWorld(m,f,(WorldVertex*)(frame+skinCursor),poses[flipSlot][player])){
            __asm__ volatile("sync" ::: "memory");
            rsxInvalidateVertexCache(ctx);
        }
        player++;
        bind(0,frameAddress+skinCursor,24,3,GCM_LOCATION_CELL);
        bind(2,frameAddress+skinCursor+12,24,3,GCM_LOCATION_CELL);
    }else{
        bind(0,g.vb,24,3);
        bind(2,g.vb+12,24,3);
    }
    timer.end(timing::Skin,start);
    start=timer.now();
    bind(3,g.color[g.ready[f.skin]?f.skin:0],12,3);
    bind(4,g.cloth,24,4);
    bind(5,g.cloth+16,24,2);
    bool cloth=f.skin && g.ready[f.skin];
    const Program &body=cloth?(lobbyScene?fabric:fabricGame):(lobbyScene?model:battle);
    if(cloth){
        gcmTexture tex={};
        tex.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN|GCM_TEXTURE_FORMAT_NRM;
        tex.mipmap=1;tex.dimension=GCM_TEXTURE_DIMS_2D;tex.remap=0xaae4;
        tex.width=256;tex.height=256;tex.depth=1;tex.pitch=1024;
        tex.location=GCM_LOCATION_RSX;tex.offset=textile[f.skin];
        rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
        rsxLoadTexture(ctx,1,&tex);
        rsxTextureControl(ctx,1,1,0,0,GCM_TEXTURE_MAX_ANISO_1);
        rsxTextureFilter(ctx,1,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);
        const u8 repeat=GCM_TEXTURE_REPEAT;
        rsxTextureWrapMode(ctx,1,repeat,repeat,repeat,0,GCM_TEXTURE_ZFUNC_NEVER,0);
    }
    rsxLoadFragmentProgramLocation(ctx,&body.fp,body.frag,GCM_LOCATION_RSX);
    const V3 root=f.nodes[N_ROOT].pos;
    float distance=v3_len(v3_sub(eye,root));
    bool far=distance>10 && (!lobbyScene || ghost>.5f);
    u32 count=far?g.count:models[f.idx].source->indices;
    static const V3 colors[]={{1,.07f,.31f},{.01f,.37f,.08f},{.023f,.07f,.75f},
                             {.26f,.036f,.69f},{.93f,.33f,.007f},{.007f,.51f,.46f}};
    V3 bc=colors[f.idx];
    float params[]={eye.x,eye.y,eye.z,1,0,ghost,float(f.skin==3 || f.skin==6),0,bc.x,bc.y,bc.z,float(SKIN_FULL[f.skin])};
    rsxLoadVertexProgramParameterBlock(ctx,cpuSkin?4:7,3,params);
    rsxSetCullFace(ctx,GCM_CULL_BACK);
    auto draw=[&](bool low){
        if(!cpuSkin){(low?g.low:g.full).draw(f);return;}
        rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,low?g.lod:g.ib,
                          low?g.count:models[f.idx].source->indices,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);
        gpu_draws++;
    };
    draw(far);
    if(cloth)rsxTextureControl(ctx,1,0,0,0,GCM_TEXTURE_MAX_ANISO_1);
    timer.end(timing::Raster,start);
    // Skip the shell for dimmed silhouettes.
    if(ghost<.5f){
        start=timer.now();
        // Ink is constant. Reuse the colour-only FP, retaining VP and bones.
        rsxLoadFragmentProgramLocation(ctx,&flat.fp,flat.frag,GCM_LOCATION_RSX);
        float ink[]={ .028f,0,0,1};
        rsxLoadVertexProgramParameterBlock(ctx,cpuSkin?5:8,1,ink);
        rsxSetDepthWriteEnable(ctx,0);
        rsxSetCullFace(ctx,GCM_CULL_FRONT);
        draw(far);
        rsxSetDepthWriteEnable(ctx,1);
        timer.end(timing::Ink,start);
        count*=2;
    }
    return count/3;
}

// Each flip owns a linear ARGB surface in mapped Cell memory. The PPU
// writes directly to that surface. No expansion into per-colour geometry.
void gpu_ui(void *buffer,u32 address){
    gpu_ui_lost=0;
    if(!buffer || (address&127) || !ctx || !layer.v){++gpu_ui_lost;return;}
    if(fightWide){
        float scale[]={W*.5f,-H*.5f,.5f,0},bias[]={640,360,.5f,0};
        rsxSetViewport(ctx,X,Y,W,H,0,1,scale,bias);
        rsxSetScissor(ctx,X,Y,W,H);
    }
    constexpr unsigned size=640*480*4;
    const float vertices[]={-1,1,0,0, -1,-1,0,1, 1,-1,1,1, 1,1,1,0};
    static_assert(size+sizeof(vertices)<=UiBytes,"canvas bounds");
    memcpy((u8*)buffer+size,vertices,sizeof(vertices));
    __asm__ volatile("sync" ::: "memory");
    rsxSetCullFaceEnable(ctx,0);
    rsxSetDepthTestEnable(ctx,0);
    rsxSetDepthWriteEnable(ctx,0);
    rsxSetBlendEnable(ctx,1);
    rsxSetBlendFunc(ctx,GCM_SRC_ALPHA,GCM_ONE_MINUS_SRC_ALPHA,GCM_ONE,GCM_ZERO);
    layer.use();
    gcmTexture tex={};
    tex.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN|GCM_TEXTURE_FORMAT_NRM;
    tex.mipmap=1;
    tex.dimension=GCM_TEXTURE_DIMS_2D;
    tex.remap=0xaae4; // identity ARGB
    tex.width=640;tex.height=480;tex.depth=1;tex.pitch=640*4;
    tex.location=GCM_LOCATION_CELL;
    tex.offset=address;
    rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
    rsxLoadTexture(ctx,1,&tex);
    rsxTextureControl(ctx,1,1,0,0,GCM_TEXTURE_MAX_ANISO_1);
    rsxTextureFilter(ctx,1,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);
    const u8 edge=GCM_TEXTURE_CLAMP_TO_EDGE;
    rsxTextureWrapMode(ctx,1,edge,edge,edge,0,GCM_TEXTURE_ZFUNC_NEVER,0);
    rsxInvalidateVertexCache(ctx);
    bind(0,address+size,16,2,GCM_LOCATION_CELL);
    bind(3,address+size+8,16,2,GCM_LOCATION_CELL);
    rsxDrawVertexArray(ctx,GCM_TYPE_QUADS,0,4);
    rsxTextureControl(ctx,1,0,0,0,GCM_TEXTURE_MAX_ANISO_1);
}
