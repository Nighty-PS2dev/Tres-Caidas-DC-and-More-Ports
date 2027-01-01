// Replay the exact SPU schedule. Defer transfers until tag completion.
#include <cassert>
#include <cstring>
#include <vector>
struct Transfer { void *to; const void *from; unsigned size; };
static std::vector<Transfer> pending[2];
static unsigned tag;
static void mfc_get(void *dst,unsigned long long ea,unsigned n,unsigned t,int,int){
    pending[t].push_back({dst,(void*)ea,n});
}
static void mfc_put(void *src,unsigned long long ea,unsigned n,unsigned t,int,int){
    pending[t].push_back({(void*)ea,src,n});
}
static void mfc_write_tag_mask(unsigned mask){assert(mask==1||mask==2);tag=mask-1;}
static void mfc_read_tag_status_all(){
    for(auto op:pending[tag])memcpy(op.to,op.from,op.size);
    pending[tag].clear();
}
#define HOST_DMA
#include "../spu/ink.cpp"
const int N=640*480;
alignas(128) static float shellZ[N],sceneZ[N];
alignas(128) static unsigned pixels[N];
int main(){
    for(int i=0;i<N;i++){
        shellZ[i]=i%13;
        sceneZ[i]=i%17;
        pixels[i]=i;
    }
    simulateInk((unsigned long long)shellZ,(unsigned long long)sceneZ,(unsigned long long)pixels,0);
    assert(pending[0].empty() && pending[1].empty());
    for(int i=0;i<N;i++)
        assert(pixels[i]==(i%13>i%17?0xff1d0b1fu:unsigned(i)));
}
