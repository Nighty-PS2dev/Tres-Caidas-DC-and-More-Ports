// Included by main.cpp after the session state declarations.
#pragma once
#include "canvas.h"
namespace screens {
using namespace art;
static void lobby(const int *display,int focus){
    const Profile &p=account.data;
    char text[56];
    for(int i=0;i<6;i++){
        int x=12+45*(i%3),y=376+44*(i/3);
        card(x,y,41,40,0xff000000|FIGHTER_MAIN[i],i==display[focus]);
        image(portrait(i,p.skin[i]),x+3,y+3,35,34);
    }
    bool ready=false;
    for(int i=0;i<3;i++){
        int ch=display[i],x=152+111*i,c=slots[i].claimed;
        ready|=c>=0;
        card(x,369,104,61,c<0?ink:UI_RO,i==focus);
        snprintf(text,sizeof(text),c<0?"Jugador %d":"Mando %d",1+(c<0?i:c));
        label(x+5,376,94,text,i==focus?yellow:white);
        label(x+5,398,94,c<0?"Entra con X":FIGHTER_NAMES[ch],white,Slab);
        for(int j=0;j<3;j++)if(ctrls[j].connected && ctrls[j].cur==i){
            snprintf(text,sizeof(text),"J%d",j+1);
            card(x+34*j,338,31,28,pink);
            label(x+34*j,342,31,text);
        }
    }
    card(493,377,134,70,ready?pink:ink,ready);
    label(498,382,124,ready?"START":"Elige luchador");
    label(498,401,124,"¡JUGAR!",ready?white:UI_DIM,Display);
    label(149,441,334,"X  Vestidor     O  Salir     []  Tienda     TR  Pase");
}
static void editor(int s){
    const Slot &v=slots[s];
    card(303,13,324,452,ink);
    label(316,25,297,"VESTIDOR",yellow,Display);
    for(int i=0;i<6;i++){
        int x=315+100*(i%3),y=72+i/3*97;
        bool taken=ch_taken_by_other(i,s),active=i==v.ch;
        card(x,y,94,90,active?pink:UI_RO,active);
        image(portrait(i,active?v.skin:account.data.skin[i]),x+15,y+4,64,60);
        label(x+6,y+63,82,taken?"OCUPADO":FIGHTER_NAMES[i]);
    }
    for(int i=0;i<2;i++){
        int y=271+i*63,id=i?11+v.fest:v.skin;
        card(315,y,294,55,account.data.owned(id)?UI_RO:0xff623369);
        image(thumb[id]<0?portrait(v.ch,v.skin):thumb[id],321,y+4,54,46);
        label(380,y+5,221,i?"[] / TR    FESTEJO":"O    TRAJE",yellow);
        label(380,y+27,221,i?FEST_NAMES[v.fest]:SKIN_NAMES[v.skin],white,Slab);
    }
    bool owned=account.data.owned(v.skin)&&account.data.owned(11+v.fest);
    label(314,402,296,owned?"X   LISTO":"VISTA PREVIA   /   BLOQUEADO",yellow,Slab);
    label(314,429,296,"Cruceta   Cambiar     START   Cancelar");
    card(12,373,277,77,ink);
    label(20,380,260,FIGHTER_NAMES[v.ch],yellow,Display);
    label(20,420,260,FIGHTER_NICKS[v.ch]);
}
static void modes(){
    char text[64];
    card(12,15,616,446,ink);
    label(22,25,282,"MODO DE JUEGO",yellow,Display);
    label(321,25,290,"L1   ESCENARIO   R1",yellow,Display);
    for(int i=0;i<6;i++){
        int y=77+43*i;
        card(24,y,280,36,ms_row==i?pink:UI_RO,ms_row==i);
        label(32,y+7,127,i<5?GM_NAMES[i]:"RIVAL",white,Body,false);
        if(i==5)snprintf(text,sizeof(text),"%s",mode_vs_ai?"2 CPU":"LOCALES");
        else if(GM_NOPTS[i])snprintf(text,sizeof(text),"< %d %s >",GM_OPTS[i][gm_opt[i]],GM_UNITS[i]);
        else snprintf(text,sizeof(text),"%s",GM_UNITS[i]);
        label(165,y+7,132,text,yellow);
    }
    image(mapBase+stageIndex,319,79,292,164,false);
    label(319,251,292,stageNames[stageIndex],yellow,Slab);
    paragraph(321,279,287,rules[stageIndex]);
    for(int i=0;i<7;i++){
        int x=320+42*i;
        image(mapBase+i,x,350,38,25,false);
        if(i==stageIndex)ui_quad(x,377,x+38,381,yellow);
    }
    for(int i=0;i<3;i++)label(25,337+20*i,276,GM_DESC[ms_row<5?ms_row:gm_mode][i],white,Light);
    int joined=0;
    for(const Slot &v:slots)joined+=v.claimed>=0;
    label(24,415,592,!mode_vs_ai&&joined<2?"Se necesitan dos mandos unidos":"X   JUGAR      TR   SORTEO      O   VOLVER",yellow,Slab);
}
static void roulette(const Draw &d){
    float k=d.t-d.reveal,pos=d.position(d.t);
    int n=int(pos+.5f);
    ui_quad(0,0,640,480,0xff441847);
    for(int j=0;j<3;j++)image(iconBase+2,j*250,0,250,22);
    label(30,22,580,"SORTEO DEL RING",yellow,Display);
    if(k<.4f && !d.direct){

        for(int i=n-2;i<=n+2;i++){
            float delta=i-pos;
            int x=int(320+d.stripOffset(delta));
            card(x-108,158,216,164,ink);
            photograph(d.order[(i+7)%7],x-105,162,210,157,0,640);
        }
    }
    if(k>=0){
        label(12,420,616,rules[stageIndex]);
        label(20,448,600,GM_NAMES[gm_mode],yellow,Slab);
    }else label(30,422,580,"X   SALTAR     O   VOLVER");
    float scale=d.scale();
    int w=int(640*.667f*scale+.5f),h=int(480*.667f*scale+.5f),x=320-w/2,y=240-h/2;
    card(x-5,y-5,w+10,h+10,ink,k>=0);
    for(int i=n-1;i<=n+1;i++){
        float delta=i-pos;
        if(fabsf(delta)>.67f)continue;
        int offset=int(roundf(d.slide(delta)*w));
        photograph(d.order[(i+7)%7],x+offset,y,w,h,x,x+w);
    }
    if(k>=0 && k<2.3f){
        card(161,353,318,45,pink);
        label(168,355,304,stageNames[stageIndex],white,Display);
    }
}
static void results(){
    char text[100];
    card(30,246,580,181,ink,true);
    if(winner>=0){
        snprintf(text,sizeof(text),"¡GANA %s!   %s",FIGHTER_NAMES[plys[winner].ch],FIGHTER_GRITOS[plys[winner].ch]);
    }else snprintf(text,sizeof(text),"EMPATE");
    label(47,250,546,text,yellow,Display);
    label(43,294,550,"Luchador                 Tumbados         Topes         Planchas        Jitomates");
    for(int i=0;i<nply;i++){
        const Ply &p=plys[i];
        int y=318+i*25;
        image(portrait(p.ch,p.f->skin),53,y,22,22);
        label(80,y,120,FIGHTER_NAMES[p.ch],i==winner?yellow:white,Body,false);
        int stats[]={p.kos,p.topes+p.sim.topes,p.slams+p.sim.planchas,p.throws+p.sim.jitomates};
        for(int j=0;j<4;j++){
            snprintf(text,sizeof(text),"%d",stats[j]);
            label(218+j*92,y,76,text);
        }
    }
    label(46,399,545,"START   Volver al lobby",yellow);
}

static void hud(bool swap){
    char text[100];
    card(484,10,144,42,ink);
    if(gm_mode==GM_TIEMPO || gm_mode==GM_INFINITO){
        int t=std::max(0,int(ceilf(match_clock-.000001f)));
        snprintf(text,sizeof(text),"%d:%02d",t/60,t%60);
        label(491,11,130,text,yellow,Display);
        if(golden_point)label(487,55,138,"PUNTO DE ORO",yellow,Slab);
    }else label(490,20,132,GM_NAMES[gm_mode],yellow,Slab);
    for(int i=0;i<nply;i++){
        const Ply &p=plys[i];
        int x=12+i*150;
        card(x,10,142,65,p.elim?ink:UI_RO,belt_holder==i);
        image(portrait(p.ch,p.f->skin),x+4,14,44,44);
        snprintf(text,sizeof(text),"%s %d",p.ctrl<0?"CPU":"J",i+1);
        label(x+46,14,90,text,p.elim?UI_DIM:yellow);
        label(x+47,34,88,FIGHTER_NAMES[p.ch],white,Slab);
        if(gm_mode==GM_RONDAS || gm_mode==GM_VIDAS){
            int n=gm_mode==GM_RONDAS?p.wins:p.lives;
            int step=126/gm_goal();
            for(int j=0;j<gm_goal();j++)
                ui_quad(x+8+j*step,59,x+5+(j+1)*step,68,j<n?yellow:ink);
        }else if(gm_mode==GM_CINTURON){
            ui_bar(x+7,59,128,9,p.pts/gm_goal(),yellow,ink);
            if(belt_holder==i)image(navBase+6,x+3,5,22,22);
        }else{
            snprintf(text,sizeof(text),"%+d",int(p.pts));
            label(x+6,48,39,text,yellow);
        }
    }
    if(winner!=-1){
        if(banner_t>.8f)results();
        return;
    }
    card(82,429,476,35,ink);
    snprintf(text,sizeof(text),"%c   Salto / Plancha       %c   Tope       START   %s",
             swap?'O':'X',swap?'X':'O',gm_mode==GM_INFINITO?"Pausa":"Lobby");
    label(96,435,448,text);
    if(round_over_t>0){
        card(140,324,360,68,pink,true);
        snprintf(text,sizeof(text),"RONDA PARA J%d",round_winner+1);
        label(151,325,338,text,white,Display);
        snprintf(text,sizeof(text),"%d de %d rondas",plys[round_winner].wins,gm_goal());
        label(151,365,338,text,yellow);
    }
    if(paused_inf){
        card(137,166,366,141,ink,true);
        label(147,179,346,"PAUSA",yellow,Display);
        label(147,228,346,"X   Terminar lucha",white,Slab);
        label(147,265,346,"O / START   Seguir");
    }
}
}
