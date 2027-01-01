#include "roster.h"
#include "vest_overlay.h"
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
    auto &m=timing::meter();m.active=true;
    for(int i=-1;i<60;i++){
        f.nodes[N_ROOT].rot.y=.14f+.18f*sinf(i*.02f);
        rig_update(f.nodes,F_NODE_COUNT);
        unsigned t=m.now();
        compat_begin(-5);
        r_dressing(0,i/60.f);
        m.end(timing::Room,t);
        assert(compat_draw(f,0,.7f,cam.eye)>0);
        t=m.now();
        vestOverlay(account,0);
        m.end(timing::UI,t);
        t=m.now();compat_safe(out.data(),true);m.end(timing::Scale,t);
        if(i<0)m.finish(1);
        if(i==0){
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
        }
    }
    m.finish(60);
    for(unsigned v:m.avg)printf("%u ",v);
    puts("us");
}
