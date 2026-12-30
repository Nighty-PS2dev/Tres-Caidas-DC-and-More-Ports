/*
 * Texto sobre PVR: el patron correcto (como el ejemplo 2ndmix de KOS) es
 * dibujar quads texturados dentro de una lista, no escribir en vram_s.
 *
 * Atlas: 256x512 ARGB4444 no-twiddled, celdas de 16x32 px, glifo 12x24
 * arriba-izquierda de cada celda. 16 columnas x 16 filas = 256 celdas,
 * horneamos Latin-1 completo (0x20..0xFF = 224 glifos).
 *
 * Los glifos se hornean en blanco (0xFFFF en ARGB4444); el color de texto
 * se aplica con el color de vertice (tintado por hardware).
 */
#include "font.h"
extern float r_ui_scale, r_ui_ox, r_ui_oy;   /* render.c (BUILD 98) */
extern float ui_off_x;                      /* ui.c (BUILD 99) */
#include <dc/pvr.h>
#include <dc/biosfont.h>
#include <string.h>
_Static_assert(sizeof(pvr_poly_hdr_t) == sizeof(pvr_vertex_t), "hdr y vertice: 32 B");

#define ATLAS_W 256
#define ATLAS_H 512
#define CELL_W  16
#define CELL_H  32
#define GLYPH_W 12
#define GLYPH_H 24

static pvr_ptr_t txr_vram;
static pvr_poly_hdr_t hdr;
static uint16_t atlas[ATLAS_W * ATLAS_H]; /* 256 KB en RAM, solo en el bake */

void font_init(void) {
    memset(atlas, 0, sizeof(atlas));

    for (uint32_t c = 0x20; c < 0x100; c++) {
        uint32_t idx = c - 0x20;
        int col = (int)(idx & 15);
        int row = (int)(idx >> 4);
        uint16_t *cell = atlas + (uint32_t)row * CELL_H * ATLAS_W
                               + (uint32_t)col * CELL_W;
        /* fg 0xFFFF = blanco opaco en ARGB4444; fondo queda transparente */
        bfont_draw_ex(cell, ATLAS_W, 0xffff, 0, 16, false, c, false, false);
    }

    txr_vram = pvr_mem_malloc(ATLAS_W * ATLAS_H * 2);
    pvr_txr_load(atlas, txr_vram, ATLAS_W * ATLAS_H * 2);

    /* Lista translucida (patron del ejemplo 2ndmix de KOS: su fuente va por
       TR con ARGB4444). PT nunca se usa en los ejemplos en C de KOS. */
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_txr(&cxt, PVR_LIST_TR_POLY,
                     PVR_TXRFMT_ARGB4444 | PVR_TXRFMT_NONTWIDDLED,
                     ATLAS_W, ATLAS_H, txr_vram, PVR_FILTER_NONE);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.depth.comparison = PVR_DEPTHCMP_ALWAYS;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    pvr_poly_compile(&hdr, &cxt);
}

/* Emite el header del atlas a la lista TR ya abierta (NO abre lista:
   una lista se abre UNA vez por frame). */
void font_begin(void) {
    pvr_prim(&hdr, sizeof(hdr));
}

void font_text_s(float x, float y, uint32_t argb, const char *s, float scale) {
    /* B35: los glifos se acumulan en un buffer y se envian en bloques
       grandes (antes 5 pvr_prim por glifo). El stream TA es identico:
       header + strip por glifo, todo dentro del buffer. */
    static pvr_vertex_t fbuf[1024];
    int fn = 0;
    pvr_vertex_t v;
    memset(&v, 0, sizeof(v));
    v.z = 48.0f;
    v.oargb = 0;
    v.argb = argb;

    for (const char *p = s; *p; p++, x += FONT_ADV_PX * scale) {   /* BUILD 95/96: el avance tambien escala */
        uint8_t c = (uint8_t)*p;
        if (c < 0x20 || c > 0xff) c = '?';
        uint32_t idx = c - 0x20;
        /* UVs NORMALIZADOS (0..1), como el ejemplo texture_render de KOS */
        float u0 = (float)((idx & 15) * CELL_W) / (float)ATLAS_W;
        float v0 = (float)((idx >> 4) * CELL_H) / (float)ATLAS_H;
        float du = (float)GLYPH_W / (float)ATLAS_W;
        float dv = (float)GLYPH_H / (float)ATLAS_H;
        float x0 = x, x1 = x + GLYPH_W * scale;
        float y0 = y, y1 = y + GLYPH_H * scale;
        /* BUILD 98: el texto viene en espacio logico 640x480; se ubica
           en la vista (panoramico PC) escalando desde el centro */
        x0 = r_ui_ox + (x0 + ui_off_x) * r_ui_scale; x1 = r_ui_ox + (x1 + ui_off_x) * r_ui_scale;   /* BUILD 99 */
        y0 = r_ui_oy + y0 * r_ui_scale; y1 = r_ui_oy + y1 * r_ui_scale;

        if (fn + 5 > 1024) {
            pvr_prim(fbuf, (size_t)fn * sizeof(pvr_vertex_t));
            fn = 0;
        }
        memcpy(&fbuf[fn++], &hdr, sizeof(hdr));   /* header POR glifo */
        /* strip orden Z (TL -> TR -> BL -> BR, diagonal v1-v2) */
        v.flags = PVR_CMD_VERTEX;
        v.x = x0; v.y = y0; v.u = u0;      v.v = v0;
        fbuf[fn++] = v;
        v.x = x1; v.y = y0; v.u = u0 + du; v.v = v0;
        fbuf[fn++] = v;
        v.x = x0; v.y = y1; v.u = u0;      v.v = v0 + dv;
        fbuf[fn++] = v;
        v.flags = PVR_CMD_VERTEX_EOL;
        v.x = x1; v.y = y1; v.u = u0 + du; v.v = v0 + dv;
        fbuf[fn++] = v;
    }
    if (fn) pvr_prim(fbuf, (size_t)fn * sizeof(pvr_vertex_t));
}

void font_text(float x, float y, uint32_t argb, const char *s) {
    font_text_s(x, y, argb, s, 1.0f);
}
