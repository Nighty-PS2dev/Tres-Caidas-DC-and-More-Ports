#include "roster.h"
#include <cassert>
#include <cmath>
#include <vector>

int main(){
    using namespace roster;
    assert(compat_init());
    Camera cam={v3(-.053372f,1.25663f,9.10809f),v3(-.00746f,1.196f,0),34.f*3.14159265f/180};
    r_set_camera(&cam);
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
            Model &m=models[k];
            std::vector<WorldVertex> stream(m.source->vertices);
            PoseCache cache={};
            assert(skinWorld(m,f,stream.data(),cache)==m.source->vertices);
            assert(skinWorld(m,f,stream.data(),cache)==0);
            cache.rows[2][3]+=1;
            assert(skinWorld(m,f,stream.data(),cache)==m.first[3]-m.first[2]);
            for(int j=0;j<19;j++)for(unsigned i=m.first[j];i<m.first[j+1];i++){
                auto &matrix=f.nodes[boneNode[j]].world;
                V3 v=m.vertices[i].p,expected,n;
                float w;
                mat4_point(&matrix,v.x,v.y,v.z,&expected.x,&expected.y,&expected.z,&w);
                mat4_dir(&matrix,m.vertices[i].n,&n);
                assert(fabs(w-1)<1e-5 && v3_len(v3_sub(expected,stream[i].p))<1e-5);
                assert(v3_len(v3_sub(n,stream[i].n))<1e-5);
            }
            compat_begin(k);
            int tris=compat_draw(f,pass?.74f:0,.7f,cam.eye);
            assert(3u*tris==(pass?models[k].lowCount:models[k].source->indices));
            int pixels=0;
            for(int i=0;i<640*480;i++)pixels+=r_fb()[i]!=0;
            assert(pixels>1000);
            printf("%d %d tri %d pixels\n",k,tris,pixels);
        }
    }
    std::vector<Pixel> safe(912*684+2,0xaabbccdd);
    Pixel *p=r_fb();
    p[640*480-1]=0xff448877;
    compat_safe(safe.data()+1,true);
    assert(safe.front()==0xaabbccdd && safe.back()==0xaabbccdd);
    assert(safe[912*684]==0xff448877);
    for(int i=0;i<640*480;i++)if(i%127==0)p[i]=0xff337799;
    for(int lobby=0;lobby<2;lobby++){
        compat_safe(safe.data()+1,lobby);
        assert(safe.front()==0xaabbccdd && safe.back()==0xaabbccdd);
        for(int y=0;y<684;y++)for(int x=0;x<912;x++){
            int i=int((y+.5)*480/684)*640+int((x+.5)*640/912);
            Pixel c=p[i];
            if(lobby && !c){
                bool edge=(i>=640 && p[i-640]) || (i<479*640 && p[i+640]) ||
                          (i%640 && p[i-1]) || (i%640!=639 && p[i+1]);
                c=edge?0xff1d0b1f:paper[int((y+.5)*720/684)*960+int((x+.5)*960/912)];
            }
            assert(safe[y*912+x+1]==c);
        }
    }
}
