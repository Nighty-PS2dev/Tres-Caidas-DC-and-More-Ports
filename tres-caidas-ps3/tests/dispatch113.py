"""Fault injection for the production submit/wait and PPU replay paths.
Extract function bodies verbatim. Stub only LV2, clock, DMA and render inputs.
"""
from pathlib import Path
import subprocess as sp

def part(file, begin, end):
    text=Path(file).read_text(encoding="utf8")
    a=text.index(begin)
    return text[a:text.index(end,a)]

src=part("tests/spu113.cpp","#include <cassert>","alignas(128) static unsigned fb").replace("pending","transfers")
src+=part("src/dispatch.cpp","alignas(128) unsigned result","sysSpuImage image")
src+=r"""
#include <cstdio>
using Pixel=unsigned;
alignas(128) static unsigned fb[640*480],safePaper[912*684],out[912*684],ref[912*684];
unsigned *r_fb(){return fb;}
bool solidPaper;
namespace timing {
enum { SpuWait };
struct Meter {bool active=true; unsigned sum[1]={};};
Meter &meter(){static Meter m;return m;}
}
static int fault,thread;
bool attempted=true,enabled=true;
unsigned ticket,timeUs,releaseAt,releaseId;
unsigned clockUs(){return timeUs;}
void usleep(unsigned n){
    timeUs+=n;
    if(releaseId && timeUs>=releaseAt){ack[0]=releaseId;releaseId=0;}
}
"""

src+=r"""
using u64=unsigned long long;
unsigned sysSpuThreadWriteSignal(int,int,unsigned id){
    if(fault==1)return 1;
    ack[1]=scaleBand((EA)fb,(EA)safePaper,(EA)result,id&1);
    if(fault==2)ack[0]=id-2;
    else ack[0]=id;
    return 0;
}
"""
src+="namespace {\n"+part("src/dispatch.cpp","unsigned rc,sent","void scale_start")
src+=part("src/dispatch.cpp","const char *scale_status","void scale_stop")
src+="#define __PS3__\n"
src+=part("src/compat.cpp","// 640:912","int compat_draw")
src+=r"""
int main(){
    ticket=2;
    hz=80000000;
    for(unsigned i=0;i<640*480;i++)fb[i]=i%7?i*98765431u:0;
    for(unsigned i=0;i<912*684;i++)safePaper[i]=i*7654321u;
    for(int lobby=0;lobby<2;lobby++){
        enabled=false;
        compat_safe(ref,lobby,nullptr);
        memcpy(out,ref,sizeof(out));
        bool dirty[480]={};
        for(int y : {0,129,319,320,479}){
            fb[y*640+42]^=0xcafebabe;
            dirty[y]=true;
            if(y)dirty[y-1]=true;
            if(y<479)dirty[y+1]=true;
        }
        compat_safe(out,lobby,dirty);
        compat_safe(ref,lobby,nullptr);
        assert(!memcmp(out,ref,sizeof(out)));
        for(fault=0;fault<3;fault++){
            enabled=true;
            memset(out,0xaa,sizeof(out));
            compat_safe(out,lobby,nullptr);
            assert(!memcmp(out,ref,sizeof(ref)));
            assert(enabled==(fault!=1));
            if(!fault)assert(dmaBytes==(lobby?2405888u:1284864u));
            if(fault==2){
                assert(pending && !strcmp(scale_status(),"PPU DRAIN"));
                unsigned blocked=ticket;
                assert(!scale_submit(lobby) && ticket==blocked);
                memset(result,0x55,sizeof(result));
                ack[0]=ticket;
                fault=0;
                compat_safe(out,lobby,nullptr);
                assert(!memcmp(out,ref,sizeof(ref)));
                assert(!pending && late==unsigned(lobby+1));
                break;
            }
        }
    }
    assert(timeUs>=300000 && timeouts==2 && sent==6 && done==4 && replays==4);
    for(unsigned i=0;i<128;i++){
        assert(scale_submit(i&1));
        timeUs+=70000;
        assert(scale_finish(out) && overlap==70000 && waited==0);
    }
    assert(done==132 && sent==134);
    // Same duration as the reported first ACK. Only residual time blocks.
    for(unsigned before : {0u,10000u,25000u,60000u}){
        fault=2;
        assert(scale_submit(true));
        releaseAt=timeUs+70400;
        releaseId=ticket;
        timeUs+=before;
        assert(scale_finish(out) && waited==70400-before);
    }
    puts("128 consecutive jobs and four residual waits at 70.4 ms");
    puts("OK 2 full surfaces x success, signal error, stale ack, late result");
}
"""
Path("build/dispatch113.cpp").write_text(src,encoding="utf8")
# Use 32-bit effective addresses as on the PPU, even with a 64-bit host.
import sys
flags=["-Wl,--image-base,0x400000,--disable-dynamicbase"] if sys.platform=="win32" else ["-no-pie"]
sp.run(["g++",*flags,"-std=gnu++11","-O2","-static","-Isrc","-Itests","build/dispatch113.cpp",
        "-o","build/dispatch113.exe"],check=True)
sp.run(["build/dispatch113.exe"],check=True)
