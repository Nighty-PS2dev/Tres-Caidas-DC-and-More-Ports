#include "account.h"
#include "canvas.h"
#include "shop.h"
#include <cassert>
#include <cstdio>
#include <string>

const char *FIGHTER_NAMES[6]={"J1"}, *SKIN_NAMES[11], *FEST_NAMES[6];
extern const uint32_t FIGHTER_MAIN[6]={0xff4b97,0x17a34f,0x2a4be0,0x8b35d9,0xf79a14,0x14bdb4};
static std::string labels;
void ui_text(float,float,uint32_t,const char *s){labels+=s;}
void ui_panel(float,float,float,float,uint32_t,uint32_t){}
void ui_quad(float,float,float,float,uint32_t){}
void ui_bar(float,float,float,float,float,uint32_t,uint32_t){}

namespace art {
void label(int,int,int,const char *s,unsigned,Face,bool){labels+=s;}
void image(int,int,int,int,int,bool,int,int){}
void labelScaled(int,int,int,const char*,unsigned,Face,bool,float){}
void paragraph(int,int,int,const char*){}
void card(int,int,int,int,unsigned,bool){}
void celebrate(){}
void confetti(){}
}
namespace shop {
bool load(){return true;}
void image(int,int,int,int,int,bool,unsigned,int,int){}
}
int main(int argc,char **){
    if(argc>1){
        for(int tier=1;tier<=12;tier++)for(int gold=0;gold<=1;gold++){
            Account menu={};
            menu.data.reset();
            menu.data.tier=tier;menu.data.gold=gold;
            menu.open(2);
            for(int i=0;i<40;i++){
                int axis=(i+tier)%4;
                int dx=axis==0?-1:axis==1?1:0,dy=axis==2?-1:axis==3?1:0;
                if(i<12){dx=1;dy=0;}
                if(i>=28){dx=-1;dy=0;}
                menu.navigate(dx,dy);
                if(i<8)menu.data.progress[i]=goals[i];
                if(i>=16 && i<24)menu.data.done|=1u<<(i-16);
                printf("%d %d %d\n",menu.row+1,menu.page-2,menu.badge());
            }
        }
        return 0;
    }
    Account tasks{};
    tasks.data.reset();
    tasks.open(4);
    for(int i=0;i<8;i++){
        tasks.row=i;
        auto snapshot=[&](){
            printf("%d %d %u %d %d\n",i,tasks.data.progress[i],tasks.data.done,tasks.data.tier,tasks.data.passXP);
        };
        while(tasks.data.progress[i]<goals[i]){
            int prior=tasks.data.progress[i];
            assert(tasks.accept() && tasks.data.progress[i]==prior+1);
            snapshot();
        }
        labels.clear();
        tasks.draw(0);
        assert(labels.find("RECLAMAR")!=std::string::npos);
        assert(tasks.accept() && !tasks.accept());
        snapshot();
    }
    assert(tasks.data.done==255);
    tasks.open(1);
    assert(tasks.preview()==17);
    tasks.move(0,1);
    assert(tasks.preview()==2);
    for(int balance : {499,500,501}){
        Account a{};
        a.data.reset();
        a.data.coins=balance;
        a.open(5);
        a.move(0,1);
        assert(!a.accept() && a.modal && a.data.coins==balance);
        a.move(1,1);
        assert(a.page==5 && a.row==1 && !a.collect());
        labels.clear();
        a.draw(0);
        assert(labels.find(balance<500?"PRUEBA GRATIS":"POR 500 FICHAS")!=std::string::npos);
        assert(a.accept() && !a.modal && a.data.gold && !a.failed);
        assert(a.data.coins==(balance<500?balance:balance-500));
        assert(!a.accept() && !a.modal);
        a.open(3);
        assert(a.available==5 && a.collect() && a.collected==5 && !a.failed);
        assert(!a.collect() && a.data.serial==2);
    }
}
