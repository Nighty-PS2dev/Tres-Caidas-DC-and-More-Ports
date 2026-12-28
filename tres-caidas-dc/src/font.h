#ifndef FONT_H
#define FONT_H

#include <stdint.h>

/* Fuente bitmap sobre PVR: atlas horneado del BIOS font (glifos 12x24,
   ISO-8859-1 completo, incluye acentos y exclamacion de apertura). */

#define FONT_ADV_PX 12
#define FONT_H_PX   24

void font_init(void);
/* Empieza la lista punch-thru y emite el header del atlas. */
void font_begin(void);
/* Quads de texto en coordenadas de pantalla. color = 0xAARRGGBB. */
void font_text(float x, float y, uint32_t argb, const char *s);
/* Igual que font_text pero con escala (1 = normal; BUILD 73: titulos
   grandes de pausa/campeon). */
void font_text_s(float x, float y, uint32_t argb, const char *s, float scale);

#endif
