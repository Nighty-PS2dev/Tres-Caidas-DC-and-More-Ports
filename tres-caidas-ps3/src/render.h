#ifndef RENDER_H
#define RENDER_H

#include "math3d.h"
#include "mesh.h"
#include "rig.h"

typedef struct {
    V3 eye, center;
    float fovy;
} Camera;

typedef struct {
    Mesh *mesh;
    int node;
    Mat4 local;
    uint32_t tint;
} Part;

// Homogeneous vertices retain near-plane clipping and perspective depth.
struct FlatVertex { float x,y,z,w,r,g,b,a; };
struct SceneBatch {
    FlatVertex *data;
    unsigned count,capacity,dropped;
    void triangle(const float *a,const float *b,const float *c,uint32_t color);
};
unsigned r_room_wings(unsigned *dst,unsigned previous);
void r_room_slot(int index,bool room);
void r_set_batch(SceneBatch *batch);
// First pixel centre at or beyond an edge. Clamp before conversion so
// off-screen triangles never produce invalid row indices.
inline int pixelEdge(float x,int limit){
    float v=x-.5f;
    if(v<=0)return 0;
    if(v>=limit)return limit;
    int whole=int(v);
    return whole+(v>whole);
}
void r_rast_tri(float x0, float y0, float z0, uint32_t a0,
                float x1, float y1, float z1, uint32_t a1,
                float x2, float y2, float z2, uint32_t a2, int mode);
void r_clip_triangle(const float *a,const float *b,const float *c,uint32_t color,bool cull=false,int mode=0);
void r_init(void);
int r_project(float wx, float wy, float wz, float *sx, float *sy);
void r_set_sky_mode(int m);
void r_draw_beams(float t);
void r_set_camera(Camera *cam);
int r_draw_parts(Node *nodes, Part *parts, int nparts);
void r_budget_begin(int n);
int r_budget_left(void);
int r_faces_total(void);
int r_tris_total(void);
void r_draw_shadow(Node *nodes, int node, float half, uint8_t alpha);
int r_project_ex(float wx, float wy, float wz, float *sx, float *sy, float *iz);
void r_draw_belt(float x, float y, float z, float yaw, float sc);
bool r_hidden(float x,float y,float radius,float nearest);
void crowdReset();
void crowdRipple(float x,float z,float t);
int drawCrowd(int map,float time,float hype);
const FlatVertex *r_furniture();
const unsigned *r_wardrobe_texture();
void r_dressing_sun(float *sun);
void r_dressing(int fighter,float time=0);
void r_draw_sky(int stage=0);

/* software framebuffer (PS3) */
void r_set_framebuffer(uint32_t *pixels);
void r_fb_clear(void);
uint32_t *r_fb(void);

// Packed XRGB, shared by the rasterizer, glyphs and HUD.
inline uint32_t blend_pixel(uint32_t dst, uint32_t src, unsigned a) {
    if (!a) return dst;
    if (!dst) return (src & 0xffffffu) | (a << 24);
    if (a == 255) return src | 0xff000000u;
    // Straight alpha for nested HUD panels and antialiased glyphs.
    unsigned da=dst>>24;
    if(da<255){
        unsigned back=(da*(255-a)+127)/255,total=a+back;
        auto channel=[&](unsigned shift){
            unsigned value=((src>>shift)&255)*a+((dst>>shift)&255)*back;
            return ((value+total/2)/total)<<shift;
        };
        return (total<<24)|channel(16)|channel(8)|channel(0);
    }
    const unsigned rb = 0x00ff00ffu, g = 0xff00u;
    a += a >> 7;
    return 0xff000000u |
        ((((dst & rb) * (256-a) + (src & rb) * a) >> 8) & rb) |
        ((((dst & g) * (256-a) + (src & g) * a) >> 8) & g);
}
int r_fb_w(void);
int r_fb_h(void);

void r_ink_begin();
void r_ink_resolve();
void r_ink_tri(float,float,float,float,float,float,float,float,float);
#endif

void r_actor_begin();
void r_actor_merge(bool commit);
void r_actor_tri(float,float,float,uint32_t,float,float,float,float,float,float);
