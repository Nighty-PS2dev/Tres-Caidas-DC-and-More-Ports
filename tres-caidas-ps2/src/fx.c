#include "fx.h"
#include <string.h>
#include <stdlib.h>

static Fx fx[FX_MAX];

void fx_init(void) { memset(fx, 0, sizeof(fx)); }
void fx_clear(void) { memset(fx, 0, sizeof(fx)); }
void fx_burst(float x, float y, float z, int type, int n, int seed) { (void)x; (void)y; (void)z; (void)type; (void)n; (void)seed; }
void fx_ko_burst(float x, float y, float z, int seed) { (void)x; (void)y; (void)z; (void)seed; }
void fx_splat(float x, float y, float z, float nx, float nz, uint32_t rgb, float power, int seed) { (void)x; (void)y; (void)z; (void)nx; (void)nz; (void)rgb; (void)power; (void)seed; }
void fx_confetti(void) { }
void fx_update(float dt) { (void)dt; }
int fx_draw(float camx, float camy, float camz) { (void)camx; (void)camy; (void)camz; return 0; }