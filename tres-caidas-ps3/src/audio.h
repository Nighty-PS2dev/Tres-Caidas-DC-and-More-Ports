#ifndef AUDIO_H
#define AUDIO_H

/* SFX del original (ZE): ids para audio_sfx() */
enum {
    A_JUMP = 0, A_DASH, A_HIT, A_SLAM, A_LAND, A_ROPE, A_CRACK, A_TILE,
    A_FALL, A_BELL, A_JOIN, A_TICK, A_CAE, A_BOOM, A_FANFARE, A_CARD, A_CHAIR, A_TOCK, A_ROAR, A_THROW, A_WIND, A_CLOCK
};

void audio_effects(bool enabled);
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

#endif
