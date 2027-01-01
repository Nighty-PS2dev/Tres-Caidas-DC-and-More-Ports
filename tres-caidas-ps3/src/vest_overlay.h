#pragma once
#include "account.h"
#include "render.h"
#include <cstring>
#include <algorithm>

// Anchor navigation and player controls to the left safe edge, balances
// and the selected sheet to the right. The nameplate stays with the doll.
// Sample outer columns from the same HUD before moving its central spans.
struct VestSides {
    unsigned generation;
    unsigned pixels[2*152*684];
    void arrange(unsigned *layer,bool shelf){
        const int shift=107;
        for(int y=0;y<684;y++){
            int sy=(2*y+1)*480/1368;
            const unsigned *row=layer+sy*640;
            for(int x=0;x<152;x++){
                int i=(2*x+1)*640/1824;
                pixels[y*152+x]=(sy<216)?row[i]:0;
                pixels[(684+y)*152+x]=row[640-shift+i];
            }
        }
        for(int y=0;y<480;y++){
            unsigned *row=layer+640*y;
            int right=y<46?440:shelf?230:330;
            int left=y<46?400:y<216?107:0;
            if(left)memmove(row,row+shift,(left-shift)*4);
            memmove(row+right+shift,row+right,(640-right-shift)*4);
            unsigned fill=y<46?row[410]:0;
            if(left)std::fill_n(row+left-shift,shift,fill);
            std::fill_n(row+right,shift,fill);
        }
        ++generation;
    }
    void composite(unsigned *out)const{
        for(int i=0;i<2*152*684;i++){
            unsigned c=pixels[i];
            if(c)out[i]=blend_pixel(out[i],c,c>>24);
        }
    }
};
inline VestSides &vestSides(){static VestSides sides={};return sides;}

// Cache the software HUD independently of both DMA targets. Transparent
// gaps leave the animated scene intact. Opaque spans need no blending.
inline void vestOverlay(const Account &a,int ch,bool wide=false){
    struct Span { unsigned start; unsigned short length,opaque; };
    static Span runs[16384];
    alignas(128) static unsigned layer[640*480];
    static Account key;
    static bool valid,wasWide;
    static int character;
    static unsigned count;
    unsigned *dst=r_fb();
    if(!valid || wide!=wasWide || character!=ch || memcmp(&key,&a,sizeof(key))){
        memset(layer,0,sizeof(layer));
        r_set_framebuffer(layer);
        a.draw(ch);
        r_set_framebuffer(dst);
        wasWide=wide;
        if(wide)vestSides().arrange(layer,a.dressCat>=0);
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
