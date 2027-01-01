"""Exercise the PS3 job ownership protocol with scripted semaphore results."""
from pathlib import Path
import subprocess
s=Path("src/compat.cpp").read_text(encoding="utf8")
cpp="""
#include <cassert>
#define __PS3__
static int ready,done,mode,posts,waits,runs;
struct InkJob {
    void run(){++runs;}
    void start();
    void wait();
};
bool launch(){return true;}
void usleep(int){}
"""+s[s.index("static InkJob *pending;"):s.index("static void processInk")]+"""
int sysSemPost(int,int){
    ++posts;
    if(mode==1)return 1;
    if(mode==2)claimInk();
    return 0;
}
int sysSemWait(int,int timeout){
    assert(timeout==50000 && ++waits<4);
    if(mode==3 && waits==1)return 0; // stale wake
    if(mode==4)claimInk(); // worker completed while producer timed out
    return 1;
}
"""+s[s.index("void InkJob::start()"):s.index("\n}\nvoid compat_shutdown()")]+"""
int main(){
    InkJob job;
    for(int i=0;i<5000;i++){
        mode=i%5;waits=0;
        job.start();
        job.wait();
        claimInk(); // late notification
        assert(runs==i+1 && posts==runs && state==Idle);
    }
}
"""
Path('build/worker117.cpp').write_text(cpp)
subprocess.run(['g++','-O2','build/worker117.cpp','-o','build/worker117.exe'],check=True)
subprocess.run(['build/worker117.exe'],check=True)
print("5000 scripted submissions, exactly one execution each")
