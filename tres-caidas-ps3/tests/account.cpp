#include "account.h"
#include "ui.h"
#include <cassert>
#include <string>

const char *FIGHTER_NAMES[6]={"J1"}, *SKIN_NAMES[11], *FEST_NAMES[6];
static std::string labels;
void ui_text(float,float,uint32_t,const char *s){labels+=s;}
void ui_panel(float,float,float,float,uint32_t,uint32_t){}
void ui_quad(float,float,float,float,uint32_t){}
void ui_bar(float,float,float,float,float,uint32_t,uint32_t){}

int main(){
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
