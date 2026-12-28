/* stub host de biosfont: font.c solo llama bfont_draw_ex para llenar el atlas */
#ifndef STUB_BIOSFONT_H
#define STUB_BIOSFONT_H
#include <stdint.h>
#include <string.h>
static inline int bfont_draw_ex(uint16_t *buf, uint32_t bufwidth, uint32_t fg,
                                int , int , int , uint32_t c, int , int ) {
    (void)buf; (void)bufwidth; (void)fg; (void)c;
    return 0;
}
#endif
