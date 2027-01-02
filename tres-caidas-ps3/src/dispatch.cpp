#include <cstdio>
#ifdef __PS3__
#include "compat.h"
#include "boot.h"
#include "cell_queue.h"
#include "timing.h"
#include "render.h"
#include <sys/spu.h>
#include <sys/time.h>
#include <sys/systime.h>
#include <string.h>
#include <unistd.h>

asm(".section .rodata\n.balign 128\nscale_image:\n.incbin \"build/scale.elf\"\n.previous");
asm(".section .rodata\n.balign 128\nprobe_image:\n.incbin \"build/probe.elf\"\n.previous");
extern "C" const char scale_image[],probe_image[];
namespace {
alignas(128) unsigned result[912*228];
alignas(128) volatile unsigned ack[128];
const char *stage="OFF";
unsigned word,expected,actual;
bool mismatch;
bool verifyWord(const char *name,unsigned index,unsigned want,unsigned got){
    if(want==got)return true;
    stage=name;word=index;expected=want;actual=got;mismatch=true;
    return false;
}
sysSpuImage image;
sys_spu_group_t group;
sys_spu_thread_t thread,workers[CellQueue::Width];
CellQueue queue;
static Launch launches[CellQueue::Width];
unsigned submitted;
bool sendWork(unsigned i,unsigned id){
    return !sysSpuThreadWriteSignal(workers[i],0,id);
}
bool imported,created,started,enabled,attempted;
unsigned ticket;
unsigned clockUs(){
    return unsigned(sysGetSystemTime());
}
}
namespace {

unsigned rc,sent,done,timeouts,replays,dmaBytes,ticks,lastAck;
unsigned issued,overlap,waited,hz,late;
bool pending;
bool available(){
    if(!enabled)return false;
    if(pending){
        if(ack[0]!=ticket)return false;
        __sync_synchronize();
        lastAck=ticket;
        pending=false;
        ++late;
    }
    return true;
}
bool check(const char *where,unsigned code){
    stage=where;
    rc=code;
    if(code)enabled=false;
    return !code;
}
bool receive(unsigned id,unsigned budget,const char *where){
    unsigned start=clockUs();
    while(ack[0]!=id){
        if(clockUs()-start>budget){
            ++timeouts;
            stage=where;
            if(!pending)enabled=false;
            return false;
        }
        usleep(50);
    }
    __sync_synchronize();
    lastAck=id;
    return true;
}
}
static bool collect(const char *where){
    if(!pending)return false;
    unsigned start=clockUs();
    overlap=start-issued;
    // Soft deadline from submission. Never overwrite an outstanding signal.
    const unsigned budget=sent==1?500000:150000;
    bool ok=receive(ticket,overlap<budget?budget-overlap:0,where);
    waited=clockUs()-start;
    if(timing::meter().active)timing::meter().sum[timing::SpuWait]+=waited;
    if(ok){
        pending=false;
        dmaBytes=ack[1];
        ticks=ack[2];
    }
    return ok;
}
void scale_start(){
    if(attempted)return;
    attempted=true;
    hz=sysGetTimebaseFrequency();
    sysSpuThreadAttribute attr={"TCscale",sizeof("TCscale"),SPU_THREAD_ATTR_NONE};
    sysSpuThreadGroupAttribute ga={sizeof("TCscale"),"TCscale",0,{0}};
    static Launch boot;
    boot={0x54435350,1,128,1,unsigned(u64(ack)),unsigned(u64(r_fb())),
          unsigned(u64(safePaper)),unsigned(u64(result)),0x118,0xace,0,{}};
    boot.check=boot.checksum();
    sysSpuThreadArgument args={u64(&boot),0,0,0};
    if((u64(r_fb())|u64(safePaper)|u64(result)|u64(ack))&15){stage="EA";return;}
    if(!check("INIT",sysSpuInitialize(6,0)))return;
    // A separate image and group keep the smoke test independent of scale.
    auto launch=[&](const char *elf,sysSpuThreadArgument &params,bool signals){
        if(!check("ELF",sysSpuImageImport(&image,elf,0)))return false;
        imported=true;
        if(!check("GROUP",sysSpuThreadGroupCreate(&group,signals?1+CellQueue::Width:1,100,&ga)))return false;
        created=true;
        if(!check("THREAD",sysSpuThreadInitialize(&thread,group,0,&image,&attr,&params)))return false;
        if(signals && !check("CONFIG",sysSpuThreadSetConfiguration(thread,SPU_SIGNAL1_OVERWRITE|SPU_SIGNAL2_OVERWRITE)))return false;
        if(signals)for(unsigned i=0;i<CellQueue::Width;i++){
            auto &b=launches[i];
            b=boot;b.key=0x121;
            b.ack=unsigned(u64(queue.slot[i].ack));
            b.result=unsigned(u64(queue.slot[i].output));
            b.check=b.checksum();
            sysSpuThreadArgument a={u64(&b),0,0,0};
            if(!check("LANE",sysSpuThreadInitialize(&workers[i],group,i+1,&image,&attr,&a)) ||
               !check("SNR",sysSpuThreadSetConfiguration(workers[i],SPU_SIGNAL1_OVERWRITE|SPU_SIGNAL2_OVERWRITE)))return false;
        }
        __sync_synchronize();
        started=check("START",sysSpuThreadGroupStart(group));
        return started;
    };

    for(unsigned i=0;i<32;i++)result[i]=i+7;
    __sync_synchronize();
    if(!launch(probe_image,args,false) || !receive(0x118,2000000,"PROBE"))return;
    u32 cause,status;
    if(!check("JOIN",sysSpuThreadGroupJoin(group,&cause,&status)))return;
    started=false;
    if(!check("DESTROY",sysSpuThreadGroupDestroy(group)))return;
    created=false;
    if(!check("CLOSE",sysSpuImageClose(&image)))return;
    imported=false;
    const u64 values[]={u64(ack),u64(result),0x118,0xace};
    for(unsigned i=0;i<4;i++){
        if(!verifyWord("ARGHI",i,values[i]>>32,ack[1+i*2]) ||
           !verifyWord("ARGLO",i,unsigned(values[i]),ack[2+i*2]))return;
    }
    for(unsigned i=0;i<32;i++)
        if(!verifyWord("PUT",i,0x504f5400u+i,ack[32+i]))return;
    for(unsigned i=0;i<32;i++)
        if(!verifyWord("GET",i,i+7,ack[64+i]))return;
    for(unsigned i=0;i<32;i++)
        if(!verifyWord("XOR",i,i?((i+7)^0xace):0x118,ack[96+i]))return;
    boot.role=2;boot.check=boot.checksum();
    ack[0]=0;
    __sync_synchronize();
    if(!launch(scale_image,args,true))return;
    if(!receive(1,2000000,"BOOT")){
        u64 probe=0;
        rc=sysSpuThreadReadLocalStorage(thread,0x30000,&probe,4);
        if(rc)stage="BOOT/LS";
        else {
            rc=unsigned(probe);
            stage=rc==0xbad?"ARGS":rc==0x116?"PUT":rc==0x117?"VIS":"ENTRY";
        }
        return;
    }
    if(ack[1]!=u64(r_fb()) || ack[2]!=u64(safePaper) || ack[3]!=u64(result)){
        stage="ECHO";return;
    }
    for(unsigned i=0;i<32;i++)result[i]=0x12340000+i;
    __sync_synchronize();
    if(!check("PING",sysSpuThreadWriteSignal(thread,0,2)) ||
       !receive(2,1000000,"PONG"))return;
    for(unsigned i=0;i<32;i++)if(!verifyWord("DATA",i,0x369c0000+4*i,result[i]))return;
    ticket=2;
    stage="READY";
    enabled=true;
}
const char *scale_status(){
    return pending?"PPU DRAIN":enabled?"SPU+DMA":attempted?"PPU FALLBACK":"PPU+DMA";
}
void scale_report(char *line,unsigned size){
    snprintf(line,size,"%s %08X J%u/%u A%u T%u R%u",stage,rc,done,sent,lastAck,timeouts,replays);
}
void scale_work(char *line,unsigned size){
    if(mismatch){snprintf(line,size,"W%u EXP %08X GOT %08X",word,expected,actual);return;}
    snprintf(line,size,"P%u W%u S%u L%u C%u E%u",overlap,waited,
             pending || !hz?0:unsigned(u64(ticks)*1000000/hz),late+queue.late,queue.completed,queue.errors);
}
// One outstanding job. The PPU never consumes partial DMA output.
bool scale_depth(const float *depth){
    if(!available())return false;
    result[0]=unsigned(u64(depth));
    ticket=((ticket&~3u)+4u)|2u;
    if(ticket<4)ticket+=4;
    __sync_synchronize();
    issued=clockUs();
    if(!check("ZSEND",sysSpuThreadWriteSignal(thread,0,ticket)))return false;
    pending=true;
    ++sent;
    return true;
}
bool scale_collect(float *grid){
    if(!collect("ZWAIT") || dmaBytes!=1248000){++replays;return false;}
    ++done;
    memcpy(grid,result,80*60*4);
    stage="ZRUN";
    return true;
}
bool sight_submit(const sight::Row *rows,unsigned n,const float *vp,const sight::Motion &motion){
    if(!enabled || !n || n>512 || queue.active)return false;
    queue.points=nullptr;
    queue.job={};
    if(vp)sight::planes(queue.job,vp);
    queue.job.motion=motion;
    queue.source=rows;
    queue.cursor=0;
    queue.total=n;
    queue.active=true;
    submitted=clockUs();
    return queue.pump(sendWork);
}
const unsigned *sight_collect(unsigned rows){
    if(!queue.active || rows!=queue.total){queue.retire();return nullptr;}
    unsigned start=clockUs();
    while(!queue.ready()){
        if(!queue.pump(sendWork))return nullptr;
        if(queue.ready())break;
        if(clockUs()-submitted>150000){
            queue.retire();++timeouts;return nullptr;
        }
        usleep(50);
    }
    if(timing::meter().active)timing::meter().sum[timing::SpuWait]+=clockUs()-start;
    queue.active=false;
    return queue.poses;
}
bool cell_skin_enabled(){return enabled && !queue.active;}
bool cell_project(const skin::Point *points,unsigned count,const skin::Job &job,void *dest){
    if(!cell_skin_enabled() || !count || count>32768 || !points)return false;
    queue.projection=job;
    queue.points=points;
    queue.total=count;
    queue.cursor=0;
    queue.active=true;
    submitted=clockUs();
    if(!queue.pump(sendWork) || !sight_collect(count))return false;
    memcpy(dest,queue.projected,count*16);
    return true;
}
bool scale_submit(bool lobby){
    if(!available())return false;
    ticket=((ticket&~3u)+4u)|unsigned(lobby);
    if(ticket<4)ticket+=4;
    __sync_synchronize();
    issued=clockUs();
    if(!check("SIGNAL",sysSpuThreadWriteSignal(thread,0,ticket))){++replays;return false;}
    pending=true;
    ++sent;
    return true;
}
bool scale_finish(uint32_t *out){
    bool ok=collect("WAIT");
    if(!ok){++replays;return false;}
    ++done;
    stage="RUN";
    memcpy(out,result,sizeof(result));
    return true;
}
void scale_stop(){
    if(started){
        u32 cause,status;
        bool abort=!enabled || pending;
        if(!abort)for(unsigned i=0;i<CellQueue::Width;i++)
            if(queue.slot[i].busy || sysSpuThreadWriteSignal(workers[i],0,0))abort=true;
        if(abort || sysSpuThreadWriteSignal(thread,0,0)){
            if(sysSpuThreadGroupTerminate(group,1))return;
        }
        if(sysSpuThreadGroupJoin(group,&cause,&status))return;
    }
    if(created)sysSpuThreadGroupDestroy(group);
    if(imported)sysSpuImageClose(&image);
}
#endif
