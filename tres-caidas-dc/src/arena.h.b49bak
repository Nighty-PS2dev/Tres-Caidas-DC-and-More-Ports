#ifndef ARENA_H
#define ARENA_H

#include "rig.h"
#include "render.h"

/*
 * La arena ademas lleva las 9 CUERDAS DINAMICAS (3 lados x 3 alturas):
 * cada cuerda es una polilinea de A_RP puntos (Verlet en el plano XZ,
 * extremos pineados a los postes) renderizada con A_SEGS segmentos de
 * tubo. Al chocar el jugador, arena_rope_impact empuja los puntos y el
 * constraint de distancia los hace ondear y volver (detalle gelatinoso).
 */
#define A_NODE_COUNT 96   /* 1 piso + 6 postes + 9*8 segs + 6 totems */
#define A_PART_COUNT 96
#define A_ROPES 9
#define A_RP 9            /* puntos por cuerda */
#define A_SEGS 8          /* segmentos de tubo por cuerda (A_RP-1) */

typedef struct {
    Node nodes[A_NODE_COUNT];
    Part parts[A_PART_COUNT];
    int nparts;
    /* cuerdas: punto actual y previo (Verlet), en XZ */
    float rx[A_ROPES][A_RP];
    float rz[A_ROPES][A_RP];
    float px[A_ROPES][A_RP];
    float pz[A_ROPES][A_RP];
} Arena;

void arena_build(Arena *a);
void arena_update(Arena *a, float dt);
/* empuje gelatinoso: u = lado (0..2), (x,z) punto de contacto,
   (nx,nz) normal de empuje, power = fuerza del golpe */
void arena_rope_impact(Arena *a, int u, float x, float z, float nx, float nz, float power);

#endif
