#include "gpu.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#define ASSET(name,path) extern const u8 name[]; \
    __asm__(".section .rodata\n.balign 128\n.globl " #name "\n" #name ":\n.incbin \"assets/" path "\"\n.section .text\n")
static u8 *loadAsset(const char *name,long expected){
    char path[128];
    snprintf(path,sizeof(path),"/dev_hdd0/game/TCPS30001/USRDIR/%s",name);
    FILE *fp=fopen(path,"rb");
    if(!fp)return nullptr;
    u8 *p=(u8*)malloc(expected);
    bool ok=p && fread(p,1,expected,fp)==(size_t)expected;
    fclose(fp);
    if(!ok){free(p);return nullptr;}
    return p;
}
ASSET(model_vp,"model.vpo");
ASSET(model_fp,"model.fpo");
ASSET(layer_vp,"layer.vpo");
ASSET(layer_fp,"layer.fpo");

extern const Mat4 &r_projection_view();
extern const int boneNode[19];
static gcmContextData *ctx;
static u32 depth,background,names,quad,patterns;
static bool failed;

static u32 upload(const void *src,u32 size) {
    void *p=rsxMemalign(128,size);
    u32 addr=0;
    if(!p || rsxAddressToOffset(p,&addr)!=0){failed=true;return 0;}
    if(src) memcpy(p,src,size);
    return addr;
}

// Adapt the big-endian RSXS container to the bundled cgcomp-era PSL1GHT.
struct Program {
    rsxVertexProgram vp;
    rsxFragmentProgram fp;
    const u32 *v;
    u32 frag;
    void init(const u8 *vertex,const u8 *fragment) {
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
static Program model,layer;
struct Bone {u32 count; V3 bind;};
struct Source {u32 vertices,indices; Bone joint[19];};
struct Model {const Source *src;u32 vb,ib,uv;};
static Model models[6];

bool gpu_init(gcmContextData *context){
    ctx=context;
    model.init(model_vp,model_fp);
    layer.init(layer_vp,layer_fp);
    depth=upload(nullptr,1280*720*4);
    u8 *stage=loadAsset("lobby.argb",960*720*4);
    u8 *stars=loadAsset("stars.argb",6*320*144*4);
    u8 *roster=loadAsset("roster.bin",7721304);
    u8 *dresses=loadAsset("dress.bin",5260864);
    u8 *maps=loadAsset("patterns.argb",9*256*256*4);
    if(!stage || !stars || !roster || !dresses || !maps)return false;
    patterns=upload(maps,9*256*256*4);
    free(maps);
    const u8 *uv=dresses;
    background=upload(stage,960*720*4);
    names=upload(stars,6*320*144*4);
    free(stage);free(stars);
    const float q[]={-1,1,0,1,0,0, -1,-1,0,1,0,1, 1,1,0,1,1,0, 1,-1,0,1,1,1};
    quad=upload(q,sizeof(q));
    const u8 *data=roster;
    for(auto &m:models){
        m.src=(const Source*)data;
        data+=sizeof(Source);
        m.uv=upload(uv,m.src->vertices*32);
        uv+=m.src->vertices*32;
        m.vb=upload(data,m.src->vertices*36);
        data+=m.src->vertices*36;
        m.ib=upload(data,m.src->indices*2);
        data+=(m.src->indices*2+3)&~3u;
    }
    free(dresses);
    return !failed;
}
static void viewport(int x=160,int y=0,int w=960,int h=720){
    float scale[]={w*.5f,-h*.5f,.5f,0},bias[]={x+w*.5f,y+h*.5f,.5f,0};
    rsxSetViewport(ctx,x,y,w,h,0,1,scale,bias);
    rsxSetScissor(ctx,x,y,w,h);
}
static void texture(u32 addr,int w,int h,u8 location,int wrap){
    gcmTexture t={};
    t.format=GCM_TEXTURE_FORMAT_A8R8G8B8|GCM_TEXTURE_FORMAT_LIN;
    t.mipmap=1;t.dimension=GCM_TEXTURE_DIMS_2D;t.remap=0xaae4;
    t.width=w;t.height=h;t.depth=1;t.location=location;t.pitch=w*4;t.offset=addr;
    rsxLoadTexture(ctx,0,&t);
    rsxTextureControl(ctx,0,1,0,0,GCM_TEXTURE_MAX_ANISO_1);
    rsxTextureFilter(ctx,0,0,GCM_TEXTURE_LINEAR,GCM_TEXTURE_LINEAR,GCM_TEXTURE_CONVOLUTION_QUINCUNX);
    rsxTextureWrapMode(ctx,0,wrap,wrap,wrap,0,GCM_TEXTURE_ZFUNC_LESS,0);
}
static void plane(u32 addr,int w,int h,u8 location){
    texture(addr,w,h,location,GCM_TEXTURE_CLAMP_TO_EDGE);
    rsxBindVertexArrayAttrib(ctx,0,0,quad,24,4,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(ctx,8,0,quad+16,24,2,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    rsxDrawVertexArray(ctx,GCM_TYPE_TRIANGLE_STRIP,0,4);
}
void gpu_begin(u32 target,bool lobby,u32 pixels){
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
    rsxSetClearColor(ctx,0xff000000);rsxSetClearDepthStencil(ctx,0xffffff00);
    rsxClearSurface(ctx,GCM_CLEAR_M);
    viewport();
    rsxSetBlendEnable(ctx,0);rsxSetCullFaceEnable(ctx,0);
    rsxSetDepthTestEnable(ctx,0);rsxSetDepthWriteEnable(ctx,0);
    rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
    layer.use();
    if(lobby)plane(background,960,720,GCM_LOCATION_RSX);
    else plane(pixels,640,480,GCM_LOCATION_CELL);
    rsxSetDepthTestEnable(ctx,1);rsxSetDepthWriteEnable(ctx,1);
    rsxSetDepthFunc(ctx,GCM_LESS);
    rsxSetFrontFace(ctx,GCM_FRONTFACE_CCW);rsxSetCullFaceEnable(ctx,1);
    model.use();
}
static V3 localDir(const Mat4 &m,V3 d){
    const float *a=m.m;
    return v3_norm(v3(a[0]*d.x+a[4]*d.y+a[8]*d.z,a[1]*d.x+a[5]*d.y+a[9]*d.z,a[2]*d.x+a[6]*d.y+a[10]*d.z));
}
int gpu_fighter(const Fighter &f,float ghost,float rim,V3 eye){
    const Model &m=models[f.idx];
    const int skin=f.skin;
    texture(patterns+skin*256*256*4,256,256,GCM_LOCATION_RSX,GCM_TEXTURE_REPEAT);
    rsxBindVertexArrayAttrib(ctx,9,0,m.uv,32,4,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(ctx,10,0,m.uv+16,32,4,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    static const u32 original[6][3]={
        {0xff4b97,0xffd3e2,0xa90f4f},{0x17a34f,0xd6f07a,0x0a5a33},
        {0x2a4be0,0xf6ead0,0x14237a},{0x8b35d9,0xfff3df,0x3f1273},
        {0xf79a14,0xfff0cf,0x7a3606},{0x14bdb4,0xfff6ea,0x0a5662}
    };
    float colors[12]={};
    for(int i=0;i<3;i++){
        u32 rgb=skin?SKIN_C[skin][i]:original[f.idx][i];
        for(int k=0;k<3;k++){
            float x=((rgb>>(16-8*k))&255)/255.f;
            colors[4*i+k]=x<=.04045f?x/12.92f:powf((x+.055f)/1.055f,2.4f);
        }
    }
    colors[3]=skin && SKIN_FULL[skin];
    colors[7]=skin==3 || skin==6;
    rsxLoadVertexProgramParameterBlock(ctx,7,3,colors);
    rsxBindVertexArrayAttrib(ctx,0,0,m.vb,36,3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(ctx,2,0,m.vb+12,36,3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    rsxBindVertexArrayAttrib(ctx,3,0,m.vb+24,36,3,GCM_VERTEX_DATA_TYPE_F32,GCM_LOCATION_RSX);
    for(int pass=0;pass<2;pass++){
        rsxSetCullFace(ctx,pass?GCM_CULL_FRONT:GCM_CULL_BACK);
        u32 offset=m.ib;
        for(int j=0;j<19;j++){
            const Bone &bone=m.src->joint[j];
            if(!bone.count)continue;
            Mat4 world=f.nodes[boneNode[j]].world;
            V3 view=localDir(world,v3_sub(eye,v3(world.m[3],world.m[7],world.m[11])));
            V3 light=localDir(world,v3(5,19,11.5f)),pivot;
            mat4_dir(&world,bone.bind,&pivot);
            world.m[3]-=pivot.x;world.m[7]-=pivot.y;world.m[11]-=pivot.z;
            Mat4 clip;
            mat4_mul(&clip,&r_projection_view(),&world);
            float params[]={light.x,light.y,light.z,v3_dot(light,view),view.x,view.y,view.z,0,
                            pass?.014f:0,ghost,rim,float(pass)};
            rsxLoadVertexProgramParameterBlock(ctx,0,4,clip.m);
            rsxLoadVertexProgramParameterBlock(ctx,4,3,params);
            rsxDrawIndexArray(ctx,GCM_TYPE_TRIANGLES,offset,bone.count,GCM_INDEX_TYPE_16B,GCM_LOCATION_RSX);
            offset+=bone.count*2;
        }
    }
    return m.src->indices/3;
}
void gpu_ui(int star,u32 pixels,bool overlay){
    rsxSetCullFaceEnable(ctx,0);rsxSetDepthTestEnable(ctx,0);rsxSetDepthWriteEnable(ctx,0);
    rsxSetBlendEnable(ctx,1);rsxSetBlendFunc(ctx,GCM_SRC_ALPHA,GCM_ONE_MINUS_SRC_ALPHA,GCM_ONE,GCM_ZERO);
    layer.use();
    if(star>=0){
        viewport(800,80,320,144);
        plane(names+star*320*144*4,320,144,GCM_LOCATION_RSX);
    }
    if(overlay){
        viewport();
        rsxInvalidateTextureCache(ctx,GCM_INVALIDATE_TEXTURE);
        plane(pixels,640,480,GCM_LOCATION_CELL);
    }
}
