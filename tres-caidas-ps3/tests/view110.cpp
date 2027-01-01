#include "roster.h"
#ifndef BASE109
#include "vest_overlay.h"
#else
#include "account.h"
#endif
#include "canvas.h"
#include "shop.h"
#include "timing.h"
#include <cassert>
#include <chrono>
#include <vector>
void font_text(float,float,uint32_t,const char*){}
int main(){
    assert(compat_init() && art::load() && shop::load());
    Account account={};
    account.data.reset();
    account.open(6,0);
    art::frame(2000,false);
    Fighter f;
    fighter_build_ext(&f,0,0);
    for(int i=0;i<26;i++){f.t=.34f;fighter_menu(&f,.06f,0,0,0);}
    float b=tanf(.52359878f/2),A=2.62f*480/(2*b*280.40625f);
    float C=179.1875f/320-1,L=1-355.203125f/240,B=sinf(.075f),X=cosf(.075f);
    Camera cam={};
    cam.eye=v3(-C*b*4/3*A,B*A-L*b*A*X,X*A+L*b*A*B);
    cam.center=v3(cam.eye.x,cam.eye.y-B*A,cam.eye.z-X*A);
    cam.fovy=.52359878f;
    r_set_camera(&cam);
    std::vector<unsigned> out(912*684);
    auto &m=timing::meter();
#ifdef SCENES111
    Fighter actors[3]={};
    for(int s=0;s<3;s++)fighter_build_ext(&actors[s],s,0);
    for(int stage:{0,-3,-4,-1}){
        bool game=stage==-1,detail=stage==-4;
        Camera scene={v3(-.053372f,1.25663f,9.10809f),v3(-.00746f,1.196f,0),.593412f};
        if(detail)scene=cam;
        if(game)scene={v3(0,5,10),v3(0,1,0),.7f};
        r_set_camera(&scene);
        unsigned elapsed=0,triangles=0;
        m.active=true;
        for(int frame=-3;frame<30;frame++){
            for(int s=0;s<3;s++){
                Fighter &actor=actors[s];
                fighter_menu(&actor,1.f/60,0,-.2f-(s?.26f:.1f)*(s-1),-s);
                const float x[]={-1.309477f,.000809f,1.717523f};
                actor.nodes[N_ROOT].pos=detail?v3(0,0,0):v3(x[s],s?0:.03f,s?-1:.35f);
                rig_update(actor.nodes,F_NODE_COUNT);
            }
            unsigned start=m.now();
            if(game)r_fb_clear();else compat_begin(stage);
            m.end(timing::Room,start);
            triangles=0;
#ifdef PAIR112
            if(!game&&!detail)triangles=compat_trio(actors[0],actors[1],actors[2],(frame+4)%3,scene.eye);
            else
#endif
            for(int s=0;s<(detail?1:3);s++)
                triangles+=compat_draw(actors[s],game||detail||s==(frame+4)%3?0:.74f,game?0:detail||s==(frame+4)%3?.7f:.885f,scene.eye);
            unsigned scale=m.now();
            compat_safe(out.data(),!game);
            m.end(timing::Scale,scale);
#ifdef PAIR112
            if(frame<0 && !game && !detail){
                std::vector<unsigned> parallel(r_fb(),r_fb()+640*480);
                compat_begin(stage);
                int count=0;
                for(int k=0;k<3;k++){
                    bool selected=k==(frame+4)%3;
                    count+=compat_draw(actors[k],selected?0:.74f,selected?.7f:.885f,scene.eye);
                }
                assert(count==triangles && std::equal(parallel.begin(),parallel.end(),r_fb()));
            }
#endif
            if(frame>=0)elapsed+=m.now()-start;
            else m.finish(1);
        }
        static int shot;
        char path[64];
        sprintf(path,"build/pair112-%d.raw",shot++);
        FILE *capture=fopen(path,"wb");
        assert(capture);
        fwrite(r_fb(),4,640*480,capture);
        fclose(capture);
        m.finish(30);
        printf("%s %u %u %u %u %u %u %u %u\n",game?"game":detail?"detail":stage?"shop":"lobby",
               triangles,m.avg[0],m.avg[1],m.avg[2],m.avg[3],m.avg[4],m.avg[6],elapsed/30);
    }
    r_set_camera(&cam);
#endif
    m.active=true;
    unsigned body=0;
    for(int i=-1;i<60;i++){
        f.nodes[N_ROOT].rot.y=.14f+.18f*sinf(i*.02f);
        rig_update(f.nodes,F_NODE_COUNT);
        unsigned t=m.now();
        compat_begin(-5);
        r_dressing(0,i/60.f);
#ifdef SHADOW113
        r_draw_shadow(f.nodes,N_ROOT,.55f,0x58);
#endif
        m.end(timing::Room,t);
        t=m.now();
        int faces=compat_draw(f,0,.7f,cam.eye);
        if(i>=0)body+=m.now()-t;
        assert(faces==48396);
#ifdef CHECK_WIDE
        if(i==0){
            std::vector<unsigned> clean(r_fb(),r_fb()+640*480),outer(2*152*684);
            for(int cat=-1;cat<=2;cat++){
                account.dressCat=cat;
                std::copy(clean.begin(),clean.end(),r_fb());
                vestOverlay(account,0,true);
                r_room_wings(outer.data(),0);
                vestSides().composite(outer.data());
                compat_safe(out.data(),true);
                char name[64];
                snprintf(name,sizeof(name),"build/wide111-%d.bgra",cat+1);
                FILE *file=fopen(name,"wb");assert(file);
                for(int y=0;y<684;y++){
                    fwrite(outer.data()+y*152,4,152,file);
                    fwrite(out.data()+y*912,4,912,file);
                    fwrite(outer.data()+(684+y)*152,4,152,file);
                }
                fclose(file);
            }
            account.dressCat=-1;
            std::copy(clean.begin(),clean.end(),r_fb());
        }
#endif
        t=m.now();
#ifdef BASE109
        account.draw(0);
#else
        vestOverlay(account,0);
#endif
        m.end(timing::UI,t);
        t=m.now();compat_safe(out.data(),true);m.end(timing::Scale,t);
        if(i<0)m.finish(1);
        if(i==0){
#ifdef BASE109
            FILE *base=fopen("build/view109.bgra","wb");assert(base);
            fwrite(r_fb(),4,640*480,base);fclose(base);
#else
            FILE *file=fopen("build/view110.bgra","wb");assert(file);
            fwrite(r_fb(),4,640*480,file);fclose(file);
            std::vector<unsigned> wings(2*152*684);
            unsigned generation=r_room_wings(wings.data(),0);
            assert(generation && r_room_wings(nullptr,generation)==generation);
            file=fopen("build/wide110.bgra","wb");assert(file);
            for(int y=0;y<684;y++){
                fwrite(wings.data()+y*152,4,152,file);
                fwrite(out.data()+y*912,4,912,file);
                fwrite(wings.data()+(684+y)*152,4,152,file);
            }
            fclose(file);
#endif
        }
    }
    m.finish(60);
#ifndef BASE109
    // Alternate cover and every shelf, including locked previews. Compare
    // retained composition against a fresh transparent render each time.
    std::vector<unsigned> expected(640*480),composite(expected.size());
    unsigned *original=r_fb();
    for(int category=-1;category<3;category++){
        account.dressCat=category;
        int rows=category<0?3:category==1?11:6;
        for(int row=0;row<rows;row++){
            account.row=row;
            std::fill(expected.begin(),expected.end(),0);
            r_set_framebuffer(expected.data());
            account.draw(0);
            for(unsigned &pixel:expected)pixel=blend_pixel(0xff274965,pixel,pixel>>24);
            r_set_framebuffer(composite.data());
            for(int repeat=0;repeat<2;repeat++){
                std::fill(composite.begin(),composite.end(),0xff274965);
                vestOverlay(account,0);
                assert(composite==expected);
            }
        }
    }
    r_set_framebuffer(original);
#endif
#ifdef CHECK_WIDE
    for(int pass=0;pass<2;pass++){
        unsigned before=shop::cardReads;
        for(int category=0;category<3;category++){
            int n=category==1?11:6;
            for(int i=0;i<n;i++)
                assert(shop::vestCard(3+i,category==0?i:0,category==1?i:0,
                    category==2?2+i:category,0,0,1,1,0));
        }
        printf("card loads pass %d: %u\n",pass,shop::cardReads-before);
        if(pass)assert(shop::cardReads==before);
    }
#endif
    for(unsigned v:m.avg)printf("%u ",v);
    printf("us body=%u total=%u\n",body/60,body/60+m.avg[timing::Room]+m.avg[timing::UI]+m.avg[timing::Scale]);
}
