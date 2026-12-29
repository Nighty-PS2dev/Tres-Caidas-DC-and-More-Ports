#include "font.h"
#include "font_atlas.h"
#include "render.h"
#include <gsKit.h>
static inline u64 GSC(uint32_t argb) { return GS_SETREG_RGBA((argb>>16)&0xff, (argb>>8)&0xff, argb&0xff, (argb>>24)&0xff); }
#include <string.h>

static GSTEXTURE font_tex;
static int font_ready = 0;

void font_init(void) {
    if (!gsGlobal) return;
    font_tex.Width = 256;
    font_tex.Height = 512;
    font_tex.PSM = GS_PSM_CT32;
    font_tex.ClutPSM = GS_CLUT_NONE;
    font_tex.TBW = 256 / 64;
    font_tex.Mem = (u32*)font_atlas;
    font_tex.Clut = NULL;
    font_tex.Vram = 0;
    font_tex.Filter = GS_FILTER_NEAREST;
    font_tex.ClutStorageMode = GS_CLUT_STOREMODE_NOLOAD;
    font_tex.Delayed = 0;
    gsKit_texture_upload(gsGlobal, &font_tex);
    font_ready = 1;
}

void font_begin(void) { }

void font_text_s(float x, float y, uint32_t argb, const char *s, float scale) {
    if (!font_ready || !gsGlobal) return;
    float cx = x;
    float w = (float)FONT_CELL_W * scale;
    float h = (float)FONT_CELL_H * scale;
    u64 color = GSC(argb);
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 0x20) c = '?';
        int idx = (c >= 0x20) ? (c - 0x20) : 0;
        int col = idx & 15;
        int row = idx >> 4;
        float u1 = (float)(col * FONT_CELL_W) / 256.0f;
        float v1 = (float)(row * FONT_CELL_H) / 512.0f;
        float u2 = u1 + (float)FONT_CELL_W / 256.0f;
        float v2 = v1 + (float)FONT_CELL_H / 512.0f;
        gsKit_prim_sprite_texture(gsGlobal, &font_tex,
            cx, y, u1, v1,
            cx + w, y + h, u2, v2,
            48, color);
        cx += (float)FONT_ADV_PX * scale;
    }
}

void font_text(float x, float y, uint32_t argb, const char *s) {
    font_text_s(x, y, argb, s, 1.0f);
}
