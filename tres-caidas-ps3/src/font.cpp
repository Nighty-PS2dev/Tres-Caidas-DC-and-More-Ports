#include "font.h"
#include "render.h"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <string.h>
#include <stdlib.h>

#define ATLAS_W 256
#define ATLAS_H 512
#define CELL_W  16
#define CELL_H  32
#define GLYPH_W 12
#define GLYPH_H 24

extern const unsigned char font_ttf[];
extern const unsigned char font_ttf_end[];

static uint16_t atlas[ATLAS_W * ATLAS_H];

extern const unsigned char font_ttf[];
extern const unsigned char font_ttf_end[];

static FT_Library ftlib;
static FT_Face ftface;

void font_init(void) {
    memset(atlas, 0, sizeof(atlas));
    if (FT_Init_FreeType(&ftlib) != 0) return;
    if (FT_New_Memory_Face(ftlib, font_ttf, (FT_Long)(font_ttf_end - font_ttf), 0, &ftface) != 0) return;
    FT_Set_Pixel_Sizes(ftface, 0, 20);

    for (uint32_t c = 0x20; c < 0x100; c++) {
        uint32_t idx = c - 0x20;
        int col = (int)(idx & 15);
        int row = (int)(idx >> 4);
        uint16_t *cell = atlas + (size_t)row * CELL_H * ATLAS_W + (size_t)col * CELL_W;
        if (FT_Load_Char(ftface, c, FT_LOAD_RENDER) != 0) continue;
        FT_GlyphSlot g = ftface->glyph;
        int xoff = (CELL_W - (int)g->bitmap.width) / 2;
        int yoff = (CELL_H - (int)g->bitmap.rows) / 2;
        if (xoff < 0) xoff = 0;
        if (yoff < 0) yoff = 0;
        for (unsigned r = 0; r < g->bitmap.rows; r++) {
            for (unsigned cc = 0; cc < g->bitmap.width; cc++) {
                unsigned char v = g->bitmap.buffer[r * g->bitmap.pitch + cc];
                if (v) {
                    int cx = xoff + (int)cc;
                    int cy = yoff + (int)r;
                    if (cx >= 0 && cx < CELL_W && cy >= 0 && cy < CELL_H)
                        cell[cy * ATLAS_W + cx] = v;
                }
            }
        }
    }
}

void font_begin(void) { /* no-op software */ }

void font_text(float x, float y, uint32_t argb, const char *s) {
    int ix = (int)x, iy = (int)y;
    uint32_t *fb = r_fb();
    for (const char *p = s; *p; p++, ix += FONT_ADV_PX) {
        uint8_t c = (uint8_t)*p;
        if (c < 0x20 || c > 0xff) c = '?';
        uint32_t idx = c - 0x20;
        int col = (int)(idx & 15), row = (int)(idx >> 4);
        int sx0 = col * CELL_W, sy0 = row * CELL_H;
        for (int gy = 0; gy < GLYPH_H; gy++) {
            for (int gx = 0; gx < GLYPH_W; gx++) {
                uint16_t v = atlas[(sy0 + gy) * ATLAS_W + (sx0 + gx)];
                if (v == 0) continue;
                int px = ix + gx, py = iy + gy;
                if (px < 0 || py < 0 || px >= 640 || py >= 480) continue;
                int i = py * 640 + px;
                fb[i] = blend_pixel(fb[i], argb, v * (argb >> 24) / 255);
            }
        }
    }
}