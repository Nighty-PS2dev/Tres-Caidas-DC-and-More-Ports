#pragma once
#include "fighter.h"
#include <rsx/rsx.h>
bool gpu_init(gcmContextData *context);
void gpu_begin(u32 target, bool lobby, u32 pixels);
int gpu_fighter(const Fighter &f, float ghost, float rim, V3 eye);
void gpu_ui(int star, u32 pixels, bool overlay);
