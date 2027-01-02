#include "native.h"
#include "render.h"
#include "sight.h"
#include <cassert>
#include <cstring>
// Compile the console crowd path against a synchronous host kernel.
#define RSX_COMPAT
#define __PS3__
#include "../src/crowd.cpp"
static unsigned results[2048];
bool sight_submit(const sight::Row *rows,unsigned n,const float *vp,const sight::Motion &motion){
    assert(!vp && n && n<=512);
    sight::Job job={};
    job.motion=motion;
    for(unsigned i=0;i<n;i++){
        auto r=sight::animate(job,rows[i]);
        memcpy(results+4*i,&r,16);
    }
    return true;
}
const unsigned *sight_collect(unsigned){return results;}
