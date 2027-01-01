// Replay the exact SPU schedule. Defer transfers until tag completion.
#include <cassert>
#include <cstring>
#include <vector>
struct Transfer { void *to; const void *from; unsigned size; };
static std::vector<Transfer> pending[2];
static unsigned tag,bytes;
static const char *mockRows;
static void mfc_get(void *dst,unsigned long long ea,unsigned n,unsigned t,int,int){
    assert(n<=16384 && !(n%16) && !(ea%16));bytes+=n;
    pending[t].push_back({dst,ea>=0x10000 && ea<0x20000?mockRows+(ea-0x10000):(void*)ea,n});
}
static void mfc_put(void *src,unsigned long long ea,unsigned n,unsigned t,int,int){
    assert(n<=16384 && !(n%16) && !(ea%16));bytes+=n;
    pending[t].push_back({(void*)ea,src,n});
}
static void mfc_write_tag_mask(unsigned mask){assert(mask==1||mask==2);tag=mask-1;}
static void mfc_read_tag_status_all(){
    for(auto op:pending[tag])memcpy(op.to,op.from,op.size);
    pending[tag].clear();
}
#define HOST_DMA
#include "../spu/scale.cpp"
#include <cstdio>
alignas(128) static unsigned fb[640*480],bg[912*684],out[912*228];
int main(){
    alignas(128) static sight::Row rows[512];
    mockRows=(const char*)rows;
    float vp[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    for(unsigned n:{1u,63u,64u,65u,255u,256u,257u,430u,512u}){
        sight::Job job={};
        job.source=0x10000;job.rows=n;
        sight::planes(job,vp);
        for(unsigned i=0;i<n*4;i++){
            rows[i/4].x[i%4]=float(int(i%9)-4);
            rows[i/4].y[i%4]=float(int(i%19)-16);
            rows[i/4].z[i%4]=float(int(i%7)-3);
        }
        memcpy(out,&job,sizeof(job));
        bytes=0;
        unsigned moved=visibility((EA)out);
        assert(bytes==moved && moved==256+n*144);
        for(unsigned i=0;i<n*4;i++){
            auto &r=rows[i/4];unsigned k=i%4;
            bool intersects=r.x[k]>=-2.5f && r.x[k]<=2.5f && r.z[k]>=-2.5f &&
                            r.z[k]<=2.5f && r.y[k]>=-4 && r.y[k]<=1.5f;
            float jump;memcpy(&jump,out+i,4);
            assert(jump==(intersects?0.f:-1.f));
        }
    }
    puts("SIMD visibility: nine DMA sizes, 7612 bounds");
    bytes=0;
    for(unsigned i=0;i<640*480;i++)fb[i]=(i/11)%3?i*1234567u:0;
    for(unsigned i=0;i<912*684;i++)bg[i]=i*7654321u;
    unsigned gridBytes=depthGrid((EA)fb,(EA)out);
    assert(gridBytes==bytes);
    for(int y=0;y<60;y++)for(int x=0;x<80;x++){
        unsigned m=~0u;
        for(int j=0;j<8;j++)for(int i=0;i<8;i++){
            unsigned v=fb[(8*y+j)*640+8*x+i];
            if(v<m)m=v;
        }
        assert(out[y*80+x]==m);
    }
    for(int lobby=0;lobby<2;lobby++){
        bytes=0;
        scaleBand((EA)fb,(EA)bg,(EA)out,lobby);
        assert(pending[0].empty() && pending[1].empty());
        for(int y=456;y<684;y++)for(int x=0;x<912;x++){
            int i=(2*x+1)*640/1824,j=(2*y+1)*480/1368,k=j*640+i;
            unsigned v=fb[k],paper=bg[y*912+x];
            if(lobby && !v)v=((i && fb[k-1]) || (i<639 && fb[k+1]) ||
                fb[k-640] || (j<479 && fb[k+640]))?0xff1d0b1f:paper;
            else if(lobby && v>>24!=255)v=blend_pixel(paper,v,v>>24);
            assert(out[(y-456)*912+x]==v);
        }
        printf("lobby=%d bytes=%u pixels=%u LS strips=%u\n",lobby,bytes,912*228,unsigned(sizeof(strips)));
    }
}
