#include "render.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <algorithm>

#define W 640
#define H 480

alignas(128) static uint32_t fb[W * H];   /* XRGB */
static float zbuf[W * H];

static Mat4 s_vp;
static V3 s_eye;
static V3 s_light = { 0.45f, 0.82f, 0.36f };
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
void r_rast_tri(float x0, float y0, float z0, uint32_t color,
                float x1, float y1, float z1, uint32_t,
                float x2, float y2, float z2, uint32_t, int mode) {
    if (y0>y1) { std::swap(y0,y1); std::swap(x0,x1); std::swap(z0,z1); }
    if (y1>y2) { std::swap(y1,y2); std::swap(x1,x2); std::swap(z1,z2); }
    if (y0>y1) { std::swap(y0,y1); std::swap(x0,x1); std::swap(z0,z1); }
    int top = std::max(0, int(ceilf(y0-.5f)));
    int end = std::min(H, int(ceilf(y2-.5f)));
    if (top >= end) return;
    float area = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0);
    if (fabsf(area)<1e-7f) return;
    float dzdx = ((z1-z0)*(y2-y0)-(z2-z0)*(y1-y0))/area;
    float longSlope = (x2-x0)/(y2-y0), zSlope = (z2-z0)/(y2-y0);
    float upper = y1>y0 ? (x1-x0)/(y1-y0) : 0;
    float lower = y2>y1 ? (x2-x1)/(y2-y1) : 0;
    for (int y=top; y<end; ++y) {
        float fy = y+.5f;
        float a = x0+(fy-y0)*longSlope;
        float b = fy<y1 ? x0+(fy-y0)*upper : x1+(fy-y1)*lower;
        int left = std::max(0,int(ceilf(std::min(a,b)-.5f)));
        int right = std::min(W,int(ceilf(std::max(a,b)-.5f)));
        float z = z0+(fy-y0)*zSlope+(left+.5f-a)*dzdx;
        int i=y*W+left, stop=y*W+right;
        if (!mode) {
            for (;i<stop;++i,z+=dzdx)
                if (z>zbuf[i]) { zbuf[i]=z; fb[i]=color; }
        } else if (mode==1) {
            for (;i<stop;++i) fb[i]=blend_pixel(fb[i],color,color>>24);
        } else {
            for (;i<stop;++i) {
                unsigned sum=(fb[i]&0xfefefe)+(color&0xfefefe);
                unsigned carry=sum&0x1010100;
                fb[i]=0xff000000u | sum | (carry-(carry>>8));
            }
        }
    }
}

void r_set_camera(Camera *cam) {
    Mat4 p, v;
    mat4_perspective(&p, cam->fovy, 640.0f / 480.0f, 0.12f, 60.0f);
    mat4_lookat(&v, cam->eye, cam->center, v3(0, 1, 0));
    mat4_mul(&s_vp, &p, &v);
    s_eye = cam->eye;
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
    if (z > 500.0f) z = 500.0f;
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

void r_draw_sky(void) {
    static const float SKY_A[3] = { 1.00f, 0.76f, 0.12f };
    static const float SKY_B[3] = { 1.00f, 0.45f, 0.09f };
    static const float SKY_C[3] = { 0.89f, 0.07f, 0.40f };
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
        std::fill(fb + i*W*H/NB, fb + (i+1)*W*H/NB, argb);
    }
    std::fill_n(zbuf, W*H, 0.f);
    if (sky_mode == 1) {
        /* sol cartel: octagon rings opaque */
        /* simplified: draw filled octagons as fans via tris - skip detail, draw circles as polygons */
        /* We'll just draw the 4 rings as octagon fans */
        for (int ri = 0; ri < 4; ri++) {
            static const uint32_t cols[4] = { 0xffe8c85a, 0xffc07818, 0xffa03028, 0xff5c1a30 };
            float R = (ri==0)?34.0f:(ri==1?62.0f:(ri==2?92.0f:128.0f));
            float thick = (ri==0)?34.0f:(ri==1?14.0f:(ri==2?14.0f:16.0f));
            float z = 0.030f + 0.001f*ri;
            /* draw ring as 8 quads */
            for (int k = 0; k < 8; k++) {
                float a0 = (float)k * (float)M_PI / 4.0f;
                float a1 = (float)(k+1) * (float)M_PI / 4.0f;
                float c0c = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
                float r0 = R - thick, r1 = R;
                float x00 = 320 + c0c*r0, y00 = 128 + s0*r0;
                float x01 = 320 + c1*r0, y01 = 128 + s1*r0;
                float x10 = 320 + c0c*r1, y10 = 128 + s0*r1;
                float x11 = 320 + c1*r1, y11 = 128 + s1*r1;
                r_rast_tri(x00,y00,z,cols[ri], x01,y01,z,cols[ri], x10,y10,z,cols[ri], 0);
                r_rast_tri(x01,y01,z,cols[ri], x11,y11,z,cols[ri], x10,y10,z,cols[ri], 0);
            }
        }
    }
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
    if (sky_mode != 1) return;
    for (int f = 0; f < 4; f++) {
        float bx = 320.0f + ((float)f - 1.5f) * 62.0f;
        float an = 0.42f * sinf(t * (0.23f + (float)f * 0.06f) + (float)f * 2.1f)
                 - ((float)f - 1.5f) * 0.45f * 0.35f;
        float dx = sinf(an), dy = cosf(an);
        float w0 = 11.0f, w1 = 46.0f, L = 560.0f;
        float x0 = bx - w0, y0 = -12.0f;
        float x1p = bx + w0, y1p = -12.0f;
        float x2 = bx + dx*L - w1, y2 = -12.0f + dy*L;
        float x3 = bx + dx*L + w1, y3 = -12.0f + dy*L;
        r_rast_tri(x0,y0,1.5f,0xff2a1808, x1p,y1p,1.5f,0xff2a1808, x2,y2,1.5f,0xff2a1808, 2);
        r_rast_tri(x1p,y1p,1.5f,0xff2a1808, x3,y3,1.5f,0xff2a1808, x2,y2,1.5f,0xff2a1808, 2);
    }
    {
        float on = fmodf(t * 0.22f, 1.0f);
        if (on < 0.98f) {
            float k = (1.0f - on) * 0.30f;
            uint32_t col = 0xff000000u | ((unsigned)(255.0f*k)<<16) | ((unsigned)(242.0f*k)<<8) | (unsigned)(208.0f*k);
            float R = 24.0f + on * 220.0f;
            float thick = 5.0f * (1.0f - on) + 2.0f;
            float z = 0.034f;
            for (int seg = 0; seg < 8; seg++) {
                float a0 = (float)seg * (float)M_PI / 4.0f;
                float a1 = (float)(seg+1) * (float)M_PI / 4.0f;
                float c0c=cosf(a0),s0=sinf(a0),c1=cosf(a1),s1=sinf(a1);
                float r0=R-thick, r1=R;
                float x00=320+c0c*r0, y00=128+s0*r0;
                float x01=320+c1*r0, y01=128+s1*r0;
                float x10=320+c0c*r1, y10=128+s0*r1;
                float x11=320+c1*r1, y11=128+s1*r1;
                r_rast_tri(x00,y00,z,col, x01,y01,z,col, x10,y10,z,col, 2);
                r_rast_tri(x01,y01,z,col, x11,y11,z,col, x10,y10,z,col, 2);
            }
        }
    }
}

int r_draw_parts(Node *nodes, Part *parts, int nparts) {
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

        /* frustum cull */
        if (m->nv > 24) {
            if (!m->bok) mesh_bound(m);
            float ccx, ccy, ccz, ccw;
            mat4_point(&mvp, m->bcx, m->bcy, m->bcz, &ccx, &ccy, &ccz, &ccw);
            float mg = m->br * 1.5f + 0.5f;
            if (ccw < 0.05f) continue;
            if (ccx < -ccw - mg || ccx > ccw + mg) continue;
            if (ccy < -ccw - mg || ccy > ccw + mg) continue;
            if (ccz < -mg || ccz > ccw + mg) continue;
        }

        for (int i = 0; i < m->nv; i++) {
            MVert *mv = &m->v[i];
            float ww;
            mat4_point(&world, mv->x, mv->y, mv->z, &s_wpos[i][0], &s_wpos[i][1], &s_wpos[i][2], &ww);
            mat4_point(&mvp, mv->x, mv->y, mv->z, &s_clip[i][0], &s_clip[i][1], &s_clip[i][2], &s_clip[i][3]);
        }

        for (int fi = 0; fi < m->nf; fi++) {
            MFace *f = &m->f[fi];
            int i0 = f->i0, i1 = f->i1, i2 = f->i2, i3 = f->i3;
            V3 a = v3_sub(v3(s_wpos[i1][0], s_wpos[i1][1], s_wpos[i1][2]),
                          v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
            V3 b = v3_sub(v3(s_wpos[i2][0], s_wpos[i2][1], s_wpos[i2][2]),
                          v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
            V3 n = v3_norm(v3_cross(a, b));
            V3 toCam = v3_sub(s_eye, v3(s_wpos[i0][0], s_wpos[i0][1], s_wpos[i0][2]));
            if (v3_dot(n, toCam) <= 0.0f) continue;

            float lam = v3_dot(n, s_light);
            if (lam < 0) lam = 0;
            float shade = 0.60f + 0.40f * lam;

            if (s_budget <= 0) break;
            s_budget -= (f->n == 4) ? 4 : 3;
            s_faces_total++;
            s_tris_total += (f->n == 4) ? 2 : 1;
            int node_faces = 0;

            uint32_t rgb = f->rgb;
            uint32_t r = (uint32_t)(((rgb >> 16) & 0xff) * shade * x1);
            uint32_t g = (uint32_t)(((rgb >> 8) & 0xff) * shade * g1);
            uint32_t bl = (uint32_t)((rgb & 0xff) * shade * b1);
            uint32_t argb = 0xff000000u | (r << 16) | (g << 8) | bl;

            int nn = (f->n == 4) ? 4 : 3;
            const float *cw[4] = { s_clip[i0], s_clip[i1], s_clip[i2], s_clip[i3] };
            int ahead = 0;
            for (int k = 0; k < nn; k++) if (cw[k][3] >= 0.12f) ahead++;
            if (ahead != nn) continue;
            /* transform clip to screen for each vertex */
            float sx[4], sy[4], sz[4];
            for (int k = 0; k < nn; k++) {
                int vi = (k==0)?i0:(k==1?i1:(k==2?i2:i3));
                float cx=s_clip[vi][0], cy=s_clip[vi][1], cwv=s_clip[vi][3];
                if (cwv < 0.05f) { sx[k]=-1000; sy[k]=-1000; sz[k]=0; }
                else {
                    float invw = 1.0f / cwv;
                    sx[k] = 320.0f + cx * invw * 320.0f;
                    sy[k] = 240.0f - cy * invw * 240.0f;
                    float z = 64.0f * invw;
                    if (z < 0.01f) z = 0.01f;
                    if (z > 500.0f) z = 500.0f;
                    sz[k] = z;
                }
            }

            if (f->n == 4) {
                /* two triangles: (0,1,2) and (0,2,3) using Z order */
                r_rast_tri(sx[0],sy[0],sz[0],argb, sx[1],sy[1],sz[1],argb, sx[3],sy[3],sz[3],argb, 0);
                r_rast_tri(sx[1],sy[1],sz[1],argb, sx[2],sy[2],sz[2],argb, sx[3],sy[3],sz[3],argb, 0);
            } else {
                r_rast_tri(sx[0],sy[0],sz[0],argb, sx[1],sy[1],sz[1],argb, sx[2],sy[2],sz[2],argb, 0);
            }
            node_faces++;
            s_faces += node_faces;
        }
    }
    return s_faces;
}

void r_draw_shadow(Node *nodes, int node, float half, uint8_t alpha) {
    Node *nd = &nodes[node];
    float cx = nd->world.m[3], cy = nd->world.m[7], cz = nd->world.m[11];
    float y = cy + 0.012f;
    uint32_t argb = ((uint32_t)alpha << 24);
    float px[4] = { cx - half, cx + half, cx + half, cx - half };
    float pz[4] = { cz - half, cz - half, cz + half, cz + half };
    float sx[4], sy[4], sz[4];
    int ok = 1;
    for (int i = 0; i < 4; i++) {
        int zo = i == 2 ? 3 : (i == 3 ? 2 : i);
        float ox, oy, oz, ow;
        mat4_point(&s_vp, px[zo], y, pz[zo], &ox, &oy, &oz, &ow);
        if (ow < 0.05f) { ok = 0; break; }
        float invw = 1.0f / ow;
        sx[i] = 320.0f + ox * invw * 320.0f;
        sy[i] = 240.0f - oy * invw * 240.0f;
        float z = 64.0f * invw * 1.02f + 0.02f;
        if (z < 0.01f) z = 0.01f;
        sz[i] = z;
    }
    if (!ok) return;
    /* alpha blend quad */
    r_rast_tri(sx[0],sy[0],sz[0],argb, sx[1],sy[1],sz[1],argb, sx[2],sy[2],sz[2],argb, 1);
    r_rast_tri(sx[0],sy[0],sz[0],argb, sx[2],sy[2],sz[2],argb, sx[3],sy[3],sz[3],argb, 1);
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