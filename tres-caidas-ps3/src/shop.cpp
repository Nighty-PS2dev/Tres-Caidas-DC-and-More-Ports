#include "shop.h"
#include "render.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace shop {
alignas(128) static unsigned pixels[bytes/4];
static bool loaded, attempted;

bool load(){
    if(attempted)return loaded;
    attempted=true;
#ifdef __PS3__
    FILE *f=fopen("/dev_hdd0/game/TCPS30001/USRDIR/shop.bin","rb");
#else
    FILE *f=fopen("build/fixtures/shop.bin","rb");
#endif
    if(!f)return false;
    bool ok=fread(pixels,1,bytes,f)==bytes && fgetc(f)==EOF;
    fclose(f);
    loaded=ok;
    return loaded;
}

void image(int id,int x,int y,int w,int h,bool cover,unsigned tint,int clipKind,int clipRadius){
    if(id<0 || id>=SH_COUNT || w<=0 || h<=0 || (!loaded && !load()))return;
    const Sprite &s=sprites[id];
    if(s.w<=0 || s.h<=0)return;
    // object-fit: cover crops the source, rather than distorting the fighter
    // or the generated rarity pattern.  The destination is also clipped to
    // the native surface and to the card rectangle.
    float scale=cover?std::max(float(w)/s.w,float(h)/s.h):std::min(float(w)/s.w,float(h)/s.h);
    float dw=s.w*scale,dh=s.h*scale;
    float ox=x+(w-dw)*.5f,oy=y+(h-dh)*.5f;
    const int surfaceW=r_fb_w(),surfaceH=r_fb_h();
    int x0=std::max(x,0),x1=std::min(x+w,surfaceW);
    int y0=std::max(y,0),y1=std::min(y+h,surfaceH);
    if(x1<=x0 || y1<=y0)return;
    uiDirty=true;
    for(int j=y0;j<y1;j++){
        int sy=std::min(s.h-1,std::max(0,int((j+.5f-oy)/scale)));
        const unsigned *row=pixels+s.offset+sy*s.w;
        unsigned *dst=r_fb()+j*r_fb_w();
        for(int i=x0;i<x1;i++){
            int sx=std::min(s.w-1,std::max(0,int((i+.5f-ox)/scale)));
            unsigned c=row[sx],a=c>>24;
            if(clipKind && a>0){
                int lx=i-x,ly=j-y;
                bool outside=false;
                if(clipKind==1 || clipKind==2){
                    int d=clipRadius<=0?8:clipRadius;
                    outside=ly<d && lx>=w-d+ly;
                    if(clipKind==2 && ly>=h-d)
                        outside=outside || lx<ly-(h-d);
                }else if(clipKind==3){
                    int d=clipRadius<=0?4:clipRadius;
                    int cx=lx<d?d:lx>=w-d?w-d-1:lx;
                    int cy=ly<d?d:ly>=h-d?h-d-1:ly;
                    int dx=lx-cx,dy=ly-cy;
                    outside=dx*dx+dy*dy>d*d;
                }
                if(outside)continue;
            }
            if(tint)c=(c&0xff000000u)|(tint&0x00ffffffu);
            if(tint&&(tint>>24)<255)a=a*(tint>>24)/255;
            if(a==255)dst[i]=c|0xff000000u;
            else if(a)dst[i]=blend_pixel(dst[i],c,a);
        }
    }
}
}
