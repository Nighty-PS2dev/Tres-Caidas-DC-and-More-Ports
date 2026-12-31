#pragma once
#include "world.h"
enum { GM_RONDAS, GM_TIEMPO, GM_VIDAS, GM_CINTURON, GM_INFINITO };

// One instance per fixed step. Preserve HT order even if the last fighter
// crosses LT later in the same rotation. Events use Rt's a,b,x,y,z,v.
struct FallStep {
    enum Kind { Out,Back,Win,Belt };
    struct Event { Kind kind; int a,b; float x,y,z; int value; };
    Event events[10];
    int used=0,won=-1;
    void emit(Kind kind,int a,int b,const Sim &s,int value=0){
        events[used++]={kind,a,b,s.x,kind==Back?0:s.y,s.z,value};
    }
    static void restore(Tiles &ring){
        for(int k=0;k<ring.count;k++)if(ring.tiles[k].state==T_LS){
            ring.tiles[k].state=T_XI;
            ring.tiles_left++;
        }
    }
    void back(int i,Tiles &ring,Sim *all,int count){
        respawnFighter(ring,all[i],all,count);
        emit(Back,i,-1,all[i]);
    }
    void finish(int i,int last,Tiles &ring,Sim *all,int count){
        restore(ring);
        won=i;
        if(all[i].out)back(i,ring,all,count);
        emit(Win,i,last,all[i]);
    }
    template<class Player>
    void fall(int i,int mode,bool golden,int &alive,int &holder,Tiles &ring,
              Sim *all,Player *players,int count){
        Sim &s=all[i];
        if(won==i)return back(i,ring,all,count);
        if(won>=0)return emit(Out,i,-1,s);
        int attacker=s.lastHit;
        if(attacker>=0)players[attacker].kos++;
        if(mode==GM_RONDAS){
            emit(Out,i,attacker,s,--alive);
            if(alive==1)for(int j=0;j<count;j++)if(!all[j].out){
                players[j].wins++;
                finish(j,i,ring,all,count);
                break;
            }
            return;
        }
        if(mode==GM_TIEMPO || mode==GM_INFINITO){
            if(attacker>=0)players[attacker].pts++;
            else players[i].pts--;
        }
        if(mode==GM_VIDAS && --players[i].lives==0)alive--;
        if(holder==i){
            holder=attacker>=0 && !all[attacker].out?attacker:-1;
            if(holder>=0)emit(Belt,holder,i,all[holder],1);
        }
        emit(Out,i,attacker,s,2);
        if(mode==GM_VIDAS && alive==1){
            for(int j=0;j<count;j++)if(players[j].lives>0)return finish(j,-1,ring,all,count);
        }
        if(golden){
            int best=0,ties=1;
            for(int j=1;j<count;j++){
                if(players[j].pts>players[best].pts){best=j;ties=1;}
                else if(players[j].pts==players[best].pts)ties++;
            }
            if(ties==1)finish(best,-1,ring,all,count);
        }
    }
};
