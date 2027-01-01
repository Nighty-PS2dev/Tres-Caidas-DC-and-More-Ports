#include "roster.h"
#include "presentation.h"
#include "arena.h"
#include "world.h"
#include <cassert>
#include <cmath>
#include <vector>


#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include <chrono>
#include <cstdio>
int main(){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    r_init();
    assert(loadScenery());
    Arena arena;arena_build(&arena);
    Tiles ring;tiles_build(&ring);
    crowdReset();
    crowdRipple(0,0,0);
    for(int map=0;map<7;map++){
        tiles_reset(&ring,map);
        Camera wide=frameRing(nullptr,0,false);
        r_set_camera(&wide);
        using namespace std::chrono;
        long long env=0,fans=0;
        for(int n=-1;n<16;n++){
            float t=1.2f+n*.04f;
            auto a=steady_clock::now();
            r_fb_clear();
            r_budget_begin(90000);
            r_draw_sky(map);
            r_draw_parts(arena.nodes,arena.parts,arena.nparts);
            tiles_draw(&ring);
            drawScenery(map,t);
            auto b=steady_clock::now();
            drawCrowd(map,t,.7f);
            auto c=steady_clock::now();
            if(n<0)continue;
            env+=duration_cast<microseconds>(b-a).count();
            fans+=duration_cast<microseconds>(c-b).count();
            if(n%5==0)assert(fwrite(r_fb(),4,640*480,stdout)==640*480);
        }
        fprintf(stderr,"%d %lld %lld\n",map,env/16,fans/16);
    }
}
