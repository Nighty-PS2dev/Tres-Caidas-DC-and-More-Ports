/* Stub minimo de dc/pvr.h para correr el codigo del juego en la PC */
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int dummy[8]; } pvr_poly_hdr_t;   /* 32B como el hardware real */
typedef struct {
    struct { int list_type, culling, shading, alpha, modifier_mode; } gen;
    struct { int comparison, write; } depth;
    struct { int enable, filter; } txr;
    struct { int color, uv, modifier; } fmt;
    struct { int src, dst, src2, dst2, dst_enable; } blend;
    int list_type;
} pvr_poly_cxt_t;

typedef struct {
    uint32_t flags;
    float x, y, z, u, v;
    uint32_t argb, oargb;
} pvr_vertex_t;

enum { PVR_LIST_OP_POLY = 0, PVR_LIST_OP_MOD, PVR_LIST_TR_POLY, PVR_LIST_TR_MOD, PVR_LIST_PT_POLY };
enum { PVR_CULLING_NONE, PVR_CULLING_SMALL, PVR_CULLING_CCW, PVR_CULLING_CW };
enum { PVR_SHADE_FLAT, PVR_SHADE_GOURAUD };
enum { PVR_DEPTHCMP_NEVER, PVR_DEPTHCMP_LESS, PVR_DEPTHCMP_EQUAL, PVR_DEPTHCMP_LEQUAL,
       PVR_DEPTHCMP_GREATER, PVR_DEPTHCMP_NOTEQUAL, PVR_DEPTHCMP_GEQUAL, PVR_DEPTHCMP_ALWAYS };
enum { PVR_DEPTHWRITE_ENABLE = 0, PVR_DEPTHWRITE_DISABLE = 1 };
enum { PVR_ALPHA_DISABLE = 0, PVR_ALPHA_ENABLE = 1 };
enum { PVR_BLEND_ONE, PVR_BLEND_ZERO, PVR_BLEND_SRCALPHA, PVR_BLEND_INVSRCALPHA };
enum { PVR_TEXTURE_DISABLE = 0, PVR_TEXTURE_ENABLE = 1 };
enum { PVR_FILTER_NONE, PVR_FILTER_BILINEAR };
enum { PVR_TXRFMT_RGB565 = 0, PVR_TXRFMT_ARGB4444 = (2 << 27) };
#define PVR_TXRFMT_NONTWIDDLED (1 << 26)

#define PVR_CMD_VERTEX      0xe0000000u
#define PVR_CMD_VERTEX_EOL  0xf0000000u

static inline void pvr_poly_cxt_col(pvr_poly_cxt_t *dst, int list) {
    memset(dst, 0, sizeof(*dst));
    dst->list_type = list;
    dst->depth.comparison = PVR_DEPTHCMP_GREATER;
    dst->depth.write = PVR_DEPTHWRITE_ENABLE;
    dst->gen.culling = PVR_CULLING_CCW;
}
static inline void pvr_poly_cxt_txr(pvr_poly_cxt_t *dst, int list, uint32_t fmt,
                                    uint32_t w, uint32_t h, void *vram, int filt) {
    pvr_poly_cxt_col(dst, list);
    dst->txr.enable = PVR_TEXTURE_ENABLE;
    dst->txr.filter = filt;
    (void)fmt; (void)w; (void)h; (void)vram;
}
static inline void pvr_poly_compile(pvr_poly_hdr_t *dst, const pvr_poly_cxt_t *src) {
    /* header REALISTA: PCW con ParaType=4 y ListType del cxt (el parser
       TA decodifica estos bits; en host antes iba en cero = fin-de-lista) */
    memset(dst, 0, sizeof(*dst));
    unsigned *w = (unsigned *)dst;
    w[0] = (4u << 29) | (((unsigned)src->list_type & 7u) << 24);
}

/* gancho para el rasterizador de software en host (dump_render) */
typedef void (*pvr_prim_fn)(const void *p, int n);
extern pvr_prim_fn pvr_prim_hook;
static inline void pvr_prim(const void *p, int n) {
    if (pvr_prim_hook) pvr_prim_hook(p, n);
}

#ifndef PVR_PTR_T_DEF
#define PVR_PTR_T_DEF
typedef void *pvr_ptr_t;
#endif
#include <stdbool.h>
/* fake malloc pool for vram on host */
static inline void *pvr_mem_malloc(size_t n) { return malloc(n); }
static inline void pvr_txr_load(const void *src, void *dst, uint32_t count) { memcpy(dst, src, count); }

#include <stdlib.h>
#include <string.h>
