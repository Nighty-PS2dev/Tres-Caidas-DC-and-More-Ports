#pragma once
#include "sight.h"
#include "skin_dma.h"
#include <string.h>

// Single PPU producer. Retired requests keep both DMA endpoints until ACK.
struct CellQueue {
    enum { Width=4, Chunk=64 };
    struct alignas(128) Slot {
        volatile unsigned ack[32];
        sight::Row input[Chunk];
        unsigned output[4096*4];
        unsigned ticket,first,count;
        bool busy,retired;
    } slot[Width];
    unsigned poses[2048],cursor,total,serial,late,completed,errors;
    bool active;
    const skin::Point *points;
    skin::Job projection;
    skin::Screen projected[32768];
    sight::Job job;
    const sight::Row *source;
    void retire(){
        for(auto &s:slot)if(s.busy)s.retired=true;
        active=false;
    }
    template<class Send> bool pump(Send send){
        bool running=false;
        for(unsigned i=0;i<Width;i++){
            Slot &s=slot[i];
            if(s.busy && s.ack[0]==s.ticket){
                __sync_synchronize();
                s.busy=false;
                if(s.retired)++late;
                else if(s.ack[1]!=(points?sizeof(projection)+32*s.count:sizeof(job)+144*s.count)){
                    ++errors;retire();return false;
                }else{
                    if(points)memcpy(projected+s.first,s.output,16*s.count);
                    else memcpy(poses+4*s.first,s.output,16*s.count);
                    ++completed;
                }
            }
            if(!s.busy && cursor<total && s.ack[0]){
                s.first=cursor;
                unsigned chunk=points?4096:Chunk;
                s.count=total-cursor>chunk?chunk:total-cursor;
                if(points){
                    // Bind positions are immutable for the lifetime of the service.
                    projection.source=unsigned((unsigned long long)(points+cursor));
                    projection.count=s.count;
                    memcpy(s.output,&projection,sizeof(projection));
                }else{
                    memcpy(s.input,source+cursor,128*s.count);
                    job.rows=s.count;
                    job.source=unsigned((unsigned long long)s.input);
                    memcpy(s.output,&job,sizeof(job));
                }
                serial+=4;
                if(!serial)serial=4;
                s.ticket=serial|(points?2:3);
                s.retired=false;
                s.ack[0]=0;
                __sync_synchronize();
                if(!send(i,s.ticket)){
                    ++errors;continue; // quarantine this lane
                }
                cursor+=s.count;
                s.busy=true;
            }
            running|=s.busy && !s.retired;
        }
        if(!running && cursor<total){retire();return false;}
        return true;
    }
    bool ready()const{
        for(auto &s:slot)if(s.busy && !s.retired)return false;
        return active && cursor==total;
    }
};
