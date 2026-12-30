#include "roster.h"
#include <cassert>
#include <cmath>
#include <vector>

int main(){
    using namespace roster;
    assert(compat_init());
    Camera cam={v3(-.053372f,1.25663f,9.10809f),v3(-.00746f,1.196f,0),34.f*3.14159265f/180};
    r_set_camera(&cam);
    std::vector<Pixel> dst(960*720+2,0x12345678);
    for(int k=0;k<6;k++){
        Fighter f;
        fighter_build(&f,k);
        for(int j=0;j<19;j++){
            assert(unsigned(boneNode[j])<F_NODE_COUNT);
            const float *m=f.nodes[boneNode[j]].world.m;
            V3 d=v3_sub(v3(m[3],m[7],m[11]),models[k].source->joint[j].bind);
            assert(v3_len(d)<.0001f);
        }
        for(int n=0;n<20;n++)fighter_menu(&f,1.f/60,0,-.2f,0);
        for(int pass=0;pass<2;pass++){
            f.nodes[N_ROOT].pos=v3(0,0,pass?-1.f:.35f);
            rig_update(f.nodes,F_NODE_COUNT);
            compat_begin(k);
            int tris=compat_draw(f,pass?.74f:0,.7f,cam.eye);
            assert(3u*tris==(pass?models[k].lowCount:models[k].source->indices));
            int pixels=0;
            for(int i=0;i<640*480;i++)pixels+=r_fb()[i]!=0;
            assert(pixels>1000);
            printf("%d %d tri %d pixels\n",k,tris,pixels);
        }
    }
    Pixel *p=r_fb();
    for(int i=0;i<640*480;i++)if(i%127==0)p[i]=0xff337799;
    for(int lobby=0;lobby<2;lobby++){
        compat_present(dst.data()+1,lobby);
        assert(dst.front()==0x12345678 && dst.back()==0x12345678);
        for(int y=0;y<720;y++)for(int x=0;x<960;x++){
            int i=y*2/3*640+x*2/3;
            Pixel c=p[i];
            if(lobby && !c){
                bool edge=(i>=640 && p[i-640]) || (i<479*640 && p[i+640]) ||
                          (i%640 && p[i-1]) || (i%640!=639 && p[i+1]);
                c=edge?0xff1d0b1f:paper[y*960+x];
            }
            assert(dst[y*960+x+1]==c);
        }
    }
}
