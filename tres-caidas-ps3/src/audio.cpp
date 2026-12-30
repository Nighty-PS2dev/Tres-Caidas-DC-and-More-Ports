/*
 * AUDIO — port del sistema procedural del original (WebAudio hi()/Qt/Yn
 * y el secuenciador QE/Tm). Todo se sintetiza en SH4 y sale por un
 * stream PCM 22050 Hz mono a AICA (snd_stream de KOS).
 *
 *   - MUSICA: secuenciador de 8 compases x 8 pasos verbatim: percusion
 *     (bandpass noise + sub), bajo triangle jE[], acordes square JE[],
 *     melodía sawtooth KE[] (+12 en la 3a repeticion), swing .94/1.06.
 *   - SFX verbatim: jump/dash/hit/slam/land/rope/crack/tile/bell/
 *     fanfare/join/tick/cae/boom/fall — con el pitch ba[] por luchador.
 *   - AMBIENTE: cama de ruido bandpass 520 Hz (el publico), mas fuerte
 *     en partida (py(n) del original).
 *
 * En host (test/dump) todo es no-op.
 */
#include "audio.h"
#include <stdint.h>

#if defined(__PS3__)
#include <audio/audio.h>
#include "ps3_audio_block.hpp"
#define AU_ON 1
#else
#define AU_ON 0
#endif
typedef void *snd_stream_hnd_t;

#include <math.h>
#include <string.h>
#include <stdlib.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define AU_HZ 22050
#define AU_MAXV 48

/* ---- voz Qt: osc con rampa exponencial de freq y decay exponencial ---- */
typedef struct {
    int on;
    int type;           /* 0 sine, 1 square, 2 triangle, 3 sawtooth, 4 noise */
    float f0, f1;       /* Hz */
    float t, dur;       /* segundos transcurridos / total */
    float gain;
    float flt_f0, flt_f1, flt_q;  /* para noise (bandpass) */
    /* estado */
    float ph;
    float bp_l, bp_b;   /* state-variable filter */
    float det;          /* segunda voz detune (par de osciladores) */
} AuV;
static AuV V[AU_MAXV];

static float bed_t;              /* fase del publico */
static float bed_l, bed_b;       /* SVF del publico */
static float bed_gain = 0.03f;   /* py(n) */
static bool effects=true;
void audio_effects(bool enabled){effects=enabled;}
static int music_on = 1;
static float bpm = 98.0f;

/* ---- tablas del secuenciador (verbatim del bundle) ---- */
static const float BA[6] = { 1.22f, 0.84f, 1.0f, 1.32f, 0.72f, 1.5f };
static const int JE[8][3] = {
    { 57, 60, 64 }, { 57, 60, 64 }, { 62, 65, 69 }, { 57, 60, 64 },
    { 64, 68, 71 }, { 64, 68, 71 }, { 57, 60, 64 }, { 56, 59, 64 }
};
static const int JE_BASS[8] = { 45, 45, 38, 45, 40, 40, 45, 40 };
static const int KE[8][8] = {
    { 76, 0, 0, 74, 0, 72, 0, 71 },
    { 72, 0, 69, 0, 0, 0, 64, 0 },
    { 74, 0, 0, 77, 0, 76, 0, 74 },
    { 76, 0, 72, 0, 0, 0, 0, 0 },
    { 71, 0, 0, 74, 0, 72, 0, 71 },
    { 68, 0, 71, 0, 76, 0, 0, 0 },
    { 72, 0, 0, 71, 0, 69, 0, 72 },
    { 71, 0, 68, 0, 64, 0, 0, 0 }
};

/* midi -> Hz (Zi con hy=0) */
static float midi(int n) { return 440.0f * powf(2.0f, (n - 69) / 12.0f); }

/* oscillator per sample (phase accumulator) */
static inline float osc(AuV *v, float f) {
    v->ph += f / (float)AU_HZ;
    if (v->ph >= 1.0f) v->ph -= 1.0f;
    float p = v->ph;
    switch (v->type) {
    case 0: return sinf(p * 2.0f * (float)M_PI);
    case 1: return p < 0.5f ? 1.0f : -1.0f;
    case 2: return 4.0f * (p < 0.25f ? p : (p < 0.75f ? 0.5f - p : p - 1.0f));
    default: return 2.0f * p - 1.0f;    /* sawtooth */
    }
}

/* envelope del original: attack linear .004, decay exponencial a 1e-4 */
static inline float env(AuV *v) {
    if (v->t < 0.004f) return v->gain * (v->t / 0.004f);
    float k = (v->t - 0.004f) / (v->dur > 0.004f ? v->dur : 0.004f);
    if (k > 1.0f) k = 1.0f;
    return v->gain * powf(1e-4f / (v->gain > 1e-4f ? v->gain : 1e-4f), k);
}

static AuV *voice_new(int type, float f0, float f1, float dur, float gain) {
    for (int i = 0; i < AU_MAXV; i++) {
        AuV *v = &V[i];
        if (v->on) continue;
        memset(v, 0, sizeof(AuV));
        v->on = 1;
        v->type = type;
        v->f0 = f0; v->f1 = f1;
        v->t = 0; v->dur = dur > 0.01f ? dur : 0.01f;
        v->gain = gain;
        return v;
    }
    return 0;
}

/* Qt(): oscilador (con par de detune opcional) */
static void qt(int type, float f0, float f1, float dur, float gain, float det) {
    AuV *v = voice_new(type, f0, f1, dur, gain);
    if (v) v->det = det;
}

/* Yn(): ruido filtrado (bandpass/lowpass/highpass por Q y tipo) */
static void nzv(int mode, float f0, float f1, float q, float dur, float gain) {
    AuV *v = voice_new(4, f0, f1, dur, gain);
    if (!v) return;
    v->flt_f0 = f0; v->flt_f1 = f1; v->flt_q = q;
    /* mode: 0 bandpass, 1 lowpass, 2 highpass — el SVF da bandpass;
       lowpass/highpass se aproximan con Q distinto */
    if (mode == 1) v->flt_q = 0.6f;
    if (mode == 2) v->flt_q = 0.9f;
}

/* ---- secuenciador QE: programa las voces de un paso ---- */
static int seq_step = 0;
static float seq_acc = 0;   /* samples hasta el proximo paso */

static void seq_schedule(void) {
    int e = (seq_step >> 3) % 8;     /* compas */
    int t = seq_step & 7;            /* paso */
    int i = (seq_step >> 6) % 3;     /* repeticion de frase */
    float n = 60.0f / bpm / 2.0f;    /* duracion de corchea */

    /* percusion */
    if (t % 2 == 0) {
        if (t % 4 == 0) {
            nzv(0, 3800, 5600, 3.0f, n * 0.85f, 0.32f);
            qt(0, 135, 46, 0.16f, 0.85f, 0);           /* sub */
        } else {
            nzv(0, 5200, 5200, 3.0f, 0.05f, 0.26f);
            nzv(0, 5200, 5200, 3.0f, 0.05f, 0.22f);     /* eco */
        }
    }

    /* bajo triangle (raiz / quinta / octava) */
    int r = JE_BASS[e];
    if (t == 0)      qt(2, midi(r), midi(r), n * 1.7f, 0.75f, 0);
    else if (t == 4) qt(2, midi(r + 7), midi(r + 7), n * 0.9f, 0.65f, 0);
    else if (t == 6) qt(2, midi(r + 12), midi(r + 12), n * 0.9f, 0.55f, 0);

    /* acordes square con detune (t%4==2) */
    if (t % 4 == 2)
        for (int a = 0; a < 3; a++) {
            qt(1, midi(JE[e][a]), midi(JE[e][a]), 0.13f, 0.085f, 1.006f);
        }

    /* melodia sawtooth (desaparece en la 1a repeticion, octava en la 3a) */
    if (i != 0) {
        int a = KE[e][t];
        if (a) {
            int l = (i == 2) ? 12 : 0;
            qt(3, midi(a + l), midi(a + l), n * 1.2f, 0.12f, 1.007f);
        }
    }

    seq_step++;
}


/* ---- reproductor de musica ADPCM (music.mp3 del repo, ver music_data.c) ----
   IMA ADPCM por bloques de 512 samples (header int16 predictor + uint8
   indice, luego 256 bytes de nibbles, low primero). Debil (weak): en
   host no se enlaza music_data.o y el simbolo es NULL -> silencio. */
#if AU_ON
extern const unsigned char music_adpcm[];   /* fuerte: retiene la seccion */
#else
extern const unsigned char music_adpcm[] __attribute__((weak));
#endif
#define MUS_TOTAL 3036591
static const short mus_step_tab[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,
    73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,
    408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,
    1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,
    7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,
    22385,24623,27086,29799,32767
};
static const signed char mus_idx_tab[16] = {
    -1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8
};
static const unsigned char *mus_cursor;
static int mus_pred, mus_idx, mus_pos, mus_total_pos, mus_on;
static float mus_next(void) {
    if (!mus_on || !music_adpcm) return 0.0f;
    if (mus_total_pos >= MUS_TOTAL) {
        mus_cursor = music_adpcm; mus_pos = 0; mus_total_pos = 0;
    }
    if (!mus_cursor) { mus_cursor = music_adpcm; mus_pos = 0; }
    if (mus_pos == 0) {
        mus_pred = (short)(mus_cursor[0] | (mus_cursor[1] << 8));
        mus_idx = mus_cursor[2];
        mus_pos = 1;
    } else {
        int k = mus_pos - 1;                    /* nibble 0..510 */
        unsigned char b = mus_cursor[4 + (k >> 1)];
        int nb = (k & 1) ? (b >> 4) : (b & 15);
        int step = mus_step_tab[mus_idx];
        int diff = step >> 3;
        if (nb & 4) diff += step;
        if (nb & 2) diff += step >> 1;
        if (nb & 1) diff += step >> 2;
        if (nb & 8) diff = -diff;
        mus_pred += diff;
        if (mus_pred > 32767) mus_pred = 32767;
        if (mus_pred < -32768) mus_pred = -32768;
        mus_idx += mus_idx_tab[nb];
        if (mus_idx < 0) mus_idx = 0;
        if (mus_idx > 88) mus_idx = 88;
        mus_pos++;
        if (mus_pos >= 512) { mus_cursor += 260; mus_pos = 0; }
    }
    float out = mus_pred / 32768.0f * 0.35f;   /* B35: volumen a la mitad (peticion del usuario) */
    /* fundido de 0.25 s en los extremos del loop (sin clic al repetir) */
    int rem = MUS_TOTAL - mus_total_pos;
    int f = mus_total_pos < rem ? mus_total_pos : rem;
    if (f < 5512) out *= (float)f / 5512.0f;
    if (f < 0) out = 0.0f;
    mus_total_pos++;
    return out;
}

/* llena n samples del mix */
__attribute__((unused)) static void audio_mix(int n, int16_t *out) {
    float dt = 1.0f / (float)AU_HZ;
    float step_smp = (60.0f / bpm / 2.0f) * (float)AU_HZ;
    for (int i = 0; i < n; i++) {
        float s = 0;

        /* secuenciador por muestra (timing exacto, con swing) */
        if (music_on) {
            seq_acc -= 1.0f;
            if (seq_acc < -step_smp * 8.0f) seq_acc = step_smp;  /* resync */
            while (seq_acc <= 0)
                { seq_schedule(); seq_acc += step_smp * ((seq_step & 1) ? 0.94f : 1.06f); }
        }

        /* --- publico: noise bandpass 520 Hz, gain lento --- */
        bed_t += dt;
        float bn = ((float)((rand() >> 9) % 4096) / 2048.0f - 1.0f);
        {
            float F = 2.0f * sinf((float)M_PI * 520.0f * dt);
            float lo = bed_l + F * bed_b;
            bed_b += F * (bn * 0.5f - bed_l - 0.72f * bed_b);
            bed_l = lo;
            s += bed_b * bed_gain * 3.0f;
        }

        /* --- musica del repo (ADPCM en loop) --- */
        float music=mus_next();

        /* --- voces --- */
        for (int vi = 0; vi < AU_MAXV; vi++) {
            AuV *v = &V[vi];
            if (!v->on) continue;
            float g = env(v);
            if (v->type == 4) {
                /* noise: SVF bandpass con Fc rampa exponencial */
                float fr = v->f0 * powf(v->f1 / v->f0, fminf(v->t / v->dur, 1.0f));
                if (fr > 9000.0f) fr = 9000.0f;
                float F = 2.0f * sinf((float)M_PI * fr * dt);
                float nz = ((float)((rand() >> 9) % 8192) / 4096.0f - 1.0f);
                float lo = v->bp_l + F * v->bp_b;
                v->bp_b += F * (nz - v->bp_l - v->flt_q * v->bp_b);
                v->bp_l = lo;
                s += v->bp_b * g * 2.2f;
            } else {
                float f = v->f0 * powf(v->f1 / v->f0, fminf(v->t / v->dur, 1.0f));
                if (f > 12000.0f) f = 12000.0f;
                s += osc(v, f) * g;
                if (v->det > 0.0f) s += osc(v, f * v->det) * g * 0.8f;
            }
            v->t += dt;
            if (v->t >= v->dur + 0.01f) v->on = 0;
        }

        int x = (int)((music+(effects?s:0)) * 20000.0f);
        if (x > 32767) x = 32767;
        if (x < -32768) x = -32768;
        out[i] = (int16_t)x;
    }
}

/* ---- FIFO de salida: mezclar REPARTIDO y entregar SIEMPRE lleno ----
   El callback del driver puede pedir hasta buffer/2 BYTES de golpe:
   mezclar eso en una llamada cuesta ~20 ms de SH4 y el frame se
   congela (los "micro-congelamientos" de B24/B25). Ahora audio_frame()
   produce poquito por frame y el callback SOLO copia de la FIFO. Si
   falta (frame trabado), rellena con silencio y devuelve el pedido
   COMPLETO: si devolviera menos, la cabeza de lectura de AICA entra
   en bytes viejos del ring y los loopea = el pitido. */
#define AU_FIFO 4096                 /* samples de colchon (~0.19 s) */
#define AU_HIGH 1536                 /* nivel objetivo del colchon */
#define AU_STEP 2048                 /* tope de mezcla por frame */
#define AU_CBMAX 2048                /* samples maximos por callback */
static int16_t au_fifo[AU_FIFO];
static int au_r, au_w, au_n;
static int16_t au_out[AU_CBMAX] __attribute__((aligned(32)));
__attribute__((unused)) static int16_t au_step_buf[AU_STEP];

static void au_push(const int16_t *s, int n) {
    for (int i = 0; i < n; i++) {
        au_fifo[au_w] = s[i];
        if (++au_w == AU_FIFO) au_w = 0;
    }
    au_n += n;
    if (au_n > AU_FIFO) {            /* overflow: descartar lo viejo */
        au_r = au_w;
        au_n = AU_FIFO;
    }
}

static void *au_cb(snd_stream_hnd_t hnd, int smp_req, int *smp_recv) {
    (void)hnd;
    int want = smp_req / 2;          /* BYTES -> samples */
    if (want > AU_CBMAX) want = AU_CBMAX;
    int got = 0;
    while (got < want && au_n > 0) {
        int n = want - got;
        if (n > AU_FIFO - au_r) n = AU_FIFO - au_r;
        if (n > au_n) n = au_n;
        memcpy(au_out + got, au_fifo + au_r, (size_t)n * 2);
        au_r += n;
        if (au_r == AU_FIFO) au_r = 0;
        au_n -= n;
        got += n;
    }
    if (got < want)                  /* underrun: SILencio, no basura */
        memset(au_out + got, 0, (size_t)(want - got) * 2);
    *smp_recv = want * 2;            /* SIEMPRE el pedido completo */
    return au_out;
}

#if AU_ON
static u32 au_port;
static audioPortConfig au_cfg;
static Ps3AudioBlock converter;
static int au_curBlock = 1;
static int au_inited = 0;
#endif

void audio_init(void) {
#if AU_ON
    if (audioInit() != 0) return;
    audioPortParam p{};
    p.numChannels = AUDIO_PORT_2CH;
    p.numBlocks = AUDIO_BLOCK_16;
    p.level = 1.0f;
    if (audioPortOpen(&p, &au_port) != 0) {
        audioQuit();
        return;
    }
    if (audioGetPortConfig(au_port, &au_cfg) != 0 || !au_cfg.readIndex ||
        !au_cfg.audioDataStart || audioPortStart(au_port) != 0) {
        audioPortClose(au_port);
        audioQuit();
        return;
    }
    au_inited = 1;
#endif
}

void audio_shutdown(void) {
#if AU_ON
    if (au_inited) {
        audioPortStop(au_port);
        audioPortClose(au_port);
        audioQuit();
        au_inited = 0;
    }
#endif
}

/* autotest del secuenciador (host): ~10 s de musica programada por
   bloques; verifica voces finitas, seq_acc acotado y samples enteros.
   Devuelve 0 = OK. */
int audio_selftest(void) {
    int16_t buf[256];
    seq_step = 0;
    seq_acc = 0;
    au_r = au_w = au_n = 0;
    for (int v = 0; v < AU_MAXV; v++) V[v].t = V[v].dur = 0;
    for (int blk = 0; blk < 3457; blk++) {       /* 3457*256/22050 ~ 40 s */
        audio_mix(256, buf);          /* producir un bloque */
        au_push(buf, 256);            /* ...a la FIFO */
        int rec = 0;                  /* drenar como el driver: 256 B */
        au_cb(0, 256, &rec);
        if (rec != 256) return 5;     /* el callback SIEMPRE llena */
        if (au_n < 0 || au_n > AU_FIFO) return 6;
        if (seq_acc < 0 || seq_acc > 1e9f) return 1;
        if (seq_step > 100000) return 2;
        for (int v = 0; v < AU_MAXV; v++) {
            if (V[v].t < V[v].dur) {
                if (!isfinite(V[v].f0) || !isfinite(V[v].f1) ||
                    !isfinite(V[v].t) || !isfinite(V[v].dur) ||
                    !isfinite(V[v].gain))
                    return 3;
            }
        }
    }
    if (seq_step < 100) return 4;    /* ~40 s a 98 bpm ~ 131 corcheas */
    {   /* drenado total: pedido se recorta a AU_CBMAX y SIEMPRE llena */
        int rec = 0, guard = 0;
        do {
            au_cb(0, 4096, &rec);
            if (rec != 4096) return 7;
        } while (au_n > 0 && ++guard < 16);
        if (au_n != 0) return 8;
        au_cb(0, 4096, &rec);        /* underrun: silencio PERO lleno */
        if (rec != 4096) return 9;
    }
    return 0;
}

void audio_frame(void) {
#if AU_ON
    int need = AU_HIGH - au_n;
    if (need > 0) {
        if (need > AU_STEP) need = AU_STEP;
        audio_mix(need, au_step_buf);
        au_push(au_step_buf, need);
    }
    if (!au_inited) return;
    // readIndex es la direccion del contador compartido con el hardware.
    const auto *reader = reinterpret_cast<const volatile u64 *>(uintptr_t(au_cfg.readIndex));
    auto *buffer = reinterpret_cast<float *>(uintptr_t(au_cfg.audioDataStart));
    for (int n = 0; n < AUDIO_BLOCK_16 && *reader != u64(au_curBlock); ++n) {
        float *block = buffer + au_curBlock * 2 * AUDIO_BLOCK_SAMPLES;
        if (!converter.write(block, au_fifo, AU_FIFO, au_r, au_n)) break;
        au_curBlock = (au_curBlock + 1) % AUDIO_BLOCK_16;
    }
#endif
}

/* musica on/off (Tm): siempre corre en el port; la dejamos continua */
void audio_music(int on, float tempo) {
    (void)tempo;
    mus_on = on ? 1 : 0;    /* suena la musica del repo (ADPCM) */
    music_on = 0;           /* el secuenciador sintetico queda apagado */
    seq_acc = 1e9f;
}

/* py(n): el publico sube en partida */
void audio_crowd(float intensity) {
    bed_gain = 0.03f + intensity * 0.14f;
    if (bed_gain > 0.22f) bed_gain = 0.22f;
}

/* ---- SFX (ZE verbatim; idx = luchador para el pitch ba[]) ---- */
void audio_sfx(int sfx, int idx, float intensity) {
    float b = BA[idx >= 0 && idx < 6 ? idx : 2];
    switch (sfx) {
    case A_CARD: nzv(2,1800,5200,1,.07f,.3f);qt(2,210,120,.05f,.2f,0);break;
    case A_CHAIR: {
        audio_sfx(A_HIT,idx,1.1f);
        const float partials[]={523,811,1290,1733};
        for(float f:partials)qt(1,f,f*.985f,.42f,.07f,0);
        break;
    }
    case A_TOCK: qt(2,300+420*intensity,170+200*intensity,.09f,.5f,0);nzv(0,1500,700,2,.05f,.4f);break;
    case A_ROAR: nzv(0,420,950,.6f,1.5f*intensity,.5f*intensity);break;
    case A_THROW: nzv(0,400,1400,2,.3f,.2f);break;
    case A_WIND: nzv(0,300,1100,.9f,intensity?2.4f:1,intensity?.75f:.35f);break;
    case A_CLOCK: qt(1,880,880,.06f,.12f,0);break;
    case A_JUMP:  qt(2, 250 * b, 520 * b, 0.14f, 0.28f, 0); break;
    case A_DASH:
        nzv(0, 500, 2600, 1.4f, 0.2f, 0.5f);
        qt(3, 180 * b, 90, 0.13f, 0.1f, 0);
        break;
    case A_HIT:
        qt(0, 190, 48, 0.2f, 0.9f * intensity, 0);
        nzv(1, 3600, 300, 0.8f, 0.11f, 0.8f * intensity);
        qt(1, 320, 70, 0.07f, 0.18f * intensity, 0);
        break;
    case A_SLAM:
        qt(0, 130, 34, 0.42f, 1.0f, 0);
        nzv(1, 1500, 120, 0.7f, 0.26f, 0.9f);
        break;
    case A_LAND:
        nzv(1, 500, 120, 0.7f, 0.08f, fminf(0.4f, intensity * 0.03f));
        break;
    case A_ROPE:
        qt(2, 140, 255, 0.3f, 0.5f, 0);
        qt(0, 280, 130, 0.35f, 0.25f, 0);
        break;
    case A_CRACK:
        nzv(2, 2500, 900, 1.0f, 0.09f, 0.3f);
        nzv(0, 900, 300, 2.0f, 0.13f, 0.3f);
        break;
    case A_TILE:
        nzv(0, 700, 160, 1.2f, 0.24f, 0.16f);
        break;
    case A_FALL:
        qt(2, 780 * b, 130, 0.75f, 0.24f, 0);
        break;
    case A_BELL:
        for (int e = 0; e < 1; e++)
            for (int k = 0; k < 5; k++) {
                static const float part[5][3] = {
                    { 1, .3f, 1.5f }, { 2.02f, .2f, 1.1f }, { 2.98f, .14f, .8f },
                    { 4.2f, .1f, .5f }, { 5.4f, .07f, .3f }
                };
                qt(0, 830 * part[k][0], 828 * part[k][0], part[k][2], part[k][1], 0);
            }
        break;
    case A_JOIN:
        qt(1, 392 * b, 392 * b, 0.07f, 0.12f, 0);
        qt(1, 587 * b, 587 * b, 0.12f, 0.12f, 0);
        break;
    case A_TICK:
        qt(1, 660, 660, 0.05f, 0.09f, 0);
        break;
    case A_CAE:
        qt(0, 520, 90, 0.24f, 0.22f, 0);
        nzv(0, 2400, 420, 1.2f, 0.24f, 0.3f);
        break;
    case A_BOOM:
        qt(0, 110, 26, 0.8f, 1.1f, 0);
        nzv(1, 5000, 90, 0.6f, 0.7f, 1.1f);
        for (int k = 0; k < 5; k++) {
            static const float tr[5] = { 880, 1175, 1568, 1319, 1760 };
            qt(2, tr[k], tr[k], 0.16f, 0.1f, 0);
        }
        break;
    case A_FANFARE: {
        static const float nt[8] = { 392, 392, 392, 523, 659, 523, 659, 784 };
        static const float tm[8] = { 0, .14f, .28f, .42f, .7f, .98f, 1.12f, 1.4f };
        for (int k = 0; k < 8; k++) {
            float dd = tm[k] == 1.4f ? 0.9f : 0.16f;
            qt(3, nt[k], nt[k], dd, 0.09f, 1.005f);
            qt(3, nt[k] * 0.5f, nt[k] * 0.5f, dd, 0.06f, 0);
        }
        break;
    }
    default: break;
    }
}
