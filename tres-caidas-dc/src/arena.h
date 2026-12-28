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
#define A_NODE_COUNT 320  /* + pinos del nevado */
#define A_PART_COUNT 1088
#define A_ROPES 9
#define A_RP 9            /* puntos por cuerda */
#define A_SEGS 8          /* segmentos de tubo por cuerda (A_RP-1) */

typedef struct {
    Node nodes[A_NODE_COUNT];
    Part parts[A_PART_COUNT];
    int nparts;
    int map;                 /* 0 = arena de lucha, 1 = luna (BUILD 51) */
    int tote0, sp0, alm0, moon0, moon1, tj0, tj1, az0, az1, dm0, dm1, lv0, lv1, sn0, sn1;  /* rangos */
    /* cuerdas: punto actual y previo (Verlet), en XZ */
    float rx[A_ROPES][A_RP];
    float rz[A_ROPES][A_RP];
    float px[A_ROPES][A_RP];
    float pz[A_ROPES][A_RP];
    float rope_drop;   /* BUILD 70: 0 cuerdas arriba, 1 caidas al piso */
} Arena;

void arena_build(Arena *a);
void arena_set_map(Arena *a, int map);  /* 0 lucha / 1 luna / 2 trajinera */
void arena_update(Arena *a, float dt);
/* fase final (BUILD 70): 0 = cuerdas en su sitio, 1 = en el piso */
void arena_set_rope_drop(Arena *a, float f);
/* empuje gelatinoso: u = lado (0..2), (x,z) punto de contacto,
   (nx,nz) normal de empuje, power = fuerza del golpe */
void arena_rope_impact(Arena *a, int u, float x, float z, float nx, float nz, float power);

#endif
