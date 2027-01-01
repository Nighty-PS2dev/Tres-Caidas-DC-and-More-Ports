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
    m.active=true;
    unsigned body=0;
    for(int i=-1;i<60;i++){
        f.nodes[N_ROOT].rot.y=.14f+.18f*sinf(i*.02f);
        rig_update(f.nodes,F_NODE_COUNT);
        unsigned t=m.now();
        compat_begin(-5);
        r_dressing(0,i/60.f);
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
    for(unsigned v:m.avg)printf("%u ",v);
    printf("us body=%u total=%u\n",body/60,body/60+m.avg[timing::Room]+m.avg[timing::UI]+m.avg[timing::Scale]);
}
