#ifndef TILES_H
#define TILES_H

#include "rig.h"
#include "render.h"

/* El ring de la Arena: hexagono de losas radio 5 (ki=5 del original, 91 losas),
   hex pointy-top: x = sqrt(3)*(q + r/2), z = 1.5*r, circumradio 1. */

#define TILE_KI 5
#define TILE_COUNT ((2 * TILE_KI + 1) * (2 * TILE_KI + 1)) /* 121 entradas, 91 vivas */

/* estados (port de Xi/ls/oa/ml/du del original) */
enum {
    T_XI = 0,   /* intacta   */
    T_LS = 1,   /* temblor (t = .55 antes de caer) */
    T_OA = 2,   /* cayendo   */
    T_ML = 3,   /* muerta    */
    T_MASK = 5,
    T_DU = 4    /* restaurandose */
};

typedef struct Tile {
    int q, r;
    int live;            /* dentro del hexagono */
    int state;
    float x, z;          /* centro en el piso */
    float t, dmg, vy, tilt, y, tx, tz;
    int node;
} Tile;

typedef struct Tiles {
    Node nodes[TILE_COUNT];
    Tile tiles[TILE_COUNT];
    int count;
    int tiles_left;
    bool ropes;
    int stage,initial;
    float wx,wz;
    int index[TILE_COUNT];
    Mesh *mesh_top[4];   /* tops por color: 0 crema, 1 blanco, 2 teal */
    Mesh *mesh_dots;     /* cluster de puntos amarillos */
    Mesh *mesh_disc;     /* circulo rojo central */
    Mesh *mesh_skirt[2]; /* faldon par=crema / impar=rojo */
    Mesh *mesh_crk;      /* grietas de tinta */
    int center_node;     /* losa central (para el disco) */
    float break_flash;   /* timer para FX */
} Tiles;

void tiles_build(Tiles *t);
void tiles_reset(Tiles *t,int stage=0);
/* port de _d(): danio a la losa bajo (x,z). e = danio (1). */
void tiles_crack(Tiles *t, float x, float z, float e);
/* port de no(): indice de losa en (x,z) (aunque este rota), -1 si no hay */
int  tiles_at(Tiles *t, float x, float z);
/* port de UT(): hay piso vivo bajo el punto con margen r? */
int  tiles_floor(Tiles *t, float x, float z, float r);
void tiles_update(Tiles *t, float dt, bool respawn = true);
void tiles_draw(Tiles *t);

#endif
