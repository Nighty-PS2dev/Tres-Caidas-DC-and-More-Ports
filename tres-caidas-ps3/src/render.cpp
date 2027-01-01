#include "timing.h"
#include "render.h"
#include "resolve.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>
#include <vector>

#define W 640
#define H 480

alignas(128) static uint32_t local_fb[W * H];
static uint32_t *fb = local_fb;
void r_set_framebuffer(uint32_t *pixels) { fb = pixels ? pixels : local_fb; }

static SceneBatch *batch;
void r_set_batch(SceneBatch *b){batch=b;}
void SceneBatch::triangle(const float *a,const float *b,const float *c,uint32_t color){
    if(count+3>capacity){++dropped;return;}
    FlatVertex v={0,0,0,1,((color>>16)&255)/255.f,((color>>8)&255)/255.f,
                  (color&255)/255.f,(color>>24)/255.f};
    for(auto p:{a,b,c}){
        v.x=p[0];v.y=p[1];v.z=p[2];v.w=p[3];
        data[count++]=v;
    }
}

// Recover the camera's OpenGL depth from the legacy 64/w screen coordinate.
static void screenPoint(float *p,float x,float y,float z){
    p[0]=x/320-1;p[1]=1-y/240;
    p[2]=(60.f+.12f-2*.12f*60.f*z/64)/(60.f-.12f);
    p[3]=1;
}
alignas(128) static float zbuf[W * H];

static Mat4 s_vp;
static V3 s_eye;
static V3 s_light = { 5.f, 19.f, 11.5f };
static int sky_mode = 0;

static int s_budget = 30000;
static int s_faces_total;
static int s_tris_total;

void r_budget_begin(int n) { s_budget = n; s_faces_total = 0; s_tris_total = 0; }
int r_budget_left(void) { return s_budget; }
int r_faces_total(void) { return s_faces_total; }
int r_tris_total(void) { return s_tris_total; }

uint32_t *r_fb(void) { return fb; }
int r_fb_w(void) { return W; }
int r_fb_h(void) { return H; }

void r_fb_clear(void) {
    std::fill_n(fb, W*H, 0xff1d0b1fu);
    std::fill_n(zbuf, W*H, 0.f);
}

// All meshes and effects use flat shading. Walk half-open spans so shared
// edges are covered exactly once, including translucent quads.
// A monochrome outline needs only the closest shell sample. The worker
// owns this plane until resolve, never reading the live scene or batch.
alignas(128) static float shellDepth[W*H];
static int inkLeft[H],inkRight[H];
void r_ink_begin(){
    std::fill_n(inkLeft,H,W);
    std::fill_n(inkRight,H,0);
}
void r_ink_resolve(){
    for(int y=0;y<H;y++){
        int end=y*W+inkRight[y];
        int i=y*W+inkLeft[y];
#if defined(__ALTIVEC__) || defined(TEST_SIMD)
        // Both depth planes are aligned. UI callers may supply unaligned color.
        for(;i<end && (i&3);i++){
            if(shellDepth[i]>zbuf[i])fb[i]=0xff1d0b1f;
            shellDepth[i]=0;
        }
        for(;i+4<=end;i+=4){
            Depth4 &shell=*(Depth4*)(shellDepth+i);
            Color4 dst;
            memcpy(&dst,fb+i,16);
            dst=resolveInk(shell,*(Depth4*)(zbuf+i),dst);
            memcpy(fb+i,&dst,16);
            shell=Depth4{};
        }
#endif
        for(;i<end;i++){
            if(shellDepth[i]>zbuf[i])fb[i]=0xff1d0b1f;
            shellDepth[i]=0;
        }
    }
}
// Separate depth allows the featured fighter to use shellDepth between
// the two background actors. Strict > preserves submission order on ties.
alignas(128) static float actorDepth[W*H];
alignas(128) static uint32_t actorPixels[W*H];
static int actorLeft[H],actorRight[H];
void r_actor_begin(){
    std::fill_n(actorLeft,H,W);
    std::fill_n(actorRight,H,0);
}
void r_actor_merge(bool commit){
    for(int y=0;y<H;y++){
        int i=y*W+actorLeft[y],end=y*W+actorRight[y];
        if(!commit){
            if(i<end)std::fill(actorDepth+i,actorDepth+end,0.f);
            continue;
        }
#if defined(__ALTIVEC__) || defined(TEST_SIMD)
        // Round outward only for the private plane, whose unused lanes are
        // clear. Scene depth is nonnegative and ties belong to the scene.
        for(i &= ~3;i<end;i+=4){
            Depth4 &src=*(Depth4*)(actorDepth+i);
            Depth4 &dst=*(Depth4*)(zbuf+i);
            Color4 old;
            memcpy(&old,fb+i,16);
            auto win=src>dst;
            Color4 out=win?*(Color4*)(actorPixels+i):old;
            dst=win?src:dst;
            memcpy(fb+i,&out,16);
            src=Depth4{};
        }
#else
        for(;i<end;i++){
            if(actorDepth[i]>zbuf[i]){
                zbuf[i]=actorDepth[i];
                fb[i]=actorPixels[i];
            }
            actorDepth[i]=0;
        }
#endif
    }
}
template<bool ink,bool actor=false>
static inline void scan(float x0,float y0,float z0,uint32_t color,
                       float x1,float y1,float z1,float x2,float y2,float z2,int mode){
    float *depth=actor?actorDepth:ink?shellDepth:zbuf;
    uint32_t *pixels=actor?actorPixels:fb;
    if (y0>y1) { std::swap(y0,y1); std::swap(x0,x1); std::swap(z0,z1); }
    if (y1>y2) { std::swap(y1,y2); std::swap(x1,x2); std::swap(z1,z2); }
    if (y0>y1) { std::swap(y0,y1); std::swap(x0,x1); std::swap(z0,z1); }
    int top = pixelEdge(y0,H);
    int end = pixelEdge(y2,H);
    if (top >= end) return;
    float area = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0);
    if (fabsf(area)<1e-7f) return;
    float dzdx=0,zSlope=0;
    bool pendingDepth=true;
    float longSlope = (x2-x0)/(y2-y0);
    float upper = top+.5f<y1 && y1>y0 ? (x1-x0)/(y1-y0) : 0;
    float lower = end-.5f>=y1 && y2>y1 ? (x2-x1)/(y2-y1) : 0;
    for (int y=top; y<end; ++y) {
        float fy = y+.5f;
        float a = x0+(fy-y0)*longSlope;
        float b = fy<y1 ? x0+(fy-y0)*upper : x1+(fy-y1)*lower;
        int left = pixelEdge(std::min(a,b),W);
        int right = pixelEdge(std::max(a,b),W);
        if(left>=right)continue;
        // Subpixel faces often miss every sample. Defer both divisions.
        if(pendingDepth){
            dzdx=((z1-z0)*(y2-y0)-(z2-z0)*(y1-y0))/area;
            zSlope=(z2-z0)/(y2-y0);
            pendingDepth=false;
        }
        float z = z0+(fy-y0)*zSlope+(left+.5f-a)*dzdx;
        int i=y*W+left, stop=y*W+right;
        if(actor){
            actorLeft[y]=std::min(actorLeft[y],left);
            actorRight[y]=std::max(actorRight[y],right);
        }
        if(ink){
            inkLeft[y]=std::min(inkLeft[y],left);
            inkRight[y]=std::max(inkRight[y],right);
        }
        if (!mode || mode==3) {
#if defined(__ALTIVEC__) || defined(TEST_SIMD)
            if(stop-i>=16){
                typedef float Depth __attribute__((vector_size(16),may_alias));
                typedef uint32_t Pixels __attribute__((vector_size(16),may_alias));
                for(;i<stop && (i&3);++i,z+=dzdx)
                    if(z>depth[i]){if(!mode)depth[i]=z;if(!ink)pixels[i]=color;}
                Depth depths={z,z+dzdx,z+2*dzdx,z+3*dzdx};
                Pixels fill={color,color,color,color};
                for(;i+4<=stop;i+=4){
                    Depth &old=*(Depth*)(depth+i);
                    Pixels dst;
                    if(!ink)memcpy(&dst,pixels+i,16);
                    auto mask=depths>old;
                    if(!mode)old=mask?depths:old;
                    if(!ink)dst=mask?fill:dst;
                    if(!ink)memcpy(pixels+i,&dst,16);
                    depths+=4*dzdx;
                }
                z=depths[0];
            }
#endif
            for (;i<stop;++i,z+=dzdx)
                if (z>depth[i]) { if(!mode)depth[i]=z; if(!ink)pixels[i]=color; }
        } else if (mode==1) {
            for (;i<stop;++i) pixels[i]=blend_pixel(pixels[i],color,color>>24);
        } else {
            for (;i<stop;++i) {
                unsigned sum=(pixels[i]&0xfefefe)+(color&0xfefefe);
                unsigned carry=sum&0x1010100;
                pixels[i]=0xff000000u | sum | (carry-(carry>>8));
            }
        }
    }
}

void r_actor_tri(float x,float y,float z,uint32_t color,float u,float v,float w,float a,float b,float c){
    scan<false,true>(x,y,z,color,u,v,w,a,b,c,0);
}
void r_ink_tri(float x,float y,float z,float u,float v,float w,float a,float b,float c){
    scan<true>(x,y,z,0,u,v,w,a,b,c,0);
}
void r_rast_tri(float x0, float y0, float z0, uint32_t color,
                float x1, float y1, float z1, uint32_t,
                float x2, float y2, float z2, uint32_t, int mode) {
    if(batch){
        float a[4],b[4],c[4];
        screenPoint(a,x0,y0,z0);screenPoint(b,x1,y1,z1);screenPoint(c,x2,y2,z2);
        if(mode==2)a[2]=b[2]=c[2]=.99999f;
        batch->triangle(a,b,c,color);
        return;
    }
    scan<false>(x0,y0,z0,color,x1,y1,z1,x2,y2,z2,mode);
}

// Only the crossing path pays for Sutherland-Hodgman. Input x,y,w are
// homogeneous. The standard perspective maps the six planes to +/-w and
// .12 <= w <= 60. A convex clipped triangle needs at most nine vertices.
void r_clip_triangle(const float *a,const float *b,const float *c,uint32_t color,bool cull,int mode){
    struct Point {float x,y,w;};
    Point tmp[2][10];
    int n=0;
    for(auto v:{a,b,c})tmp[0][n++]={v[0],v[1],v[3]};
    for(int plane=0;plane<6;plane++){
        auto dist=[plane](Point p){
            switch(plane){
                case 0:return p.w-.12f;
                case 1:return 60.f-p.w;
                case 2:return p.w+p.x;
                case 3:return p.w-p.x;
                case 4:return p.w+p.y;
                default:return p.w-p.y;
            }
        };
        Point *in=tmp[plane&1],*out=tmp[1-(plane&1)];
        int m=0;
        Point p=in[n-1];
        float d=dist(p);
        for(int i=0;i<n;i++){
            Point q=in[i];
            float e=dist(q);
            if((d<0 && e>0)||(d>0 && e<0)){
                float t=d/(d-e);
                out[m++]={p.x+t*(q.x-p.x),p.y+t*(q.y-p.y),p.w+t*(q.w-p.w)};
            }
            if(e>=0)out[m++]=q;
            p=q;d=e;
        }
        if(m<3)return;
        n=m;
    }
    Point *v=tmp[0];
    for(int i=0;i<n;i++){
        Point p=v[i];
        v[i]={320+320*p.x/p.w,240-240*p.y/p.w,64/p.w};
    }
    for(int i=2;i<n;i++){
        Point p=v[0],q=v[i-1],r=v[i];
        if(cull && (q.x-p.x)*(r.y-p.y)>=(r.x-p.x)*(q.y-p.y))continue;
        r_rast_tri(p.x,p.y,p.w,color,q.x,q.y,q.w,color,r.x,r.y,r.w,color,mode);
    }
}

void r_set_camera(Camera *cam) {
    Mat4 p, v;
    mat4_perspective(&p, cam->fovy, 640.0f / 480.0f, 0.12f, 60.0f);
    mat4_lookat(&v, cam->eye, cam->center, v3(0, 1, 0));
    mat4_mul(&s_vp, &p, &v);
    s_eye = cam->eye;
}

static float tileMin[60*80];
static bool depthPending;
void r_depth_begin(){
    if(batch)return;
#ifdef __PS3__
    extern bool scale_depth(const float*);
    depthPending=scale_depth(zbuf);
#endif
}
void r_depth_collect(){
    if(batch)return;
#ifdef __PS3__
    extern bool scale_collect(float*);
    if(depthPending && scale_collect(tileMin))return;
#endif
    std::fill_n(tileMin,4800,-1.f);
}
// Depth can only increase during the crowd pass. A stale minimum is safe.
static inline float lowerBound(int x,int y){
    float &m=tileMin[(y>>3)*80+(x>>3)];
    if(m<0){
        m=1e30f;
        for(int j=y&~7;j<(y&~7)+8 && m>0;j++){
            const float *row=zbuf+j*W+(x&~7);
            for(int i=0;i<8;i++)m=std::min(m,row[i]);
        }
    }
    return m;
}
// The limb tips stay inside +/-0.96 in XZ and [0,2.62] in Y
// before seat scale. Project the box using homogeneous interval bounds.
bool r_seat_hidden(V3 center,float scale){
    float x,y,z,w;
    mat4_point(&s_vp,center.x,center.y,center.z,&x,&y,&z,&w);
    auto extent=[&](int offset){
        const float *r=s_vp.m+offset;
        return scale*(.97f*(fabsf(r[0])+fabsf(r[2]))+1.34f*fabsf(r[1]));
    };
    float dw=extent(12),nearW=w-dw;
    if(nearW<=.12f)return false;
    float rx=320*(extent(0)+fabsf(x/w)*dw)/nearW;
    float ry=240*(extent(4)+fabsf(y/w)*dw)/nearW;
    return r_hidden(320+320*x/w,240-240*y/w,1+fmaxf(rx,ry),64/nearW);
}
// The depth buffer already contains the opaque ring. Reject a spectator
// only if every sample in its conservative screen bounds is closer.
bool r_hidden(float x,float y,float radius,float nearest){
    int l=std::max(0,int(floorf(x-radius))),r=std::min(W,int(ceilf(x+radius)));
    int t=std::max(0,int(floorf(y-radius))),b=std::min(H,int(ceilf(y+radius)));
    if(l>=r || t>=b)return true;
    if(batch)return false;
    for(int j=t;j<b;j=(j|7)+1)for(int i=l;i<r;i=(i|7)+1){
        if(lowerBound(i,j)>nearest)continue;
        int endX=std::min(r,(i|7)+1),endY=std::min(b,(j|7)+1);
        for(int y0=j;y0<endY;y0++)for(int x0=i;x0<endX;x0++)
            if(zbuf[y0*W+x0]<=nearest)return false;
    }
    return true;
}

void r_set_sky_mode(int m) { sky_mode = m; }

static inline void emit_vert_screen(float *sx, float *sy, float *sz,
                                    float cx, float cy, float cz, float cw) {
    if (cw < 0.05f) { *sx = -1000; *sy = -1000; *sz = 0; return; }
    float invw = 1.0f / cw;
    *sx = 320.0f + cx * invw * 320.0f;
    *sy = 240.0f - cy * invw * 240.0f;
    float z = 64.0f * invw;
    if (z < 0.01f) z = 0.01f;

    *sz = z;
}

int r_project(float wx, float wy, float wz, float *sx, float *sy) {
    float cx, cy, cz, cw;
    mat4_point(&s_vp, wx, wy, wz, &cx, &cy, &cz, &cw);
    if (cw < 0.05f) return 0;
    float invw = 1.0f / cw;
    *sx = 320.0f + cx * invw * 320.0f;
    *sy = 240.0f - cy * invw * 240.0f;
    return 1;
}

int r_project_ex(float wx, float wy, float wz, float *sx, float *sy, float *iz) {
    float cx, cy, cz, cw;
    mat4_point(&s_vp, wx, wy, wz, &cx, &cy, &cz, &cw);
    if (cw < 0.05f) return 0;
    float invw = 1.0f / cw;
    *sx = 320.0f + cx * invw * 320.0f;
    *sy = 240.0f - cy * invw * 240.0f;
    *iz = invw;
    return 1;
}

void r_init(void) {
    s_light = v3_norm(s_light);
    r_fb_clear();
}

void r_draw_sky(int stage) {
    static const unsigned sky[][3]={
        {0xffc213,0xff7417,0xe31266},{0xff8fa8,0xffc58a,0x17a08f},
        {0x2a0a2c,0xa3152f,0xff7a1c},{0x58b7e8,0xc4ecfb,0xffffff},
        {0x0e0828,0x2b1a66,0x6b49c4},{0x5a3aa6,0xff7a6b,0xffc86b},{0x160a36,0x5a2470,0xff8a3c}};
    float SKY_A[3],SKY_B[3],SKY_C[3];
    for(int k=0;k<3;k++){
        int shift=16-k*8;
        SKY_A[k]=((sky[stage][0]>>shift)&255)/255.f;
        SKY_B[k]=((sky[stage][1]>>shift)&255)/255.f;
        SKY_C[k]=((sky[stage][2]>>shift)&255)/255.f;
    }
    const int NB = 24;
    for (int i = 0; i < NB; i++) {
        float v0 = 1.0f - (float)(i + 1) / NB;
        float v1 = 1.0f - (float)i / NB;
        float vm = 0.5f * (v0 + v1);
        float t1 = (vm - 0.42f) / (0.92f - 0.42f);
        if (t1 < 0) t1 = 0;
        if (t1 > 1) t1 = 1;
        t1 = t1 * t1 * (3.0f - 2.0f * t1);
        float t2 = (vm + 0.05f) / (0.5f + 0.05f);
        if (t2 < 0) t2 = 0;
        if (t2 > 1) t2 = 1;
        t2 = t2 * t2 * (3.0f - 2.0f * t2);
        float r = (SKY_C[0] + ((SKY_B[0] + (SKY_A[0] - SKY_B[0]) * t1) - SKY_C[0]) * t2) * 255.0f;
        float g = (SKY_C[1] + ((SKY_B[1] + (SKY_A[1] - SKY_B[1]) * t1) - SKY_C[1]) * t2) * 255.0f;
        float b = (SKY_C[2] + ((SKY_B[2] + (SKY_A[2] - SKY_B[2]) * t1) - SKY_C[2]) * t2) * 255.0f;
        uint32_t argb = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        if(batch){
            float top=1-2.f*i/NB,bottom=1-2.f*(i+1)/NB;
            float a[]={-1,top,1,1},b[]={1,top,1,1},c[]={1,bottom,1,1},d[]={-1,bottom,1,1};
            batch->triangle(a,b,c,argb);batch->triangle(a,c,d,argb);
        }else std::fill(fb + i*W*H/NB, fb + (i+1)*W*H/NB, argb);
    }
    if(!batch)std::fill_n(zbuf, W*H, 0.f);
}

void r_draw_beams(float t) {
    if (sky_mode == 2) {
        static const uint32_t RC[4] = { 0xffc2185b, 0xffffc213, 0xff0c6f7c, 0xff7417a8 };
        for (int k = 0; k < 4; k++) {
            float ph = fmodf(t * 0.09f + (float)k * 0.25f, 1.0f);
            float R = 40.0f + ph * 420.0f;
            float thick = 26.0f * (1.0f - ph) + 5.0f;
            float z = 0.030f + 0.001f * (float)k;
            uint32_t col = RC[k];
            for (int seg = 0; seg < 8; seg++) {
                float a0 = (float)seg * (float)M_PI / 4.0f;
                float a1 = (float)(seg+1) * (float)M_PI / 4.0f;
                float c0c=cosf(a0),s0=sinf(a0),c1=cosf(a1),s1=sinf(a1);
                float r0=R-thick, r1=R;
                float x00=320+c0c*r0, y00=252+s0*r0;
                float x01=320+c1*r0, y01=252+s1*r0;
                float x10=320+c0c*r1, y10=252+s0*r1;
                float x11=320+c1*r1, y11=252+s1*r1;
                r_rast_tri(x00,y00,z,col, x01,y01,z,col, x10,y10,z,col, 2);
                r_rast_tri(x01,y01,z,col, x11,y11,z,col, x10,y10,z,col, 2);
            }
        }
        return;
    }
}

namespace {
struct DistrictBuffer {std::vector<FlatVertex> vertices;};
DistrictBuffer geometry[7];
bool resident;
}
bool r_use_district(int map){
    resident=false;
#if defined(__PS3__) && !defined(RSX_COMPAT)
    if(batch && map>=2){
        extern bool gpu_static_begin(int,const FlatVertex*,unsigned);
        auto &v=geometry[map].vertices;
        resident=gpu_static_begin(map,v.data(),v.size());
    }
#endif
    return resident;
}
void r_bake_district(Part *parts,unsigned count,int map){
    auto &vertices=geometry[map].vertices;
    for(unsigned k=0;k<count;k++){
        Mesh &m=*parts[k].mesh;
        m.baked=new StaticFace[m.nf];
        int last[420];
        std::fill_n(last,m.nv,-1);
        auto point=[&](int i){MVert p=m.v[i];return v3(p.x,p.y,p.z);};
        for(int j=0;j<m.nf;j++){
            MFace f=m.f[j];
            StaticFace &b=m.baked[j];
            V3 a=point(f.i0);
            b.normal=v3_cross(v3_sub(point(f.i1),a),v3_sub(point(f.i2),a));
            float l=fmaxf(0,v3_dot(v3_norm(b.normal),s_light));
            float shade=.60f+.40f*l*l*(3-2*l);
            auto channel=[&](int shift){return unsigned(((f.rgb>>shift)&255)*shade);};
            unsigned r=channel(16),g=channel(8),blue=channel(0);
            b.color=0xff000000u|(r<<16)|(g<<8)|blue;
            int n=0;
            for(int i:{f.i0,f.i1,f.i2}){
                int &id=last[i];
                V3 p=point(i);
                FlatVertex v={p.x,p.y,p.z,1,r/255.f,g/255.f,blue/255.f,1};
                if(id<0 || memcmp(&vertices[id],&v,sizeof(v))){
                    id=vertices.size();
                    vertices.push_back(v);
                }
                b.index[n++]=id;
            }
        }
    }
}
int r_draw_parts(Node *nodes, Part *parts, int nparts) {
    auto &meter=timing::meter();
    static unsigned sample;
    struct Screen {float x,y,z;};
    static Screen screen[420];
    static bool projected[420];
    static float s_wpos[420][3];
    static float s_clip[420][4];
    s_faces_total += 0;
    int s_faces = 0;
    for (int pi = 0; pi < nparts; pi++) {
        Part *pt = &parts[pi];
        Mesh *m = pt->mesh;
        if (!m || m->nv > 420) continue;
        float x1 = ((pt->tint >> 16) & 0xff) / 255.0f;
        float g1 = ((pt->tint >> 8) & 0xff) / 255.0f;
        float b1 = (pt->tint & 0xff) / 255.0f;

        Mat4 world, mvp;
        mat4_mul(&world, &nodes[pt->node].world, &pt->local);
        mat4_mul(&mvp, &s_vp, &world);

        bool measure=meter.active && (++sample%31==0);
        unsigned stamp=measure?meter.now():0;
        bool rejected=false;
        /* frustum cull */
        if (m->nv > 24) {
            if (!m->bok) mesh_bound(m);
            float ccx, ccy, ccz, ccw;
            mat4_point(&mvp, m->bcx, m->bcy, m->bcz, &ccx, &ccy, &ccz, &ccw);
            // Bound each plane with its transformed normal, including scale.
            auto outside=[&](int row,float value){
                const float *w=mvp.m+12,*r=mvp.m+row;
                for(int sign=-1;sign<=1;sign+=2){
                    float d=ccw+sign*value;
                    if(d>=0)continue;
                    V3 normal=v3(w[0]+sign*r[0],w[1]+sign*r[1],w[2]+sign*r[2]);
                    if(d*d>m->br*m->br*v3_dot(normal,normal))return true;
                }
                return false;
            };
            if(outside(0,ccx)||outside(4,ccy)||outside(8,ccz))rejected=true;
        }

        if(measure){
            unsigned end=meter.now();
            meter.sum[timing::Cull]+=31*(end-stamp);
            stamp=end;
        }
        if(rejected)continue;
        if(!resident)for(int i=0;i<m->nv;i++){
            const MVert &v=m->v[i];
            auto dot=[&](const float *q){return q[0]*v.x+q[1]*v.y+q[2]*v.z+q[3];};
            if(!m->baked)for(int k=0;k<3;k++)s_wpos[i][k]=dot(world.m+4*k);
            float *c=s_clip[i];
            for(int k=0;k<4;k++)c[k]=dot(mvp.m+4*k);
            projected[i]=false;
        }
        auto project=[&](int i){
            if(projected[i])return;
            float *c=s_clip[i];
            float inv=1.f/c[3];
            screen[i]={320.f+c[0]*inv*320.f,240.f-c[1]*inv*240.f,64.f*inv};
            projected[i]=true;
        };
        if(measure)meter.sum[timing::Transform]+=31*(meter.now()-stamp);

        for (int fi = 0; fi < m->nf; fi++) {
            MFace *f = &m->f[fi];
            int i0 = f->i0, i1 = f->i1, i2 = f->i2, i3 = f->n==4 ? f->i3 : i2;
            if(unsigned(i0)>=unsigned(m->nv) || unsigned(i1)>=unsigned(m->nv) ||
               unsigned(i2)>=unsigned(m->nv) || unsigned(i3)>=unsigned(m->nv))continue;
            uint32_t argb;
            if(m->baked){
                const StaticFace &face=m->baked[fi];
                const MVert &p=m->v[i0];
                if(v3_dot(face.normal,v3_sub(s_eye,v3(p.x,p.y,p.z)))<=0)continue;
                argb=face.color;
            }else{
                V3 a = v3_sub(v3(s_wpos[i1][0], s_wpos[i1][1], s_wpos[i1][2]),
                              v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
                V3 b = v3_sub(v3(s_wpos[i2][0], s_wpos[i2][1], s_wpos[i2][2]),
                              v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
                V3 n = v3_cross(a, b);
                V3 toCam = v3_sub(s_eye, v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
                if (v3_dot(n, toCam) <= 0.0f) continue;
                n=v3_norm(n);

                float lam = v3_dot(n, s_light);
                if (lam < 0) lam = 0;
                float shade = .60f+.40f*lam*lam*(3-2*lam);
                if (sky_mode == 1) {
                    shade = lam < .12f ? .56f : lam < .55f ? .83f : 1.f;
                    if (nodes[0].pos.z < 0.f) shade *= .62f;
                }

                uint32_t rgb = f->rgb;
                uint32_t r = (uint32_t)(((rgb >> 16) & 0xff) * shade * x1);
                uint32_t g = (uint32_t)(((rgb >> 8) & 0xff) * shade * g1);
                uint32_t bl = (uint32_t)((rgb & 0xff) * shade * b1);
                argb = 0xff000000u | (r << 16) | (g << 8) | bl;

            }
            // Budget is telemetry. SceneBatch enforces actual storage bounds.
            s_budget -= (f->n == 4) ? 4 : 3;
            s_faces_total++;
            s_tris_total += (f->n == 4) ? 2 : 1;
            int node_faces = 0;

#if defined(__PS3__) && !defined(RSX_COMPAT)
            if(resident && m->baked){
                extern void gpu_static_face(const uint32_t*);
                gpu_static_face(m->baked[fi].index);
                ++s_faces;
                continue;
            }
#endif
            int nn = (f->n == 4) ? 4 : 3;
            const float *cw[4] = { s_clip[i0], s_clip[i1], s_clip[i2], s_clip[i3] };
            if(batch){
                if(nn==4){
                    batch->triangle(cw[0],cw[1],cw[3],argb);
                    batch->triangle(cw[1],cw[2],cw[3],argb);
                }else batch->triangle(cw[0],cw[1],cw[2],argb);
                s_faces++;
                continue;
            }
            int ahead = 0;
            for (int k = 0; k < nn; k++) if (cw[k][3]>=.12f && cw[k][3]<=60) ahead++;
            if (ahead != nn){
                r_clip_triangle(cw[0],cw[1],cw[nn-1],argb);
                if(nn==4)r_clip_triangle(cw[1],cw[2],cw[3],argb);
                s_faces++;
                continue;
            }
            project(i0);project(i1);project(i2);if(nn==4)project(i3);
            const Screen &p=screen[i0],&q=screen[i1],&u=screen[i2],&v=screen[i3];
            if(measure)stamp=meter.now();
            r_rast_tri(p.x,p.y,p.z,argb,q.x,q.y,q.z,argb,v.x,v.y,v.z,argb,0);
            if(nn==4)r_rast_tri(q.x,q.y,q.z,argb,u.x,u.y,u.z,argb,v.x,v.y,v.z,argb,0);
            if(measure)meter.sum[timing::SceneRaster]+=31*(meter.now()-stamp);
            node_faces++;
            s_faces += node_faces;
        }
    }
    return s_faces;
}

void r_draw_shadow(Node *nodes, int node, float half, uint8_t alpha) {
    Node *nd = &nodes[node];
    float cx = nd->world.m[3], cy = nd->world.m[7], cz = nd->world.m[11];
    // Project a contact ellipse onto the floor even during a jump.
    float fade=1/(1+std::max(0.f,cy)*.65f);
    uint32_t argb=(uint32_t(alpha*fade)<<24)|0x240c25;
    float center[4],prev[4],next[4];
    auto project=[&](float *p,float x,float z){
        mat4_point(&s_vp,x,.009f,z,p,p+1,p+2,p+3);
    };
    cx-=cy*(5.f/19);cz-=cy*(11.5f/19);
    project(center,cx,cz);
    project(prev,cx+half,cz);
    for(int i=1;i<=16;i++){
        float a=i*(2.f*M_PI/16);
        project(next,cx+half*cosf(a),cz+.72f*half*sinf(a));
        if(batch)batch->triangle(center,prev,next,argb);
        else r_clip_triangle(center,prev,next,argb,false,1);
        memcpy(prev,next,sizeof(prev));
    }
}

void r_draw_belt(float x, float y, float z, float yaw, float sc) {
    for (int k = 0; k < 8; k++) {
        float a0 = yaw + (float)k * (float)M_PI / 4.0f;
        float a1 = yaw + (float)(k + 1) * (float)M_PI / 4.0f;
        float wpx[4], wpz[4];
        wpx[0] = x + cosf(a0) * 0.30f * sc; wpz[0] = z + sinf(a0) * 0.30f * sc;
        wpx[1] = x + cosf(a1) * 0.30f * sc; wpz[1] = z + sinf(a1) * 0.30f * sc;
        wpx[2] = x + cosf(a0) * 0.47f * sc; wpz[2] = z + sinf(a0) * 0.47f * sc;
        wpx[3] = x + cosf(a1) * 0.47f * sc; wpz[3] = z + sinf(a1) * 0.47f * sc;
        int ok = 1;
        float psx[4], psy[4], psz[4];
        for (int j = 0; j < 4; j++) {
            float ox, oy, oz, ow;
            mat4_point(&s_vp, wpx[j], y, wpz[j], &ox, &oy, &oz, &ow);
            if (ow < 0.05f) { ok = 0; break; }
            float invw = 1.0f / ow;
            psx[j] = 320.0f + ox * invw * 320.0f;
            psy[j] = 240.0f - oy * invw * 240.0f;
            float zz = 64.0f * invw;
            if (zz < 0.01f) zz = 0.01f;
            if (zz > 500.0f) zz = 500.0f;
            psz[j] = zz;
        }
        if (!ok) continue;
        uint32_t col = 0xffffc213;
        r_rast_tri(psx[0],psy[0],psz[0],col, psx[1],psy[1],psz[1],col, psx[2],psy[2],psz[2],col, 0);
        r_rast_tri(psx[1],psy[1],psz[1],col, psx[3],psy[3],psz[3],col, psx[2],psy[2],psz[2],col, 0);
    }
}

void r_fb_present(void) {
    /* no-op here; main handles flip */
}
#include "vestdata.h"
#include "dressing.inc"
const Mat4 &r_projection_view(){return s_vp;}
void r_clear_depth(){std::fill_n(zbuf,W*H,0.f);}
