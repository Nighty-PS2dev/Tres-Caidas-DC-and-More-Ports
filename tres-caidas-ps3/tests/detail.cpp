#include "fighter.h"
#include <cmath>
#include <cassert>
#include <cstdio>
int main(){
    for(int ch=0;ch<6;ch++)for(int slot=0;slot<2;slot++){
        Fighter f{};
        fighter_build_ext(&f,ch,7);
        DetailAnim a;
        fighter_detail(&f,a,1./60,.14f);
        a.wait=0;
        a.gestureCount=slot;
        for(int tick=1;tick<=300;tick++){
            a.time=tick/60.f;
            float air=fighter_detail(&f,a,1./60,.14f,false,tick==1);
            assert(std::isfinite(air) && air==a.air && std::isfinite(a.hy));
            if(tick==1)assert(a.clipActive && a.gestureSlot==slot);
            for(int i=0;i<57;i++)assert(std::isfinite(a.cur[i]) && std::isfinite(a.tgt[i]));
        }
        assert(!a.clipActive);
    }
    puts("OK 12 detail gestures, 3600 frames");
}
