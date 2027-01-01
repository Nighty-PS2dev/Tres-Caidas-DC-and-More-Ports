#pragma once
#include "fighter.h"
#include <rsx/rsx.h>
extern unsigned gpu_draws,gpu_ui_lost;
unsigned gpu_dropped();
void gpu_reset_stage();
bool gpu_init(gcmContextData *context);
constexpr unsigned MB=1024*1024;
constexpr unsigned SceneBytes=8*MB, SkinBytes=3*MB, UiBytes=2*MB;
constexpr unsigned IndexOffset=SceneBytes+SkinBytes+UiBytes;
constexpr unsigned FrameBytes=IndexOffset+MB;
void gpu_scene(void *buffer,bool hybrid,int map,float time,float hype);
void gpu_transparent();
void gpu_effects();
void gpu_begin(u32 target, bool lobby,int star,int slot,u32 *pixels,u32 address);
int gpu_fighter(const Fighter &f, float ghost, float rim, V3 eye);
void gpu_ui(void *buffer,u32 address);
