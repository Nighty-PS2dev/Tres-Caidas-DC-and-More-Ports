"""Fault injection for the production submit/wait and PPU replay paths.
Extract function bodies verbatim. Stub only LV2, clock, DMA and render inputs.
"""
from pathlib import Path
import subprocess as sp

def part(file, begin, end):
    text=Path(file).read_text(encoding="utf8")
    a=text.index(begin)
    return text[a:text.index(end,a)]

src=part("tests/spu113.cpp","#include <cassert>","alignas(128) static unsigned fb")
src+=r"""
#include <cstdio>
using Pixel=unsigned;
alignas(128) static unsigned fb[640*480],safePaper[912*684],out[912*684],ref[912*684];
unsigned *r_fb(){return fb;}
bool solidPaper;
namespace timing {
enum { SpuWait };
struct Meter {void end(int,unsigned){}};
Meter meter(){return {};}
}
static int fault,thread;
bool attempted=true,enabled=true;
unsigned ticket,timeUs;
unsigned clockUs(){return timeUs;}
void usleep(unsigned n){timeUs+=n;}
"""
src+=part("src/dispatch.cpp","alignas(128) unsigned result","sysSpuImage image")
src+=r"""
int sysSpuThreadWriteSignal(int,int,unsigned id){
    if(fault==1)return 1;
    scaleBand((EA)fb,(EA)safePaper,(EA)result,id&1);
    if(fault==2)ack[0]=id-2;
    else ack[0]=id;
    return 0;
}
"""
src+=part("src/dispatch.cpp","namespace {\nconst char *stage","void scale_start")
src+=part("src/dispatch.cpp","const char *scale_status","void scale_stop")
src+="#define __PS3__\n"
src+=part("src/compat.cpp","void compat_safe","int compat_draw")
src+=r"""
int main(){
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
            assert(enabled==(fault==0));
            if(fault){
                assert(!strcmp(scale_status(),"PPU FALLBACK"));
                memset(result,0x55,sizeof(result));
                ack[0]=ticket; // delayed completion after quarantine
                compat_safe(out,lobby,nullptr);
                assert(!memcmp(out,ref,sizeof(ref)));
            }
        }
    }
    assert(timeUs>=24000);
    puts("OK 2 full surfaces x success, signal error, stale ack, late result");
}
"""
Path("build/dispatch113.cpp").write_text(src,encoding="utf8")
sp.run(["g++","-std=gnu++11","-O2","-static","-Isrc","-Itests","build/dispatch113.cpp",
        "-o","build/dispatch113.exe"],check=True)
sp.run(["build/dispatch113.exe"],check=True)
