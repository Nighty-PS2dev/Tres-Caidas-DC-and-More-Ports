/* ------------------------------------------------------------------
 * fx.h — particulas 3D para el port (F7).
 * Pool fijo, quads TR (alpha por vertex), culling por distancia.
 * Efectos: bursts tematicos (confetti / gotas / chispas / estrellas /
 * nieve) como en el bundle original, explosion del KO vertical y
 * "splat" gelatinoso de la embestida.
 * ------------------------------------------------------------------ */
#ifndef FX_H
#define FX_H

#include <stdint.h>

#define FX_MAX 220

typedef struct {
    float x, y, z, vx, vy, vz;
    float t, dur, size;
    int   rgb, glw, on;   /* on: slot del pool en uso (BUILD 66) */
} Fx;

void fx_init(void);
void fx_clear(void);

/* emite n particulas alrededor de (x,y,z) con la receta del tipo */
void fx_burst(float x, float y, float z, int type, int n, int seed);
#define FX_DEFAULT 0
#define FX_STAR    1
#define FX_PUFF    2
#define FX_BOOM    3
#define FX_DROP    4
#define FX_SMOKE   5

/* explosión del KO vertical (estilo Smash): haz radial de estrellas
   + columnas ascendentes */
void fx_ko_burst(float x, float y, float z, int seed);

/* impacto de embestida: salpicadura gelatinosa del color del agresor */
void fx_splat(float x, float y, float z, float nx, float nz,
              uint32_t rgb, float power, int seed);

/* campo de confetti del festejo de victoria */
void fx_confetti(void);

void fx_update(float dt);
/* dibuja todas las particulas vivas en la lista TR abierta */
int  fx_draw(float camx, float camy, float camz);

#endif
