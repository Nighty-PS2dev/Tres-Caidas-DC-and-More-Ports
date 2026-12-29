#include "ui.h"
#include "font.h"
#include "render.h"
#include <gsKit.h>
static inline u64 GSC(uint32_t argb) { return GS_SETREG_RGBA((argb>>16)&0xff, (argb>>8)&0xff, argb&0xff, (argb>>24)&0xff); }
#include <string.h>
#include <math.h>

void ui_init(void) { }
void ui_set_quad_enabled(int e) { (void)e; }
void ui_set_text_enabled(int e) { (void)e; }
void ui_flush(void) { }

static void q4(float x0, float y0, float x1, float y1, uint32_t argb) {
    u64 c = GSC(argb);
    gsKit_prim_quad_3d(gsGlobal, x0, y0, 48, x1, y0, 48, x0, y1, 48, x1, y1, 48, c);
}

void ui_quad(float x0, float y0, float x1, float y1, uint32_t argb) {
    q4(x0, y0, x1, y1, argb);
}

void ui_panel(float x, float y, float w, float h, uint32_t fill, uint32_t border) {
    q4(x, y, x + w, y + h, fill);
    q4(x, y, x + w, y + 2, border);
    q4(x, y + h - 2, x + w, y + h, border);
    q4(x, y, x + 2, y + h, border);
    q4(x + w - 2, y, x + w, y + h, border);
}

void ui_slot(float x, float y, float w, float h, uint32_t fill) {
    q4(x, y, x + w, y + h, fill);
}

void ui_button(float x, float y, float w, float h, const char *label,
               int sel, uint32_t base) {
    uint32_t fill = sel ? UI_PANEL2 : UI_PANEL;
    uint32_t bor  = sel ? UI_SEL : UI_BOR_DIM;
    ui_panel(x, y, w, h, fill, bor);
    if (sel) {
        q4(x + 2, y + 2, x + w - 2, y + 5, 0x66ffc213);
    } else {
        q4(x + 2, y + 2, x + w - 2, y + h - 2, base);
    }
    float tw = (float)strlen(label) * FONT_ADV_PX;
    ui_text(x + (w - tw) * 0.5f, y + (h - FONT_H_PX) * 0.5f,
            sel ? UI_SEL : UI_TXT, label);
}

void ui_bar(float x, float y, float w, float h, float frac,
            uint32_t fg, uint32_t bg) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    q4(x, y, x + w, y + h, bg);
    if (frac > 0) q4(x, y, x + w * frac, y + h, fg);
    q4(x, y, x + w, y + 1, UI_BOR_DIM);
    q4(x, y + h - 1, x + w, y + h, UI_BOR_DIM);
    q4(x, y, x + 1, y + h, UI_BOR_DIM);
    q4(x + w - 1, y, x + w, y + h, UI_BOR_DIM);
}

void ui_text(float x, float y, uint32_t argb, const char *s) {
    font_text(x + 1, y + 1, 0x80000000, s);
    font_text(x, y, argb, s);
}

void ui_text_s(float x, float y, uint32_t argb, const char *s, float scale) {
    font_text_s(x + scale, y + scale, 0x80000000, s, scale);
    font_text_s(x, y, argb, s, scale);
}

void ui_arrow(float x, float y, float size, uint32_t argb) {
    u64 c = GSC(argb);
    gsKit_prim_triangle_3d(gsGlobal, x, y, 48, x, y + size, 48, x + size, y + size * 0.5f, 48, c);
}

void ui_tri(float x0, float y0, float x1, float y1,
            float x2, float y2, uint32_t argb) {
    u64 c = GSC(argb);
    gsKit_prim_triangle_3d(gsGlobal, x0, y0, 48, x1, y1, 48, x2, y2, 48, c);
}

void ui_quad4(float x0, float y0, float x1, float y1,
              float x2, float y2, float x3, float y3, uint32_t argb) {
    u64 c = GSC(argb);
    gsKit_prim_quad_3d(gsGlobal, x0, y0, 48, x1, y1, 48, x2, y2, 48, x3, y3, 48, c);
}

void ui_line(float x0, float y0, float x1, float y1,
             float w, uint32_t argb) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-4f) return;
    float px = -dy / len * w * 0.5f, py = dx / len * w * 0.5f;
    float pts[8] = { x0 - px, y0 - py, x1 - px, y1 - py,
                     x0 + px, y0 + py, x1 + px, y1 + py };
    u64 c = GSC(argb);
    gsKit_prim_quad_3d(gsGlobal, pts[0], pts[1], 48, pts[2], pts[3], 48, pts[4], pts[5], 48, pts[6], pts[7], 48, c);
}

void ui_disc(float cx, float cy, float r, uint32_t argb) {
    for (int k = 0; k < 8; k++) {
        float a0 = (float)k * (float)M_PI * 0.25f;
        float a1 = (float)(k + 1) * (float)M_PI * 0.25f;
        ui_tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r,
               cx + cosf(a1) * r, cy + sinf(a1) * r, argb);
    }
}

void ui_card(float x, float y, float w, float h, uint32_t col, int sel) {
    uint32_t bor = sel ? UI_SEL : UI_BOR_DIM;
    uint32_t fill = sel ? (col & 0xffffff) | 0xf0000000 : (col & 0xffffff) | 0xb0000000;
    ui_panel(x, y, w, h, fill, bor);
    if (sel) {
        q4(x + 2, y + 2, x + w - 2, y + 4, 0x88ffc213);
        q4(x + 2, y + h - 4, x + w - 2, y + h - 2, 0x88ffc213);
    }
}
