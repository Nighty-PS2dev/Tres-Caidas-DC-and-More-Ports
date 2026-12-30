/* Shim PC/Android de <dc/pvr.h>. El formato de la cabecera lo consume
   parse_header() de pc/pc_raster.c; el vertice ocupa 32 bytes como en KOS. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef void *pvr_ptr_t;

#define PVR_LIST_OP_POLY 0
#define PVR_LIST_OP_MOD  1
#define PVR_LIST_TR_POLY 2
#define PVR_LIST_TR_MOD  3
#define PVR_LIST_PT_POLY 4

#define PVR_BINSIZE_0  0
#define PVR_BINSIZE_8  8
#define PVR_BINSIZE_16 16
#define PVR_BINSIZE_32 32

#define PVR_SHADE_FLAT    0
#define PVR_SHADE_GOURAUD 1

#define PVR_CULLING_NONE  0
#define PVR_CULLING_SMALL 1
#define PVR_CULLING_CCW   2
#define PVR_CULLING_CW    3

#define PVR_DEPTHCMP_NEVER    0
#define PVR_DEPTHCMP_LESS     1
#define PVR_DEPTHCMP_EQUAL    2
#define PVR_DEPTHCMP_LEQUAL   3
#define PVR_DEPTHCMP_GREATER  4
#define PVR_DEPTHCMP_NOTEQUAL 5
#define PVR_DEPTHCMP_GEQUAL   6
#define PVR_DEPTHCMP_ALWAYS   7

#define PVR_DEPTHWRITE_ENABLE  0
#define PVR_DEPTHWRITE_DISABLE 1

/* 2 bits en la cabecera del shim */
#define PVR_BLEND_ZERO        0
#define PVR_BLEND_ONE         1
#define PVR_BLEND_SRCALPHA    2
#define PVR_BLEND_INVSRCALPHA 3

#define PVR_FILTER_NONE     0
#define PVR_FILTER_NEAREST  0
#define PVR_FILTER_BILINEAR 2

#define PVR_UVFLIP_NONE 0
#define PVR_UVFLIP_V    1
#define PVR_UVFLIP_U    2
#define PVR_UVFLIP_UV   3

#define PVR_TXRFMT_NONE        0
#define PVR_TXRFMT_NONTWIDDLED (1 << 26)
#define PVR_TXRFMT_RGB565      (1 << 27)
#define PVR_TXRFMT_ARGB4444    (2 << 27)

#define PVR_CMD_VERTEX     0xe0000000u
#define PVR_CMD_VERTEX_EOL 0xf0000000u

typedef struct {
    uint32_t flags;
    float x, y, z;
    float u, v;
    uint32_t argb, oargb;
} pvr_vertex_t;

typedef struct {
    uint32_t cmd, mode1, mode2, mode3, d1, d2, d3, d4;
} pvr_poly_hdr_t;

typedef struct {
    int list_type;
    struct { int alpha, shading, fog_type, culling, color_clamp, clip_mode, modifier_mode, specular; } gen;
    struct { int src, dst, src_enable, dst_enable; } blend;
    struct { int comparison, write; } depth;
    struct { int enable, filter, mipmap, mipmap_bias, uv_flip, uv_clamp, alpha, env, width, height, format; pvr_ptr_t base; } txr;
} pvr_poly_cxt_t;

typedef struct {
    int opb_sizes[5];
    int vertex_buf_size;
    int dma_enabled;
    int fsaa_enabled;
    int autosort_disabled;
    int opb_overflow_count;
    int vbuf_doublebuf_disabled;
} pvr_init_params_t;

static inline void pvr_poly_cxt_col(pvr_poly_cxt_t *c, int list) {
    memset(c, 0, sizeof(*c));
    c->list_type = list;
    c->gen.alpha = list != PVR_LIST_OP_POLY;
    c->gen.shading = PVR_SHADE_GOURAUD;
    c->gen.culling = PVR_CULLING_CCW;
    c->blend.src = list == PVR_LIST_OP_POLY ? PVR_BLEND_ONE : PVR_BLEND_SRCALPHA;
    c->blend.dst = list == PVR_LIST_OP_POLY ? PVR_BLEND_ZERO : PVR_BLEND_INVSRCALPHA;
    c->depth.comparison = PVR_DEPTHCMP_GREATER;
    c->depth.write = PVR_DEPTHWRITE_ENABLE;
}

static inline void pvr_poly_cxt_txr(pvr_poly_cxt_t *c, int list, int fmt, int w, int h,
                                    pvr_ptr_t base, int filter) {
    pvr_poly_cxt_col(c, list);
    c->txr.enable = 1;
    c->txr.format = fmt;
    c->txr.width = w;
    c->txr.height = h;
    c->txr.base = base;
    c->txr.filter = filter;
}

static inline void pvr_poly_compile(pvr_poly_hdr_t *d, const pvr_poly_cxt_t *c) {
    uint64_t tp = (uint64_t)(uintptr_t)c->txr.base;
    memset(d, 0, sizeof(*d));
    d->cmd = (4u << 29) | ((uint32_t)(c->list_type & 7) << 24);
    d->mode1 = (uint32_t)(c->txr.enable & 1)
             | ((uint32_t)(c->gen.alpha != 0) << 1)
             | ((uint32_t)(c->blend.src & 3) << 2)
             | ((uint32_t)(c->blend.dst & 3) << 4)
             | ((uint32_t)(c->depth.comparison & 7) << 6)
             | ((uint32_t)(c->depth.write & 1) << 9)
             | ((uint32_t)(c->gen.shading == PVR_SHADE_GOURAUD) << 12)
             | ((uint32_t)((c->txr.format & PVR_TXRFMT_ARGB4444) != 0) << 13)
             | ((uint32_t)(c->txr.uv_flip & 3) << 14)
             | ((uint32_t)(c->txr.filter != PVR_FILTER_NONE) << 16);
    d->mode2 = (uint32_t)tp;
    d->mode3 = (uint32_t)(tp >> 32);
    d->d1 = (uint32_t)c->txr.width;
    d->d2 = (uint32_t)c->txr.height;
}

/* implementados en pc_raster.c */
void tc_pvr_prim(const void *data, int size);
void *tc_pvr_mem_malloc(size_t size);
#define pvr_prim(p, n)      tc_pvr_prim((p), (int)(n))
#define pvr_mem_malloc(n)   tc_pvr_mem_malloc(n)
#define pvr_txr_load(s, d, n) memcpy((d), (s), (n))

void pvr_init(const pvr_init_params_t *params);
void pvr_shutdown(void);
void pvr_wait_ready(void);
void pvr_scene_begin(void);
void pvr_scene_finish(void);
void pvr_list_begin(int list);
void pvr_list_finish(void);
void pvr_set_bg_color(float r, float g, float b);
