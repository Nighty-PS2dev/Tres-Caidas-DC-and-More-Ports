/* Entrada PC: el mismo main del juego con plataforma Win32. */
#include <windows.h>
#include "pc_internal.h"

extern int tc_game_main(int argc, char **argv);

int WINAPI WinMain(HINSTANCE hinst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd;
    tc_platform_init(hinst, show);
    tc_raster_init();
    return tc_game_main(0, NULL);
}
