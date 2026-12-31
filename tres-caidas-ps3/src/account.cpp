#include "account.h"
#include "fighter.h"
#include "canvas.h"
#include <cstdio>
#include <algorithm>

static const int stock[] = {17, 2, 3, 4, 5, 6, 7, 8, 13, 14, 15, 16};
static const int rows[] = {0, 12, 12, 12, 8, 2};
static const char *const tabs[] = {"", "TIENDA", "PASE LIBRE", "PASE ORO", "MISIONES", "SUBIR NIVEL"};
static const char *const tasks[] = {
    "JUGAR UNA LUCHA",  "VISITAR EL PASE",         "EQUIPAR TITULO O MARCO", "JUGAR TRES LUCHAS",
    "RECLAMAR PREMIOS", "EQUIPAR TRAJE O FESTEJO", "GANAR UNA LUCHA",        "LUCHAR EN EL PANTEON"};
int Account::badge() const {
    int total=0;
    for(int j=0;j<data.tier;j++)for(int lane=0;lane<=(data.gold?1:0);lane++)
        total+=!(data.claimed[lane]&(1u<<j));
    for(int q=0;q<8;q++)
        total+=!(data.done&(1u<<q)) && data.progress[q]>=goals[q];
    return total;
}
// battlePassView.bpKeyNav. Shoulder buttons switch sections independently.
void Account::navigate(int dx,int dy){
    if(modal)return;
    if(page==2 || page==3){
        collected=0;
        row=std::max(0,std::min(11,row+dx));
        if(dy)page=dy<0?2:3;
    }else move(dx,dy);
}
int Account::preview() const {
    return page==1?stock[row]:-1;
}
void Account::open(int section) {
    page = section;
    row = collected = 0;
    modal = false;
    available = data.collect(false);
    if (page == 2)
        data.bump(1);
}
bool Account::collect() {
    if (modal || (page != 2 && page != 3))
        return false;
    collected = data.collect(true);
    available = 0;
    if (collected){art::celebrate();save();}
    return collected != 0;
}
void Account::move(int tab, int delta) {
    if (modal)
        return;
    collected = 0;
    if (tab) {
        page = 1 + (page - 1 + tab + 5) % 5;
        row = 0;
    }
    row = (row + delta + rows[page]) % rows[page];
    if (page == 2)
        data.bump(1);
}
bool Account::accept() {
    bool changed = false;
    if (page == 1)
        changed = data.buy(stock[row]);
    if (page == 2 || page == 3)
        changed = data.claim((page - 2) * 12 + row);
    if (page == 4) {
        // battlePassView exposes a +1 action for unfinished demo quests.
        if(data.progress[row]<goals[row] && !(data.done & (1u<<row))){
            data.bump(row);
            changed=true;
        }else changed=data.mission(row);
    }
    collected = 0;
    if (page == 5 && !row)
        changed = data.upgrade(false);
    if (page == 5 && row && !data.gold) {
        if (!modal) {
            modal = true;
            return false;
        }
        changed = data.coins < 500 ? data.tryGold() : data.upgrade(true);
        modal = false;
    }
    if (changed) {
        art::celebrate();
        available = data.collect(false);
        save();
    }
    return changed;
}
static const char *itemName(int item){
    return item==17?"PAQUETE FERIA":item<11?SKIN_NAMES[item]:FEST_NAMES[item-11];
}
void Account::draw(int ch) const {
    using namespace art;
    char buf[120];
    if(!page){
        int crowns=0;
        for(int n:data.crowns)crowns+=n;
        label(12,10,88,"LOBBY",white,Slab);
        const char *keys[]={"START","X","L1","[]","TR","R1"};
        for(int i=0;i<6;i++){
            int x=118+i*57;
            card(x,4,53,32,i==0?pink:i==4?UI_TI:sky);
            image(navBase+i,x+4,11,18,18);
            label(x+24,9,24,keys[i]);
        }
        int pending=badge();
        if(pending){
            snprintf(buf,sizeof(buf),"%d",pending);
            card(379,0,27,24,ink,true);
            label(380,1,25,buf,yellow);
        }
        for(int i=0;i<2;i++){
            int x=468+80*i;
            image(navBase+6+i,x,10,21,21);
            if(i)label(x,9,21,"F",white,Slab);
            snprintf(buf,sizeof(buf),"%d",i?data.coins:crowns);
            label(x+24,10,49,buf);
        }
        int need=100+data.level*50;
        card(13,130,144,31,ink);
        ui_bar(68,137,82,17,float(data.xp)/need,pink,ink);
        snprintf(buf,sizeof(buf),"Nv. %d",data.level);
        label(19,135,45,buf,yellow,Slab);
        snprintf(buf,sizeof(buf),"%d / %d",data.xp,need);
        label(70,134,78,buf);
        card(13,168,144,30,UI_RO);
        snprintf(buf,sizeof(buf),"T1   Nv. %d   %d/300",data.tier,data.passXP);
        label(19,172,132,buf);
        if(pending){
            snprintf(buf,sizeof(buf),"%d",pending);
            card(139,160,29,26,ink,true);
            label(140,161,27,buf,yellow);
        }
        if(data.title || data.frame){
            card(13,208,144,36,data.frame==4?pink:data.frame==8?UI_TI:ink);
            label(20,214,130,data.title?prizeName[data.title]:FIGHTER_NAMES[ch]);
        }
    }else{
        if(page!=1){
            ui_quad(0,0,640,480,0xff221032);
            for(int i=0;i<3;i++)image(iconBase+2,i*250,0,250,22);
        }
        card(12,24,616,50,ink);
        image(navBase+(page==1?3:4),24,34,30,30);
        label(64,28,302,page==1?"TIENDA  /  FERIA":"PASE DE BATALLA   /   T1",yellow,Display,false);
        image(navBase+7,494,36,24,24);
        snprintf(buf,sizeof(buf),"%d FICHAS",data.coins);
        label(520,37,95,buf);
        if(page==1){
            int item=preview();
            card(292,84,336,340,ink);
            for(int j=0;j<12;j++){
                int x=303+78*(j%4),y=96+79*(j/4),id=stock[j];
                card(x,y,72,72,j==row?pink:data.owned(id)?UI_RO:0xff512b6a,j==row);
                image(thumb[id],x+5,y+4,62,43);
                if(data.owned(id))snprintf(buf,sizeof(buf),"TUYO");
                else snprintf(buf,sizeof(buf),"%d",data.price(id));
                label(x+4,y+45,64,buf,yellow);
            }
            image(tall[item],303,333,104,82);
            label(414,333,202,itemName(item),yellow,Slab);
            snprintf(buf,sizeof(buf),"%d FICHAS",data.price(item));
            label(414,359,202,item==17?"Alebrije + Sarape + Trompo":buf);
            label(414,388,202,data.owned(item)?"TUYO":data.coins<data.price(item)?"FALTAN FICHAS":"X   COMPRAR",yellow);
            card(14,370,265,52,UI_RO);
            label(22,375,248,FIGHTER_NAMES[ch],white,Slab);
            label(22,395,248,"L1 / R1    Cambiar modelo");
        }else{
            snprintf(buf,sizeof(buf),"< %s >     NV %d   %d / 300 XP",tabs[page],data.tier,data.passXP);
            label(20,82,600,buf,yellow,Slab);
            ui_bar(34,109,572,8,data.passXP/300.f,pink,UI_BOR_DIM);
            if(page<=3){
                int start=row/6*6,idx=(page-2)*12+row;
                for(int lane=0;lane<2;lane++)for(int j=start;j<start+6;j++){
                    int i=lane*12+j,x=19+(j-start)*101,y=128+lane*101;
                    bool focus=i==idx,got=data.claimed[lane]&(1u<<j);
                    card(x,y,94,92,focus?pink:lane?0xff94511e:UI_RO,focus);
                    image(prizeArt[i],x+6,y+5,82,56);

                    snprintf(buf,sizeof(buf),"%02d  %s",j+1,got?"TUYO":j>=data.tier?"CERRADO":lane&&!data.gold?"ORO":"LISTO");
                    label(x+7,y+63,80,buf);
                }
                label(28,332,580,prizeName[idx],yellow,Slab);
                paragraph(33,356,574,description[idx]);
                if(collected)snprintf(buf,sizeof(buf),"RECOMPENSAS COBRADAS   +%d",collected);
                else snprintf(buf,sizeof(buf),"[] COBRAR TODO (%d)    %d / 12",available,row+1);
            }else if(page==4){
                int done=0,ready=0,xp=0;
                for(int i=0;i<8;i++){
                    int x=20+305*(i/4),y=126+i%4*67;
                    bool got=data.done&(1u<<i);
                    if(got)done++;
                    else{xp+=prizes[i];ready+=data.progress[i]>=goals[i];}
                    card(x,y,292,60,i==row?pink:got?UI_RO:ink,i==row);
                    image(navBase+2,x+9,y+14,28,28);
                    label(x+46,y+5,233,tasks[i],white,Body,false);
                    snprintf(buf,sizeof(buf),"%d / %d    +%d XP",data.progress[i],goals[i],prizes[i]);
                    label(x+46,y+26,222,got?"COBRADA":buf,yellow,Body,false);
                    ui_bar(x+46,y+48,228,5,float(data.progress[i])/goals[i],yellow,ink);
                }
                snprintf(buf,sizeof(buf),"%d/8 HECHAS   %d LISTAS   +%d XP",done,ready,xp);
            }else{
                for(int i=0;i<2;i++){
                    int x=27+i*300;
                    card(x,131,280,254,row==i?pink:UI_RO,row==i);
                    image(i?prizeArt[23]:iconBase,x+38,151,204,139);
                    label(x+15,301,250,i?"PASE ORO":"SUBIR UN NIVEL",white,Slab);
                    label(x+15,336,250,i?(data.gold?"ACTIVO":"500 FICHAS"):(data.tier==12?"MÁXIMO":"120 FICHAS"),yellow);
                }
                snprintf(buf,sizeof(buf),"NV %d    %d XP    %d CORONAS",data.level,data.xp,data.crowns[ch]);
                if(!row && data.coins<120 && data.tier<12)snprintf(buf,sizeof(buf),"FALTAN %d FICHAS",120-data.coins);
            }
            label(20,402,600,buf,yellow);
        }
        const char *action="ACEPTAR";
        if(page==4)action=data.done&(1u<<row)?"HECHO":data.progress[row]>=goals[row]?"RECLAMAR":"+1 PROGRESO";
        if(page<=3 && page>=2){
            int i=(page-2)*12+row;
            action=!(data.claimed[page-2]&(1u<<row))?"RECLAMAR":
                (i==1||i==6||i==4||i==8)?(data.title==i||data.frame==i?"QUITAR":"EQUIPAR"):"TUYO";
        }
        card(12,433,616,36,ink);
        snprintf(buf,sizeof(buf),"<> SECCIÓN     ARRIBA / ABAJO     X %s     O VOLVER",action);
        if(page==2||page==3)
            snprintf(buf,sizeof(buf),"L1 / R1   SECCIÓN     CRUCETA   PREMIO     X %s     O VOLVER",action);
        label(24,439,592,buf);
    }
    if(modal){
        ui_quad(0,0,640,480,0xb01d0b1f);
        card(60,79,520,319,ink,true);
        label(83,96,474,"PASE ORO   /   TEMPORADA 1",yellow,Display);
        const int ids[]={18,22,23};
        for(int i=0;i<3;i++){
            image(prizeArt[ids[i]],86+i*160,146,143,99);
            label(86+i*160,245,143,prizeName[ids[i]]);
        }
        bool demo=data.coins<500;
        snprintf(buf,sizeof(buf),demo?"FALTAN %d FICHAS":"SALDO TRAS COMPRA   %d",demo?500-data.coins:data.coins-500);
        label(85,281,470,buf);
        label(85,315,470,demo?"X ACTIVAR PRUEBA GRATIS":"X ACTIVAR POR 500 FICHAS",yellow,Slab);
        label(85,352,470,"O CANCELAR");
    }
    confetti();
    if(failed)label(100,1,440,"ERROR AL GUARDAR EL PERFIL",UI_AT);
}
