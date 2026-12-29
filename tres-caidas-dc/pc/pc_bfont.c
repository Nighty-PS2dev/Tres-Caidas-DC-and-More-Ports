/* BIOS font PC: dibuja el glifo 12x24 en el buffer (ARGB4444). */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "dc/biosfont.h"
#include "pc_glyphs.h"

size_t bfont_draw_ex(void *buffer, uint32_t bufwidth, uint32_t fg,
                     uint32_t bg, uint8_t bpp, bool opaque, uint32_t c,
                     bool wide, bool iskana) {
    (void)bg; (void)bpp; (void)opaque; (void)wide; (void)iskana;
    uint16_t *buf = (uint16_t *)buffer;
    if (c < 0x20 || c > 0xff) c = '?';
    const unsigned char *g = tc_glyph_bits[c - 0x20];
    uint16_t col = (uint16_t)fg;
    for (int y = 0; y < 24; y++) {
        unsigned bits = (g[y * 2] << 8) | g[y * 2 + 1];
        for (int x = 0; x < 12; x++)
            if (bits & (1u << (15 - x)))
                buf[y * bufwidth + x] = col;
    }
    return 1;
}
