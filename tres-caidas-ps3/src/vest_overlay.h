#pragma once
#include "account.h"
#include "render.h"
#include <cstring>

// Cache the software HUD independently of both DMA targets. Transparent
// gaps leave the animated scene intact. Opaque spans need no blending.
inline void vestOverlay(const Account &a,int ch){
    struct Span { unsigned start; unsigned short length,opaque; };
    static Span runs[16384];
    alignas(128) static unsigned layer[640*480];
    static Account key;
    static bool valid;
    static int character;
    static unsigned count;
    unsigned *dst=r_fb();
    if(!valid || character!=ch || memcmp(&key,&a,sizeof(key))){
        memset(layer,0,sizeof(layer));
        r_set_framebuffer(layer);
        a.draw(ch);
        r_set_framebuffer(dst);
        memcpy(&key,&a,sizeof(key));
        character=ch;
        count=0;
        valid=true;
        for(unsigned i=0;i<640*480;){
            if(!layer[i]){++i;continue;}
            unsigned begin=i,end=(i/640+1)*640;
            bool opaque=(layer[i]>>24)==255;
            do{++i;}while(i<end && layer[i] && ((layer[i]>>24)==255)==opaque);
            if(count==16384){valid=false;break;}
            runs[count++]={begin,(unsigned short)(i-begin),(unsigned short)opaque};
        }
    }
    if(!valid){a.draw(ch);return;}
    for(unsigned n=0;n<count;n++){
        const Span &s=runs[n];
        if(s.opaque)memcpy(dst+s.start,layer+s.start,s.length*4);
        else for(unsigned i=s.start;i<s.start+s.length;i++)
            dst[i]=blend_pixel(dst[i],layer[i],layer[i]>>24);
    }
}
