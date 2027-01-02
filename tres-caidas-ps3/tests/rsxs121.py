"""Exercise the actual PPU validator with the linked RSXS files on a LE host."""
from pathlib import Path
import subprocess
source=Path("src/gpu.cpp").read_text()
check=source[source.index("    static bool valid("):source.index("    void init(")]
# On PS3 the aligned u32 loads decode big-endian words directly.
check=check.replace("const u32 *h=(const u32*)p;", "Words h={p};")
test=r"""
#include <cstdio>
#include <cassert>
#include <cstring>
using u8=unsigned char;
using u32=unsigned;
using u64=unsigned long long;
struct Words {
    const u8 *p;
    u32 operator[](unsigned i)const{
        auto q=p+i*4;
        return u32(q[0])<<24|q[1]<<16|q[2]<<8|q[3];
    }
};
""" + check + r"""
int main(int argc,char **argv){
    for(int k=1;k<argc;k++){
        alignas(128) u8 p[65536]={};
        FILE *f=fopen(argv[k],"rb");assert(f);
        unsigned n=fread(p,1,sizeof(p),f);fclose(f);
        unsigned t=strstr(argv[k],".vpo")?1:2;
        assert(valid(p,n,t) && !valid(p,n,3-t));
        assert(!valid(p+1,n-1,t));
        for(unsigned i=0;i<n;i++)assert(!valid(p,i,t));
        for(int i:{0,4,8,12,16}){
            u8 tmp=p[i];p[i]=255;
            assert(!valid(p,n,t));p[i]=tmp;
        }
        unsigned reg=t==1?52:46;
        u8 old=p[reg];p[reg]=0;assert(!valid(p,n,t));p[reg]=old;
        if(t==1 && Words{p}[6]%65536){
            unsigned off=Words{p}[7];
            p[off]=255;assert(!valid(p,n,t));p[off]=0;
            p[28]=255;assert(!valid(p,n,t));
        }
    }
    printf("OK %d RSXS assets, truncated and malformed variants\n",argc-1);
}
"""
p=Path("build/rsxs121.cpp")
p.write_text("#include <initializer_list>\n"+test)
subprocess.run(["g++","-std=c++11","-O2",p,"-o","build/rsxs121.exe"],check=True)
subprocess.run(["build/rsxs121.exe",*sorted(Path("assets").glob("*po"))],check=True)
