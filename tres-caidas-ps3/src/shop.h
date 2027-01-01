#pragma once
#include "ui.h"

namespace shop {
struct Sprite { unsigned offset; int w,h,advance; };
#include "shop_atlas.h"

bool load();
// Draw one extracted canvas layer into the 640 x 480 native UI surface.
// cover matches the modular canvas object-fit:cover; tint is optional ARGB.
void image(int id,int x,int y,int w,int h,bool cover=true,unsigned tint=0,int clipKind=0,int clipRadius=0);
}
namespace shop { extern unsigned cardReads; bool vestCard(int,int,int,int,int,int,int,int,int); }
