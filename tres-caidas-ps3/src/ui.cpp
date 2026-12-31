#include "ui.h"
#include <algorithm>
#include "font.h"
#include "render.h"
#include <string.h>

bool uiDirty;
static int ui_quad_on = 1, ui_text_on = 1;
void ui_init(void) { }
void ui_set_quad_enabled(int e) { ui_quad_on = e; }
void ui_set_text_enabled(int e) { ui_text_on = e; }
void ui_flush(void) { }

static void fill_rect(float x0, float y0, float x1, float y1, uint32_t argb) {
    if (!ui_quad_on) return;
    int ix0 = (int)x0, iy0 = (int)y0, ix1 = (int)x1, iy1 = (int)y1;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > 640) ix1 = 640;
    if (iy1 > 480) iy1 = 480;
    uiDirty=true;
    uint32_t *fb = r_fb();
    if(ix0>=ix1 || iy0>=iy1)return;
    if((argb>>24)==255){
        for(int y=iy0;y<iy1;y++)std::fill(fb+y*640+ix0,fb+y*640+ix1,argb);
        return;
    }
    for (int y = iy0; y < iy1; ++y)
        for (int x = ix0; x < ix1; ++x) {
            int i = y * 640 + x;
            fb[i] = blend_pixel(fb[i], argb, argb >> 24);
        }
}

void ui_quad(float x0, float y0, float x1, float y1, uint32_t argb) {
    fill_rect(x0, y0, x1, y1, argb);
}

void ui_panel(float x, float y, float w, float h, uint32_t fill, uint32_t border) {
    ui_quad(x, y, x + w, y + h, fill);
    ui_quad(x, y, x + w, y + 2, border);
    ui_quad(x, y + h - 2, x + w, y + h, border);
    ui_quad(x, y, x + 2, y + h, border);
    ui_quad(x + w - 2, y, x + w, y + h, border);
}

void ui_slot(float x, float y, float w, float h, uint32_t fill) {
    ui_quad(x, y, x + w, y + h, fill);
}

void ui_button(float x, float y, float w, float h, const char *label, int sel, uint32_t base) {
    uint32_t fill = sel ? 0xf02a1030 : 0xd81d0b1f;
    uint32_t bor = sel ? 0xffffc213 : 0xff6b5a70;
    ui_panel(x, y, w, h, fill, bor);
    if (sel) ui_quad(x + 2, y + 2, x + w - 2, y + 5, 0x66ffc213);
    else ui_quad(x + 2, y + 2, x + w - 2, y + h - 2, base);
    float tw = (float)strlen(label) * 12.0f;
    ui_text(x + (w - tw) * 0.5f, y + (h - 24.0f) * 0.5f, sel ? 0xffffc213 : 0xfff6ead0, label);
}

void ui_bar(float x, float y, float w, float h, float frac, uint32_t fg, uint32_t bg) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    ui_quad(x, y, x + w, y + h, bg);
    if (frac > 0) ui_quad(x, y, x + w * frac, y + h, fg);
    ui_quad(x, y, x + w, y + 1, 0xff6b5a70);
    ui_quad(x, y + h - 1, x + w, y + h, 0xff6b5a70);
    ui_quad(x, y, x + 1, y + h, 0xff6b5a70);
    ui_quad(x + w - 1, y, x + w, y + h, 0xff6b5a70);
}

void ui_text(float x, float y, uint32_t argb, const char *s) {
    if (!ui_text_on) return;
    uiDirty=true;
    font_text(x + 1, y + 1, 0x80000000, s);
    font_text(x, y, argb, s);
}

void ui_arrow(float x, float y, float size, uint32_t argb) {
    if (!ui_quad_on) return;
    int ix = (int)x, iy = (int)y, is = (int)size;
    for (int row = 0; row < is; row++) {
        float w = (row < is/2) ? (size * 0.5f * (row*2.0f/is)) : (size * 0.5f * (2.0f - row*2.0f/(float)is));
        int xr = ix + (int)w;
        if (iy + row < 0 || iy + row >= 480) continue;
        for (int xx = ix; xx <= xr && xx < 640; xx++) {
            if (xx < 0) continue;
            int i = (iy + row) * 640 + xx;
            uiDirty=true;
            r_fb()[i] = argb;
        }
    }
}

void ui_card(float x, float y, float w, float h, uint32_t col, int sel) {
    uint32_t bor = sel ? 0xffffc213 : 0xff6b5a70;
    uint32_t fill = sel ? ((col & 0xffffff) | 0xf0000000) : ((col & 0xffffff) | 0xb0000000);
    ui_panel(x, y, w, h, fill, bor);
    if (sel) {
        ui_quad(x + 2, y + 2, x + w - 2, y + 4, 0x88ffc213);
        ui_quad(x + 2, y + h - 4, x + w - 2, y + h - 2, 0x88ffc213);
    }
}