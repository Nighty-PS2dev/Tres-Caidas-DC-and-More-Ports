/* ------------------------------------------------------------------
 * ui.c — primitivas de interfaz (F8). Todo se emite en la lista TR
 * (la UI se dibuja al final, despues del 3D, con depth ALWAYS para
 * que nunca la tape un luchador) y sin escribir profundidad.
 * ------------------------------------------------------------------ */
#include "ui.h"
#include "font.h"
#include <dc/pvr.h>
#include <string.h>

static pvr_poly_hdr_t hdr_ui;

void ui_init(void) {
    /* Paneles en la lista TR como en B31 (la OP se satura con la
       escena 3D: en B32 los luchadores se perdian). z=48: visible
       sobre todo el 3D confirmado en B31. La deformacion en cuña
       NO era la lista ni la z: era el ORDEN de vertices de la strip
       (ver ui_quad). */
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    cxt.depth.comparison = PVR_DEPTHCMP_ALWAYS;   /* la UI siempre encima */
    pvr_poly_compile(&hdr_ui, &cxt);
}

static int ui_quad_on = 1, ui_text_on = 1;

void ui_set_quad_enabled(int e) { ui_quad_on = e; }
void ui_set_text_enabled(int e) { ui_text_on = e; }

/* --- batching de quads (B35, rendimiento): los quads consecutivos se
   acumulan y se envian con UN pvr_prim. El orden del stream no
   cambia: ui_text vacia el lote antes de pintar texto, asi que cada
   panel sigue debajo de su texto como siempre. --- */
#define UI_BUF_SLOTS 2048
static pvr_vertex_t ui_buf[UI_BUF_SLOTS];
static int ui_bn = 0;

void ui_flush(void) {
    if (ui_bn > 0) {
        pvr_prim(ui_buf, (size_t)ui_bn * sizeof(pvr_vertex_t));
        ui_bn = 0;
    }
}

static void ui_push(const pvr_vertex_t *q, int nv) {
    if (ui_bn + 1 + nv > UI_BUF_SLOTS) ui_flush();
    memcpy(&ui_buf[ui_bn++], &hdr_ui, sizeof(hdr_ui));
    memcpy(&ui_buf[ui_bn], q, (size_t)nv * sizeof(pvr_vertex_t));
    ui_bn += nv;
}

void ui_quad(float x0, float y0, float x1, float y1, uint32_t argb) {
    if (!ui_quad_on) return;
    pvr_vertex_t q[4];
    /* ORDEN Z (TL,TR,BL,BR: diagonal TR-BL = v1-v2). En orden
       perimetral (TL,TR,BR,BL) los 2 triangulos de la strip se
       solapan y dejan una CUÑA sin dibujar a la izquierda: era el
       bug de los menus desde F8 (misma leccion que el cielo). */
    q[0].x = x0; q[0].y = y0;   /* TL */
    q[1].x = x1; q[1].y = y0;   /* TR */
    q[2].x = x0; q[2].y = y1;   /* BL */
    q[3].x = x1; q[3].y = y1;   /* BR */
    q[0].flags = q[1].flags = q[2].flags = PVR_CMD_VERTEX;
    q[3].flags = PVR_CMD_VERTEX_EOL;
    for (int j = 0; j < 4; j++) {
        q[j].z = 48.0f; q[j].u = 0; q[j].v = 0;
        q[j].argb = argb; q[j].oargb = 0;
    }
    ui_push(q, 4);   /* al lote (B35) */
}

void ui_panel(float x, float y, float w, float h, uint32_t fill, uint32_t border) {
    ui_quad(x, y, x + w, y + h, fill);
    /* borde de 2 px en cuatro tiras */
    ui_quad(x, y, x + w, y + 2, border);
    ui_quad(x, y + h - 2, x + w, y + h, border);
    ui_quad(x, y, x + 2, y + h, border);
    ui_quad(x + w - 2, y, x + w, y + h, border);
}

void ui_slot(float x, float y, float w, float h, uint32_t fill) {
    ui_quad(x, y, x + w, y + h, fill);
}

void ui_button(float x, float y, float w, float h, const char *label,
               int sel, uint32_t base) {
    uint32_t fill = sel ? UI_PANEL2 : UI_PANEL;
    uint32_t bor  = sel ? UI_SEL : UI_BOR_DIM;
    ui_panel(x, y, w, h, fill, bor);
    if (sel) {
        /* brillo interior: tira amarilla fina arriba */
        ui_quad(x + 2, y + 2, x + w - 2, y + 5, 0x66ffc213);
    } else {
        ui_quad(x + 2, y + 2, x + w - 2, y + h - 2, base);
    }
    /* etiqueta centrada (con sombra) */
    float tw = (float)strlen(label) * FONT_ADV_PX;
    ui_text(x + (w - tw) * 0.5f, y + (h - FONT_H_PX) * 0.5f,
            sel ? UI_SEL : UI_TXT, label);
}

void ui_bar(float x, float y, float w, float h, float frac,
            uint32_t fg, uint32_t bg) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    ui_quad(x, y, x + w, y + h, bg);
    if (frac > 0) ui_quad(x, y, x + w * frac, y + h, fg);
    ui_quad(x, y, x + w, y + 1, UI_BOR_DIM);
    ui_quad(x, y + h - 1, x + w, y + h, UI_BOR_DIM);
    ui_quad(x, y, x + 1, y + h, UI_BOR_DIM);
    ui_quad(x + w - 1, y, x + w, y + h, UI_BOR_DIM);
}

void ui_text(float x, float y, uint32_t argb, const char *s) {
    if (!ui_text_on) return;
    ui_flush();   /* B35: los quads pendientes van antes que el texto */
    /* sombra desplazada 1px */
    font_text(x + 1, y + 1, 0x80000000, s);
    font_text(x, y, argb, s);
}

void ui_arrow(float x, float y, float size, uint32_t argb) {
    if (!ui_quad_on) return;
    /* triangulo: punta a la derecha */
    pvr_vertex_t q[3];
    q[0].x = x;          q[0].y = y;
    q[1].x = x;          q[1].y = y + size;
    q[2].x = x + size;   q[2].y = y + size * 0.5f;
    q[0].flags = q[1].flags = PVR_CMD_VERTEX;
    q[2].flags = PVR_CMD_VERTEX_EOL;
    for (int j = 0; j < 3; j++) {
        q[j].z = 48.0f; q[j].u = 0; q[j].v = 0;
        q[j].argb = argb; q[j].oargb = 0;
    }
    ui_push(q, 3);   /* al lote (B35) */
}

void ui_card(float x, float y, float w, float h, uint32_t col, int sel) {
    uint32_t bor = sel ? UI_SEL : UI_BOR_DIM;
    uint32_t fill = sel ? (col & 0xffffff) | 0xf0000000 : (col & 0xffffff) | 0xb0000000;
    ui_panel(x, y, w, h, fill, bor);
    if (sel) {
        ui_quad(x + 2, y + 2, x + w - 2, y + 4, 0x88ffc213);
        ui_quad(x + 2, y + h - 4, x + w - 2, y + h - 2, 0x88ffc213);
    }
}
