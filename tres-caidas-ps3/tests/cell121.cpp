#include "cell_queue.h"
#include <cassert>
#include <cstdio>
#include <vector>
#define main previous_dma_tests
#include "spu113.cpp"
#undef main
static CellQueue q;
alignas(128) static sight::Row rows121[512];
alignas(128) static skin::Point verts[32768];
static unsigned ids[4];
static bool send(unsigned i,unsigned id){
    assert(!ids[i]);
    ids[i]=id;
    return true;
}
static void complete(unsigned i,bool bad=false){
    auto &s=q.slot[i];
    assert(ids[i] && s.busy);
    bytes=0;
    unsigned moved;
    if((ids[i]&3)==3){
        mockRows=(const char*)s.input;
        sight::Job job;
        memcpy(&job,s.output,sizeof(job));
        job.source=0x10000;
        memcpy(s.output,&job,sizeof(job));
        moved=visibility((EA)s.output);
    }else{
        mockRows=(const char*)(verts+s.first);
        skin::Job job;
        memcpy(&job,s.output,sizeof(job));
        job.source=0x10000;
        memcpy(s.output,&job,sizeof(job));
        moved=projectBatch((EA)s.output);
    }
    assert(moved==bytes && pending[0].empty() && pending[1].empty());
    s.ack[1]=bad?0:moved;
    s.ack[0]=ids[i];ids[i]=0;
}
static void begin(unsigned n){
    q.source=rows121;q.active=true;q.total=n;q.cursor=0;
    assert(q.pump(send));
}
static void drain(){
    for(unsigned loop=0;!q.ready();loop++){
        assert(loop<64);
        for(int i=3;i>=0;i--)if(ids[i]){
            complete(i);
            assert(q.pump(send));
            break;
        }
    }
    q.active=false;
}
int main(){
    for(auto &s:q.slot)s.ack[0]=1;
    for(unsigned i=0;i<512;i++)rows121[i].phase[2]=.1f*i;
    begin(512);
    assert(q.cursor==256 && ids[0]!=ids[1] && ids[2]!=ids[3]);
    q.slot[1].ack[0]=ids[0];
    assert(q.pump(send) && q.cursor==256);
    drain();
    for(unsigned i=0;i<512;i++){
        auto r=sight::animate(q.job,rows121[i]);
        assert(!memcmp(&r,q.poses+4*i,16));
    }
    begin(130);complete(1,true);assert(!q.pump(send) && q.errors==1);
    unsigned delayed=ids[0];
    begin(64);assert(ids[0]==delayed);q.retire();
    for(int i=0;i<4;i++)if(ids[i])complete(i);
    q.points=verts;
    for(unsigned j=0;j<19;j++){
        auto &a=q.projection.clip[j];
        a[0]=a[5]=1;a[15]=j==0?.05f:j==1?61.f:2.f;
    }
    for(unsigned i=0;i<32768;i++)verts[i]={float(i%9)-4,float(i%7)-3,0,i%19};
    for(unsigned n:{1u,127u,128u,129u,4095u,4096u,4097u,32768u}){
        begin(n);drain();
        for(unsigned i=0;i<n;i++){
            auto &v=verts[i];auto &p=q.projected[i];
            if(v.bone<2){assert(!p.z);continue;}
            assert(p.x==320+160*v.x && p.y==240-120*v.y && p.z==32);
            unsigned x=p.x<0?0:p.x>640?640:unsigned(p.x);
            unsigned y=p.y<0?0:p.y>480?480:unsigned(p.y);
            assert(p.edges==((y<<16)|x));
        }
    }
    assert(q.late==3);
    q.active=true;q.cursor=0;q.total=1;
    assert(!q.pump([](unsigned,unsigned){return false;}));
    printf("OK 4 lanes, %u completed, %u late, bad byte count, rejected sends\n",q.completed,q.late);
}
