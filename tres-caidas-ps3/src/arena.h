#ifndef ARENA_H
#define ARENA_H

#include "rig.h"
#include "render.h"

#define A_NODE_COUNT 13
#define A_PART_COUNT 208
#define A_ROPES 9
#define A_SEGS 18
#define A_RP (A_SEGS+1)
struct RopeWave {
    float amplitude,age,contact,weight[A_RP];
};
struct Arena {
    Node nodes[A_NODE_COUNT];
    Part parts[A_PART_COUNT];
    int nparts;
    RopeWave waves[3];
};
void arena_build(Arena *a);
void arena_update(Arena *a,float dt,bool warning=false,float time=0);
void arena_rope_impact(Arena *a,int side,float x,float z,float nx,float nz,float speed);
#endif
