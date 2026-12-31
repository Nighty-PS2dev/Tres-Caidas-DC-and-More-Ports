/*
 * Rasterizador PVR por software para el port PC (BUILD 94: reescrito
 * con scanline por segmentos y variantes especializadas por macro).
 * Consume el mismo stream que el TA de la Dreamcast (headers de
 * 32 B + strips) y dibuja en un framebuffer 640x480:
 * - atributos premultiplicados por iw (1/w del emisor): perspectiva
 *   con UNA division por pixel (o ninguna si iw es constante)
 * - sombreado FLAT del header (o colores iguales): color constante
 *   por triangulo, camino de relleno directo sin divisiones
 * - texturas RGB565 / ARGB4444 (nearest o bilinear, wrap espejo UV)
 * - listas OP (opaco) y TR (alpha blend o aditivo segun header)
 * - depth: GREATER con/sin escritura, o ALWAYS (sin tocar zb);
 *   otros compares caen al camino lento barbarico original
 */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "dc/pvr.h"
#include "pc_internal.h"

/* BUILD 98: el tamano del fb es variable (640x480 clasico o
   960x540 panoramico); los arrays van al maximo posible. W/H siguen
   siendo macros pero ahora expanden a las variables fb_w/fb_h. */
#define TC_FB_MAXW 1920
#define TC_FB_MAXH 1080
static int fb_w = 640, fb_h = 480;
#define W fb_w
#define H fb_h

static uint32_t fb_static[TC_FB_MAXW * TC_FB_MAXH];
static uint32_t *fb = fb_static;
static float zb[TC_FB_MAXW * TC_FB_MAXH];
static int frame_count = 0;
static float bg_r = 0.114f, bg_g = 0.043f, bg_b = 0.122f;

int tc_frame_count(void) { return frame_count; }
const uint32_t *tc_framebuffer(void) { return fb; }
void tc_raster_set_fb(uint32_t *ext) { if (ext) fb = ext; }
void tc_raster_set_size(int w, int h) {
    if (w >= 16 && h >= 16 && w <= TC_FB_MAXW && h <= TC_FB_MAXH) { fb_w = w; fb_h = h; }
}
int tc_raster_fb_w(void) { return fb_w; }
int tc_raster_fb_h(void) { return fb_h; }

typedef struct {
    int list, texen, alphaen, bsrc, bdst, dcmp, dwrite, fmt4444, uvflip, bilinear, flat;
    const void *tex;
    int tw, th;
} TCState;

typedef struct {
    float x, y, z, u, v;
    uint32_t argb;
} TCVert;

#define STRIP_MAX 8192
static TCVert strip[STRIP_MAX];
static int strip_n = 0;
static TCState cur, strip_state;
static int have_cur = 0;

static void parse_header(const uint32_t w[8]) {
    cur.list = (int)((w[0] >> 24) & 7u);
    cur.texen = (int)(w[1] & 1u);
    cur.alphaen = (int)((w[1] >> 1) & 1u);
    cur.bsrc = (int)((w[1] >> 2) & 3u);
    cur.bdst = (int)((w[1] >> 4) & 3u);
    cur.dcmp = (int)((w[1] >> 6) & 7u);
    cur.dwrite = (int)((w[1] >> 9) & 1u);
    cur.fmt4444 = (int)((w[1] >> 13) & 1u);
    cur.uvflip = (int)((w[1] >> 14) & 3u);
    cur.bilinear = (int)((w[1] >> 16) & 1u);
    cur.flat = (int)(((w[1] >> 12) & 1u) == 0u);   /* shim: bit12 = gouraud */
    uint64_t tp = (uint64_t)w[2] | ((uint64_t)w[3] << 32);
    cur.tex = (const void *)(uintptr_t)tp;
    cur.tw = (int)w[4];
    cur.th = (int)w[5];
    have_cur = 1;
}

/* --- texturas --- */
static inline float wrap_mirror(float x) {
    float fl = floorf(x);
    float fr = x - fl;
    if ((long long)fl & 1LL) fr = 1.0f - fr;
    return fr;
}
static inline int wrap_idx(int i, int n) {
    if (n <= 1) return 0;
    int p = 2 * n;
    i %= p;
    if (i < 0) i += p;
    return (i < n) ? i : (p - 1 - i);
}
static inline void fetch_texel(const TCState *st, int x, int y, int *r, int *g, int *b, int *a) {
    const uint16_t *img = (const uint16_t *)st->tex;
    uint16_t v = img[y * st->tw + x];
    if (st->fmt4444) {
        *a = ((v >> 12) & 15) * 17;
        *r = ((v >> 8) & 15) * 17;
        *g = ((v >> 4) & 15) * 17;
        *b = (v & 15) * 17;
    } else {
        int rr = (v >> 11) & 31, gg = (v >> 5) & 63, bb = v & 31;
        *r = (rr << 3) | (rr >> 2);
        *g = (gg << 2) | (gg >> 4);
        *b = (bb << 3) | (bb >> 2);
        *a = 255;
    }
}
/* texmode: 1 nearest, 2 bilinear (literal en el llamador: se pliega) */
static inline void sample_tex_m(const TCState *st, float u, float v,
                                int *r, int *g, int *b, int *a, int texmode) {
    if ((st->uvflip & 1)) u = 1.0f - u;
    if ((st->uvflip & 2)) v = 1.0f - v;
    u = wrap_mirror(u);
    v = wrap_mirror(v);
    if (texmode == 1) {
        int x = (int)(u * st->tw); if (x >= st->tw) x = st->tw - 1;
        int y = (int)(v * st->th); if (y >= st->th) y = st->th - 1;
        fetch_texel(st, x, y, r, g, b, a);
        return;
    }
    float fx = u * st->tw - 0.5f, fy = v * st->th - 0.5f;
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    float tx = fx - (float)x0, ty = fy - (float)y0;
    int acc0 = 0, acc1 = 0, acc2 = 0, acc3 = 0;
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            int rr, gg, bb, aa;
            fetch_texel(st, wrap_idx(x0 + i, st->tw), wrap_idx(y0 + j, st->th), &rr, &gg, &bb, &aa);
            float wgt = (i ? tx : 1.0f - tx) * (j ? ty : 1.0f - ty);
            acc0 += (int)(rr * wgt); acc1 += (int)(gg * wgt);
            acc2 += (int)(bb * wgt); acc3 += (int)(aa * wgt);
        }
    *r = acc0; *g = acc1; *b = acc2; *a = acc3;
}

/* --- parametros de una fila (span) --- */
typedef struct {
    const TCState *st;
    uint32_t *frow;
    float *zrow;
    float invC;
    int xs, xe;
    float iw, diw, r, dr, g, dg, b, db, a, da, u, du, v, dv;
    int blendmode, depthmode;      /* para el relleno plano */
    int fr, fg, fb2, fa;           /* color plano */
} Span;
typedef void (*SpanFn)(Span *);

/* Variantes especializadas: TEX 0/1/2, BLEND 0 opaco/1 aditivo/2 alpha,
   DEPTH 0 ignora/1 test+escribe/2 test, PERSP 0 iw cte/1 divide. */
#define TRI_FN(name, TEX, BLEND, DEPTH, PERSP) \
static void name(Span *sp) { \
    const TCState *st = sp->st; \
    float iw = sp->iw, r = sp->r, g = sp->g, b = sp->b, a = sp->a, u = sp->u, v = sp->v; \
    uint32_t *frow = sp->frow; float *zrow = sp->zrow; \
    for (int px = sp->xs; px < sp->xe; px++) { \
        if (DEPTH > 0 && !(iw > zrow[px])) { \
            iw += sp->diw; r += sp->dr; g += sp->dg; b += sp->db; a += sp->da; u += sp->du; v += sp->dv; \
            continue; \
        } \
        float inv = PERSP ? (1.0f / iw) : sp->invC; \
        int sr = (int)(r * inv + 0.5f), sg = (int)(g * inv + 0.5f); \
        int sb = (int)(b * inv + 0.5f), sa = (int)(a * inv + 0.5f); \
        if ((unsigned)sr > 255u) sr = 255; \
        if ((unsigned)sg > 255u) sg = 255; \
        if ((unsigned)sb > 255u) sb = 255; \
        if ((unsigned)sa > 255u) sa = 255; \
        if (TEX > 0) { \
            int tr, tg, tb, ta; \
            sample_tex_m(st, u * inv, v * inv, &tr, &tg, &tb, &ta, TEX); \
            sr = sr * tr / 255; sg = sg * tg / 255; sb = sb * tb / 255; sa = sa * ta / 255; \
        } \
        if (DEPTH == 1) zrow[px] = iw; \
        if (BLEND == 0) { \
            frow[px] = 0xff000000u | ((uint32_t)sr << 16) | ((uint32_t)sg << 8) | (uint32_t)sb; \
        } else if (BLEND == 1) { \
            uint32_t d = frow[px]; \
            int orr = sr + (int)((d >> 16) & 255u); if (orr > 255) orr = 255; \
            int ogg = sg + (int)((d >> 8) & 255u);  if (ogg > 255) ogg = 255; \
            int obb = sb + (int)(d & 255u);         if (obb > 255) obb = 255; \
            frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb; \
        } else { \
            if (sa > 0) { \
                uint32_t d = frow[px]; \
                int isa = 255 - sa; \
                int orr = (sr * sa + (int)((d >> 16) & 255u) * isa) / 255; \
                int ogg = (sg * sa + (int)((d >> 8) & 255u) * isa) / 255; \
                int obb = (sb * sa + (int)(d & 255u) * isa) / 255; \
                frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb; \
            } \
        } \
        iw += sp->diw; r += sp->dr; g += sp->dg; b += sp->db; a += sp->da; u += sp->du; v += sp->dv; \
    } \
}
#include "tri_list.inc"
#undef TRI_FN

static SpanFn const tri_tab[54] = {
#define TRI_FN(name, TEX, BLEND, DEPTH, PERSP) name,
#include "tri_list.inc"
#undef TRI_FN
};

/* Relleno plano sin textura: color constante, sin divisiones. */
static void span_flatfill(Span *sp) {
    uint32_t packc = 0xff000000u | ((uint32_t)sp->fr << 16) |
                     ((uint32_t)sp->fg << 8) | (uint32_t)sp->fb2;
    float iw = sp->iw;
    if (sp->depthmode == 0) {
        if (sp->blendmode == 0) {
            for (int px = sp->xs; px < sp->xe; px++) sp->frow[px] = packc;
        } else if (sp->blendmode == 1) {
            for (int px = sp->xs; px < sp->xe; px++) {
                uint32_t d = sp->frow[px];
                int orr = sp->fr + (int)((d >> 16) & 255u); if (orr > 255) orr = 255;
                int ogg = sp->fg + (int)((d >> 8) & 255u);  if (ogg > 255) ogg = 255;
                int obb = sp->fb2 + (int)(d & 255u);        if (obb > 255) obb = 255;
                sp->frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb;
                iw += sp->diw;
            }
        } else {
            int sa = sp->fa, isa = 255 - sa;
            if (sa > 0)
                for (int px = sp->xs; px < sp->xe; px++) {
                    uint32_t d = sp->frow[px];
                    int orr = (sp->fr * sa + (int)((d >> 16) & 255u) * isa) / 255;
                    int ogg = (sp->fg * sa + (int)((d >> 8) & 255u) * isa) / 255;
                    int obb = (sp->fb2 * sa + (int)(d & 255u) * isa) / 255;
                    sp->frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb;
                }
        }
        (void)iw;
        return;
    }
    for (int px = sp->xs; px < sp->xe; px++, iw += sp->diw) {
        if (!(iw > sp->zrow[px])) continue;
        if (sp->depthmode == 1) sp->zrow[px] = iw;
        if (sp->blendmode == 0) {
            sp->frow[px] = packc;
        } else if (sp->blendmode == 1) {
            uint32_t d = sp->frow[px];
            int orr = sp->fr + (int)((d >> 16) & 255u); if (orr > 255) orr = 255;
            int ogg = sp->fg + (int)((d >> 8) & 255u);  if (ogg > 255) ogg = 255;
            int obb = sp->fb2 + (int)(d & 255u);        if (obb > 255) obb = 255;
            sp->frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb;
        } else if (sp->fa > 0) {
            uint32_t d = sp->frow[px];
            int sa = sp->fa, isa = 255 - sa;
            int orr = (sp->fr * sa + (int)((d >> 16) & 255u) * isa) / 255;
            int ogg = (sp->fg * sa + (int)((d >> 8) & 255u) * isa) / 255;
            int obb = (sp->fb2 * sa + (int)(d & 255u) * isa) / 255;
            sp->frow[px] = 0xff000000u | ((uint32_t)orr << 16) | ((uint32_t)ogg << 8) | (uint32_t)obb;
        }
    }
}

/* --- camino lento (compares de profundidad exoticos; el juego no los usa) --- */
static int depth_pass_slow(const TCState *st, float z, float buf) {
    switch (st->dcmp) {
        case PVR_DEPTHCMP_NEVER: return 0;
        case PVR_DEPTHCMP_LESS: return z < buf;
        case PVR_DEPTHCMP_LEQUAL: return z <= buf;
        case PVR_DEPTHCMP_GREATER: return z > buf;
        case PVR_DEPTHCMP_NOTEQUAL: return z != buf;
        case PVR_DEPTHCMP_GEQUAL: return z >= buf;
        case PVR_DEPTHCMP_EQUAL: return z == buf;
        default: return 1;
    }
}
static void raster_tri_slow(const TCState *st, const TCVert *A, const TCVert *B, const TCVert *C) {
    float zA = A->z > 0.001f ? A->z : 0.001f;
    float zB = B->z > 0.001f ? B->z : 0.001f;
    float zC = C->z > 0.001f ? C->z : 0.001f;
    float vvA = A->v * zA, vvB = B->v * zB, vvC = C->v * zC;
    float det = (B->y - C->y) * (A->x - C->x) + (C->x - B->x) * (A->y - C->y);
    if (det == 0.0f) return;
    float inv_det = 1.0f / det;
    int minx = (int)floorf(fminf(A->x, fminf(B->x, C->x))); if (minx < 0) minx = 0;
    int maxx = (int)ceilf(fmaxf(A->x, fmaxf(B->x, C->x))); if (maxx >= W) maxx = W - 1;
    int miny = (int)floorf(fminf(A->y, fminf(B->y, C->y))); if (miny < 0) miny = 0;
    int maxy = (int)ceilf(fmaxf(A->y, fmaxf(B->y, C->y))); if (maxy >= H) maxy = H - 1;
    if (minx > maxx || miny > maxy) return;
    float aA = (float)((A->argb >> 24) & 255u) * zA, aB = (float)((B->argb >> 24) & 255u) * zB, aC = (float)((C->argb >> 24) & 255u) * zC;
    float rA = (float)((A->argb >> 16) & 255u) * zA, rB = (float)((B->argb >> 16) & 255u) * zB, rC = (float)((C->argb >> 16) & 255u) * zC;
    float gA = (float)((A->argb >> 8) & 255u) * zA, gB = (float)((B->argb >> 8) & 255u) * zB, gC = (float)((C->argb >> 8) & 255u) * zC;
    float bA = (float)(A->argb & 255u) * zA, bB = (float)(B->argb & 255u) * zB, bC = (float)(C->argb & 255u) * zC;
    int do_tex = (st->texen && st->tex && st->tw > 0 && st->th > 0);
    float puA = A->u * zA, puB = B->u * zB, puC = C->u * zC;
    for (int py = miny; py <= maxy; py++) {
        float fy = (float)py + 0.5f;
        for (int px = minx; px <= maxx; px++) {
            float fx = (float)px + 0.5f;
            float wA = ((B->y - C->y) * (fx - C->x) + (C->x - B->x) * (fy - C->y)) * inv_det;
            float wB = ((C->y - A->y) * (fx - C->x) + (A->x - C->x) * (fy - C->y)) * inv_det;
            float wC = 1.0f - wA - wB;
            if (wA < 0.0f || wB < 0.0f || wC < 0.0f) continue;
            float z = wA * zA + wB * zB + wC * zC;
            int idx = py * W + px;
            if (!depth_pass_slow(st, z, zb[idx])) continue;
            float iz = 1.0f / z;
            int sr = (int)((wA * rA + wB * rB + wC * rC) * iz + 0.5f);
            int sg = (int)((wA * gA + wB * gB + wC * gC) * iz + 0.5f);
            int sb = (int)((wA * bA + wB * bB + wC * bC) * iz + 0.5f);
            int sa = (int)((wA * aA + wB * aB + wC * aC) * iz + 0.5f);
            if (do_tex) {
                float u = (wA * puA + wB * puB + wC * puC) * iz;
                float v = (wA * vvA + wB * vvB + wC * vvC) * iz;
                int tr, tg, tb, ta;
                sample_tex_m(st, u, v, &tr, &tg, &tb, &ta, st->bilinear ? 2 : 1);
                sr = sr * tr / 255; sg = sg * tg / 255; sb = sb * tb / 255;
                sa = sa * ta / 255;
            }
            if ((unsigned)sr > 255u) sr = 255;
            if ((unsigned)sg > 255u) sg = 255;
            if ((unsigned)sb > 255u) sb = 255;
            if ((unsigned)sa > 255u) sa = 255;
            uint32_t dst = fb[idx];
            int dr = (int)((dst >> 16) & 255u), dg = (int)((dst >> 8) & 255u), db = (int)(dst & 255u);
            int out_r, out_g, out_b;
            if (st->list == PVR_LIST_OP_POLY || !st->alphaen) {
                out_r = sr; out_g = sg; out_b = sb;
            } else if (st->bsrc == PVR_BLEND_ONE && st->bdst == PVR_BLEND_ONE) {
                out_r = sr + dr; out_g = sg + dg; out_b = sb + db;
                if (out_r > 255) out_r = 255;
                if (out_g > 255) out_g = 255;
                if (out_b > 255) out_b = 255;
            } else if (st->bsrc == PVR_BLEND_ONE) {
                out_r = sr; out_g = sg; out_b = sb;
            } else {
                out_r = (sr * sa + dr * (255 - sa)) / 255;
                out_g = (sg * sa + dg * (255 - sa)) / 255;
                out_b = (sb * sa + db * (255 - sa)) / 255;
            }
            fb[idx] = 0xff000000u | ((uint32_t)out_r << 16) | ((uint32_t)out_g << 8) | (uint32_t)out_b;
            if (!st->dwrite) zb[idx] = z;
        }
    }
}

/* --- camino rapido scanline --- */
typedef struct { float x, y, iw, r, g, b, a, u, v; } IV;
typedef struct {
    float x, iw, r, g, b, a, u, v;
    float dx, diw, dr, dg, db, da, du, dv;
} Edge;

static int edge_init(Edge *e, const IV *p, const IV *q, float yc) {
    float dy = q->y - p->y;
    if (dy == 0.0f) return 0;
    float t = (yc - p->y) / dy;
    e->x  = p->x  + (q->x  - p->x)  * t;
    e->iw = p->iw + (q->iw - p->iw) * t;
    e->r  = p->r  + (q->r  - p->r)  * t;
    e->g  = p->g  + (q->g  - p->g)  * t;
    e->b  = p->b  + (q->b  - p->b)  * t;
    e->a  = p->a  + (q->a  - p->a)  * t;
    e->u  = p->u  + (q->u  - p->u)  * t;
    e->v  = p->v  + (q->v  - p->v)  * t;
    float idy = 1.0f / dy;
    e->dx  = (q->x  - p->x)  * idy;
    e->diw = (q->iw - p->iw) * idy;
    e->dr  = (q->r  - p->r)  * idy;
    e->dg  = (q->g  - p->g)  * idy;
    e->db  = (q->b  - p->b)  * idy;
    e->da  = (q->a  - p->a)  * idy;
    e->du  = (q->u  - p->u)  * idy;
    e->dv  = (q->v  - p->v)  * idy;
    return 1;
}
static inline void edge_adv(Edge *e) {
    e->x += e->dx; e->iw += e->diw; e->r += e->dr; e->g += e->dg;
    e->b += e->db; e->a += e->da; e->u += e->du; e->v += e->dv;
}

static void raster_tri_fast(const TCState *st, const TCVert *A, const TCVert *B, const TCVert *C, uint32_t first_argb) {
    IV sv[3];
    const TCVert *src[3] = { A, B, C };
    for (int i = 0; i < 3; i++) {
        float iw = src[i]->z > 0.001f ? src[i]->z : 0.001f;
        sv[i].x = src[i]->x; sv[i].y = src[i]->y; sv[i].iw = iw;
        sv[i].u = src[i]->u * iw; sv[i].v = src[i]->v * iw;
        sv[i].r = sv[i].g = sv[i].b = sv[i].a = 0.0f;
    }
    int flatcol = 0;
    uint32_t ccol = 0;
    if (st->flat) { flatcol = 1; ccol = first_argb; }
    else if (A->argb == B->argb && B->argb == C->argb) { flatcol = 1; ccol = A->argb; }
    float cr = (float)((ccol >> 16) & 255u), cg = (float)((ccol >> 8) & 255u);
    float cb = (float)(ccol & 255u), ca = (float)((ccol >> 24) & 255u);
    for (int i = 0; i < 3; i++) {
        if (flatcol) {
            sv[i].r = cr * sv[i].iw; sv[i].g = cg * sv[i].iw;
            sv[i].b = cb * sv[i].iw; sv[i].a = ca * sv[i].iw;
        } else {
            uint32_t cc = src[i]->argb;
            sv[i].r = (float)((cc >> 16) & 255u) * sv[i].iw;
            sv[i].g = (float)((cc >> 8) & 255u) * sv[i].iw;
            sv[i].b = (float)(cc & 255u) * sv[i].iw;
            sv[i].a = (float)((cc >> 24) & 255u) * sv[i].iw;
        }
    }
    /* ordenar por y (arriba -> abajo) */
    if (sv[0].y > sv[1].y) { IV t = sv[0]; sv[0] = sv[1]; sv[1] = t; }
    if (sv[1].y > sv[2].y) { IV t = sv[1]; sv[1] = sv[2]; sv[2] = t; }
    if (sv[0].y > sv[1].y) { IV t = sv[0]; sv[0] = sv[1]; sv[1] = t; }

    int texmode = (st->texen && st->tex && st->tw > 0 && st->th > 0)
                ? (st->bilinear ? 2 : 1) : 0;
    int blendmode = (st->list == PVR_LIST_OP_POLY || !st->alphaen) ? 0
        : (st->bsrc == PVR_BLEND_ONE && st->bdst == PVR_BLEND_ONE) ? 1
        : (st->bsrc == PVR_BLEND_ONE) ? 0 : 2;
    int depthmode = (st->dcmp == PVR_DEPTHCMP_ALWAYS) ? 0 : (st->dwrite ? 2 : 1);
    int persp = (sv[0].iw == sv[1].iw && sv[1].iw == sv[2].iw) ? 0 : 1;
    float invC = persp ? 0.0f : 1.0f / sv[0].iw;

    SpanFn fn;
    if (flatcol && texmode == 0)
        fn = span_flatfill;
    else
        fn = tri_tab[((texmode * 3 + blendmode) * 3 + depthmode) * 2 + persp];

    const IV *T = &sv[0], *M = &sv[1], *Bt = &sv[2];
    for (int seg = 0; seg < 2; seg++) {
        const IV *sp = seg ? M : T;
        const IV *sq = seg ? Bt : M;
        int y0r = (int)ceilf(sp->y - 0.5f);
        int y1r = (int)ceilf(sq->y - 0.5f);
        if (y0r < 0) y0r = 0;
        if (y1r > H) y1r = H;
        if (y0r >= y1r) continue;
        Edge el, es;
        float yc = (float)y0r + 0.5f;
        if (!edge_init(&el, T, Bt, yc)) continue;
        if (!edge_init(&es, sp, sq, yc)) continue;
        for (int py = y0r; py < y1r; py++) {
            const Edge *L = &el, *Rg = &es;
            if (es.x < el.x) { L = &es; Rg = &el; }
            float xl = L->x, xr = Rg->x;
            int xs = (int)ceilf(xl - 0.5f);
            int xe = (int)ceilf(xr - 0.5f);
            if (xs < 0) xs = 0;
            if (xe > W) xe = W;
            if (xs < xe) {
                float span = xr - xl;
                float invspan = span > 0.0f ? 1.0f / span : 0.0f;
                float t0 = ((float)xs + 0.5f - xl) * invspan;
                Span s;
                s.st = st; s.frow = &fb[py * W]; s.zrow = &zb[py * W];
                s.invC = invC; s.xs = xs; s.xe = xe;
                s.iw = L->iw + (Rg->iw - L->iw) * t0; s.diw = (Rg->iw - L->iw) * invspan;
                s.r  = L->r  + (Rg->r  - L->r)  * t0; s.dr  = (Rg->r  - L->r)  * invspan;
                s.g  = L->g  + (Rg->g  - L->g)  * t0; s.dg  = (Rg->g  - L->g)  * invspan;
                s.b  = L->b  + (Rg->b  - L->b)  * t0; s.db  = (Rg->b  - L->b)  * invspan;
                s.a  = L->a  + (Rg->a  - L->a)  * t0; s.da  = (Rg->a  - L->a)  * invspan;
                s.u  = L->u  + (Rg->u  - L->u)  * t0; s.du  = (Rg->u  - L->u)  * invspan;
                s.v  = L->v  + (Rg->v  - L->v)  * t0; s.dv  = (Rg->v  - L->v)  * invspan;
                s.blendmode = blendmode; s.depthmode = depthmode;
                s.fr = (int)cr; s.fg = (int)cg; s.fb2 = (int)cb; s.fa = (int)ca;
                fn(&s);
            }
            edge_adv(&el);
            edge_adv(&es);
        }
    }
}

static void raster_tri(const TCState *st, const TCVert *A, const TCVert *B, const TCVert *C, uint32_t first_argb) {
    if (st->dcmp == PVR_DEPTHCMP_NEVER) return;
    if (st->dcmp == PVR_DEPTHCMP_GREATER || st->dcmp == PVR_DEPTHCMP_ALWAYS)
        raster_tri_fast(st, A, B, C, first_argb);
    else
        raster_tri_slow(st, A, B, C);
}

static void flush_strip(void) {
    if (strip_n < 3) { strip_n = 0; return; }
    for (int i = 0; i + 2 < strip_n; i++) {
        if ((i & 1) == 0)
            raster_tri(&strip_state, &strip[i], &strip[i + 1], &strip[i + 2], strip[i].argb);
        else
            raster_tri(&strip_state, &strip[i + 1], &strip[i], &strip[i + 2], strip[i].argb);
    }
    strip_n = 0;
}

void tc_pvr_prim(const void *p, int n) {
    if (!have_cur) {
        TCState d;
        memset(&d, 0, sizeof(d));
        d.list = PVR_LIST_OP_POLY;
        d.dcmp = PVR_DEPTHCMP_GREATER;
        d.texen = 0;
        cur = d;
        have_cur = 1;
    }
    const uint32_t *w = (const uint32_t *)p;
    int nblk = n / 32;
    for (int b = 0; b < nblk; b++, w += 8) {
        unsigned ptype = (w[0] >> 29) & 7u;
        unsigned eos = (w[0] >> 28) & 1u;
        if (ptype == 4u) {
            flush_strip();
            parse_header(w);
        } else if (ptype == 7u) {
            if (strip_n == 0) strip_state = cur;
            if (strip_n < STRIP_MAX) {
                TCVert *v = &strip[strip_n++];
                v->x = *(const float *)&w[1];
                v->y = *(const float *)&w[2];
                v->z = *(const float *)&w[3];
                v->u = *(const float *)&w[4];
                v->v = *(const float *)&w[5];
                v->argb = w[6];
            }
            if (eos) flush_strip();
        } else {
            flush_strip();
        }
    }
}

void *tc_pvr_mem_malloc(size_t n) { return malloc(n); }

void tc_raster_init(void) {
    frame_count = 0;
    strip_n = 0;
    have_cur = 0;
    memset(&cur, 0, sizeof(cur));
}

void pvr_init(const pvr_init_params_t *params) {
    (void)params;
    tc_raster_init();
}
void pvr_shutdown(void) {}
void pvr_wait_ready(void) {}
void pvr_list_begin(int list) { (void)list; }
void pvr_list_finish(void) { flush_strip(); }
void pvr_set_bg_color(float r, float g, float b) { bg_r = r; bg_g = g; bg_b = b; }

void pvr_scene_begin(void) {
    flush_strip();
    uint32_t col = 0xff000000u
        | ((uint32_t)(bg_r * 255.0f) << 16)
        | ((uint32_t)(bg_g * 255.0f) << 8)
        | (uint32_t)(bg_b * 255.0f);
    for (int i = 0; i < W * H; i++) fb[i] = col;
    memset(zb, 0, sizeof(zb));
}

void pvr_scene_finish(void) {
    flush_strip();
    frame_count++;
    tc_platform_present(fb);
}
