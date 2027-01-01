#pragma once
#include <stdint.h>
inline uint32_t blend_pixel(uint32_t dst, uint32_t src, unsigned a) {
    if (!a) return dst;
    if (!dst) return (src & 0xffffffu) | (a << 24);
    if (a == 255) return src | 0xff000000u;
    // Straight alpha for nested HUD panels and antialiased glyphs.
    unsigned da=dst>>24;
    if(da<255){
        unsigned back=(da*(255-a)+127)/255,total=a+back;
        auto channel=[&](unsigned shift){
            unsigned value=((src>>shift)&255)*a+((dst>>shift)&255)*back;
            return ((value+total/2)/total)<<shift;
        };
        return (total<<24)|channel(16)|channel(8)|channel(0);
    }
    const unsigned rb = 0x00ff00ffu, g = 0xff00u;
    a += a >> 7;
    return 0xff000000u |
        ((((dst & rb) * (256-a) + (src & rb) * a) >> 8) & rb) |
        ((((dst & g) * (256-a) + (src & g) * a) >> 8) & g);
}
