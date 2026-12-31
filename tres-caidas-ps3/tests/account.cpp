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
void labelScaled(int,int,int,const char *s,unsigned,Face,bool,float){labels+=s;}
void paragraph(int,int,int,const char*){}
void card(int,int,int,int,unsigned,bool){}
void celebrate(){}
void confetti(){}
}
namespace shop {
bool vestCard(int,int,int,int,int,int,int,int,int){return false;}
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
    Account store{};
    store.data.reset();
    store.open(1);
    const int shelves[3][7]={{17,8,16,6,5},{2,3,4,5,6,7,8},{13,14,15,16}};
    for(int k=0;k<3;k++){
        for(int item:shelves[k]){
            if(!item)break;
            assert(store.selectedItem()==item);
            store.navigate(1,0);
        }
        assert(store.selectedItem()==shelves[k][0]);
        store.cycleShelf(1);
    }
    store.openDetail();
    int ch=store.detailChar;
    for(int i=0;i<6;i++)store.navigate(1,0);
    assert(ch==store.detailChar && store.selectedItem()==7);
    store.data.coins=0;
    assert(!store.accept());
    store.data.coins=5000;
    int balance=5000-store.data.price(17);
    assert(store.accept() && store.data.owned(17));
    for(int item:{7,3,14}){
        assert(store.selectedItem()==item);
        store.accept();
        assert((item<11?store.data.skin[ch]:11+store.data.fest[ch])==item);
        assert(!store.accept() && store.data.coins==balance);
        store.navigate(0,1);
    }
    store.closeDetail();
    assert(store.selectedItem()==17);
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

    // 01.08: claiming and equipping are distinct reward actions.
    const int rewardItems[24]={-1,-1,-1,14,-1,-1,-1,-1,-1,7,-1,8,
                               2,13,3,-1,4,15,9,5,6,-1,16,10};
    for(int i=0;i<24;i++)assert(rewardItemId(i)==rewardItems[i]);
    for(int i=0;i<24;i++){
        assert(rewardTitleId(i)==(i==1 || i==6));
        assert(rewardFrameId(i)==(i==4 || i==8));
    }
    Account rewards{};
    rewards.data.reset();
    rewards.data.tier=12;
    rewards.data.gold=1;
    rewards.open(2);
    rewards.row=3; // free level 4: Trompo
    assert(rewards.passCast==3);
    assert(rewards.accept());
    assert(rewards.data.owned(14) && rewards.data.fest[3]==0);
    assert(rewards.accept());
    assert(rewards.data.fest[3]==3 && rewards.data.progress[5]==1);

    Account suitReward{};
    suitReward.data.reset();
    suitReward.data.tier=12;
    suitReward.data.gold=1;
    suitReward.open(3);
    suitReward.row=0; // gold level 1: Dona
    suitReward.passCast=4;
    assert(suitReward.accept() && suitReward.data.owned(2));
    assert(suitReward.accept() && suitReward.data.skin[4]==2);
    assert(suitReward.data.skin[3]==0);

    Account titles{};
    titles.data.reset();
    titles.data.tier=12;
    titles.open(2);
    titles.row=1; // free level 2: title
    assert(titles.accept() && titles.data.title==1);
    assert(titles.accept() && titles.data.title==0 && titles.data.progress[2]==1);

    Account dress{};
    dress.data.reset();
    dress.open(6,3);
    assert(dress.page==6 && dress.dressChar==3 && dress.dressCat==-1);
    // The category list is vertical: horizontal navigation is not a fighter
    // change, and the legacy move path follows the same rule.
    dress.navigate(1,0);
    assert(dress.row==0 && dress.dressChar==3);
    dress.navigate(-1,0);
    assert(dress.row==0 && dress.dressChar==3);
    dress.move(0,1);
    assert(dress.row==1 && dress.dressChar==3);
    dress.move(0,-1);
    assert(dress.row==0 && dress.dressChar==3);
    dress.navigate(0,1);
    assert(dress.row==1 && !dress.accept() && dress.dressCat==1);
    dress.row=2;
    dress.data.suits|=1u<<2;
    assert(dress.accept() && dress.data.skin[3]==2 && dress.data.progress[5]==1);
    // Cm is an owned-item action, even when the same item is equipped again.
    int equippedProgress=dress.data.progress[5];
    assert(dress.accept() && dress.data.skin[3]==2);
    assert(dress.data.progress[5]==equippedProgress+1);

    // Círculo goes from a catalog to categories, not straight to the lobby.
    dress.back();
    assert(dress.page==6 && dress.dressCat==-1 && dress.row==0);
    dress.back();
    assert(dress.page==0);

    // The D-pad moves the card focus; Triangle alone changes dressChar.
    dress.open(6,3);
    assert(!dress.accept() && dress.dressCat==0 && dress.row==0);
    dress.navigate(1,0);
    assert(dress.row==1 && dress.dressChar==3);
    dress.navigate(0,1);
    assert(dress.row==4 && dress.dressChar==3);
    dress.navigate(0,-1);
    assert(dress.row==1);
    assert(!dress.accept() && dress.dressChar==1);
    dress.cycleDressChar(1);
    assert(dress.dressChar==2 && dress.row==2);
    dress.back();
    assert(dress.page==6 && dress.dressCat==-1);

    // Trajes has 11 cards in three columns.  Moving down from the last
    // column of the preceding row selects the last available card, never an
    // invalid index or a different fighter.
    Account grids{};
    grids.data.reset();
    grids.open(6,3);
    grids.row=1;
    assert(!grids.accept() && grids.dressCat==1 && grids.row==0);
    grids.row=8;
    grids.navigate(0,1);
    assert(grids.row==10 && grids.dressChar==3);
    grids.navigate(1,0);
    assert(grids.row==10 && grids.dressChar==3);
    grids.navigate(0,-1);
    assert(grids.row==7 && grids.dressChar==3);
    grids.cycleDressChar(1);
    assert(grids.row==7 && grids.dressChar==4);

    // bpKeyNav changes lvl/lane only; bpSel.cast survives navigation and
    // reopening the pass until the explicit Triangle action changes it.
    Account pass{};
    pass.data.reset();
    pass.data.tier=12;
    pass.data.gold=1;
    pass.open(2);
    assert(pass.passCast==3);
    pass.passCast=4;
    pass.navigate(1,0);
    assert(pass.row==1 && pass.passCast==4);
    pass.navigate(0,1);
    assert(pass.page==3 && pass.passCast==4);
    pass.open(2);
    assert(pass.passCast==4);
    pass.back();
    assert(pass.page==0 && pass.passCast==4);
    pass.open(3);
    assert(pass.page==3 && pass.passCast==4);
    pass.open(2);
    assert(pass.page==2 && pass.passCast==4);
    pass.cyclePassCast(1);
    assert(pass.passCast==5);
    pass.navigate(-1,0);
    assert(pass.passCast==5);

    Profile matches;
    matches.reset();
    matches.finish(2,0,30,false);
    assert(matches.progress[0]==1 && matches.progress[3]==1);
    assert(matches.progress[6]==1 && matches.progress[7]==0);
    matches.finish(-1,0,30,true);
    assert(matches.progress[3]==2 && matches.progress[6]==1 && matches.progress[7]==1);
}
