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

void r_rast_tri(float x0, float y0, float z0, uint32_t a0,
                float x1, float y1, float z1, uint32_t a1,
                float x2, float y2, float z2, uint32_t a2, int mode);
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
void r_draw_sky(void);

/* software framebuffer (PS3) */
void r_fb_clear(void);
void r_fb_present(void);
unsigned char *r_fb(void);
int r_fb_w(void);
int r_fb_h(void);

#endif