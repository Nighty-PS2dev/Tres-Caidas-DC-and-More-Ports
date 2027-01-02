#define SCALE_RECIPROCAL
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
typedef unsigned Pixels __attribute__((vector_size(16),may_alias));
typedef unsigned char Mask __attribute__((vector_size(16)));
static Mask masks[228];
static unsigned startX[228];
static bool initialized;
static void initScale(){
    for(unsigned d=1;d<=255;d++)reciprocal[d]=65536u/d;
    for(int x=0;x<912;x+=4){
        unsigned base=((2*x+1)*640/1824)&~3u;
        if(base>632)base=632;
        startX[x/4]=base;
        for(int i=0;i<16;i++)
            masks[x/4][i]=4*((2*(x+i/4)+1)*640/1824-base)+i%4;
    }
    initialized=true;
}
static inline Pixels expand(const unsigned *row,int k){
    const Pixels *p=(const Pixels*)(row+startX[k]);
#ifndef HOST_DMA
    return spu_shuffle(p[0],p[1],masks[k]);
#else
    Pixels v;
    for(int i=0;i<4;i++)v[i]=row[startX[k]+masks[k][i*4]/4];
    return v;
#endif
}
static void waitTag(unsigned t){
    mfc_write_tag_mask(1u<<t);
    mfc_read_tag_status_all();
    asm volatile("" ::: "memory");
}
static int source(int y){return (2*y+1)*480/1368;}
static unsigned scaleBand(EA frame,EA paper,EA output,bool lobby){
    unsigned bytes=57*14592*(1+unsigned(lobby));
    if(!initialized)initScale();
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
            Pixels *target=(Pixels*)dst;
            if(!lobby){
                if(j && sy==source(y-5+j))__builtin_memcpy(dst,dst-912,3648);
                else for(int k=0;k<228;k++)target[k]=expand(row,k);
                continue;
            }
            // Outline in source space once per distinct scanline.
            static unsigned ink[640] __attribute__((aligned(16)));
            if(!j || sy!=source(y-5+j)){
                for(int i=0;i<640;i+=4){
                    Pixels c=*(Pixels*)(row+i);
                    Pixels near=*(Pixels*)(row+i-640);
                    if(sy<479)near|=*(Pixels*)(row+i+640);
                    Pixels left,right;
                    __builtin_memcpy(&left,row+i-(i?1:0),16);
                    __builtin_memcpy(&right,row+i+(i<636?1:0),16);
                    if(!i)left=Pixels{0,row[0],row[1],row[2]};
                    if(i==636)right=Pixels{row[637],row[638],row[639],0};
                    Pixels edge=(Pixels)((c==0)&((near|left|right)!=0));
                    *(Pixels*)(ink+i)=c|(edge&0xff1d0b1fu);
                }
            }
            for(int k=0;k<228;k++){
                Pixels c=expand(ink,k),bg=((Pixels*)(b.paper+j*912))[k];
                Pixels alpha=c>>24;
                Pixels mixed=(Pixels)((alpha!=0)&(alpha!=255));
                Pixels v=(alpha==0)?bg:c;
                if(mixed[0]|mixed[1]|mixed[2]|mixed[3])
                    for(int i=0;i<4;i++)if(mixed[i])v[i]=blend_pixel(bg[i],c[i],alpha[i]);
                target[k]=v;
            }
        }
        asm volatile("" ::: "memory");
        mfc_put(b.dst,output+(n-1)*14592,14592,t,0,0);
    }
    waitTag(0);
    waitTag(1);
    return bytes;
}

// Produce 80x60 conservative minimum depths, 8 rows at a time.
// Positive IEEE depths have the same unsigned ordering. Avoid FP rounding.
static unsigned depthGrid(EA depth,EA output){
    struct __attribute__((aligned(128))) Block { unsigned rows[8*640],grid[80]; };
    static Block blocks[2] __attribute__((aligned(128)));
    // Each tag owns both transfers for a block. Fetch y+1 while reducing y.
    for(unsigned n=0;n<=60;n++){
        unsigned t=n&1;
        if(n<60){
            if(n>=2)waitTag(t);
            for(unsigned i=0;i<2;i++)
                mfc_get(blocks[t].rows+2560*i,depth+n*20480+i*10240,10240,t,0,0);
        }
        if(!n)continue;
        t^=1;
        waitTag(t);
        Block &b=blocks[t];
        for(unsigned x=0;x<80;x++){
            typedef unsigned Quad __attribute__((vector_size(16),may_alias));
            Quad a={~0u,~0u,~0u,~0u},c=a;
            for(unsigned j=0;j<8;j++){
                const Quad *v=(const Quad*)(b.rows+j*640+8*x);
                a=(a<v[0])?a:v[0];
                c=(c<v[1])?c:v[1];
            }
            a=(a<c)?a:c;
            unsigned m=a[0];
            for(int k=1;k<4;k++)if(a[k]<m)m=a[k];
            b.grid[x]=m;
        }
        asm volatile("" ::: "memory");
        mfc_put(b.grid,output+(n-1)*320,320,t,0,0);
    }
    waitTag(0);
    waitTag(1);
    return 60*(20480+320);
}
#include "skin_dma.h"
static unsigned projectBatch(EA output){
    static skin::Job job;
    static skin::Point input[2][128] __attribute__((aligned(128)));
    static skin::Screen screen[2][128] __attribute__((aligned(128)));
    mfc_get(&job,output,sizeof(job),0,0,0);
    waitTag(0);
    if(!job.source || (job.source&15) || !job.count || job.count>4096)return 0;
    unsigned blocks=(job.count+127)/128;
    bool valid=true;
    for(unsigned b=0;b<=blocks;b++){
        unsigned t=b&1;
        if(b<blocks){
            if(b>=2)waitTag(t);
            unsigned n=job.count-b*128;
            mfc_get(input[t],job.source+b*2048,n>128?2048:n*16,t,0,0);
        }
        if(!b)continue;
        t^=1;
        waitTag(t);
        unsigned n=job.count-(b-1)*128;
        if(n>128)n=128;
        for(unsigned i=0;i<n;i++){
            const skin::Point &p=input[t][i];
            if(p.bone>=19){valid=false;break;}
            screen[t][i]=skin::project(p,job.clip[p.bone]);
        }
        asm volatile("" ::: "memory");
        if(valid)mfc_put(screen[t],output+(b-1)*2048,n*16,t,0,0);
    }
    waitTag(0);waitTag(1);
    return valid?sizeof(job)+32*job.count:0;
}

#include "sight.h"
static unsigned visibility(EA output){
    static sight::Job job;
    static sight::Row rows[2][64] __attribute__((aligned(128)));
    static sight::Four poses[512] __attribute__((aligned(128)));
    mfc_get(&job,output,sizeof(job),0,0,0);
    waitTag(0);
    if(!job.source || (job.source&127) || !job.rows || job.rows>512)return 0;
    unsigned blocks=(job.rows+63)/64;
    for(unsigned b=0;b<=blocks;b++){
        unsigned t=b&1;
        if(b<blocks){
            unsigned n=job.rows-b*64;
            if(n>64)n=64;
            mfc_get(rows[t],job.source+b*8192,n*128,t,0,0);
        }
        if(!b)continue;
        waitTag(t^1);
        unsigned first=(b-1)*64;
        for(unsigned j=0;j<64 && first+j<job.rows;j++)
            poses[first+j]=sight::animate(job,rows[t^1][j]);
    }
    asm volatile("" ::: "memory");
    mfc_put(poses,output,job.rows*16,0,0,0);
    waitTag(0);
    return sizeof(job)+job.rows*144;
}
#ifndef HOST_DMA
#include "boot.h"
int main(EA descriptor){
    static Launch boot;
    if(!descriptor || (descriptor&0xffffffff0000007fULL)){spu_thread_exit(2);return 2;}
    mfc_get(&boot,descriptor,128,0,0,0);
    waitTag(0);
    if(!boot.valid(2)){spu_thread_exit(3);return 3;}
    EA completion=boot.ack,frame=boot.frame,paper=boot.paper,output=boot.result;
    volatile unsigned *probe=(volatile unsigned*)0x30000;
    probe[0]=0x115;
    if(!completion || !frame || !paper || !output ||
       ((completion|frame|paper|output)&0xffffffff0000000fULL)){
        probe[0]=0xbad;
        spu_thread_exit(1);
        return 1;
    }
    probe[0]=0x116;
    static unsigned ack[32] __attribute__((aligned(128)));
    ack[1]=frame;ack[2]=paper;ack[3]=output;
    ack[0]=1;
    asm volatile("" ::: "memory"); // boot, before reading signal 1
    mfc_put(ack,completion,128,0,0,0);
    waitTag(0);
    probe[0]=0x117;
    for(;;){
        unsigned ticket=spu_read_signal1();
        if(!ticket)break;
        if(ticket==2){
            mfc_get(ack,output,128,0,0,0);
            waitTag(0);
            for(unsigned i=0;i<32;i++)ack[i]=ack[i]*3u+i;
            asm volatile("" ::: "memory");
            mfc_put(ack,output,128,0,0,0);
            waitTag(0);
        }else{
            unsigned begin=spu_read_decrementer();
            if((ticket&3)==3)ack[1]=visibility(output);
            else if((ticket&3)==2 && boot.key==0x121)ack[1]=projectBatch(output);
            else if((ticket&3)==2){
                mfc_get(ack,output,128,0,0,0);
                waitTag(0);
                ack[1]=depthGrid(ack[0],output);
            }else ack[1]=scaleBand(frame,paper,output,ticket&1);
            ack[2]=begin-spu_read_decrementer();
        }
        ack[0]=ticket;
        asm volatile("" ::: "memory");
        mfc_put(ack,completion,128,0,0,0);
        waitTag(0);
    }
    spu_thread_exit(0);
    return 0;
}
#endif
