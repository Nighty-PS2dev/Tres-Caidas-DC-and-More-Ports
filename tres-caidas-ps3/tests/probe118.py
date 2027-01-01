"""Simulate the actual probe and PPU checker with delayed, 32-bit mock EAs."""
from pathlib import Path
import subprocess
probe=Path('spu/probe.cpp').read_text()
ppu=Path('src/dispatch.cpp').read_text()
src=r'''
#include <cassert>
#include <cstring>
using u64=unsigned long long;
alignas(128) unsigned ram[288];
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
    assert(!tag && !count && (ea==640 || ea==896));
    to=p;from=ram+ea/4;count=size;
}
'''
src+=probe[probe.index('typedef'):].replace('int main(', 'int probe(')
src+=ppu[ppu.index('const char *stage'):ppu.index('sysSpuImage image')]
src+='void check(){\n'+ppu[ppu.index('    const u64 values'):ppu.index('    boot.role=2;')].replace('u64(ack),u64(result)','128,640')+'}\n'
src+=r'''
int main(){
    for(unsigned i=0;i<32;i++)result[i]=i+7;
    Launch launch={0x54435350,1,128,1,128,256,384,640,0x118,0xace,0,{}};
    launch.check=launch.checksum();
    memcpy(ram+224,&launch,128);
    assert(!probe(896));
    assert(!count && writes==4 && ack[0]==0x118);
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
    assert(probe(897)==2);
    for(unsigned i=0;i<11;i++){
        ram[224+i]^=1;
        assert(probe(896)==3);
        ram[224+i]^=1;
    }
    writes=0;
    launch.key=0x73c2;
    launch.check=launch.checksum();
    memcpy(ram+224,&launch,128);
    assert(!probe(896) && ack[97]==(8^launch.key));
    launch.role=2;launch.check=launch.checksum();
    assert(launch.valid(2) && !launch.valid(1));
}
'''
Path('build/probe118.cpp').write_text(src)
subprocess.run(['g++','-Isrc','-std=c++11','-O2','build/probe118.cpp','-o','build/probe118.exe'],check=True)
subprocess.run(['build/probe118.exe'],check=True)
print('OK: completion last, 104 corruptions detected, 11 descriptor faults rejected, variable key')
