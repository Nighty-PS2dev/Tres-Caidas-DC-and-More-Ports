#include <spu_mfcio.h>
#include <sys/spu_thread.h>
typedef unsigned long long EA;
static unsigned line[32] __attribute__((aligned(128)));
static void drain(){
    mfc_write_tag_mask(1);
    mfc_read_tag_status_all();
}
int main(EA dst,EA src,EA token,EA key){
    if(!dst || !src || ((src|dst)&0xffffffff0000007fULL)){
        spu_thread_exit(1);
        return 1;
    }
    mfc_get(line,src,128,0,0,0);
    drain();
    for(unsigned i=1;i<32;i++)line[i]^=unsigned(key);
    line[0]=unsigned(token);
    asm volatile("" ::: "memory");
    mfc_put(line,dst,128,0,0,0);
    drain();
    spu_thread_exit(0);
    return 0;
}
