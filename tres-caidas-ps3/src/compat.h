#pragma once
#include "fighter.h"
extern void (*lobbyLayer)(uint32_t *);
extern unsigned lobbyRevision,lobbyBase;
extern uint32_t safePaper[912*684];
void preparePaper(int star);
bool compat_init();
void compat_begin(int star);
int compat_draw(const Fighter &f,float ghost,float rim,V3 eye);
void compat_safe(uint32_t *out,bool lobby,const bool *dirty=nullptr);
void compat_shutdown();

bool compat_prepare_fighter(const Fighter &f,V3 eye);
int compat_commit_fighter();
int compat_trio(const Fighter &,const Fighter &,const Fighter &,int,V3);

void scale_start();
void scale_stop();
const char *scale_status();
void scale_report(char*,unsigned);
void scale_work(char*,unsigned);
bool scale_submit(bool lobby);
bool scale_finish(uint32_t *out);
