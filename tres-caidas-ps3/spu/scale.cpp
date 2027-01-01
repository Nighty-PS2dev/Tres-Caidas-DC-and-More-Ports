#include "blend.h"
#ifndef HOST_DMA
#include <spu_intrinsics.h>
#include <spu_mfcio.h>
#include <sys/spu_thread.h>
#endif
typedef unsigned long long EA;
// Four output rows require at most four input rows and two neighbours.
struct Strip {
    unsigned src[6*640],paper[4*912],dst[4*912];
};
static Strip strips[2] __attribute__((aligned(128)));
static unsigned sx[912];
static void waitTag(unsigned t){
    mfc_write_tag_mask(1u<<t);
    mfc_read_tag_status_all();
}
static int source(int y){return (2*y+1)*480/1368;}
static unsigned scaleBand(EA frame,EA paper,EA output,bool lobby){
    unsigned bytes=57*14592*(1+unsigned(lobby));
    for(int x=0;x<912;x++)sx[x]=(2*x+1)*640/1824;
    for(int n=0;n<=57;n++){
        int t=n&1,y=456+n*4;
        if(n<57){
            Strip &b=strips[t];
            int top=source(y)-int(lobby);
            int end=source(y+3)+1;
            if(lobby && end<480)++end;
            if(n>=2)waitTag(t);
            bytes+=(end-top)*2560;
            mfc_get(b.src,frame+top*2560,(end-top)*2560,t,0,0);
            if(lobby)mfc_get(b.paper,paper+y*3648,14592,t,0,0);
        }
        if(!n)continue;
        t^=1;
        waitTag(t);
        Strip &b=strips[t];
        int first=source(y-4)-int(lobby);
        for(int j=0;j<4;j++){
            int sy=source(y-4+j);
            unsigned *row=b.src+(sy-first)*640,*dst=b.dst+j*912;
            if(!lobby){
                for(int x=0;x<912;x++)dst[x]=row[sx[x]];
                continue;
            }
            for(int x=0;x<912;x++){
                int i=sx[x];
                unsigned c=row[i],bg=b.paper[j*912+x];
                if(c && (c>>24)<255)c=blend_pixel(bg,c,c>>24);
                else if(!c){
                    bool edge=(i && row[i-1]) || (i<639 && row[i+1]) ||
                              row[i-640] || (sy<479 && row[i+640]);
                    c=edge?0xff1d0b1f:bg;
                }
                dst[x]=c;
            }
        }
        mfc_put(b.dst,output+(n-1)*14592,14592,t,0,0);
    }
    waitTag(0);
    waitTag(1);
    return bytes;
}
#ifndef HOST_DMA
int main(EA frame,EA paper,EA output,EA completion){
    static unsigned ack[32] __attribute__((aligned(128)));
    ack[0]=1; // boot, before reading signal 1
    mfc_put(ack,completion,128,0,0,0);
    waitTag(0);
    for(;;){
        unsigned ticket=spu_read_signal1();
        if(!ticket)break;
        if(ticket==2){
            mfc_get(ack,output,128,0,0,0);
            waitTag(0);
            for(unsigned i=0;i<32;i++)ack[i]=ack[i]*3u+i;
            mfc_put(ack,output,128,0,0,0);
            waitTag(0);
        }else{
            unsigned begin=spu_read_decrementer();
            ack[1]=scaleBand(frame,paper,output,ticket&1);
            ack[2]=begin-spu_read_decrementer();
        }
        ack[0]=ticket;
        mfc_put(ack,completion,128,0,0,0);
        waitTag(0);
    }
    spu_thread_exit(0);
    return 0;
}
#endif
