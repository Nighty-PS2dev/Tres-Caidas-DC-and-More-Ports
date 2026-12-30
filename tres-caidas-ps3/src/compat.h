#pragma once
#include "fighter.h"
bool compat_init();
void compat_begin(int star);
int compat_draw(const Fighter &f,float ghost,float rim,V3 eye);
void compat_present(uint32_t *out,bool lobby);
