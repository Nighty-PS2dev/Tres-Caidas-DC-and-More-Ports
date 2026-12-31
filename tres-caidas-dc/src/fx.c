/* ------------------------------------------------------------------
 * fx.c — particulas 3D (F7). Port de la idea de los bursts del bundle
 * (gotas/chispas/estrellas/nieve por tema), simplificado a quads TR
 * billboarded con alpha por vertice.
 * ------------------------------------------------------------------ */
#include "fx.h"
#include <string.h>
#include "render.h"
#include "math3d.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define FX_CULL2 32.0f * 32.0f

/* OBJECT POOLING (BUILD 66): pool fijo con freelist circular.
   Emitir reutiliza el primer slot libre (O(1) amortizado) sin
   desplazar el arreglo; apagar marca on=0. */
static Fx fx[FX_MAX];
static int fx_cur = 0;

void fx_init(void) { memset(fx, 0, sizeof(fx)); fx_cur = 0; }
void fx_clear(void) { memset(fx, 0, sizeof(fx)); fx_cur = 0; }

static void rnd(int seed, int k, float *a, float *b, float *c) {
    uint32_t s = (uint32_t)seed * 2654435761u + (uint32_t)k * 40503u;
    s ^= s >> 15; s *= 0x2c1b3c6du; s ^= s >> 12;
    *a = (float)(s & 1023) / 1023.0f;
    s ^= s >> 15; s *= 0x297a2d39u; s ^= s >> 12;
    *b = (float)(s & 1023) / 1023.0f;
    s ^= s >> 15; s *= 0x1d8e4b17u; s ^= s >> 12;
    *c = (float)(s & 1023) / 1023.0f;
}

static void emit(float x, float y, float z, float vx, float vy, float vz,
                 float dur, float size, int rgb, int glw) {
    for (int k = 0; k < FX_MAX; k++) {
        int i = (fx_cur + k) % FX_MAX;
        if (fx[i].on) continue;
        fx_cur = (i + 1) % FX_MAX;
        Fx *f = &fx[i];
        f->x = x; f->y = y; f->z = z;
        f->vx = vx; f->vy = vy; f->vz = vz;
        f->t = 0; f->dur = dur; f->size = size;
        f->rgb = rgb; f->glw = glw; f->on = 1;
        return;
    }
}

/* paletas por tipo: devuelven colores al azar del set */
static const int *fx_palette(int type, int *n) {
    static const int DROP[2]   = { 0xffd8fff6, 0xff7fe6da };
    static const int STAR[3]   = { 0xffd9d6f7, 0xffffc213, 0xffffffff };
    static const int CONFI[5]  = { 0xffffc213, 0xffe31266, 0xff0c6f7c,
                                   0xff8b35d9, 0xff17a34f };
    static const int BOOM[3]   = { 0xfff79a14, 0xffd8202f, 0xfffff0c0 };
    static const int SMOKE[3]  = { 0xffd9d9d9, 0xffb4b4b4, 0xff8f8f8f };
    static const int PUFF[1]   = { 0xffffffff };   /* antes: literal compuesto local que moria al salir (color basura) */
    switch (type) {
    case FX_STAR:  *n = 3; return STAR;
    case FX_PUFF:  *n = 1; return PUFF;
    case FX_BOOM:  *n = 3; return BOOM;
    case FX_DROP:  *n = 2; return DROP;
    case FX_SMOKE: *n = 3; return SMOKE;
    default:       *n = 5; return CONFI;
    }
}

void fx_burst(float x, float y, float z, int type, int n, int seed) {
    int paln;
    const int *pal = fx_palette(type, &paln);
    for (int k = 0; k < n; k++) {
        float a, b, c;
        rnd(seed, k, &a, &b, &c);
        float ang = a * 2.0f * (float)M_PI;
        float sp = 1.5f + 4.5f * b;
        float up = (type == FX_PUFF) ? 0.6f * c
                 : (type == FX_SMOKE) ? 0.7f + 1.1f * c : 2.2f * c + 0.8f;
        if (type == FX_SMOKE)     /* humo grande y lento (BUILD 93) */
            emit(x, y, z,
                 cosf(ang) * sp * 0.7f, up, sinf(ang) * sp * 0.7f,
                 0.85f + 0.85f * c, 0.65f + 0.55f * b,
                 pal[(int)(a * paln) % paln], 0);
        else
            emit(x, y, z,
                 cosf(ang) * sp, up, sinf(ang) * sp,
                 0.55f + 0.45f * c, 0.09f + 0.10f * b,
                 pal[(int)(a * paln) % paln], (type == FX_STAR || type == FX_PUFF));
    }
}

void fx_ko_burst(float x, float y, float z, int seed) {
    /* haz radial de estrellas (16) */
    fx_burst(x, y, z, FX_STAR, 16, seed);
    /* dos columnas ascendentes (chispas naranjas) */
    for (int j = 0; j < 2; j++) {
        for (int k = 0; k < 10; k++) {
            float a, b, c;
            rnd(seed + j, k, &a, &b, &c);
            emit(x + (a - 0.5f) * 0.5f, y + (float)k * 0.45f, z + (c - 0.5f) * 0.5f,
                 (a - 0.5f) * 0.8f, 3.5f + 2.0f * b, (c - 0.5f) * 0.8f,
                 0.8f, 0.14f, (k & 1) ? 0xfff79a14 : 0xffd8202f, 1);
        }
    }
}

void fx_splat(float x, float y, float z, float nx, float nz,
              uint32_t rgb, float power, int seed) {
    int n = 12 + (int)(power * 2.0f);
    if (n > 56) n = 56;   /* el pool entero es 220: un golpe no lo puede vaciar */
    for (int k = 0; k < n; k++) {
        float a, b, c;
        rnd(seed, k, &a, &b, &c);
        float ang = a * 2.0f * (float)M_PI;
        float sp = (1.0f + 3.0f * b) * (0.7f + power * 0.5f);
        emit(x, y, z,
             cosf(ang) * sp + nx * 1.5f,
             1.0f + 3.0f * c * power,
             sinf(ang) * sp + nz * 1.5f,
             0.5f + 0.4f * c, 0.10f + 0.12f * b, (int)rgb, 0);
    }
}

void fx_confetti(void) {
    float a, b, c;
    rnd((int)(rand() & 0xffff), (int)(rand() & 0xffff), &a, &b, &c);
    int paln;
    const int *pal = fx_palette(FX_DEFAULT, &paln);
    emit(-6.0f + 12.0f * a, 6.5f + 2.0f * b, -6.0f + 12.0f * c,
         0.3f * (c - 0.5f), -1.2f - b, 0.3f * (a - 0.5f),
         2.2f, 0.10f, pal[(int)(a * paln) % paln], 0);
}

void fx_update(float dt) {
    for (int i = 0; i < FX_MAX; i++) {
        Fx *f = &fx[i];
        if (!f->on) continue;
        f->t += dt;
        if (f->t >= f->dur) { f->on = 0; continue; }
        f->vy -= 9.8f * dt;            /* gravedad */
        f->x += f->vx * dt;
        f->y += f->vy * dt;
        f->z += f->vz * dt;
        if (f->y < 0.02f && f->vy < 0) { f->y = 0.02f; f->vy *= -0.35f; f->vx *= 0.7f; f->vz *= 0.7f; }
    }
}

int fx_draw(float camx, float camy, float camz) {
    int drawn = 0;
    /* B35: particulas en lote (antes 2 pvr_prim por particula) */
    static pvr_vertex_t fxbuf[1024];
    int fxn = 0;
    for (int i = 0; i < FX_MAX; i++) {
        Fx *f = &fx[i];
        if (!f->on) continue;
        float dx = f->x - camx, dy = f->y - camy, dz = f->z - camz;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 > FX_CULL2) continue;
        float life = f->t / f->dur;
        float sc = f->size * (life < 0.75f ? 1.0f : 1.0f - (life - 0.75f) * 4.0f);
        if (sc < 0.01f) continue;
        unsigned a = (unsigned)(255.0f * (1.0f - life * life));
        if (f->glw) a = (unsigned)(255.0f * (1.0f - life));
        uint32_t rgb = f->rgb & 0xffffff;
        /* billboard XZ: lateral perpendicular al vector camara->particula */
        float rx = -dz, rz = dx;
        float rl = sqrtf(rx * rx + rz * rz) + 1e-6f;
        rx = rx / rl * sc; rz = rz / rl * sc;
        pvr_vertex_t q[4];
        q[0].x = f->x - rx; q[0].y = f->y - sc; q[0].z = f->z - rz;
        q[1].x = f->x + rx; q[1].y = f->y - sc; q[1].z = f->z + rz;
        /* orden Z (BL,BR,TL,TR); era perimetral: cuña en cada particula */
        q[2].x = f->x - rx; q[2].y = f->y + sc; q[2].z = f->z - rz;
        q[3].x = f->x + rx; q[3].y = f->y + sc; q[3].z = f->z + rz;
        q[0].flags = q[1].flags = q[2].flags = PVR_CMD_VERTEX;
        q[3].flags = PVR_CMD_VERTEX_EOL;
        float dist = sqrtf(d2);
        float pz = 64.0f / (dist < 0.5f ? 0.5f : dist);   /* K/w del pipeline */
        for (int j = 0; j < 4; j++) {
            q[j].z = pz; q[j].u = 0; q[j].v = 0;
            q[j].argb = (a << 24) | rgb;
            q[j].oargb = 0;
        }
        if (fxn + 5 > 1024) {
            pvr_prim(fxbuf, (size_t)fxn * sizeof(pvr_vertex_t));
            fxn = 0;
        }
        memcpy(&fxbuf[fxn++], r_hdr_fx(), sizeof(pvr_poly_hdr_t));
        memcpy(&fxbuf[fxn], q, sizeof(q));
        fxn += 4;
        drawn++;
    }
    if (fxn) pvr_prim(fxbuf, (size_t)fxn * sizeof(pvr_vertex_t));
    return drawn;
}
