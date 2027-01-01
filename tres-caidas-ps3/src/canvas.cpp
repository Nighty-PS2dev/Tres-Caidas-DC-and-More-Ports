#include "canvas.h"
#include "render.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace art {
alignas(128) static unsigned pixels[bytes/4];
static unsigned clockMs,burst;
static bool calm;

bool load(){
#ifdef __PS3__
    FILE *f=fopen("/dev_hdd0/game/TCPS30001/USRDIR/atlas.bin","rb");
#else
    FILE *f=fopen("build/fixtures/atlas.bin","rb");
#endif
    if(!f)return false;
    bool ok=fread(pixels,1,bytes,f)==bytes && fgetc(f)==EOF;
    fclose(f);
    return ok;
}
void component(unsigned *target,int key){
    const Dom &d=dom[key];
    const Sprite &s=sprites[d.id];
    for(int y=0;y<s.h;y++){
        unsigned *dst=target+(y+d.y)*912+d.x;
        const unsigned *src=pixels+s.offset+y*s.w;
        for(int x=0;x<s.w;x++)dst[x]=blend_pixel(dst[x],src[x],src[x]>>24);
    }
}
// lobby.css #star.in: entra / sello, transform-origin 100% 50%.
static float ease(float t){
    float lo=0,hi=1;
    for(int i=0;i<14;i++){
        float u=(lo+hi)*.5f,v=1-u;
        if(3*v*v*u*.16f+3*v*u*u*.3f+u*u*u<t)lo=u;else hi=u;
    }
    return 3*(1-lo)*(1-lo)*lo*1.2f+3*(1-lo)*lo*lo+lo*lo*lo;
}
void starLayer(unsigned *target,int star,unsigned age){
    const unsigned delays[]={0,80,200};
    for(int i=0;i<3;i++){
        const int key=domStar0+3*star+i;
        if(age<=delays[i])continue;
        if(age>=delays[i]+500){component(target,key);continue;}
        const Dom &d=dom[key];
        const Sprite &s=sprites[d.id];
        float t=ease((age-delays[i])*.002f),scale=i==1?1+.9f*(1-t):1;
        int w=int(s.w*scale+.5f),h=int(s.h*scale+.5f);
        int x0=d.x+(i==1?s.w-w:int(60*(1-t))),y0=d.y+(s.h-h)/2;
        for(int y=0;y<h;y++)for(int x=0;x<w && x0+x<912;x++){
            unsigned c=pixels[s.offset+(y*s.h/h)*s.w+x*s.w/w];
            unsigned &dst=target[(y0+y)*912+x0+x];
            dst=blend_pixel(dst,c,unsigned((c>>24)*std::min(1.f,t)));
        }
    }
}
void frame(unsigned ms,bool reduced){clockMs=ms;calm=reduced;}
static unsigned mix(unsigned a,unsigned b,unsigned t){
    const unsigned mask=0xff00ff;
    return (a&0xff000000)|((((a&mask)*(256-t)+(b&mask)*t)>>8)&mask)
        |((((a&0xff00)*(256-t)+(b&0xff00)*t)>>8)&0xff00);
}
static void roundBox(int x,int y,int w,int h,unsigned a,unsigned b){
    int radius=std::min(10,std::min(w,h)/2);
    for(int j=0;j<h;j++){
        int dy=std::max(0,radius-1-std::min(j,h-1-j));
        int inset=dy?radius-int(sqrtf(radius*radius-dy*dy)):0;
        ui_quad(x+inset,y+j,x+w-inset,y+j+1,mix(a,b,j*256/h));
    }
}
void card(int x,int y,int w,int h,unsigned color,bool active){
    roundBox(x+2,y+4,w,h,0xb01d0b1f,0xb01d0b1f);
    unsigned edge=active?(calm?yellow:mix(yellow,white,int(80+76*sinf(clockMs%2000*.006283185f)))):white;
    int border=active?3:2;
    roundBox(x,y,w,h,edge,edge);
    roundBox(x+border,y+border,w-2*border,h-2*border,mix(color,white,23),mix(color,ink,50));
}
static void blit(int id,int x,int y,int w,int h,unsigned tint,int left,int right,unsigned opacity=255){
    const Sprite &s=sprites[id];
    int x0=std::max(x,left),x1=std::min(x+w,right);
    if(x1<=x0 || h<=0)return;
    uiDirty=true;
    unsigned dx=(s.w<<16)/w,dy=(s.h<<16)/h;
    for(int j=std::max(0,y);j<std::min(480,y+h);j++){
        const unsigned *row=pixels+s.offset+((dy*(j-y)+dy/2)>>16)*s.w;
        unsigned *dst=r_fb()+j*640;
        unsigned u=(x0-x)*dx+dx/2;
        for(int i=x0;i<x1;i++,u+=dx){
            unsigned c=row[u>>16],a=c>>24;
            if(tint)c=tint;
            if(opacity<255)a=a*opacity/255;
            if(a==255)dst[i]=c;
            else if(a)dst[i]=blend_pixel(dst[i],c,a);
        }
    }
}
void image(int id,int x,int y,int w,int h,bool fit,int left,int right){
    if(id<0 || w<=0 || h<=0)return;
    const Sprite &s=sprites[id];
    if(fit){
        float k=std::min(float(w)/s.w,float(h)/s.h);
        int a=int(s.w*k+.5f),b=int(s.h*k+.5f);
        x+=(w-a)/2;y+=(h-b)/2;w=a;h=b;
    }
    blit(id,x,y,w,h,0,std::max(0,left),std::min(640,right));
}
// modes.css uses object-fit:cover on the 16:9 canvases. Clip both the
// moving canvas and the enclosing frame, without stretching the fighters.
void photograph(int stage,int x,int y,int w,int h,int left,int right,unsigned opacity){
    int full=(16*h+8)/9;
    left=std::max(0,std::max(left,x));
    right=std::min(640,std::min(right,x+w));
    blit(mapBase+stage,x-(full-w)/2,y,full,h,0,left,right,opacity);
}
static int next(const char *&p){
    unsigned c=(unsigned char)*p++;
    if((c==194 || c==195) && (*p&192)==128)c=(c-194)*64+128+(*p++&63);
    else if(c>127 || c<32)c='?';
    return c-32;
}
static int measure(const char *p,Face face){
    int w=0;
    while(*p)w+=sprites[fonts[face]+next(p)].advance;
    return w;
}
void label(int x,int y,int width,const char *p,unsigned color,Face face,bool center){
    int w=measure(p,face);
    if(!w)return;
    int span=std::min(w,width),at=0;
    if(center)x+=(width-span)/2;
    while(*p){
        int id=fonts[face]+next(p);
        const Sprite &s=sprites[id];
        blit(id,x+at*span/w-2,y,s.w*span/w,s.h,color,0,640);
        at+=s.advance;
    }
}
// CSS-sized labels for the modular shop.  The atlas glyphs remain the
// single source of font outlines; only their native scale changes.
void labelScaled(int x,int y,int width,const char *p,unsigned color,Face face,bool center,float scale){
    int base=measure(p,face);
    if(!base || scale<=0)return;
    int w=int(base*scale+.5f),span=std::min(w,width),at=0;
    if(center)x+=(width-span)/2;
    float k=span/float(base);
    while(*p){
        int id=fonts[face]+next(p);
        const Sprite &s=sprites[id];
        int gw=std::max(1,int(s.w*k+.5f)),gh=std::max(1,int(s.h*k+.5f));
        int ox=x+int(at*k+.5f)-2;
        if(gw==s.w && gh==s.h)blit(id,ox,y,gw,gh,color,0,640);
        else if(s.w && s.h){
            // Filter glyph coverage only. RGB comes from the requested ink.
            uiDirty=true;
            const unsigned *src=pixels+s.offset;
            auto coord=[](int i,int size,int target){
                return std::max(0,std::min((size-1)*256,(2*i+1)*128*size/target-128));
            };
            for(int j=std::max(0,-y);j<gh && y+j<480;j++){
                int v=coord(j,s.h,gh),fy=v&255;
                const unsigned *a=src+(v>>8)*s.w;
                const unsigned *b=(v>>8)+1<s.h?a+s.w:a;
                unsigned *dst=r_fb()+(y+j)*640;
                for(int i=std::max(0,-ox);i<gw && ox+i<640;i++){
                    int u=coord(i,s.w,gw),ix=u>>8,fx=u&255;
                    int right=std::min(ix+1,int(s.w)-1);
                    auto sample=[&](const unsigned *row){
                        return (row[ix]>>24)*(256-fx)+(row[right]>>24)*fx;
                    };
                    unsigned alpha=(sample(a)*(256-fy)+sample(b)*fy+32768)>>16;
                    if(alpha)dst[ox+i]=blend_pixel(dst[ox+i],color,alpha);
                }
            }
        }
        at+=s.advance;
    }
}
void paragraph(int x,int y,int width,const char *p){
    char line[192]={};
    while(*p){
        const char *end=strchr(p,' ');
        if(!end)end=p+strlen(p);
        int n=strlen(line),len=end-p;
        if(n+len+2>int(sizeof(line)))return;
        if(n)line[n]=' ';
        memcpy(line+n+!!n,p,len);
        line[n+!!n+len]=0;
        if(n && measure(line,Light)>width){
            line[n]=0;
            label(x,y,width,line,white,Light,false);
            y+=19;line[0]=0;
        }else p=end+!!*end;
    }
    label(x,y,width,line,white,Light,false);
}
void celebrate(){burst=clockMs;}
bool celebrating(){return !calm && burst && clockMs-burst<1450;}
void confetti(){
    unsigned age=clockMs-burst;
    if(calm || !burst || age>=1450)return;
    const unsigned colors[]={yellow,pink,sky,white,UI_TI};
    for(int i=0;i<86;i++){
        int x=(i*137+int(14*sinf(i+age*.009f))+640)%640;
        int y=int(age*(.31f+.04f*(i%6)))-i*47%170;
        ui_quad(x,y,x+3+i%5,y+6,colors[i%5]);
    }
}
}
