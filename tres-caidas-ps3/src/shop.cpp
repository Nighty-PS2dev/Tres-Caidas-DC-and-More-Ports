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
#include "vestdata.h"
#ifdef __PS3__
#include <zlib.h>
#endif
namespace shop {
// One working set across all shelves. Avoid evicting a suit when the
// same grid position shows a character or a celebration.
unsigned cardReads;
bool vestCard(int cell,int ch,int skin,int pose,int x,int y,int w,int h,int slant){
    using namespace vestdata;
    if(unsigned(cell)>=14 || unsigned(ch)>=6 || unsigned(skin)>=11 || unsigned(pose)>=8)return false;
    constexpr int slots=24;
    static unsigned tiles[slots][cardPixels],keys[slots],used[slots],serial;
    const unsigned key=(skin*6+ch)*8+pose;
    cell=0;
    for(int i=0;i<slots;i++){
        if(keys[i]==key+1){cell=i;break;}
        if(!keys[i] || used[i]<used[cell])cell=i;
    }
    used[cell]=++serial;
    unsigned *tile=tiles[cell];
    if(keys[cell]!=key+1){
        FILE *file=vestdata::open();
        if(!file)return false;
        keys[cell]=0;
#ifdef __PS3__
        // Absolute big-endian offsets, one independent checksummed stream per card.
        static unsigned char compressed[73728];
        unsigned bounds[2]={};
        uLongf bytes=cardPixels*4;
        bool ok=!fseek(file,cardsOffset+key*4,SEEK_SET) &&
                fread(bounds,4,2,file)==2 && bounds[0]>=cardsOffset+529*4 &&
                bounds[1]>bounds[0] && bounds[1]-bounds[0]<=sizeof(compressed);
        unsigned length=bounds[1]-bounds[0];
        ok=ok && !fseek(file,bounds[0],SEEK_SET) &&
           fread(compressed,1,length,file)==length &&
           uncompress((Bytef*)tile,&bytes,compressed,length)==Z_OK && bytes==cardPixels*4;
#else
        bool ok=!fseek(file,cardsOffset+key*cardPixels*4,SEEK_SET) &&
                 fread(tile,4,cardPixels,file)==cardPixels;
#endif
        fclose(file);
        if(!ok)return false;
        keys[cell]=key+1;
        ++cardReads;
    }
    uiDirty=true;
    for(int j=0;j<h && y+j<r_fb_h();j++){
        if(y+j<0)continue;
        unsigned *dst=r_fb()+(y+j)*r_fb_w();
        const unsigned *row=tile+153*((2*j+1)*120/(2*h));
        for(int i=std::max(-x,slant*(h-1-j)/h);i<w && x+i<r_fb_w();i++){
            unsigned c=row[(2*i+1)*153/(2*w)];
            dst[x+i]=(c>>24)==255?c:blend_pixel(dst[x+i],c,c>>24);
        }
    }
    return true;
}
}
