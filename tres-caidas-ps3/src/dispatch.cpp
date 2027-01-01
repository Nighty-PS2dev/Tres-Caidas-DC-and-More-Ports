#ifdef __PS3__
#include "compat.h"
#include "timing.h"
#include "render.h"
#include <sys/spu.h>
#include <sys/time.h>
#include <string.h>
#include <unistd.h>

asm(".section .rodata\n.balign 128\nscale_image:\n.incbin \"build/scale.elf\"\n.previous");
extern "C" const char scale_image[];
namespace {
alignas(128) unsigned result[912*228];
alignas(128) volatile unsigned ack[32];
sysSpuImage image;
sys_spu_group_t group;
sys_spu_thread_t thread;
bool imported,created,started,enabled,attempted;
unsigned ticket;
unsigned clockUs(){
    timeval v;
    gettimeofday(&v,nullptr);
    return unsigned(v.tv_sec)*1000000u+v.tv_usec;
}
}
void scale_start(){
    if(attempted)return;
    attempted=true;
    sysSpuThreadAttribute attr={"TCscale",8,SPU_THREAD_ATTR_NONE};
    sysSpuThreadGroupAttribute ga={8,"TCscale",0,{0}};
    sysSpuThreadArgument args={u64(r_fb()),u64(safePaper),u64(result),u64(ack)};
    if(sysSpuInitialize(1,0) || sysSpuImageImport(&image,scale_image,0))return;
    imported=true;
    if(sysSpuThreadGroupCreate(&group,1,100,&ga))return;
    created=true;
    if(sysSpuThreadInitialize(&thread,group,0,&image,&attr,&args) ||
       sysSpuThreadSetConfiguration(thread,SPU_SIGNAL1_OVERWRITE|SPU_SIGNAL2_OVERWRITE) ||
       sysSpuThreadGroupStart(group))return;
    enabled=started=true;
}
const char *scale_status(){
    return enabled?(ticket?"SPU+DMA":"SPU INIT"):attempted?"SPU ERR":"PPU+DMA";
}
bool scale_submit(bool lobby){
    if(!enabled)return false;
    ticket=((ticket&~1u)+2u)|unsigned(lobby);
    if(ticket<2)ticket+=2;
    __sync_synchronize();
    if(sysSpuThreadWriteSignal(thread,0,ticket))enabled=false;
    return enabled;
}
bool scale_finish(uint32_t *out){
    unsigned start=clockUs();
    while(ack[0]!=ticket){
        if(clockUs()-start>12000){
            enabled=false;
            return false;
        }
        usleep(50);
    }
    __sync_synchronize();
    timing::meter().end(timing::SpuWait,start);
    memcpy(out,result,sizeof(result));
    return true;
}
void scale_stop(){
    if(started){
        u32 cause,status;
        if(!enabled || sysSpuThreadWriteSignal(thread,0,0)){
            if(sysSpuThreadGroupTerminate(group,1))return;
        }
        if(sysSpuThreadGroupJoin(group,&cause,&status))return;
    }
    if(created)sysSpuThreadGroupDestroy(group);
    if(imported)sysSpuImageClose(&image);
}
#endif
