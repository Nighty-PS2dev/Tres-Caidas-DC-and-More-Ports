/* Harness BUILD98 (PC, -DTC_PC sin Android): valida el flujo nuevo:
   titulo -> lobby -> AJUSTES -> pagina GRAFICOS (4:3/16:9, cielo) ->
   ESC con confirmacion -> reclamo P1 -> MODESEL -> carrera Acapulco
   (skybox+agua) -> ESC pausa -> salir al menu -> ESC -> salir.
   Plataforma falsa: reloj virtual, pad guionado, dumps PPM. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "dc/maple/controller.h"
#include "dc/maple.h"
#include "dc/sound/stream.h"
#include "dc/video.h"
#include "arch/timer.h"
#include "pc_internal.h"
extern int tc_game_main(int argc, char **argv);
extern int tc_get_mode(void);
static uint64_t vms = 1000000;
uint64_t timer_ms_gettime64(void) { vms += 11; return vms; } /* dt ~33ms/frame */
void vid_set_mode(int mode, int pm) { (void)mode; (void)pm; }
void snd_stream_init(void) {}
snd_stream_hnd_t snd_stream_alloc(snd_stream_cb_t cb, int ss) { (void)cb; (void)ss; return (snd_stream_hnd_t)1; }
int snd_stream_start(snd_stream_hnd_t h, int hz, int t) { (void)h; (void)hz; (void)t; return 0; }
int snd_stream_queue_go(snd_stream_hnd_t h) { (void)h; return 0; }
void snd_stream_poll(snd_stream_hnd_t h) { (void)h; }
void snd_stream_shutdown(void) {}
struct tc_maple_device { int id; };
static struct tc_maple_device dev;
static cont_state_t pad;
static int frame_no = 0;
static int quit_req = 0;
static int scr_x = -1, scr_y = -1;

static int click_frames[] = { 120, 260, 400, 580, 660, 780, 840, 920, 1000,
                              1060, 1120, 1440, 1620, 1760, 1900, 1980, -1 };
static int click_done[32];
extern float r_vw, r_ui_scale;   /* render.c */
static void script_mouse(int f) {
    /* BUILD 99: posiciones adaptadas al ancho panoramico vigente */
    float exf = r_vw / (r_ui_scale > 0.0f ? r_ui_scale : 1.0f) - 640.0f;
    int ex = exf > 0.0f ? (int)exf : 0;
    int exh = ex / 2;
    float card_w = (492.0f + (float)ex - 40.0f) / 3.0f;
    scr_x = -1; scr_y = -1;
    if (f >= 100 && f < 240) { scr_x = 320 + exh; scr_y = 240; }        /* titulo */
    else if (f >= 240 && f < 380) { scr_x = 400 + ex; scr_y = 22; }    /* engrane -> ajustes */
    else if (f >= 380 && f < 560) { scr_x = 319 + exh; scr_y = 85; }   /* tarjeta GRAFICOS */
    else if (f >= 560 && f < 760) { scr_x = 320 + exh; scr_y = 304; }  /* fila PANTALLA */
    else if (f >= 760 && f < 900) { scr_x = 320 + exh; scr_y = 258; }  /* fila CIELO */
    else if (f >= 900 && f < 1040) { scr_x = 320 + exh; scr_y = 304; } /* PANTALLA otra vez */
    else if (f >= 1040 && f < 1420) { scr_x = 320 + exh; scr_y = 258; }/* CIELO otra vez */
    else if (f >= 1420 && f < 1560) { scr_x = (int)(16.0f + card_w * 0.5f); scr_y = 420; }  /* tarjeta P1: reclamar */
    else if (f >= 1560 && f < 1700) { scr_x = 150; scr_y = 410; }      /* tarjeta vestidor: volver */
    else if (f >= 1700 && f < 1860) { scr_x = 560 + ex; scr_y = 420; } /* JUGAR */
    else if (f >= 1860) { scr_x = 609 + exh; scr_y = 200; }            /* columna CARRERAS */
}
void tc_mouse_get(int *x, int *y, int *down) { script_mouse(tc_frame_count()); *x = scr_x; *y = scr_y; *down = 0; }
int tc_mouse_take_click(void) {
    int f = tc_frame_count();
    for (int i = 0; click_frames[i] >= 0; i++)
        if (!click_done[i] && f >= click_frames[i]) { click_done[i] = 1; return 1; }
    return 0;
}
int tc_mouse_wheel(void) { return 0; }
maple_device_t *maple_enum_type(int index, int func) { (void)func; return index == 0 ? (maple_device_t *)&dev : NULL; }
static void script_pad(int f) {
    if (f == 1180 || f == 1260 || f == 1400) pad.buttons |= CONT_B;    /* volver/cerrar dialogo */
    if (f == 1320 || f == 2450 || f == 2540 || f == 2640 || f == 2840)
        pad.buttons |= CONT_C;                                         /* ESC */
    if (f == 2680 || f == 2720) pad.buttons |= CONT_DPAD_DOWN;         /* pausa: a "Salir" */
    if (f == 2060 || f == 2760 || f == 2920) pad.buttons |= CONT_A;    /* confirmar */
    if (f >= 2200 && f < 2400) pad.buttons |= CONT_A;                  /* acelera en carrera */
}
void *maple_dev_status(maple_device_t *d) {
    (void)d; memset(&pad, 0, sizeof(pad));
    script_pad(tc_frame_count());
    tc_mouse_augment(&pad);
    return &pad;
}
static void dump_ppm(const char *name, const uint32_t *fb) {
    int w = tc_raster_fb_w(), h = tc_raster_fb_h();
    FILE *f = fopen(name, "wb");
    if (!f) { printf("no se pudo escribir %s\n", name); return; }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; i++) { unsigned char rgb[3] = { (fb[i] >> 16) & 255, (fb[i] >> 8) & 255, fb[i] & 255 }; fwrite(rgb, 1, 3, f); }
    fclose(f); printf("volcado %s (%dx%d, frame %d)\n", name, w, h, frame_no); fflush(stdout);
}
void tc_platform_init(void *h, int show) { (void)h; (void)show; }
void tc_platform_set_video(int fbw, int fbh, int winw, int winh) {
    printf("[harness] set_video fb %dx%d ventana %dx%d\n", fbw, fbh, winw, winh);
    fflush(stdout);
}
void tc_request_quit(void) { quit_req = 1; }
static int last_mode = -1;
void tc_platform_present(const uint32_t *fb) {
    frame_no++;
    int m = tc_get_mode();
    if (m != last_mode) {
        printf("[harness] frame %d modo %d -> %d\n", frame_no, last_mode, m);
        fflush(stdout);
        last_mode = m;
    }
    if (frame_no == 80) dump_ppm("../tmpbuild/hpc_80.ppm", fb);
    if (frame_no == 700) dump_ppm("../tmpbuild/hpc_700.ppm", fb);
    if (frame_no == 1360) dump_ppm("../tmpbuild/hpc_1360.ppm", fb);
    if (frame_no == 2350) dump_ppm("../tmpbuild/hpc_2350.ppm", fb);
    if (frame_no == 2490) dump_ppm("../tmpbuild/hpc_2490.ppm", fb);
    if (frame_no == 2880) dump_ppm("../tmpbuild/hpc_2880.ppm", fb);
    if (quit_req) { printf("FIN harness PC OK (salida confirmada)\n"); exit(0); }
    if (frame_no > 3400) { printf("TIMEOUT harness (modo=%d quit_req=%d)\n", m, quit_req); exit(1); }
}
int main(void) { tc_platform_init(NULL, 0); tc_raster_init(); return tc_game_main(0, NULL); }
