#ifndef AUDIO_H
#define AUDIO_H

/* SFX del original (ZE): ids para audio_sfx() */
enum {
    A_JUMP = 0, A_DASH, A_HIT, A_SLAM, A_LAND, A_ROPE, A_CRACK, A_TILE,
    A_FALL, A_BELL, A_JOIN, A_TICK, A_CAE, A_BOOM, A_FANFARE
};

void audio_init(void);
void audio_shutdown(void);
/* autotest del secuenciador (0=OK); en host cubre todo el mixer */
int audio_selftest(void);
/* llamar cada frame: bombea el stream y avanza el secuenciador */
void audio_frame(void);
/* Tm(): musica del secuenciador on/off + tempo */
void audio_music(int on, float tempo);
/* py(n): intensidad del publico (0 menu .. 1 partida) */
void audio_crowd(float intensity);
/* SFX verbatim con pitch por luchador (idx) e intensidad (hit/land) */
void audio_sfx(int sfx, int idx, float intensity);
/* BUILD 75 (ajustes): interruptores de sonido/musica */
void audio_set_sfx(int on);
int audio_sfx_on(void);
int audio_music_on(void);

#endif
