#ifndef RENDER_H
#define RENDER_H

#include <dc/pvr.h>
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
    uint32_t tint;   /* multiplicador 0xRRGGBB sobre el color de cara */
} Part;

void r_init(void);
const pvr_poly_hdr_t *r_hdr_op(void);
/* mundo -> pantalla en espacio LOGICO 640x480 (para tags del HUD:
   la UI lo transforma a la vista); 0 si esta detras de la camara */
int r_project(float wx, float wy, float wz, float *sx, float *sy);
const pvr_poly_hdr_t *r_hdr_tr(void);
/* TR con alpha-blend (particulas) */
const pvr_poly_hdr_t *r_hdr_fx(void);
/* fondo atardecer pantalla-fija (bandas, port del shader Iv) */
void r_draw_sky(void);
/* modo de cielo de menus: 0 partida, 1 lobby (sol-cartel), 2 charsel */
void r_set_sky_mode(int m);
/* reflectores del lobby (TR; llamar al abrir la lista TR) */
void r_draw_beams(float t);
/* plano de agua texturizado ANIMADO (mapa trajinera): t en segundos */
void r_draw_water(float t);
void r_draw_water_rect(float x0, float x1, float z0, float z1, float t,
                       float camx, float camz);
void r_draw_lava(float t);   /* mapa volcan: frames del agua en gris, tint naranja */
void r_set_camera(Camera *cam);
int r_draw_parts(Node *nodes, Part *parts, int nparts);
/* exencion de niebla/LOD por llamada (BUILD 68): los luchadores y su
   sombra se dibujan siempre completos, sin fundido ni omision de
   detalle fino (el entorno si conserva la niebla+LOD de BUILD 66) */
void r_set_lod_off(int off);
/* plano lejano de la perspectiva (140 normal, 280 carreras) */
void r_set_far(float f);
void r_set_fog(float near_, float far_);   /* BUILD 85 */
/* presupuesto de vertices por frame (0 = sin limite) */
void r_budget_begin(int n);
int r_budget_left(void);
/* stats del ultimo frame (para el HUD de rendimiento) */
int r_faces_total(void);
int r_tris_total(void);
/* contorno toon: shell expandida solo con caras traseras (silueta) */
int r_draw_outline(Node *nodes, Part *parts, int nparts, float scale, uint32_t rgb);
void r_draw_shadow(Node *nodes, int node, float half, uint8_t alpha);
/* vista (BUILD 98): tamanio del framebuffer + transformacion de la UI
   (la UI se dibuja en espacio logico 640x480 y esto la ubica en la
   vista; en DC/Android queda identidad 1:1) */
extern float r_vw, r_vh, r_ui_scale, r_ui_ox, r_ui_oy;
void r_set_view(float w, float h);
/* sombras dinamicas + agua/cielo avanzados (solo PC; en DC/Android los
   flags quedan en 0 y todo sigue como siempre) */
extern int r_water_fancy, r_dyn_shadow, r_skybox_on;
extern float r_sun_x, r_sun_z;
void r_set_sun(float x, float z);   /* direccion de desplazamiento de la sombra */
/* mancha de sombra proyectada en (x,y,z): solo actua con r_dyn_shadow */
void r_draw_blob(float x, float y, float z, float half, uint8_t alpha);
void r_skybox_init(void);
int r_skybox_ready(void);
void r_draw_skybox(float cx, float cz);
int r_project_ex(float wx, float wy, float wz, float *sx, float *sy, float *iz);
void r_draw_belt(float x, float y, float z, float yaw, float sc);

#endif
