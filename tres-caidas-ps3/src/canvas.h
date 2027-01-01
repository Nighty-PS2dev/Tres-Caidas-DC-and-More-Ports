#pragma once
#include "ui.h"

namespace art {
struct Sprite { unsigned offset; int w,h,advance; };
#include "atlas.h"
enum Face { Body, Slab, Display, Light };
constexpr unsigned ink=0xff1d0b1f,pink=0xfff5248c,yellow=0xffffd21f,sky=0xff1490d8,white=0xffffffff;
bool load();
extern unsigned lobbySides[2*152*684];
void lobbyPlate(unsigned *dst,const int *layers,int count,int star,unsigned age,
                const int *skins,bool rebuild);
void starLayer(unsigned *target,int star,unsigned age);
void component(unsigned *target,int key);
void frame(unsigned ms,bool reduced);
void card(int x,int y,int w,int h,unsigned color,bool active=false);
void image(int id,int x,int y,int w,int h,bool fit=true,int left=0,int right=640);
void label(int x,int y,int width,const char *text,unsigned color=white,Face face=Body,bool center=true);
void labelScaled(int x,int y,int width,const char *text,unsigned color,Face face,bool center,float scale);
void paragraph(int x,int y,int width,const char *text);
void photograph(int stage,int x,int y,int w,int h,int left,int right,unsigned opacity=255);
void celebrate();
bool celebrating();
void confetti();
inline int portrait(int ch,int skin){return portraits[skin*6+ch];}
}
