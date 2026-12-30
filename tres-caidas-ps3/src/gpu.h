#pragma once
#include "fighter.h"
#include <rsx/rsx.h>
extern unsigned gpu_draws;
void gpu_reset_stage();
bool gpu_init(gcmContextData *context);
void gpu_begin(u32 target, bool lobby,int star,int slot,u32 *pixels,u32 address);
int gpu_fighter(const Fighter &f, float ghost, float rim, V3 eye);
void gpu_ui(void *buffer,u32 address);
