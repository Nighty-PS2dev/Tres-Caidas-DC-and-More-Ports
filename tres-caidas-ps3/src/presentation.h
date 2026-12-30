#pragma once
#include "render.h"
#include <algorithm>
#include <cstdlib>

struct Subject {float x,z; bool out,eliminated;};
// runtime.F3. Eliminated spectators keep the wide view during play.
inline Camera frameRing(const Subject *players,int count,bool ending,float intro=-1){
    if(intro>=0)ending=false;
    float x=0,z=0,left=99,right=-99,back=99,front=-99;
    int n=0;
    bool wide=false;
    for(int i=0;i<count;i++){
        const Subject &p=players[i];
        if(p.out){wide|=p.eliminated;continue;}
        float a=clampf(p.x,-9,9),b=clampf(p.z,-9,9);
        x+=a;z+=b;n++;
        left=fminf(left,a);right=fmaxf(right,a);
        back=fminf(back,b);front=fmaxf(front,b);
    }
    if(n){x/=n;z/=n;}
    else {left=back=-4;right=front=4;}
    const float aspect=4.f/3;
    float span=fmaxf((right-left)/aspect,(front-back)*1.05f);
    if(wide)span=fmaxf(span,11);
    float h=ending?14:26.6f+fmaxf(0,span-9)*.45f;
    if(intro>=0)h=31-fminf(1,intro/2)*2;
    h*=powf(1.45f/aspect,.85f);
    float follow=ending?1:wide?.12f:.26f;
    V3 look=v3(x*follow,ending?2.1f:.2f,z*follow-(ending?0:.35f));
    float pitch=ending?.52f:.84f;
    V3 eye=v3(look.x*(ending?1:.9f),sinf(pitch)*h+(ending?1.5f:0),look.z+cosf(pitch)*h);
    return {eye,look,34.f*(float)M_PI/180};
}

// draw.qy, distance in cards. Shuffle excludes the chosen card.
struct Draw {
    float t,reveal,overshoot;
    int turns,order[7];
    bool active;
    void start(int stage,bool reduced){
        turns=18+rand()%5;
        overshoot=!reduced && rand()/(RAND_MAX+1.f)<.35f?.44f:0;
        reveal=overshoot?5.55f:5.1f;
        t=reduced?reveal-.02f:0;
        int n=0;
        for(int i=0;i<7;i++)if(i!=stage)order[n++]=i;
        for(int i=5;i>0;i--)std::swap(order[i],order[rand()%(i+1)]);
        for(int i=6;i>turns%7;i--)order[i]=order[i-1];
        order[turns%7]=stage;
        active=true;
    }
    float position(float time) const {
        if(time>=5){
            float u=clampf((time-5)/.55f,0,1),v=1-u;
            return turns+overshoot*(u<.5f?1-4*u*u*u:4*v*v*v);
        }
        float a=clampf((time-.3f)/.5f,0,1),b=clampf(time-.8f,0,.9f);
        float c=clampf((time-1.7f)/3.3f,0,1);
        return (turns+overshoot)/2.65f*(.25f*a*a+b+1.5f*(1-powf(1-c,2.2f)));
    }
    void skip(){
        if(t<reveal)t=reveal-.001f;
        else if(t>reveal+.35f && t<reveal+2.3f)t=reveal+2.299f;
    }
};
