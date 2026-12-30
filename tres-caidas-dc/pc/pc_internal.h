/* Plataforma PC: servicios compartidos entre pc_main/platform/raster. */
#pragma once
#include <stdint.h>
#include "dc/maple/controller.h"

void tc_platform_init(void *hinst, int show);
void tc_platform_present(const uint32_t *fb);
int tc_frame_count(void);
void tc_raster_init(void);
const uint32_t *tc_framebuffer(void);
void tc_raster_set_fb(uint32_t *ext);   /* dibujar directo en un buffer externo (el DIB de la ventana) */
void tc_raster_set_size(int w, int h);   /* BUILD 98: framebuffer panoramico (default 640x480) */
int tc_raster_fb_w(void);
int tc_raster_fb_h(void);
/* BUILD 98: la grafica pide cambiar el tamano del fb y la ventana */
void tc_platform_set_video(int fbw, int fbh, int winw, int winh);
void tc_request_quit(void);              /* salir del juego (confirmado) */

/* Mouse (lo implementa la plataforma; el harness de pruebas da una version falsa).
   Coordenadas en el espacio del juego 640x480; x<0 si no hay mouse todavia. */
void tc_mouse_get(int *x, int *y, int *down);
int tc_mouse_take_click(void);  /* 1 una sola vez por cada botonada (consumo) */
int tc_mouse_wheel(void);       /* notches acumulados (consumo): +1 rueda arriba del juego */

/* El juego agrega el mouse como botones virtuales (definido en main.c, solo TC_PC). */
void tc_mouse_augment(cont_state_t *st);
