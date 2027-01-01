#pragma once
#include <sys/time.h>
// Main thread only. Ink includes worker wait and resolve. Intervals are PPU wall times, never GPU completion.
namespace timing {
enum Phase { Room, Skin, Light, Raster, Ink, UI, Scale, Dma, SpuWait, Env, Objects, Crowd, Transform, Cull, SceneRaster, Worker, Count };
struct Meter {
    bool active;
    unsigned sum[Count],avg[Count];
    unsigned now() const {
        if(!active)return 0;
        timeval t;
        gettimeofday(&t,nullptr);
        return unsigned(t.tv_sec)*1000000u+unsigned(t.tv_usec);
    }
    void end(Phase p,unsigned start){
        if(active)sum[p]+=now()-start;
    }
    void finish(unsigned n){
        for(int i=0;i<Count;i++){avg[i]=sum[i]/n;sum[i]=0;}
    }
};
inline Meter &meter(){static Meter m={};return m;}
}
