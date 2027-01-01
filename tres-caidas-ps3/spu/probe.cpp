#include <spu_mfcio.h>
#include <sys/spu_thread.h>
typedef unsigned long long EA;
static unsigned line[32] __attribute__((aligned(128)));
static unsigned report[32] __attribute__((aligned(128)));
static void drain(){
    mfc_write_tag_mask(1);
    mfc_read_tag_status_all();
    asm volatile("" ::: "memory");
}
static void send(unsigned *p,EA dst){
    asm volatile("" ::: "memory");
    mfc_put(p,dst,128,0,0,0);
    drain();
}
#include "boot.h"
int main(EA descriptor){
    static Launch boot;
    if(!descriptor || (descriptor&0xffffffff0000007fULL)){spu_thread_exit(2);return 2;}
    mfc_get(&boot,descriptor,128,0,0,0);
    drain();
    if(!boot.valid(1)){spu_thread_exit(3);return 3;}
    EA dst=boot.ack,src=boot.result,token=boot.token,key=boot.key;
    if(!dst || (dst&0xffffffff0000007fULL)){
        spu_thread_exit(1);
        return 1;
    }
    report[0]=boot.token;
    EA args[]={dst,src,token,key};
    for(unsigned i=0;i<4;i++){
        report[1+i*2]=args[i]>>32;
        report[2+i*2]=unsigned(args[i]);
    }
    if(src && !(src&0xffffffff0000007fULL)){
        for(unsigned i=0;i<32;i++)line[i]=0x504f5400u+i;
        send(line,dst+128);
        mfc_get(line,src,128,0,0,0);
        drain();
        send(line,dst+256);
        for(unsigned i=1;i<32;i++)line[i]^=unsigned(key);
        line[0]=unsigned(token);
        send(line,dst+384);
    }
    send(report,dst);
    spu_thread_exit(0);
    return 0;
}
