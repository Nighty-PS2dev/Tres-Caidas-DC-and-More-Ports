// Offline lossless upper bound on stream reuse. No graphics driver needed.
#include "roster.h"
#include "presentation.h"
#include "arena.h"
#include "world.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
#include <unordered_map>
#include <string>
int main(){
    static_assert(sizeof(FlatVertex)==32,"vertex format");
    r_init();
    assert(loadScenery());
    Arena arena;arena_build(&arena);
    Tiles ring;tiles_build(&ring);
    std::vector<FlatVertex> stream(8*1024*1024/sizeof(FlatVertex));
    crowdReset();
    crowdRipple(0,0,0);
    for(int map=0;map<7;map++){
        tiles_reset(&ring,map);
        Camera cam=frameRing(nullptr,0,false);
        r_set_camera(&cam);
        std::vector<FlatVertex> previous;
        for(int frame=0;frame<2;frame++){
            float t=1.2f+frame*.04f;
            SceneBatch batch={stream.data(),0,unsigned(stream.size()),0};
            r_set_batch(&batch);
            r_budget_begin(90000);
            r_draw_sky(map);
            r_draw_parts(arena.nodes,arena.parts,arena.nparts);
            tiles_draw(&ring);
            drawScenery(map,t);
            unsigned fixed=batch.count;
            drawCrowd(map,t,.7f);
            r_set_batch(nullptr);
            assert(batch.count && !batch.dropped);
            if(frame){
                unsigned common=0;
                while(common<previous.size() && common<fixed &&
                      !memcmp(&previous[common],&stream[common],32))++common;
                printf(" prefix %u/%u\n",common*32,fixed*32);
                continue;
            }
            previous.assign(stream.begin(),stream.begin()+fixed);
            std::unordered_map<std::string,unsigned> addresses;
            std::vector<FlatVertex> unique;
            std::vector<uint16_t> indices;
            for(unsigned k=0;k<batch.count;k++){
                std::string key((const char*)&stream[k],32);
                auto entry=addresses.emplace(key,unique.size());
                if(entry.second)unique.push_back(stream[k]);
                assert(entry.first->second<65536);
                indices.push_back(entry.first->second);
            }
            for(unsigned k=0;k<batch.count;k++)
                assert(!memcmp(&unique[indices[k]],&stream[k],32));
            printf("%d raw %u indexed %u",map,batch.count*32,
                   unsigned(unique.size()*32+indices.size()*2));
        }
    }
}
