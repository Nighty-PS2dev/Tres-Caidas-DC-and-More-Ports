#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

size_t bfont_draw_ex(void *buffer, uint32_t bufwidth, uint32_t fg, uint32_t bg,
                     uint8_t bpp, bool opaque, uint32_t c, bool wide, bool iskana);
