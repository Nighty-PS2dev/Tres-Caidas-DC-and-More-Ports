// Exercise the native submission branch with a CPU capture of the index stream.
#include "roster.h"
#include "presentation.h"
#include "world.h"
#include <cassert>
#include <cstdio>
#define __PS3__
#include "../src/render.cpp"
#undef __PS3__
bool scale_depth(const float*,float*){return false;}
static bool capture;
static const FlatVertex *vb;
static unsigned limit;
static std::vector<FlatVertex> expanded;
bool gpu_static_begin(int,const FlatVertex *data,unsigned count){
    vb=data;
    limit=count;
    return capture;
}
void gpu_static_face(const uint32_t *indices){
    for(int k=0;k<3;k++){
        assert(indices[k]<limit);
        FlatVertex p=vb[indices[k]];
        mat4_point(&r_projection_view(),p.x,p.y,p.z,&p.x,&p.y,&p.z,&p.w);
        expanded.push_back(p);
    }
}
int main(){
    r_init();
    assert(loadScenery());
    std::vector<FlatVertex> stream(3*35308);
    for(int map=2;map<=6;map++){
        for(int view=0;view<3;view++){
            Camera cam=frameRing(nullptr,0,false);
            cam.eye.x+=view-1;
            r_set_camera(&cam);
            SceneBatch b={stream.data(),0,unsigned(stream.size()),0};
            r_set_batch(&b);
            capture=false;
            drawScenery(map,0);
            unsigned count=b.count;
            b.count=0;
            expanded.clear();
            capture=true;
            drawScenery(map,0);
            assert(!b.count && !b.dropped && count==expanded.size());
            if(count)assert(!memcmp(stream.data(),expanded.data(),count*32));
            printf("%d %d resident %u raw %u indices %u\n",map,view,limit*32,count*32,count*4);
        }
    }
}
