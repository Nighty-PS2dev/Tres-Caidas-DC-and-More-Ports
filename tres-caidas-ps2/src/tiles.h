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
    T_DU = 4    /* restaurandose */
};

typedef struct Tile {
    int q, r;
    int live;            /* dentro del hexagono */
    int state;
    float x, z;          /* centro en el piso */
    float t, dmg, vy, tilt, y, tx, tz;
    int node;
    int hole;              /* baldosa ausente (permanente en la partida) */
    int ice;               /* baldosa de hielo (nevado): se rompe al pisarla */
    int norestore;         /* fase final (BUILD 70): no regenera hasta
                              el tiles_reset de la siguiente ronda */
} Tile;

typedef struct Tiles {
    Node nodes[TILE_COUNT];
    Tile tiles[TILE_COUNT];
    int count;
    int tiles_left;
    Mesh *mesh_top[10];  /* 0 crema, 1 blanco, 2 teal, 3 base, 4 borde DM, 5 top DM, 6 basalto, 7 nieve, 8 hielo, 9 rojo central (B77) */
    Mesh *mesh_dots;     /* cluster de puntos amarillos */
    Mesh *mesh_skirt[2]; /* faldon par=crema / impar=rojo */
    Mesh *mesh_crk;      /* grietas de tinta */
    int map;               /* 0 lucha, 1 luna, 2 trajinera, 3 azotea, 4 muertos, 5 volcan, 6 nevado */
    float break_flash;   /* timer para FX */
} Tiles;

void tiles_build(Tiles *t);
void tiles_reset(Tiles *t);
/* por mapa: baldosas ausentes permanentes (y resetea el piso) */
void tiles_set_map(Tiles *t, int map);
/* port de _d(): danio a la losa bajo (x,z). e = danio (1). */
void tiles_crack(Tiles *t, float x, float z, float e);
/* port de no(): indice de losa en (x,z) (aunque este rota), -1 si no hay */
int  tiles_at(Tiles *t, float x, float z);
/* port de UT(): hay piso vivo bajo el punto con margen r? */
int  tiles_floor(Tiles *t, float x, float z, float r);
/* BUILD 78: idx si la baldosa es sana para generar/aterrizar:
   presente (no hueco del mapa), intacta (T_XI: no temblando, caida
   ni restaurandose) y sin hielo; -1 si no lo es */
int  tiles_safe_idx(Tiles *t, int idx);
/* baldosa sana mas cercana a (x,z) no presente en taken[]; -1 si no hay */
int  tiles_nearest_safe(Tiles *t, float x, float z, const int *taken, int ntaken);
void tiles_update(Tiles *t, float dt);
/* fase final (BUILD 70): rompe una baldosa viva al azar (temblor y
   caida, sin regenerar en esta ronda); indice o -1 */
int tiles_phase_break(Tiles *t);
/* baldosa de hielo pisada: la agrieta (cae tras el temblor); 1 si rompio */
int  tiles_ice_touch(Tiles *t, int idx);
void tiles_draw(Tiles *t);

#endif
