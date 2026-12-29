#include "fx.h"
#include "render.h"
#include "math3d.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define FX_CULL2 32.0f * 32.0f

static Fx fx[FX_MAX];
static int fx_n;

void fx_init(void) { memset(fx, 0, sizeof(fx)); fx_n = 0; }
void fx_clear(void) { fx_n = 0; }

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
    if (fx_n >= FX_MAX) return;
    Fx *f = &fx[fx_n++];
    f->x = x; f->y = y; f->z = z;
    f->vx = vx; f->vy = vy; f->vz = vz;
    f->t = 0; f->dur = dur; f->size = size;
    f->rgb = rgb; f->glw = glw;
}

static const uint32_t *fx_palette(int type, int *n) {
    static const uint32_t DROP[2]   = { 0xffd8fff6, 0xff7fe6da };
    static const uint32_t STAR[3]   = { 0xffd9d6f7, 0xffffc213, 0xffffffff };
    static const uint32_t CONFI[5]  = { 0xffffc213, 0xffe31266, 0xff0c6f7c,
                                   0xff8b35d9, 0xff17a34f };
    static const uint32_t BOOM[3]   = { 0xfff79a14, 0xffd8202f, 0xfffff0c0 };
    switch (type) {
    case FX_STAR:  *n = 3; return STAR;
    case FX_PUFF:  *n = 1; return &STAR[2];
    case FX_BOOM:  *n = 3; return BOOM;
    case FX_DROP:  *n = 2; return DROP;
    default:       *n = 5; return CONFI;
    }
}

void fx_burst(float x, float y, float z, int type, int n, int seed) {
    int paln;
    const uint32_t *pal = fx_palette(type, &paln);
    for (int k = 0; k < n; k++) {
        float a, b, c;
        rnd(seed, k, &a, &b, &c);
        float ang = a * 2.0f * (float)M_PI;
        float sp = 1.5f + 4.5f * b;
        float up = (type == FX_PUFF) ? 0.6f * c : 2.2f * c + 0.8f;
        emit(x, y, z,
             cosf(ang) * sp, up, sinf(ang) * sp,
             0.55f + 0.45f * c, 0.09f + 0.10f * b,
             pal[(int)(a * paln) % paln], (type == FX_STAR || type == FX_PUFF));
    }
}

void fx_ko_burst(float x, float y, float z, int seed) {
    fx_burst(x, y, z, FX_STAR, 16, seed);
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
    int n = 14 + (int)(power * 10.0f);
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
    if (fx_n >= FX_MAX - 4) return;
    float a, b, c;
    rnd((int)(rand() & 0xffff), fx_n, &a, &b, &c);
    int paln;
    const uint32_t *pal = fx_palette(FX_DEFAULT, &paln);
    emit(-6.0f + 12.0f * a, 6.5f + 2.0f * b, -6.0f + 12.0f * c,
         0.3f * (c - 0.5f), -1.2f - b, 0.3f * (a - 0.5f),
         2.2f, 0.10f, pal[(int)(a * paln) % paln], 0);
}

void fx_update(float dt) {
    int w = 0;
    for (int i = 0; i < fx_n; i++) {
        Fx *f = &fx[i];
        f->t += dt;
        if (f->t >= f->dur) continue;
        f->vy -= 9.8f * dt;
        f->x += f->vx * dt;
        f->y += f->vy * dt;
        f->z += f->vz * dt;
        if (f->y < 0.02f && f->vy < 0) { f->y = 0.02f; f->vy *= -0.35f; f->vx *= 0.7f; f->vz *= 0.7f; }
        fx[w++] = *f;
    }
    fx_n = w;
}

int fx_draw(float camx, float camy, float camz) {
    if (!fx_n) return 0;
    int drawn = 0;
    unsigned char *fb = r_fb();
    for (int i = 0; i < fx_n; i++) {
        Fx *f = &fx[i];
        float dx = f->x - camx, dy = f->y - camy, dz = f->z - camz;
        if (dx * dx + dy * dy + dz * dz > FX_CULL2) continue;
        float life = f->t / f->dur;
        float sc = f->size * (life < 0.75f ? 1.0f : 1.0f - (life - 0.75f) * 4.0f);
        if (sc < 0.01f) continue;
        unsigned a = (unsigned)(255.0f * (1.0f - life * life));
        if (f->glw) a = (unsigned)(255.0f * (1.0f - life));
        uint32_t rgb = f->rgb & 0xffffff;
        float rx = -dz, rz = dx;
        float rl = sqrtf(rx * rx + rz * rz) + 1e-6f;
        rx = rx / rl * sc; rz = rz / rl * sc;
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        float pz = 64.0f / (dist < 0.5f ? 0.5f : dist);
        /* quad corners in "screen" (replicate original: world coords used directly) */
        float q0x = f->x - rx, q0y = f->y - sc, q0z = f->z - rz;
        float q1x = f->x + rx, q1y = f->y - sc, q1z = f->z + rz;
        float q2x = f->x - rx, q2y = f->y + sc, q2z = f->z - rz;
        float q3x = f->x + rx, q3y = f->y + sc, q3z = f->z + rz;
        /* Use original: x/y are world coords treated as screen? Replicate by projecting center? 
           Original PVR used these as x/y directly with z=pz. Keep. */
        /* rasterize as two tris with alpha blend, z=pz */
        /* convert world x/y to screen-ish by using as-is (original behavior) */
        float s0x=q0x, s0y=q0y; float s1x=q1x, s1y=q1y;
        float s2x=q2x, s2y=q2y; float s3x=q3x, s3y=q3y;
        uint32_t col = (a << 24) | rgb;
        /* alpha blend tris */
        /* use r_rast_tri mode 1 */
        r_rast_tri(s0x,s0y,pz,col, s1x,s1y,pz,col, s2x,s2y,pz,col, 1);
        r_rast_tri(s1x,s1y,pz,col, s3x,s3y,pz,col, s2x,s2y,pz,col, 1);
        drawn++;
    }
    return drawn;
}