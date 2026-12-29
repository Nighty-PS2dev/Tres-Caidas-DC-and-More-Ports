#include "ui.h"
#include "font.h"
#include "render.h"
#include <string.h>

static int ui_quad_on = 1, ui_text_on = 1;
void ui_init(void) { }
void ui_set_quad_enabled(int e) { ui_quad_on = e; }
void ui_set_text_enabled(int e) { ui_text_on = e; }
void ui_flush(void) { }

static void fill_rect(float x0, float y0, float x1, float y1, uint32_t argb) {
    if (!ui_quad_on) return;
    int ix0 = (int)x0, iy0 = (int)y0, ix1 = (int)x1, iy1 = (int)y1;
    if (ix0 < 0) ix0 = 0; if (iy0 < 0) iy0 = 0;
    if (ix1 > 640) ix1 = 640; if (iy1 > 480) iy1 = 480;
    unsigned char *fb = r_fb();
    unsigned a = (argb >> 24) & 0xff;
    unsigned r = (argb >> 16) & 0xff;
    unsigned g = (argb >> 8) & 0xff;
    unsigned b = argb & 0xff;
    float alpha = a / 255.0f;
    for (int y = iy0; y < iy1; y++)
        for (int x = ix0; x < ix1; x++) {
            int i = y * 640 + x;
            fb[i*4+0] = (unsigned char)(fb[i*4+0]*(1-alpha) + r*alpha);
            fb[i*4+1] = (unsigned char)(fb[i*4+1]*(1-alpha) + g*alpha);
            fb[i*4+2] = (unsigned char)(fb[i*4+2]*(1-alpha) + b*alpha);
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
    font_text(x + 1, y + 1, 0x80000000, s);
    font_text(x, y, argb, s);
}

void ui_arrow(float x, float y, float size, uint32_t argb) {
    if (!ui_quad_on) return;
    int ix = (int)x, iy = (int)y, is = (int)size;
    for (int row = 0; row < is; row++) {
        float t = (row + 0.5f) / size;
        /* left edge x=ix, right edge from ix (top) to ix+size (middle) then back */
        int xr;
        if (row < is/2) xr = ix + (int)(size * 2.0f * t * 0.5f);
        else xr = ix + (int)(size * (1.0f - 2.0f*(t-0.5f)) * 0.5f? 0 : 0);
        /* simpler: linearly expand then shrink */
        float w = (row < is/2) ? (size * 0.5f * (row*2.0f/is)) : (size * 0.5f * (2.0f - row*2.0f/(float)is));
        xr = ix + (int)w;
        if (iy + row < 0 || iy + row >= 480) continue;
        for (int xx = ix; xx <= xr && xx < 640; xx++) {
            if (xx < 0) continue;
            int i = (iy + row) * 640 + xx;
            unsigned char *fb = r_fb();
            fb[i*4+0] = (argb >> 16) & 0xff;
            fb[i*4+1] = (argb >> 8) & 0xff;
            fb[i*4+2] = argb & 0xff;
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