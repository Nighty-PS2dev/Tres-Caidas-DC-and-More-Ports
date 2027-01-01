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
using u64=unsigned long long;
struct sysSpuThreadAttribute {const char *name;unsigned n,flags;};
struct sysSpuThreadGroupAttribute {unsigned n;const char *name;unsigned flags,a[1];};
struct sysSpuThreadArgument {u64 completion,frame,paper,output;};
enum {SPU_THREAD_ATTR_NONE,SPU_SIGNAL1_OVERWRITE,SPU_SIGNAL2_OVERWRITE};
int image,group,scale_image,boot;
bool imported,created,started;
unsigned lv2(int step){return boot==step?0x80010000u+step:0;}
unsigned sysSpuInitialize(int count,int raw){assert(count==6&&!raw);return lv2(1);}
unsigned sysSpuImageImport(int*,int,int){return lv2(2);}
unsigned sysSpuThreadGroupCreate(int*,int n,int,sysSpuThreadGroupAttribute *a){
    assert(n==1 && a->n==strlen(a->name)+1);return lv2(3);
}
unsigned sysSpuThreadInitialize(int*,int,int,int*,sysSpuThreadAttribute *a,sysSpuThreadArgument *p){
    assert(a->n==strlen(a->name)+1);
    assert(p->frame==u64(fb) && p->paper==u64(safePaper));
    assert(p->output==u64(result) && p->completion==u64(ack));
    return lv2(4);
}
unsigned sysSpuThreadSetConfiguration(int,int){return lv2(5);}
unsigned sysSpuThreadReadLocalStorage(int,unsigned address,u64 *v,unsigned size){
    assert(address==0x30000 && size==4);
    *v=boot==11?0xbad:boot==12?0x116:boot==13?0x117:0;
    return boot==14?1:0;
}
unsigned sysSpuThreadGroupStart(int){
    if(boot!=7 && (boot<11 || boot==15))ack[0]=1;
    ack[1]=unsigned(u64(fb));ack[2]=unsigned(u64(safePaper));ack[3]=unsigned(u64(result));
    if(boot==15)ack[3]^=1;
    return lv2(6);
}
unsigned sysSpuThreadWriteSignal(int,int,unsigned id){
    if(id==2){
        if(boot==8)return lv2(8);
        if(boot==9)return 0;
        for(unsigned i=0;i<32;i++)result[i]=3*result[i]+i;
        if(boot==10)result[31]^=1;
        ack[0]=2;
        return 0;
    }
    if(fault==1)return 1;
    ack[1]=scaleBand((EA)fb,(EA)safePaper,(EA)result,id&1);
    if(fault==2)ack[0]=id-2;
    else ack[0]=id;
    return 0;
}
"""
src+=part("src/dispatch.cpp","namespace {\nconst char *stage","const char *scale_status")
src+=part("src/dispatch.cpp","const char *scale_status","void scale_stop")
src+="#define __PS3__\n"
src+=part("src/compat.cpp","void compat_safe","int compat_draw")
src+=r"""
int main(){
    const char *expected[]={"READY","INIT","ELF","GROUP","THREAD","CONFIG","START","ENTRY","PING","PONG","DATA","ARGS","PUT","VIS","LSREAD","ECHO"};
    for(boot=15;boot>=0;--boot){
        attempted=enabled=started=created=imported=false;
        timeouts=ack[0]=0;
        scale_start();
        assert(!strcmp(stage,expected[boot]));
        assert(enabled==(boot==0));
        if(boot<11)assert(rc==((boot>0 && boot<=6)||boot==8?0x80010000u+boot:0));
        assert(timeouts==unsigned(boot==7 || boot==9 || (boot>=11 && boot<=14)));
        assert(!sent && !done);
    }
    timeUs=0;
    puts("OK boot: LV2, entry, arguments, PUT, visibility, LS read, echo, ping and data");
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
            if(!fault)assert(dmaBytes==(lobby?2405888u:1284864u));
            assert(done==unsigned(lobby+1));
            if(fault){
                assert(!strcmp(scale_status(),"PPU FALLBACK"));
                memset(result,0x55,sizeof(result));
                ack[0]=ticket; // delayed completion after quarantine
                compat_safe(out,lobby,nullptr);
                assert(!memcmp(out,ref,sizeof(ref)));
            }
        }
    }
    assert(timeUs>=100000 && timeouts==2 && sent==4 && done==2 && replays==4);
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
