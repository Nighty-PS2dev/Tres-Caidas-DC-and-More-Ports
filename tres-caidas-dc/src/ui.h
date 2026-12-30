/* ------------------------------------------------------------------
 * ui.h — interfaz de verdad (F8): paneles, botones, barras, flechas
 * y texto con sombra, dibujados con quads en la lista TR.
 * Paleta del port (bundle): gt #1d0b1f, Xe #f6ead0, Fe #ffc213,
 * Ti #ff7417, yu #e31266, ro #0c6f7c, At #d8202f.
 * ------------------------------------------------------------------ */
#ifndef UI_H
#define UI_H

#include <stdint.h>

/* colores de interfaz */
#define UI_PANEL   0xd81d0b1f   /* panel oscuro semitransparente */
#define UI_PANEL2  0xf02a1030   /* panel seleccionado (mas claro) */
#define UI_BOR     0xfff6ead0   /* borde crema */
#define UI_BOR_DIM 0xff6b5a70   /* borde apagado */
#define UI_SEL     0xffffc213   /* amarillo seleccion */
#define UI_TXT     0xfff6ead0   /* texto crema */
#define UI_DIM     0xff8f8596   /* texto secundario */
#define UI_TI      0xffff7417   /* naranja */
#define UI_YU      0xffe31266   /* magenta */
#define UI_RO      0xff0c6f7c   /* teal */
#define UI_AT      0xffd8202f   /* rojo */

void ui_init(void);

/* pasadas de dibujo: paneles (OP) y textos (PT) por separado */
void ui_set_quad_enabled(int e);
void ui_set_text_enabled(int e);
/* BUILD 99: desplazamiento horizontal extra (logico) para adaptar
   pantallas al panoramico; 0 = sin desplazamiento */
void ui_set_offset_x(float dx);
void ui_flush(void);   /* vacia el lote de quads (batching B35) */

/* rectangulo plano de pantalla (x0,y0)-(x1,y1), argb con alpha */
void ui_quad(float x0, float y0, float x1, float y1, uint32_t argb);

/* panel con relleno y borde de 2 px */
void ui_panel(float x, float y, float w, float h, uint32_t fill, uint32_t border);

/* boton: caja con etiqueta; sel = borde amarillo + fondo claro */
void ui_button(float x, float y, float w, float h, const char *label,
               int sel, uint32_t base);

/* barra de progreso 0..1 con borde */
void ui_bar(float x, float y, float w, float h, float frac,
            uint32_t fg, uint32_t bg);

/* texto con sombra (pasa por font_text) */
void ui_text(float x, float y, uint32_t argb, const char *s);
/* Texto con escala (1 = normal; BUILD 73 para titulos grandes). */
void ui_text_s(float x, float y, uint32_t argb, const char *s, float scale);

/* flecha cursor apuntando a la derecha (para la opcion activa) */
void ui_arrow(float x, float y, float size, uint32_t argb);

/* carta de color (selector de luchador): recuadro con borde grueso */
void ui_card(float x, float y, float w, float h, uint32_t col, int sel);

/* caja de texto dentro de un panel (fondo sutil) */
void ui_slot(float x, float y, float w, float h, uint32_t fill);

/* --- primitivas extra (BUILD 67: menu en 3 pantallas) --- */
/* triangulo suelto (iconos) */
void ui_tri(float x0, float y0, float x1, float y1,
            float x2, float y2, uint32_t argb);
/* cuadrilatero en orden de strip: (TL,TR,BL,BR) — permite paralelogramos
   inclinados (columnas de modo) y rombos/necesidades de los iconos */
void ui_quad4(float x0, float y0, float x1, float y1,
              float x2, float y2, float x3, float y3, uint32_t argb);
/* linea gruesa de (x0,y0) a (x1,y1) */
void ui_line(float x0, float y0, float x1, float y1,
             float w, uint32_t argb);
/* disco octogonal aproximado (centro cx,cy, radio r) */
void ui_disc(float cx, float cy, float r, uint32_t argb);

#endif
