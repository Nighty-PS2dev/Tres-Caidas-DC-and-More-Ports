#include "roster.h"
#include "presentation.h"
#include "arena.h"
#include "world.h"
#include <cassert>
#include <cmath>
#include <vector>

// Compare the new deferred depth reduction with the original immediate
// mode 3 on intersecting, clipped, thin, degenerate and empty spans.
static void checkInk(){
    std::vector<unsigned> expected(640*480);
    for(unsigned frame=0;frame<12;frame++){
        for(int deferred=0;deferred<=1;deferred++){
            r_fb_clear();
            std::fill_n(r_fb(),640*480,0xff337799);
            r_rast_tri(-40,0,3,0xff669922,690,30,6,0,300,500,9,0,0);
            unsigned seed=frame+1;
            auto sample=[&](int range){
                seed=1664525u*seed+1013904223u;
                return float((seed>>8)%(range*16))/16;
            };
            if(deferred)r_ink_begin();
            for(unsigned j=0;j<(frame%3?1500u:0u);j++){
                float x=sample(720)-40,y=sample(560)-40,z=1+sample(10);
                float u=x+sample(80),v=y+sample(80),w=1+sample(10);
                float a=x-sample(80),b=y+sample(60),c=1+sample(10);
                if(j%7==0)v=b=y;
                if(j%5==0)u=x+.1f;
                if(deferred)r_ink_tri(x,y,z,u,v,w,a,b,c);
                else r_rast_tri(x,y,z,0xff1d0b1f,u,v,w,0,a,b,c,0,3);
            }
            if(deferred){
                r_ink_resolve();
                assert(std::equal(expected.begin(),expected.end(),r_fb()));
            }else std::copy_n(r_fb(),expected.size(),expected.begin());
        }
    }
    puts("OK immediate vs deferred ink, 12 frames");
}

int main(){
    checkInk();
    using namespace roster;
    assert(compat_init() && loadScenery());
    FlatVertex buffer[4]={};
    SceneBatch batch={buffer,0,3,0};
    float a[]={-1,-1,0,1},b[]={1,-1,0,1},c[]={0,1,0,-.1f};
    batch.triangle(a,b,c,0xffffffff);
    batch.triangle(a,b,c,0xffffffff);
    assert(batch.count==3 && batch.dropped==1 && buffer[3].w==0);
    r_fb_clear();
    r_clip_triangle(a,b,c,0xff001122);
    assert(r_fb()[240*640+320]==0xff001122);
    r_fb_clear();
    r_clip_triangle(c,c,c,0xff001122);
    assert(r_fb()[240*640+320]==0xff1d0b1f);
    // Exercise the exact world-space stream sent to RSX, including both
    // camera offsets, all six palettes and moving paper flags.
    std::vector<FlatVertex> room(32768);
    assert(r_furniture() && r_wardrobe_texture());
    unsigned maxRoom=0;
    for(int ch=0;ch<6;ch++)for(float x:{1.32f,1.9f}){
        Camera camera={v3(x,1.7f,8.3f),v3(x,1.07f,0),.52359878f};
        r_set_camera(&camera);
        SceneBatch mesh={room.data(),0,unsigned(room.size()),0};
        r_set_batch(&mesh);
        float sun[4];r_dressing_sun(sun);
        assert(sun[0]<0 && sun[1]>0 && sun[2]>0 && sun[2]<1);
        r_dressing(ch,float(ch));
        r_set_batch(nullptr);
        assert(mesh.count>3000 && mesh.count%3==0 && mesh.dropped==0);
        unsigned printed=0;
        for(unsigned i=0;i<mesh.count;i++){
            const FlatVertex &v=room[i];
            if(v.a==0){
                assert(v.r>0 && v.r<1 && v.g>0 && v.g<1);
                printed++;
            }
            assert(std::isfinite(v.x+v.y+v.z+v.w) && (v.a==1 || v.a==0) && v.w==1);
        }
        assert(printed==19*6);
        if(maxRoom<mesh.count)maxRoom=mesh.count;
    }
    printf("Vestidor RSX: %u vertices, %u bytes, no overflow\n",maxRoom,unsigned(maxRoom*sizeof(FlatVertex)));
    Arena arena;arena_build(&arena);
    Tiles ring;tiles_build(&ring);
    std::vector<FlatVertex> vertices(8*1024*1024/sizeof(FlatVertex));
    crowdReset();
    crowdRipple(0,0,0);
    for(int map=0;map<7;map++){
        tiles_reset(&ring,map);
        Camera wide=frameRing(nullptr,0,false);
        r_set_camera(&wide);
        SceneBatch frame={vertices.data(),0,unsigned(vertices.size()),0};
        r_set_batch(&frame);
        r_budget_begin(90000);
        r_draw_sky(map);
        r_draw_parts(arena.nodes,arena.parts,arena.nparts);
        tiles_draw(&ring);
        drawScenery(map,1.2f);
        unsigned before=frame.count;
        int seats=drawCrowd(map,1.2f,.7f);
        assert(!frame.dropped && seats>0);
        printf("stage %d seats %d crowd tris %u total %u\n",map,seats,(frame.count-before)/3,frame.count/3);
        r_set_batch(nullptr);
    }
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
            BoneRanges ranges;
            unsigned total=pass?m.lowCount:m.source->indices;
            assert(ranges.split(m,pass?m.lod:m.indices,total));
            assert(ranges.first[19]==total);
            if(!pass)for(int j=0;j<19;j++)
                assert(ranges.first[j+1]-ranges.first[j]==m.source->joint[j].count);
            uint16_t bad[]={0,1,uint16_t(m.source->vertices)};
            assert(!ranges.split(m,bad,3));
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
            assert(compat_prepare_fighter(f,cam.eye));
            r_draw_sky(0);
            int asyncCount=compat_commit_fighter();
            std::vector<unsigned> asyncFrame(r_fb(),r_fb()+640*480);
            compat_begin(k);
            r_draw_sky(0);
            assert(asyncCount==compat_draw(f,0,0,cam.eye));
            assert(std::equal(asyncFrame.begin(),asyncFrame.end(),r_fb()));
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
    p[0]=0x80804020;
    for(int lobby=0;lobby<2;lobby++){
        compat_safe(safe.data()+1,lobby);
        assert(safe.front()==0xaabbccdd && safe.back()==0xaabbccdd);
        for(int y=0;y<684;y++)for(int x=0;x<912;x++){
            int i=int((y+.5)*480/684)*640+int((x+.5)*640/912);
            Pixel c=p[i];
            if(lobby && c && (c>>24)<255){
                c=blend_pixel(paper[int((y+.5)*720/684)*960+int((x+.5)*960/912)],c,c>>24);
            }else if(lobby && !c){
                bool edge=(i>=640 && p[i-640]) || (i<479*640 && p[i+640]) ||
                          (i%640 && p[i-1]) || (i%640!=639 && p[i+1]);
                c=edge?0xff1d0b1f:paper[int((y+.5)*720/684)*960+int((x+.5)*960/912)];
            }
            assert(safe[y*912+x+1]==c);
        }
    }
}
