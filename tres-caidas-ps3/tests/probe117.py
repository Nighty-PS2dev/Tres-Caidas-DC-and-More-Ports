"""Simulate the actual probe and PPU checker with delayed, 32-bit mock EAs."""
from pathlib import Path
import subprocess
probe=Path('spu/probe.cpp').read_text()
ppu=Path('src/dispatch.cpp').read_text()
src=r'''
#include <cassert>
#include <cstring>
using u64=unsigned long long;
alignas(128) unsigned ram[256];
unsigned *ack=ram+32,*result=ram+160;
void *to;
const void *from;
unsigned count, writes;
void spu_thread_exit(int){}
void mfc_write_tag_mask(unsigned mask){assert(mask==1);}
void mfc_read_tag_status_all(){
    assert(count==128);
    memcpy(to,from,count);
    count=0;
}
void mfc_put(void *p,u64 ea,unsigned size,int tag,int,int){
    assert(!tag && !count && !(ea%128));
    const unsigned order[]={256,384,512,128};
    assert(ea==order[writes++]);
    to=ram+ea/4;from=p;count=size;
}
void mfc_get(void *p,u64 ea,unsigned size,int tag,int,int){
    assert(!tag && !count && ea==640);
    to=p;from=ram+ea/4;count=size;
}
'''
src+=probe[probe.index('typedef'):].replace('int main(', 'int probe(')
src+=ppu[ppu.index('const char *stage'):ppu.index('sysSpuImage image')]
src+='void check(){\n'+ppu[ppu.index('    const u64 values'):ppu.index('    ack[0]=0;')].replace('u64(ack),u64(result)','128,640')+'}\n'
src+=r'''
int main(){
    for(unsigned i=0;i<32;i++)result[i]=i+7;
    assert(!probe(128,640,0x117,0xace));
    assert(!count && writes==4 && ack[0]==0x117);
    check();assert(!mismatch);
    for(unsigned i=1;i<128;i++){
        if(i>8 && i<32)continue;
        unsigned old=ack[i];
        ack[i]^=0x80000001;
        check();
        assert(mismatch && expected==old && actual==ack[i]);
        assert(word==(i<9?(i-1)/2:i%32));
        assert(!strcmp(stage,i<9?(i%2?"ARGHI":"ARGLO"):i<64?"PUT":i<96?"GET":"XOR"));
        ack[i]=old;mismatch=false;
    }
    assert(probe(129,640,0x117,0xace)==1);
}
'''
Path('build/probe117.cpp').write_text(src)
subprocess.run(['g++','-std=c++11','-O2','build/probe117.cpp','-o','build/probe117.exe'],check=True)
subprocess.run(['build/probe117.exe'],check=True)
print('OK: completion last, 104 corruptions detected, unaligned destination rejected')
