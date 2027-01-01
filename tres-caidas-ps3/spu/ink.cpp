// Standalone managed SPU prototype. Arguments are 128-byte aligned EAs of
// three 640x480 planes. Dispatch only after both producers have completed.
#ifndef HOST_DMA
#include <spu_mfcio.h>
#include <sys/spu_thread.h>
#endif
#include "resolve.h"
struct Block {
    Depth4 shell[512],scene[512];
    Color4 pixels[512];
};
static Block blocks[2] __attribute__((aligned(128)));
static void waitTag(unsigned tag){
    mfc_write_tag_mask(1u<<tag);
    mfc_read_tag_status_all();
}
#ifdef HOST_DMA
int simulateInk(
#else
int main(
#endif
unsigned long long shell,unsigned long long scene,unsigned long long pixels,unsigned long long){
    const unsigned bytes=8192;
    for(unsigned i=0;i<150;i++){
        unsigned t=i&1,offset=i*bytes;
        Block &b=blocks[t];
        if(i>=2)waitTag(t);
        mfc_get(b.shell,shell+offset,bytes,t,0,0);
        mfc_get(b.scene,scene+offset,bytes,t,0,0);
        mfc_get(b.pixels,pixels+offset,bytes,t,0,0);
        if(i){
            Block &prev=blocks[t^1];
            waitTag(t^1);
            for(unsigned k=0;k<512;k++)
                prev.pixels[k]=resolveInk(prev.shell[k],prev.scene[k],prev.pixels[k]);
            mfc_put(prev.pixels,pixels+offset-bytes,bytes,t^1,0,0);
        }
    }
    waitTag(1);
    Block &last=blocks[1];
    for(unsigned k=0;k<512;k++)
        last.pixels[k]=resolveInk(last.shell[k],last.scene[k],last.pixels[k]);
    mfc_put(last.pixels,pixels+149*bytes,bytes,1,0,0);
    waitTag(0);
    waitTag(1);
#ifndef HOST_DMA
    spu_thread_exit(0);
#endif
    return 0;
}
