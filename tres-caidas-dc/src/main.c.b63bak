/*
 * Tres Caídas — Dreamcast
 * FASE 5: DOS MODOS DE JUEGO con 3 luchadores en el ring.
 *
 *   VS AI — 1 humano + 2 CPU (persiguen al mas cercano: saltan, pegan
 *           dash y se atacan entre ellos, port del io del original).
 *   VS OP — hasta 3 humanos, cada uno con su mando (controles 1/2/3).
 *
 * Flujo: LOBBY (reclamar J1/J2/J3) -> CHARSEL (personaje/skin/festejo)
 * -> MODOSEL (VS AI / VS OP) -> GAME -> LOBBY. Golpe entre luchadores:
 * io() del bundle (stun .22 / inv .75). TRES CAIDAS = eliminacion;
 * gana el ultimo en pie.
 */
#include <kos.h>
#include <dc/pvr.h>
#include <dc/video.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>
#include <arch/timer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "render.h"
#include "fighter.h"
#include "arena.h"
#include "tiles.h"
#include "font.h"
#include "sim.h"
#include "audio.h"
#include "fx.h"
#include "ui.h"

static pvr_init_params_t pvr_params = {
    /* OJO: la API solo acepta 0/8/16/32 (assert en pvr_buffers.c). El
       margen de OPB se pide en el penultimo parametro (8: F3+ trae
       ~5k tris con 3 luchadores y el overflow daba streaks). */
    { PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_32 },
    1024 * 1024, 0, 0, 0, 8, 0
};

static Arena arena;   /* global: el hook de cuerdas lo necesita */
static Tiles tiles;     /* global: start_game elige el mapa (BUILD 62) */

static void rope_hook(int u, float x, float z, float nx, float nz, float power) {
    arena_rope_impact(&arena, u, x, z, nx, nz, power);
    audio_sfx(A_ROPE, 0, 0);
}

/* ---- estado F4/F5 ---- */
enum { M_LOBBY = 0, M_CHARSEL, M_MODESEL, M_GAME };

typedef struct {
    int claimed;        /* mando que reclama el slot (-1 = libre) */
    int ch, skin, fest;
} Slot;
static Slot slots[3] = { { -1, 0, 0, 0 }, { -1, 1, 0, 0 }, { -1, 4, 0, 0 } };

typedef struct {
    int connected;
    uint32_t prev;
    int cur;
} Ctrl;
static Ctrl ctrls[3];

static int mode = M_LOBBY;
static int editor_ctrl = -1;
static int editor_slot = -1;      /* casilla en edicion (CHARSEL): la elegida al entrar */
static int starter_ctrl = -1, starter_slot = -1;
static int mode_vs_ai = 1;

/* jugadores de la ronda (F5) */
typedef struct {
    Sim sim;
    Fighter *f;
    int slot, ctrl;     /* ctrl = -1 para CPU */
    int ch, elim;
    float aiT;
    int stretch;        /* dash en curso (gelatina) */
    int ko;             /* KO vertical en curso */
    float ko_t;
    float pts;            /* puntos (tiempo/infinito) o segundos (cinturon) */
    int lives;            /* vidas restantes (VIDAS; -1 = sin limite) */
    int wins;             /* rondas ganadas (RONDAS) */
    int lastHit;          /* ultimo agresor (lo anota hit_hook) */
    float lastHitT;       /* ventana de 5 s del ultimo golpe */
    int prev_caidas;      /* para detectar la caida de este frame */
} Ply;
static Ply plys[3];

/* --- F9: modos de juego del original (array Ci de logica_del_juego.js) --- */
enum { GM_RONDAS = 0, GM_TIEMPO, GM_VIDAS, GM_CINTURON, GM_INFINITO };
static const char *GM_NAMES[5] = { "RONDAS", "CONTRARRELOJ", "VIDAS",
                                   "CINTURON", "TIEMPO INFINITO" };
static const int GM_OPTS[5][4] = { {1,3,5,0}, {1,2,3,5}, {3,5,7,0},
                                   {20,30,60,0}, {0,0,0,0} };
static const int GM_NOPTS[5] = { 3, 4, 3, 3, 0 };
static const char *GM_UNITS[5] = { "rondas", "min", "vidas", "seg", "Sin final" };
/* descripciones del original (recortadas a la pantalla) */
static const char *GM_DESC[5][3] = {
    { "El ultimo en pie gana la ronda.",
      "Primero en juntarlas: campeon.", "" },
    { "Tumbar a alguien: +1 punto.",
      "Caerte solo: -1 punto.",
      "Al sonar la campana gana el mejor." },
    { "Cada caida pierdes una vida.",
      "Gana el ultimo al que le queden.", "" },
    { "Ponte el cinturon: suma segundos.",
      "Un golpe o plancha te lo quita.", "" },
    { "Sin reloj ni final: caes y vuelves.",
      "START: pausa y Terminar lucha.", "" }
};
static const float GM_SPAWN[3][2] = { { -3.464f, 3.0f }, { 5.196f, 0 }, { -1.732f, 6.0f } };
static int gm_mode = 0;                     /* modo elegido (lo fija MODESEL) */
static int gm_opt[5] = { 1, 1, 0, 1, 0 };   /* opcion por modo (def del original) */
static int cur_map = 0;   /* 0 lucha, 1 luna, 2 trajinera, 3 azotea, 4 muertos, 5 volcan, 6 nevado */
static int ms_row = 0;                      /* cursor MODESEL: 0-4 modos, 5 = rival */
static int gm_goal(void) {
    return GM_NOPTS[gm_mode] ? GM_OPTS[gm_mode][gm_opt[gm_mode]] : 0;
}
/* estado de la partida segun el modo */
static float match_clock;       /* tiempo: cuenta atras; infinito: hacia arriba */
static int golden_point;        /* contrarreloj empatado al 0:00: vale el proximo punto */
static int paused;              /* pausa de partida (START, BUILD 62) */
static int pause_sel;           /* 0 = reanudar, 1 = salir de la lucha */
static int belt_holder = -1;    /* ply con el cinturon (-1 nadie) */
static int belt_on;             /* cinturon suelto cayendo/en el piso */
static float belt_x, belt_y, belt_z, belt_vy, belt_in;
static float round_over_t;      /* transicion entre rondas (cuenta atras) */
static int round_winner = -1;   /* ganador de la ultima ronda */
static int alive_left;          /* VIDAS: jugadores con vidas restantes */

static int nply = 0;
static int winner = -1;   /* indice de plys que gana; -2 empate total */

/* impacto de embestida: salpicadura del color del agresor + gelatina
   (la victima se aplasta, el agresor rebota estirado) */
static void hit_hook(int atk_i, int vic_i, float power) {
    /* F9: sin sonido de choque (A_HIT retirado a peticion del usuario).
       Se anota el ultimo agresor (ventana de 5 s, como el original) y,
       en modo cinturon, el golpe roba el cinturon (tope o plancha). */
    plys[vic_i].lastHit = atk_i;
    plys[vic_i].lastHitT = 5.0f;
    if (gm_mode == GM_CINTURON && belt_holder == vic_i && winner == -1) {
        belt_holder = atk_i;
        audio_sfx(A_BELL, atk_i, 0);
    }
    Sim *vs = &plys[vic_i].sim;
    Sim *as = &plys[atk_i].sim;
    float dx = vs->x - as->x, dz = vs->z - as->z;
    float d = sqrtf(dx * dx + dz * dz) + 1e-5f;
    uint32_t col = FIGHTER_MAIN[plys[atk_i].ch];
    fx_splat(vs->x, vs->y + 1.0f, vs->z, dx / d, dz / d, col,
             power, (int)(vs->x * 91 + vs->z * 57 + power * 13));
    fighter_poke(plys[vic_i].f, -4.5f - power * 2.0f);   /* aplastar */
    fighter_poke(plys[atk_i].f, 2.5f);                   /* estirar */
}

/* los 8 luchadores preconstruidos (skin original); los slots CPU pueden
   reconstruir el suyo con la skin elegida/aleatoria */
static Fighter fs[8];
static Fighter pv;

/* acumulador de fisica y banner de fin de ronda (start_game los reinicia) */
static float acc = 0.0f;
static float banner_t = 0.0f;

static int slot_of(int c) {
    for (int i = 0; i < 3; i++)
        if (slots[i].claimed == c) return i;
    return -1;
}

static int ch_taken_by_other(int ch, int myslot) {
    for (int i = 0; i < 3; i++)
        if (i != myslot && slots[i].claimed >= 0 && slots[i].ch == ch) return 1;
    return 0;
}

static int ch_step(int ch, int dir, int myslot) {
    for (int k = 0; k < 8; k++) {
        ch = (ch + dir + 8) % 8;
        if (!ch_taken_by_other(ch, myslot)) return ch;
    }
    return ch;
}

/* IA de los 2 CPU: persigue al rival vivo mas cercano; salta y pega
   dash con probabilidades por segundo; no actua mientras cae. */
static void ai_input(Ply *P, float dt, float *ix, float *iz, int *jump, int *dash, int *punch) {
    Sim *S = &P->sim;
    *ix = *iz = 0; *jump = *dash = 0; *punch = 0;
    if (S->out || S->stun > 0) return;

    /* objetivo: rival vivo mas cercano */
    int tgt = -1;
    float bd = 1e9f;
    for (int i = 0; i < nply; i++) {
        if (&plys[i] == P || plys[i].elim || plys[i].sim.out) continue;
        float dx = plys[i].sim.x - S->x, dz = plys[i].sim.z - S->z;
        float d = dx * dx + dz * dz;
        if (d < bd) { bd = d; tgt = i; }
    }
    if (tgt < 0) return;
    float dx = plys[tgt].sim.x - S->x, dz = plys[tgt].sim.z - S->z;
    float dist = sqrtf(dx * dx + dz * dz);
    if (dist < 1e-3f) dist = 1e-3f;
    float nx = dx / dist, nz = dz / dist;

    /* ruido de rumbo (que no sea un misil perfecto) */
    float wob = ((rand() % 1000) / 1000.0f - 0.5f) * 1.1f;
    float c = cosf(wob), s2 = sinf(wob);
    float mx = nx * c - nz * s2, mz = nx * s2 + nz * c;

    *ix = mx; *iz = mz;
    if (dist < 3.6f && S->dashCd <= 0 && (rand() % 1000) < 1400.0f * dt)
        *dash = 1;
    if (dist < 2.4f && S->punchCd <= 0 && (rand() % 1000) < 900.0f * dt)
        *punch = 1;
    if ((rand() % 1000) < 900.0f * dt)
        *jump = 1;
}

/* armar la ronda segun el modo elegido */
static int ch_dup(int ch, int upto) {
    for (int q = 0; q < upto; q++)
        if (plys[q].ch == ch) return 1;
    return 0;
}

/* --- F9: logica de modos (Qp/bd/HT/vv del original) --- */
static int leader_by_pts(void) {   /* Qp(): maximo unico de pts, o -1 si hay empate */
    float best = -1e9f;
    int bi = -1, cnt = 0;
    for (int p = 0; p < nply; p++) {
        if (plys[p].pts > best) { best = plys[p].pts; bi = p; cnt = 1; }
        else if (plys[p].pts == best) cnt++;
    }
    return cnt == 1 ? bi : -1;
}

static void match_end(int w) {   /* bd(): se acabo la partida */
    winner = w;
    banner_t = 0;
    if (w >= 0) audio_sfx(A_FANFARE, plys[w].ch, 0);
}

static void trigger_ko(Ply *P) {   /* KO vertical (el clasico de las 3 caidas) */
    P->ko = 1;
    P->ko_t = 0;
    P->sim.out = 1;
    P->sim.vy = 19.0f;
    fx_ko_burst(P->sim.x, 1.2f, P->sim.z, (int)(P->sim.x * 91 + P->sim.z * 57));
    audio_sfx(A_CAE, P->ch, 0);
    audio_sfx(A_BOOM, P->ch, 0);
}

static void belt_reset(void) {   /* vv(): el cinturon vuelve a aparecer */
    belt_holder = -1;
    belt_on = 0;
    belt_in = 0.5f;
}

static void belt_update(Tiles *tiles, float dt) {
    if (belt_on) {
        belt_vy -= 16.0f * dt;
        belt_y += belt_vy * dt;
        if (belt_y < 0.8f && belt_y > -0.6f && tiles_floor(tiles, belt_x, belt_z, 0.3f)) {
            belt_y = 0.8f; belt_vy = 0;
        } else if (belt_y < -9.0f) {
            belt_reset();
            return;
        }
        for (int p = 0; p < nply; p++) {
            Ply *P = &plys[p];
            if (P->elim || P->sim.out) continue;
            float dx = P->sim.x - belt_x, dz = P->sim.z - belt_z;
            if (sqrtf(dx * dx + dz * dz) < 0.75f + 0.55f * P->sim.scale &&
                fabsf(P->sim.y + 0.6f - belt_y) < 1.5f) {
                belt_on = 0;
                belt_holder = p;
                audio_sfx(A_BELL, P->ch, 0);
                break;
            }
        }
    } else {
        belt_in -= dt;
        if (belt_in <= 0.0f) {
            float bx = 0.0f, bz = 0.0f;
            for (int t = 0; t < 12; t++) {
                int ti = rand() % tiles->count;
                Tile *tl = &tiles->tiles[ti];
                if (tl->state == T_XI && fabsf(tl->x) < 4.5f && fabsf(tl->z) < 4.5f) {
                    bx = tl->x; bz = tl->z;
                    break;
                }
            }
            belt_on = 1;
            belt_x = bx; belt_y = 9.0f; belt_z = bz; belt_vy = 0;
        }
    }
}

/* HT(): el jugador p acaba de caer fuera del ring */
static void on_fall(int p) {
    Ply *P = &plys[p];
    int atk = P->lastHit;
    if (gm_mode == GM_TIEMPO || gm_mode == GM_INFINITO) {
        if (atk >= 0) plys[atk].pts += 1.0f;   /* tumbaron a alguien: +1 */
        else P->pts -= 1.0f;                    /* caida propia: -1 */
        if (golden_point && winner == -1) {
            int w = leader_by_pts();
            if (w >= 0) match_end(w);
        }
    } else if (gm_mode == GM_VIDAS) {
        if (P->lives > 0) P->lives--;
        if (P->lives <= 0 && !P->ko && !P->elim) {
            trigger_ko(P);
            alive_left--;
            /* el ganador se resuelve tras procesar TODAS las caidas
               del frame (abajo): si todos perdieron a la vez, el
               juego elige uno al azar entre los eliminados */
        }
    } else if (gm_mode == GM_CINTURON) {
        if (belt_holder == p) {
            if (atk >= 0 && !plys[atk].elim && !plys[atk].sim.out)
                belt_holder = atk;   /* lo tumbaron: el cinturon pasa al agresor */
            else
                belt_reset();
        }
    } else {   /* RONDAS: una caida = fuera de la ronda */
        if (nply >= 2 && !P->ko && !P->elim) trigger_ko(P);
    }
    P->lastHit = -1;
    P->lastHitT = 0;
}

static void reset_round(Tiles *tiles) {
    for (int p = 0; p < nply; p++) {
        Ply *P = &plys[p];
        sim_reset(&P->sim, GM_SPAWN[p][0], GM_SPAWN[p][1]);
        P->sim.i = p;
        P->elim = 0; P->ko = 0; P->ko_t = 0; P->stretch = 0;
        P->lastHit = -1; P->lastHitT = 0; P->prev_caidas = 0;
    }
    tiles_reset(tiles);
}

/* --- Esqueleto del mapa dia de muertos: emerge una lapida, el
   esqueleto golpea a los luchadores para tirarlos; si lo golpeas a
   velocidad (dash/plancha) se cae y vuelve a salir pasados unos s. --- */
static Fighter skel_f;
static Sim skel_sim;
static int skel_state = 0;   /* 0 oculto, 1 emergiendo, 2 activo, 3 tumbado */
static float skel_t = 0.0f, skel_next = 10.0f, skel_cd = 0.0f;
static float skel_x = 0.0f, skel_z = 0.0f, skel_tomb_y = -4.0f;
static Node skel_tnode[1];
static Part skel_tparts[2];

static void skel_update(float dt) {
    static const float SP[4][2] = { { 2.598f, 1.5f }, { 0, 3.0f },
                                    { 2.598f, -1.5f }, { -1.732f, -3.0f } };
    if (cur_map != 4 || winner != -1 || mode != M_GAME) {
        if (skel_state != 0) { skel_state = 0; skel_t = 0.0f; skel_next = 10.0f; }
    } else {
        skel_t += dt;
        if (skel_state == 0) {
            if (skel_t >= skel_next) {
                int k2 = rand() % 4;
                skel_x = SP[k2][0]; skel_z = SP[k2][1];
                sim_reset(&skel_sim, skel_x, skel_z);
                skel_state = 1; skel_t = 0.0f;
                audio_sfx(A_BOOM, 0, 0);
            }
        } else if (skel_state == 1) {
            float f = skel_t / 1.2f; if (f > 1) f = 1;
            skel_tomb_y = -1.9f + 1.9f * f;
            if (skel_t >= 1.2f) { skel_state = 2; skel_t = 0.0f; skel_cd = 1.2f; }
        } else if (skel_state == 2) {
            skel_tomb_y = 0.0f;
            if (skel_sim.dashT > 0.0f) skel_sim.dashT -= dt;
            /* mira al luchador mas cercano */
            float bd = 1e9f; int bi = -1;
            for (int i = 0; i < nply; i++) {
                if (plys[i].elim || plys[i].sim.out) continue;
                float dx = plys[i].sim.x - skel_x, dz = plys[i].sim.z - skel_z;
                float d = dx * dx + dz * dz;
                if (d < bd) { bd = d; bi = i; }
            }
            if (bi >= 0) {
                float dx = plys[bi].sim.x - skel_x, dz = plys[bi].sim.z - skel_z;
                float ty = atan2f(dx, dz);
                float dy = ty - skel_sim.yaw;
                dy = atan2f(sinf(dy), cosf(dy));
                float f = 3.0f * dt; if (f > 1) f = 1;
                skel_sim.yaw += dy * f;
            }
            skel_cd -= dt;
            if (bi >= 0 && skel_cd <= 0.0f && bd < 5.3f) {
                skel_cd = 2.2f;                 /* golpe de esqueleto */
                skel_sim.dashT = 0.2f;
                fighter_poke(&skel_f, -2.0f);
                audio_sfx(A_DASH, 0, 0);
                for (int i = 0; i < nply; i++) {
                    Ply *P = &plys[i];
                    if (P->elim || P->sim.out) continue;
                    float dx = P->sim.x - skel_x, dz = P->sim.z - skel_z;
                    float d = sqrtf(dx * dx + dz * dz);
                    if (d < 1.9f && d > 0.01f) {
                        P->sim.vx = dx / d * 8.5f;
                        P->sim.vz = dz / d * 8.5f;
                        P->sim.vy = 5.5f;
                        P->sim.grounded = 0;
                        P->sim.knock = 0.5f;
                        P->sim.stun = 0.35f;
                        P->lastHit = -1; P->lastHitT = 5.0f;
                        fighter_poke(P->f, -5.0f);
                        fx_splat(P->sim.x, P->sim.y + 1.0f, P->sim.z,
                                 dx / d, dz / d, 0xf5f2ea, 1.0f,
                                 (int)(P->sim.x * 91 + P->sim.z * 57));
                        audio_sfx(A_HIT, 1, 0);
                    }
                }
            }
            /* contacto con un luchador rapido (dash/plancha): lo tumba */
            for (int i = 0; i < nply; i++) {
                Ply *P = &plys[i];
                if (P->elim || P->sim.out) continue;
                float dx = P->sim.x - skel_x, dz = P->sim.z - skel_z;
                float d = sqrtf(dx * dx + dz * dz);
                if (d < 0.85f && d > 0.01f) {
                    float sp2 = sqrtf(P->sim.vx * P->sim.vx +
                                      P->sim.vz * P->sim.vz);
                    P->sim.x = skel_x + dx / d * 0.85f;
                    P->sim.z = skel_z + dz / d * 0.85f;
                    if (sp2 > 4.5f || P->sim.dashT > 0 || P->sim.slam) {
                        skel_state = 3; skel_t = 0.0f;
                        fighter_poke(&skel_f, -5.0f);
                        audio_sfx(A_BOOM, 0, 0);
                        fx_splat(skel_x, 1.0f, skel_z, dx / d, dz / d,
                                 0xf5f2ea, 1.2f, 7);
                        P->sim.vy = 4.0f;
                    }
                }
            }
        } else {   /* tumbado: la lapida se hunde y vuelve a salir despues */
            if (skel_t > 2.5f) {
                float f = (skel_t - 2.5f) / 1.5f; if (f > 1) f = 1;
                skel_tomb_y = -1.9f * f;
            }
            if (skel_t >= 4.0f) {
                skel_state = 0; skel_t = 0.0f;
                skel_next = 9.0f + (rand() % 4);
            }
        }
    }
    /* poses / visibilidad */
    skel_sim.x = skel_x; skel_sim.z = skel_z;
    skel_sim.y = 0.0f; skel_sim.vx = skel_sim.vz = 0.0f;
    skel_sim.grounded = 1;
    fighter_animate(&skel_f, &skel_sim, dt);
    Node *R = &skel_f.nodes[N_ROOT];
    if (skel_state == 0) {
        R->pos.y = -4.0f; R->rot = v3(0, 0, 0); R->scl = v3(1, 1, 1);
    } else if (skel_state == 1) {
        R->pos.y = -2.0f; R->rot = v3(0, 0, 0); R->scl = v3(1, 1, 1);
    } else if (skel_state == 3) {
        R->pos.y = -0.35f * skel_t; R->rot = v3(-1.45f, 0, 0); R->scl = v3(1, 1, 1);
    } else {
        R->pos.y = 0.0f; R->rot = v3(0, 0, 0); R->scl = v3(1, 1, 1);
    }
    rig_update(skel_f.nodes, F_NODE_COUNT);
    skel_tnode[0].pos = v3(skel_x - sinf(skel_sim.yaw) * 0.5f, skel_tomb_y,
                           skel_z - cosf(skel_sim.yaw) * 0.5f);
    skel_tnode[0].rot = v3(0, skel_sim.yaw, 0);
    rig_update(skel_tnode, 1);
}

/* --- Mapa volcan: rocas flotantes que avanzan hacia la camara y
   meteoros que caen sobre la arena (aviso pulsante en el suelo,
   1.5 s para esquivar, impacto con knockback). --- */
static Node rock_nodes[6];
static Part rock_parts[6];
static float rock_s[6], rock_p[6], rock_sp[6], rock_ph[6];
static Node met_node[1];
static Part met_parts[1];
static Node warn_node[1];
static Part warn_parts[1];
static int met_state = 0;   /* 0 en espera, 1 aviso, 2 cayendo */
static float met_t = 0.0f, met_next = 6.0f, met_x = 0.0f, met_z = 0.0f;
static float lava_t = 0.0f;

static void lava_update(float dt) {
    lava_t += dt;
    if (cur_map != 5 || winner != -1 || mode != M_GAME) {
        warn_node[0].scl = v3(0, 0, 0);
        rig_update(warn_node, 1);
        if (met_state != 0) { met_state = 0; met_t = 0.0f; met_next = 6.0f; }
        return;
    }
    /* rocas flotantes hacia la camara (yaw fijo 0.7) */
    float dx = sinf(0.7f), dz = cosf(0.7f);
    float px2 = cosf(0.7f), pz2 = -sinf(0.7f);
    for (int i = 0; i < 6; i++) {
        rock_s[i] += rock_sp[i] * dt;
        if (rock_s[i] > 19.0f) {   /* paso la camara: desaparece y vuelve atras */
            rock_s[i] = -19.0f;
            float sg = (rand() & 1) ? 1.0f : -1.0f;
            rock_p[i] = sg * (4.5f + (rand() % 70) / 10.0f);
        }
        float bob = sinf(lava_t * 1.3f + rock_ph[i]) * 0.12f;
        rock_nodes[i].pos = v3(dx * rock_s[i] + px2 * rock_p[i], -0.95f + bob,
                               dz * rock_s[i] + pz2 * rock_p[i]);
        rock_nodes[i].rot = v3(sinf(lava_t * 0.7f + rock_ph[i]) * 0.25f,
                               lava_t * 0.4f + rock_ph[i], 0);
        rock_nodes[i].scl = v3(1, 1, 1);
    }
    rig_update(rock_nodes, 6);
    /* meteoros: espera -> aviso -> caida -> impacto */
    met_t += dt;
    if (met_state == 0) {
        warn_node[0].scl = v3(0, 0, 0);
        met_node[0].pos.y = -50.0f;
        if (met_t >= met_next) {
            int alive[3], na = 0;
            for (int i = 0; i < nply; i++)
                if (!plys[i].elim && !plys[i].sim.out) alive[na++] = i;
            if (na > 0) {
                Ply *T = &plys[alive[rand() % na]];
                met_x = T->sim.x + (((rand() % 200) - 100) / 100.0f) * 1.6f;
                met_z = T->sim.z + (((rand() % 200) - 100) / 100.0f) * 1.6f;
                float d = sqrtf(met_x * met_x + met_z * met_z);
                if (d > 6.0f) { met_x *= 6.0f / d; met_z *= 6.0f / d; d = 6.0f; }
                if (d < 3.0f) {   /* nunca en el hueco central */
                    if (d > 0.01f) { met_x *= 3.0f / d; met_z *= 3.0f / d; }
                    else { met_x = 3.0f; met_z = 0.0f; }
                }
                met_state = 1; met_t = 0.0f;
                audio_sfx(A_TICK, 0, 0);   /* aviso */
            } else met_t = 0.0f;
        }
    } else if (met_state == 1) {
        float pulse = 2.0f + 0.25f * sinf(met_t * 18.0f);
        warn_node[0].pos = v3(met_x, 0.05f, met_z);
        warn_node[0].rot = v3(0, met_t * 2.0f, 0);
        warn_node[0].scl = v3(1, 1, 1);
        mat4_compose(&warn_parts[0].local, v3(0, 0, 0), v3(0, 0, 0),
                     v3(pulse, pulse, pulse));
        met_node[0].pos.y = -50.0f;
        if (met_t >= 1.5f) { met_state = 2; met_t = 0.0f; audio_sfx(A_DASH, 0, 0); }
    } else {
        float f = met_t / 0.38f; if (f > 1.0f) f = 1.0f;
        float yy = 13.0f * (1.0f - f * f) + 0.5f;   /* acelerando */
        met_node[0].pos = v3(met_x + 2.5f * (1.0f - f), yy,
                             met_z - 1.5f * (1.0f - f));
        met_node[0].rot = v3(met_t * 20.0f, 0, met_t * 13.0f);
        met_node[0].scl = v3(1, 1, 1);
        if (met_t >= 0.38f) {
            audio_sfx(A_BOOM, 0, 0);
            fx_burst(met_x, 0.5f, met_z, FX_BOOM, 26, rand() & 0xffff);
            fx_splat(met_x, 0.7f, met_z, 0.6f, 0.8f, 0xff7a18, 1.5f, 11);
            for (int i = 0; i < nply; i++) {
                Ply *P = &plys[i];
                if (P->elim || P->sim.out) continue;
                float ddx = P->sim.x - met_x, ddz = P->sim.z - met_z;
                float d = sqrtf(ddx * ddx + ddz * ddz);
                if (d < 2.1f) {
                    float ux, uz;
                    if (d > 0.05f) { ux = ddx / d; uz = ddz / d; }
                    else { ux = 1.0f; uz = 0.0f; }
                    P->sim.vx = ux * 11.0f; P->sim.vz = uz * 11.0f;
                    P->sim.vy = 8.0f;
                    P->sim.grounded = 0;
                    P->sim.knock = 0.6f; P->sim.stun = 0.4f;
                    P->lastHit = -1; P->lastHitT = 5.0f;
                    fighter_poke(P->f, -5.0f);
                    fx_splat(P->sim.x, P->sim.y + 1.0f, P->sim.z, ux, uz,
                             0xff7a18, 1.2f,
                             (int)(P->sim.x * 91 + P->sim.z * 57));
                    audio_sfx(A_HIT, 1, 0);
                }
            }
            met_state = 0; met_t = 0.0f; met_next = 4.0f + (rand() % 4);
            met_node[0].pos.y = -50.0f;
            warn_node[0].scl = v3(0, 0, 0);
        }
    }
    rig_update(warn_node, 1);
    rig_update(met_node, 1);
}

/* --- Sombra plana del luchador (BUILD 62): copia del modelo con
   la raiz aplastada en Y (x0.03) y tint negro, fijo en el suelo
   (y=0.05) siguiendo x/z del jugador. Es su silueta proyectada. --- */
static Node sh_nodes[F_NODE_COUNT];
static Part sh_parts[F_PART_COUNT];

static void draw_shadow(Fighter *f, float x, float z) {
    memcpy(sh_nodes, f->nodes, sizeof(Node) * F_NODE_COUNT);
    memcpy(sh_parts, f->parts, sizeof(Part) * f->nparts);
    for (int i = 0; i < f->nparts; i++) sh_parts[i].tint = 0x000000;
    Node *R = &sh_nodes[N_ROOT];
    float sxz = R->scl.x * 1.05f;
    R->scl.x = sxz; R->scl.z *= 1.05f; R->scl.y = sxz * 0.03f;
    R->pos.x = x; R->pos.z = z; R->pos.y = 0.05f;
    rig_update(sh_nodes, F_NODE_COUNT);
    r_draw_parts(sh_nodes, sh_parts, f->nparts);
}

/* --- Mapa azotea: rafagas de brisa periodicas. Aviso con lineas
   de viento cruzando la arena y despues 1.5 s de empuje en una
   direccion al azar (puede sacar a quien este cerca del borde
   hacia donde sopla). --- */
static Node wind_nodes[24];
static Part wind_parts[24];
static float wind_s[24], wind_p[24], wind_y[24];
static int wind_state = 0;   /* 0 calma, 1 aviso, 2 rafaga */
static float wind_t = 0.0f, wind_next = 7.0f;
static float wind_dx = 1.0f, wind_dz = 0.0f;
static float wind_vx = 0.0f, wind_vz = 0.0f;   /* rampa del viento */

static void wind_reset_streak(int i) {
    wind_s[i] = -14.0f - (rand() % 60) / 10.0f;
    wind_p[i] = ((rand() % 180) - 90) / 10.0f;
    wind_y[i] = 0.3f + (rand() % 150) / 100.0f;
}

static void azotea_update(float dt) {
    if (cur_map != 3 || winner != -1 || mode != M_GAME) {
        wind_vx = wind_vz = 0.0f; sim_wind_vx = sim_wind_vz = 0.0f;
        if (wind_state != 0) { wind_state = 0; wind_t = 0.0f; wind_next = 7.0f; }
        for (int i = 0; i < 24; i++) wind_nodes[i].pos.y = -50.0f;
        rig_update(wind_nodes, 24);
        return;
    }
    wind_t += dt;
    if (wind_state == 0) {
        for (int i = 0; i < 24; i++) wind_nodes[i].pos.y = -50.0f;
        /* tras la rafaga el viento amaina tambien en la calma */
        {
            float wl = sqrtf(wind_vx * wind_vx + wind_vz * wind_vz);
            float dec = 18.0f * dt;
            if (wl <= dec || wl < 1e-4f) { wind_vx = wind_vz = 0.0f; }
            else { float ks = (wl - dec) / wl; wind_vx *= ks; wind_vz *= ks; }
            sim_wind_vx = wind_vx; sim_wind_vz = wind_vz;
        }
        if (wind_t >= wind_next) {
            float ang = (rand() % 628) / 100.0f;   /* cualquier direccion */
            wind_dx = sinf(ang); wind_dz = cosf(ang);
            for (int i = 0; i < 24; i++) {
                wind_reset_streak(i);
                wind_s[i] += (rand() % 100) / 7.0f;   /* repartidas */
            }
            wind_state = 1; wind_t = 0.0f;
            audio_sfx(A_DASH, 0, 0);
        }
    } else {
        float sp = (wind_state == 1) ? 11.0f : 17.0f;
        float px = wind_dz, pz = -wind_dx;
        for (int i = 0; i < 24; i++) {
            wind_s[i] += sp * dt;
            if (wind_s[i] > 14.0f) wind_reset_streak(i);
            wind_nodes[i].pos = v3(wind_dx * wind_s[i] + px * wind_p[i],
                                   wind_y[i],
                                   wind_dz * wind_s[i] + pz * wind_p[i]);
            wind_nodes[i].rot = v3(0, atan2f(-wind_dz, wind_dx), 0);
            wind_nodes[i].scl = v3(1, 1, 1);
        }
        /* rampa de viento: en la rafaga la velocidad del viento
           sube hasta 9 uds/s (supera caminar en contra, 6.7); en
           calma/aviso amaina. La sim la suma al objetivo del servo
           en vez de tocar vx directo (el servo lo cancelaba). */
        if (wind_state == 2) {
            wind_vx += wind_dx * 14.0f * dt;
            wind_vz += wind_dz * 14.0f * dt;
            float wl = sqrtf(wind_vx * wind_vx + wind_vz * wind_vz);
            if (wl > 9.0f) { wind_vx *= 9.0f / wl; wind_vz *= 9.0f / wl; }
        } else {
            float wl = sqrtf(wind_vx * wind_vx + wind_vz * wind_vz);
            float dec = 18.0f * dt;
            if (wl <= dec || wl < 1e-4f) { wind_vx = wind_vz = 0.0f; }
            else { float ks = (wl - dec) / wl; wind_vx *= ks; wind_vz *= ks; }
        }
        sim_wind_vx = wind_vx; sim_wind_vz = wind_vz;
        if (wind_state == 1 && wind_t >= 1.2f) {
            wind_state = 2; wind_t = 0.0f;
            audio_sfx(A_DASH, 1, 0);
        } else if (wind_state == 2 && wind_t >= 1.5f) {
            wind_state = 0; wind_t = 0.0f;
            wind_next = 8.0f + (rand() % 6);
        }
    }
    rig_update(wind_nodes, 24);
}

static void start_game(int vs_ai) {
    nply = 0;
    winner = -1;
    banner_t = 0;
    acc = 0.0f;
    cur_map = rand() % 7;   /* el mapa se elige al azar (los 7 mapas) */
    arena_set_map(&arena, cur_map);
    tiles_set_map(&tiles, cur_map);
    skel_state = 0; skel_t = 0.0f; skel_next = 10.0f; skel_cd = 0.0f;
    met_state = 0; met_t = 0.0f; met_next = 6.0f;
    wind_state = 0; wind_t = 0.0f; wind_next = 7.0f;
    wind_vx = wind_vz = 0.0f; sim_wind_vx = sim_wind_vz = 0.0f;
    if (vs_ai) {
        /* humano = starter primero; los otros 2 slots son CPU (con el
           personaje/skin de su slot si estaban reclamados; si no, uno
           aleatorio libre) */
        int order[3];
        int no = 0;
        order[no++] = starter_slot;
        for (int s = 0; s < 3; s++)
            if (s != starter_slot) order[no++] = s;
        for (int k = 0; k < no; k++) {
            int s = order[k];
            Ply *P = &plys[nply++];
            memset(P, 0, sizeof(Ply));
            P->slot = s;
            P->ch = slots[s].ch;
            if (s == starter_slot) {
                P->ctrl = starter_ctrl;
            } else {
                P->ctrl = -1;
                if (slots[s].claimed < 0) {
                    int ok = 0;
                    for (int tries = 0; tries < 12 && !ok; tries++) {
                        P->ch = rand() % 8;
                        ok = !ch_dup(P->ch, nply - 1) && P->ch != slots[starter_slot].ch;
                    }
                    if (!ok) {
                        for (P->ch = 0; P->ch < 6; P->ch++)
                            if (!ch_dup(P->ch, nply - 1) && P->ch != slots[starter_slot].ch)
                                break;
                    }
                    slots[s].ch = P->ch;
                    slots[s].skin = rand() % 11;
                    fighter_build_ext(&fs[P->ch], P->ch, slots[s].skin);
                }
            }
            P->f = &fs[P->ch];
            sim_reset(&P->sim, GM_SPAWN[nply - 1][0], GM_SPAWN[nply - 1][1]);
            P->sim.i = nply - 1;
        }
    } else {
        for (int s = 0; s < 3; s++) {
            if (slots[s].claimed < 0) continue;
            Ply *P = &plys[nply++];
            memset(P, 0, sizeof(Ply));
            P->slot = s;
            P->ch = slots[s].ch;
            P->ctrl = slots[s].claimed;
            P->f = &fs[P->ch];
            sim_reset(&P->sim, GM_SPAWN[nply - 1][0], GM_SPAWN[nply - 1][1]);
            P->sim.i = nply - 1;
        }
    }
    /* estado de partida segun el modo elegido (F9) */
    {
        int goal = gm_goal();
        match_clock = (gm_mode == GM_TIEMPO) ? (float)goal * 60.0f : 0.0f;
        golden_point = 0;
        paused = 0;
        round_over_t = 0;
        round_winner = -1;
        belt_reset();
        belt_in = 0.6f;
        alive_left = nply;
        for (int p = 0; p < nply; p++) {
            plys[p].pts = 0;
            plys[p].wins = 0;
            plys[p].lives = (gm_mode == GM_VIDAS) ? goal : -1;
            plys[p].lastHit = -1;
            plys[p].lastHitT = 0;
            plys[p].prev_caidas = 0;
        }
    }
    mode = M_GAME;
    audio_sfx(A_BELL, 0, 0);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;

    maple_device_t *cont;
    cont_state_t *st;
    int finished = 0;
    uint64_t last_ms = timer_ms_gettime64();
    uint64_t fps_t0 = last_ms;
    int fps_frames = 0, fps_show = 0;
    char line[112];
    uint32_t prev_btn[3] = { 0, 0, 0 };

    vid_set_mode(DM_640x480, PM_RGB565);
    srand((unsigned)(timer_ms_gettime64() & 0xffffffu) ^ 0x9e3779b9u);
    pvr_init(&pvr_params);
    pvr_set_bg_color(0.114f, 0.043f, 0.122f);
    r_init();
    font_init();
    audio_init();
    fx_init();
    ui_init();
    audio_music(1, 98.0f);          /* el tema del juego (QE del original) */
    sim_hit_hook = hit_hook;

    arena_build(&arena);
    sim_rope_hook = rope_hook;

    tiles_build(&tiles);

    for (int i = 0; i < 8; i++)
        fighter_build(&fs[i], i);
    /* esqueleto del mapa dia de muertos (malla calavera de la Catrina)
       + su lapida emergente */
    fighter_build_ext(&skel_f, 3, 0);
    sim_reset(&skel_sim, 0, 0);
    {
        Mesh *tb = mesh_new(); mesh_box(tb, .82f, 1.05f, .16f, 0x8f87a8);
        Mesh *tt = mesh_new(); mesh_uv_sphere(tt, .41f, 6, 4, 0x9a93ad);
        rig_init(&skel_tnode[0], -1, v3(0, -4, 0));
        skel_tparts[0].mesh = tb; skel_tparts[0].node = 0;
        skel_tparts[0].tint = 0xffffff;
        mat4_compose(&skel_tparts[0].local, v3(0, .52f, 0), v3(0, 0, 0), v3(1, 1, 1));
        skel_tparts[1].mesh = tt; skel_tparts[1].node = 0;
        skel_tparts[1].tint = 0xffffff;
        mat4_compose(&skel_tparts[1].local, v3(0, 1.02f, 0), v3(0, 0, 0),
                     v3(1, .62f, .22f));
    }

    /* mapa volcan: rocas flotantes, meteoro y aviso de impacto */
    {
        Mesh *rock_m = mesh_new(); mesh_uv_sphere(rock_m, 1.0f, 7, 5, 0x3b2230);
        for (int i = 0; i < 6; i++) {
            rig_init(&rock_nodes[i], -1, v3(0, -50, 0));
            rock_parts[i].mesh = rock_m; rock_parts[i].node = i;
            rock_parts[i].tint = 0xffffff;
            float ws = 0.9f + (i % 3) * 0.35f;
            mat4_compose(&rock_parts[i].local, v3(0, 0, 0), v3(0, i * 0.8f, 0),
                         v3(ws * 1.25f, ws * 0.65f, ws));
            rock_s[i] = -16.0f + i * 6.0f;
            rock_p[i] = ((i & 1) ? 1.0f : -1.0f) * (5.0f + ((i * 37) % 60) / 10.0f);
            rock_sp[i] = 1.5f + (i % 3) * 0.4f;
            rock_ph[i] = i * 1.7f;
        }
        Mesh *met_m = mesh_new(); mesh_uv_sphere(met_m, 0.55f, 7, 5, 0x7a2d10);
        rig_init(&met_node[0], -1, v3(0, -50, 0));
        met_parts[0].mesh = met_m; met_parts[0].node = 0;
        met_parts[0].tint = 0xffffff;
        mat4_ident(&met_parts[0].local);
        Mesh *warn_m = mesh_new(); mesh_disc(warn_m, 1.0f, 0xff3b12);
        rig_init(&warn_node[0], -1, v3(0, -50, 0));
        warn_node[0].scl = v3(0, 0, 0);
        warn_parts[0].mesh = warn_m; warn_parts[0].node = 0;
        warn_parts[0].tint = 0xffffff;
        mat4_ident(&warn_parts[0].local);
    }

    /* mapa azotea: lineas de brisa de las rafagas */
    {
        Mesh *wind_m = mesh_new(); mesh_box(wind_m, 1.4f, .035f, .035f, 0xeaf7ff);
        for (int i = 0; i < 24; i++) {
            rig_init(&wind_nodes[i], -1, v3(0, -50, 0));
            wind_parts[i].mesh = wind_m; wind_parts[i].node = i;
            wind_parts[i].tint = 0xffffff;
            float ws = 0.7f + (i % 4) * 0.3f;
            mat4_compose(&wind_parts[i].local, v3(0, 0, 0), v3(0, 0, 0),
                         v3(ws, 1, 1));
        }
    }

    int pv_ch = -1, pv_skin = -1;

    float cam_yaw = 0.7f, cam_radius = 13.5f;   /* camara FIJA al frente (BUILD 62) */
    V3 cam_look = v3(0, 0.75f, 0);

    const float FIXED_DT = 1.0f / 60.0f;
    int caras = 0;
    int cpu_ms = 0;
    float myaw = 0;
    float water_t = 0.0f;   /* reloj de la animacion del agua */

    while (!finished) {
        audio_frame();
        uint64_t now = timer_ms_gettime64();
        float frame_dt = (now - last_ms) / 1000.0f;
        last_ms = now;
        if (frame_dt > 0.1f) frame_dt = 0.1f;
        if (frame_dt <= 0.0f) frame_dt = FIXED_DT;
        myaw = (float)(now % 10000000) * 0.001f * 0.22f;
        water_t += frame_dt;

        /* --- input de los 3 mandos --- */
        int in_jump[3] = { 0, 0, 0 }, in_dash[3] = { 0, 0, 0 };
        int in_punch[3] = { 0, 0, 0 };
        float in_ix[3] = { 0, 0, 0 }, in_iz[3] = { 0, 0, 0 };
        for (int c = 0; c < 3; c++) {
            cont = maple_enum_type(c, MAPLE_FUNC_CONTROLLER);
            uint32_t btn = 0;
            st = NULL;
            if (cont != NULL) {
                st = (cont_state_t *)maple_dev_status(cont);
                if (st != NULL) btn = st->buttons;
            }
            ctrls[c].connected = (cont != NULL && st != NULL);
            uint32_t press = btn & ~prev_btn[c];

            if (mode == M_LOBBY) {
                if (!ctrls[c].connected) {
                    for (int i = 0; i < 3; i++)
                        if (slots[i].claimed == c) slots[i].claimed = -1;
                    prev_btn[c] = btn;
                    continue;
                }
                if (press & (CONT_DPAD_LEFT | CONT_DPAD_UP))
                    { ctrls[c].cur = (ctrls[c].cur + 2) % 3; audio_sfx(A_TICK, 0, 0); }
                if (press & (CONT_DPAD_RIGHT | CONT_DPAD_DOWN))
                    { ctrls[c].cur = (ctrls[c].cur + 1) % 3; audio_sfx(A_TICK, 0, 0); }
                if (press & CONT_A) {
                    int s = ctrls[c].cur;
                    if (slots[s].claimed == c || slots[s].claimed == -1) {
                        slots[s].claimed = c;
                        editor_ctrl = c;
                        editor_slot = s;
                        mode = M_CHARSEL;
                        audio_sfx(A_JOIN, s, 0);
                    }
                }
                if (press & CONT_B) {
                    int s = ctrls[c].cur;
                    if (slots[s].claimed == c) slots[s].claimed = -1;
                }
                if (press & CONT_START) {
                    /* B37: el titular (tu P1 en pantalla) es SIEMPRE tu
                       primera casilla reclamada (la de mas a la izquierda),
                       no la del cursor: con el cursor, al pulsar START tras
                       editar la casilla 3, el jugador 1 recibia el
                       personaje de la casilla 3. El cursor solo manda
                       al reclamar/editar/soltar. */
                    int s = slot_of(c);
                    if (s >= 0) {
                        starter_ctrl = c;
                        starter_slot = s;
                        mode = M_MODESEL;
                    }
                }
                } else if (mode == M_CHARSEL) {
                if (c != editor_ctrl || !ctrls[c].connected) {
                    if (c == editor_ctrl && !ctrls[c].connected) {
                        editor_ctrl = -1;
                        editor_slot = -1;
                        mode = M_LOBBY;
                    }
                    prev_btn[c] = btn;
                    continue;
                }
                int s = editor_slot;
                if (s < 0 || s > 2 || slots[s].claimed != c) { editor_ctrl = -1; editor_slot = -1; mode = M_LOBBY; prev_btn[c] = btn; continue; }
                if (press & (CONT_DPAD_LEFT | CONT_DPAD_UP))
                    slots[s].ch = ch_step(slots[s].ch, -1, s);
                if (press & (CONT_DPAD_RIGHT | CONT_DPAD_DOWN))
                    slots[s].ch = ch_step(slots[s].ch, 1, s);
                if (press & CONT_X)  slots[s].fest = (slots[s].fest + 1) % 6;
                if (press & CONT_Y)  slots[s].fest = (slots[s].fest + 5) % 6;
                if (press & CONT_B) slots[s].skin = (slots[s].skin + 1) % 11;
                if (press & CONT_A) {
                    fighter_build_ext(&fs[slots[s].ch], slots[s].ch, slots[s].skin);
                    editor_ctrl = -1;
                    editor_slot = -1;
                    mode = M_LOBBY;
                }
            } else if (mode == M_MODESEL) {
                if (c != starter_ctrl || !ctrls[c].connected) {
                    prev_btn[c] = btn;
                    continue;
                }
                if (press & CONT_DPAD_UP)   ms_row = (ms_row + 5) % 6;
                if (press & CONT_DPAD_DOWN) ms_row = (ms_row + 1) % 6;
                if (press & (CONT_DPAD_LEFT | CONT_DPAD_RIGHT)) {
                    int dir = (press & CONT_DPAD_RIGHT) ? 1 : -1;
                    if (ms_row < 5) {
                        int no = GM_NOPTS[ms_row];
                        if (no > 0) gm_opt[ms_row] = (gm_opt[ms_row] + dir + no) % no;
                    } else {
                        mode_vs_ai = !mode_vs_ai;   /* fila RIVAL */
                    }
                }
                if (press & CONT_A) {
                    if (ms_row < 5) gm_mode = ms_row;
                    start_game(mode_vs_ai);
                }
                if (press & CONT_B) mode = M_LOBBY;
            } else if (mode == M_GAME && ctrls[c].connected) {
                if (paused) {
                    /* menu de pausa (BUILD 62): D-pad elige, A confirma.
                       B o START reanudan directo. */
                    if (press & (CONT_DPAD_UP | CONT_DPAD_DOWN)) {
                        pause_sel ^= 1;
                        audio_sfx(A_TICK, 0, 0);
                    }
                    if (press & CONT_A) {
                        if (pause_sel == 0) {
                            paused = 0;               /* REANUDAR */
                        } else {                      /* SALIR DE LA LUCHA */
                            paused = 0;
                            mode = M_LOBBY;
                            tiles_reset(&tiles);
                            banner_t = 0;
                        }
                    } else if (press & (CONT_B | CONT_START)) {
                        paused = 0;
                    }
                    prev_btn[c] = btn;
                    continue;
                }
                /* START abre la pausa para CUALQUIER jugador conectado,
                   aunque este eliminado (B35), en todos los modos. */
                if (press & CONT_START) {
                    paused = 1;
                    pause_sel = 0;
                    audio_sfx(A_TICK, 0, 0);
                    prev_btn[c] = btn;
                    continue;
                }
                for (int p = 0; p < nply; p++) {
                    if (plys[p].ctrl != c || plys[p].elim) continue;
                    if ((btn & CONT_A) && !(prev_btn[c] & CONT_A)) {
                        in_jump[p] = 1;
                        audio_sfx(A_JUMP, plys[p].ch, 0);
                    }
                    if ((btn & CONT_B) && !(prev_btn[c] & CONT_B)) {
                        in_dash[p] = 1;
                        audio_sfx(A_DASH, plys[p].ch, 0);
                    }
                    if ((btn & CONT_X) && !(prev_btn[c] & CONT_X))
                        in_punch[p] = 1;   /* golpe X (BUILD 62) */
                    if (btn & CONT_DPAD_LEFT)  in_ix[p] -= 1;
                    if (btn & CONT_DPAD_RIGHT) in_ix[p] += 1;
                    if (btn & CONT_DPAD_UP)    in_iz[p] -= 1;
                    if (btn & CONT_DPAD_DOWN)  in_iz[p] += 1;
                    if (st->joyx > 40 || st->joyx < -40) in_ix[p] += st->joyx / 126.0f;
                    if (st->joyy > 40 || st->joyy < -40) in_iz[p] += st->joyy / 126.0f;
                }
            }
            prev_btn[c] = btn;
        }

        /* --- actualizacion por modo --- */
        acc += frame_dt;
        float alive = 0;
        for (int p = 0; p < nply; p++)
            if (!plys[p].elim) alive += 1;

        if (mode == M_GAME) {
            int frozen = (paused || round_over_t > 0.0f);
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (!P->ko) continue;
                P->ko_t += frame_dt;
                P->sim.y += P->sim.vy * frame_dt;
                P->sim.vy *= expf(-1.1f * frame_dt);
                P->sim.yaw += 7.0f * frame_dt;
                if ((int)(P->ko_t * 12.0f) & 1) fighter_poke(P->f, -3.0f);
                if (P->ko_t > 0.9f) {
                    P->ko = 0;
                    P->elim = 1;
                    P->sim.active = 0;
                }
            }
            for (int p = 0; p < nply; p++)
                if (plys[p].ctrl < 0 && !plys[p].elim && !frozen) {
                    int j0 = in_jump[p], d0 = in_dash[p];
                    ai_input(&plys[p], frame_dt, &in_ix[p], &in_iz[p],
                             &in_jump[p], &in_dash[p], &in_punch[p]);
                    if (in_jump[p] && !j0) audio_sfx(A_JUMP, plys[p].ch, 0);
                    if (in_dash[p] && !d0) audio_sfx(A_DASH, plys[p].ch, 0);
                }
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->ko || frozen) continue;
                float ix = in_ix[p], iz = in_iz[p];
                if (P->ctrl >= 0) {
                    /* pantalla -> mundo segun la camara fija (yaw 0.7):
                       derecha = (cos,-sin), arriba = -(sin,cos) */
                    float cy = cosf(cam_yaw), sy = sinf(cam_yaw);
                    float wx = ix * cy + iz * sy;
                    float wz = -ix * sy + iz * cy;
                    ix = wx; iz = wz;
                }
                if (gm_mode == GM_CINTURON && belt_holder == p) {
                    ix *= 0.93f; iz *= 0.93f;   /* el cinturon pesa (original) */
                }
                /* golpe X (BUILD 62): dispara el temporizador de la sim */
                if (in_punch[p] && P->sim.punchCd <= 0 && !P->sim.out &&
                    P->sim.stun <= 0 && P->sim.dashT <= 0 && !P->sim.slam &&
                    P->sim.flat <= 0) {
                    int kind = (P->ch == 6) ? 1 : (P->ch == 7) ? 2 : 0;
                    P->sim.punchDur = kind == 1 ? 0.42f : kind == 2 ? 0.38f : 0.30f;
                    P->sim.punchT = P->sim.punchDur;
                    P->sim.punchCd = kind == 1 ? 0.62f : kind == 2 ? 0.68f : 0.50f;
                    P->sim.punchDone = 0;
                }
                sim_input(&P->sim, ix, iz, in_jump[p], in_dash[p]);
            }
            if (frozen) acc = 0.0f;
            while (!frozen && acc >= FIXED_DT) {
                acc -= FIXED_DT;
                for (int p = 0; p < nply; p++) {
                    Ply *P = &plys[p];
                    if (P->elim || P->ko) continue;
                    sim_update(&P->sim, FIXED_DT, &tiles);
                }
                {
                    Sim all[3];
                    for (int p = 0; p < nply; p++) all[p] = plys[p].sim;
                    sim_pair_pass(all, nply, FIXED_DT);
                    for (int p = 0; p < nply; p++) plys[p].sim = all[p];
                }
            }
            /* golpe X (BUILD 62): puñetazo / cola girando / guitarrazo */
            if (!frozen) for (int p = 0; p < nply; p++) {
                Ply *A = &plys[p];
                if (A->elim || A->ko || A->sim.out || A->sim.punchDone) continue;
                Sim *S = &A->sim;
                if (S->punchT <= 0 || S->punchDur <= 0) continue;
                float pfrac = S->punchT / S->punchDur;
                if (pfrac < 0.25f || pfrac > 0.92f) continue;  /* ventana de impacto */
                int kind = (A->ch == 6) ? 1 : (A->ch == 7) ? 2 : 0;
                float range = kind == 1 ? 1.75f : kind == 2 ? 1.85f : 1.45f;
                float pw = kind == 1 ? 13.0f : kind == 2 ? 15.0f : 11.0f;
                float fwfx = sinf(S->yaw), fwfz = cosf(S->yaw);
                for (int q = 0; q < nply; q++) {
                    if (q == p) continue;
                    Ply *V = &plys[q];
                    if (V->elim || V->ko || V->sim.out) continue;
                    Sim *T = &V->sim;
                    if (T->ioIv > 0 || T->safe > 0) continue;
                    float dx = T->x - S->x, dz = T->z - S->z;
                    float d = sqrtf(dx * dx + dz * dz);
                    if (d > range || d < 1e-4f) continue;
                    if (fabsf(T->y - S->y) > 1.3f) continue;
                    /* la cola azota a cualquier lado; puño y guitarra, al frente */
                    if (kind != 1 && d > 0.75f &&
                        (dx * fwfx + dz * fwfz) / d < 0.15f) continue;
                    T->vx = dx / d * pw;
                    T->vz = dz / d * pw;
                    T->vy = kind == 2 ? 6.5f : kind == 1 ? 5.5f : 5.0f;
                    T->stun = kind == 2 ? 0.42f : kind == 1 ? 0.34f : 0.28f;
                    T->knock = kind == 2 ? 0.58f : kind == 1 ? 0.50f : 0.45f;
                    T->ioIv = 0.75f;
                    T->grounded = 0;
                    S->punchDone = 1;
                    sim_hit_hook(p, q, pw);
                    audio_sfx(A_HIT, A->ch, 0);
                    break;
                }
            }
            tiles_update(&tiles, frame_dt);
            arena_update(&arena, frame_dt);
            skel_update(frame_dt);
            lava_update(frame_dt);
            azotea_update(frame_dt);
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                /* ventana de 5 s del ultimo agresor (vence lastHit) */
                if (P->lastHitT > 0.0f) {
                    P->lastHitT -= frame_dt;
                    if (P->lastHitT <= 0.0f) P->lastHit = -1;
                }
                /* caida fuera del ring este frame -> logica del modo (HT) */
                if (!P->elim && P->sim.caidas > P->prev_caidas) {
                    P->prev_caidas = P->sim.caidas;
                    on_fall(p);
                }
                /* baldosa de hielo pisada (mapa nevado): se agrieta */
                if (!P->elim && !P->sim.out && P->sim.grounded) {
                    int ti = tiles_at(&tiles, P->sim.x, P->sim.z);
                    if (ti >= 0 && tiles_ice_touch(&tiles, ti))
                        audio_sfx(A_CRACK, P->ch, 0);
                }
                if (P->elim) continue;
                if (P->sim.dashT > 0 && !P->stretch) {
                    fighter_poke(P->f, 3.2f);
                    P->stretch = 1;
                }
                if (P->sim.dashT <= 0) P->stretch = 0;
                fighter_animate(P->f, &P->sim, frame_dt);
            }
            /* --- estado de partida segun el modo (F9) --- */
            if (winner == -1 && !paused) {
                if (gm_mode == GM_TIEMPO && !golden_point) {
                    match_clock -= frame_dt;
                    if (match_clock <= 0.0f) {
                        match_clock = 0;
                        audio_sfx(A_BELL, 0, 0);   /* suena la campana */
                        int w = leader_by_pts();
                        if (w >= 0) match_end(w);
                        else golden_point = 1;   /* empate: vale el proximo punto */
                    }
                } else if (gm_mode == GM_INFINITO) {
                    match_clock += frame_dt;
                } else if (gm_mode == GM_CINTURON) {
                    if (belt_holder >= 0) {
                        plys[belt_holder].pts += frame_dt;
                        if (plys[belt_holder].pts >= (float)gm_goal()) {
                            plys[belt_holder].pts = (float)gm_goal();
                            match_end(belt_holder);
                        }
                    } else {
                        belt_update(&tiles, frame_dt);
                    }
                }
            }
            if (gm_mode == GM_RONDAS && winner == -1 && nply >= 2) {
                if (round_over_t > 0.0f) {
                    round_over_t -= frame_dt;
                    if (round_over_t <= 0.0f) reset_round(&tiles);
                } else {
                    int ec = 0, last = -1;
                    for (int p = 0; p < nply; p++)
                        if (plys[p].elim) ec++; else last = p;
                    if (ec == nply - 1 && last >= 0) {
                        round_winner = last;
                        plys[last].wins++;
                        if (plys[last].wins >= gm_goal()) match_end(last);
                        else { round_over_t = 2.4f; audio_sfx(A_BELL, 0, 0); }
                    } else if (ec == nply) {
                        /* todos eliminados a la vez: elegir uno al azar
                           entre los eliminados define al ganador */
                        int cand[3], nc = 0;
                        for (int p2 = 0; p2 < nply; p2++)
                            if (plys[p2].elim) cand[nc++] = p2;
                        if (nc > 0) {
                            int w2 = cand[rand() % nc];
                            round_winner = w2;
                            plys[w2].wins++;
                            if (plys[w2].wins >= gm_goal()) match_end(w2);
                            else { round_over_t = 2.4f; audio_sfx(A_BELL, 0, 0); }
                        }
                    }
                }
            }
            if (gm_mode == GM_VIDAS && winner == -1 && alive_left <= 1) {
                if (alive_left == 1) {
                    for (int q = 0; q < nply; q++)
                        if (plys[q].lives > 0) { match_end(q); break; }
                } else {
                    int cand[3], nc = 0;
                    for (int q = 0; q < nply; q++)
                        if (plys[q].elim || plys[q].ko) cand[nc++] = q;
                    if (nc > 0) match_end(cand[rand() % nc]);
                }
            }
            if (winner != -1) {
                banner_t += frame_dt;
                if (winner >= 0 && banner_t > 0.8f && banner_t < 5.0f) {
                    fx_confetti();
                    fx_confetti();
                }
            }
        } else {
            if (cur_map != 0) {   /* fuera de la partida: lobby en mapa lucha */
                cur_map = 0;
                arena_set_map(&arena, 0);
                tiles_set_map(&tiles, 0);
            }
            tiles_reset(&tiles);
            arena_update(&arena, frame_dt);

            if (mode == M_LOBBY || mode == M_MODESEL) {
                for (int s = 0; s < 3; s++) {
                    if (slots[s].claimed < 0) continue;
                    Fighter *lf = &fs[slots[s].ch];
                    fighter_menu(lf, frame_dt, 0, myaw);
                    lf->nodes[N_ROOT].pos.x = (s - 1) * 3.4f;
                    rig_update(lf->nodes, F_NODE_COUNT);
                }
            } else if (mode == M_CHARSEL) {
                int s = editor_slot;
                if (s >= 0 && s <= 2 && slots[s].claimed == editor_ctrl) {
                    if (pv_ch != slots[s].ch || pv_skin != slots[s].skin) {
                        pv_ch = slots[s].ch;
                        pv_skin = slots[s].skin;
                        fighter_build_ext(&pv, pv_ch, pv_skin);
                    }
                    if (slots[s].fest == 0)
                        fighter_menu(&pv, frame_dt, 1, myaw);
                    else
                        fighter_party(&pv, frame_dt, slots[s].fest, myaw);
                } else {
                    editor_ctrl = -1;
                    editor_slot = -1;
                    mode = M_LOBBY;
                }
            }
        }

        /* --- camara --- */
        Camera cam;
        if (mode == M_GAME) {
            V3 target = v3(0, 0.75f, 0);
            if (alive > 0) {
                float ax = 0, az = 0;
                for (int p = 0; p < nply; p++)
                    if (!plys[p].elim) { ax += plys[p].sim.x; az += plys[p].sim.z; }
                target = v3(ax / alive * 0.45f, 0.75f, az / alive * 0.45f);
            }
            float ck = 1.0f - expf(-4.0f * frame_dt);
            cam_look = v3(cam_look.x + (target.x - cam_look.x) * ck,
                          cam_look.y,
                          cam_look.z + (target.z - cam_look.z) * ck);
            /* camara fija al frente: ni gira ni se acerca; solo sigue
               suavemente al grupo para encuadrar la accion */
            cam.center = cam_look;
            cam.fovy = 48.0f * (float)M_PI / 180.0f;
            float rad = nply >= 3 ? cam_radius + 2.5f : cam_radius;
            cam.eye = v3(cam_look.x + sinf(cam_yaw) * rad,
                         cam_look.y + rad * 0.78f,
                         cam_look.z + cosf(cam_yaw) * rad);
        } else if (mode == M_LOBBY) {
            cam.center = v3(0, 1.15f, 0);
            cam.fovy = 40.0f * (float)M_PI / 180.0f;
            cam.eye = v3(sinf(myaw) * 8.2f, 2.3f, cosf(myaw) * 8.2f);
        } else {
            cam.center = v3(cosf(myaw) * 0.95f, 1.05f, -sinf(myaw) * 0.95f);
            cam.fovy = 34.0f * (float)M_PI / 180.0f;
            cam.eye = v3(sinf(myaw) * 5.2f, 1.55f, cosf(myaw) * 5.2f);
        }
        r_set_camera(&cam);
        r_set_sky_mode(mode == M_LOBBY || mode == M_MODESEL ? 1
                       : (mode == M_CHARSEL ? 2
                       : (mode == M_GAME && cur_map == 1) ? 3
                       : (mode == M_GAME && cur_map == 2) ? 4
                       : (mode == M_GAME && cur_map == 3) ? 5
                       : (mode == M_GAME && cur_map == 4) ? 6
                       : (mode == M_GAME && cur_map == 5) ? 7
                       : (mode == M_GAME && cur_map == 6) ? 8 : 0));
        audio_crowd(mode == M_GAME ? 0.8f : 0.0f);

        fx_update(frame_dt);

        uint64_t cpu_t0 = timer_ms_gettime64();
        pvr_wait_ready();
        r_budget_begin(30000);
        pvr_scene_begin();
        pvr_list_begin(PVR_LIST_OP_POLY);
        r_draw_sky();
        if (mode == M_GAME && cur_map == 2) r_draw_water(water_t);
        if (mode == M_GAME && cur_map == 5) r_draw_lava(water_t);
        pvr_prim(r_hdr_op(), sizeof(pvr_poly_hdr_t));
        r_draw_parts(arena.nodes, arena.parts, arena.nparts);
        tiles_draw(&tiles);
        caras = 0;
        if (mode == M_GAME) {
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (!P->elim && !P->sim.out && P->sim.y > -1.0f)
                    draw_shadow(P->f, P->sim.x, P->sim.z);
            }
            for (int p = 0; p < nply; p++)
                if (!plys[p].elim)
                    caras += r_draw_parts(plys[p].f->nodes, plys[p].f->parts,
                                          plys[p].f->nparts);
        }
        if (mode == M_GAME && cur_map == 4 && skel_state != 0) {
            if (skel_state == 2) draw_shadow(&skel_f, skel_x, skel_z);
            r_draw_parts(skel_tnode, skel_tparts, 2);
            caras += r_draw_parts(skel_f.nodes, skel_f.parts, skel_f.nparts);
        }
        if (mode == M_GAME && cur_map == 5) {
            r_draw_parts(rock_nodes, rock_parts, 6);
            if (met_state == 1 || met_state == 2)
                r_draw_parts(warn_node, warn_parts, 1);
            if (met_state == 2)
                r_draw_parts(met_node, met_parts, 1);
        }
        if (mode == M_GAME && cur_map == 3 && wind_state != 0)
            r_draw_parts(wind_nodes, wind_parts, 24);
        if (mode == M_LOBBY || mode == M_MODESEL) {
            for (int s = 0; s < 3; s++) {
                if (slots[s].claimed < 0) continue;
                Fighter *lf = &fs[slots[s].ch];
                caras += r_draw_parts(lf->nodes, lf->parts, lf->nparts);
            }
        } else if (mode == M_CHARSEL) {
            if (pv_ch >= 0)
                caras += r_draw_parts(pv.nodes, pv.parts, pv.nparts);
        }
        if (mode == M_GAME && gm_mode == GM_CINTURON && winner == -1) {
            if (belt_holder >= 0) {
                Ply *H = &plys[belt_holder];
                if (!H->sim.out)
                    r_draw_belt(H->sim.x, H->sim.y + 1.05f, H->sim.z,
                                H->sim.yaw, H->sim.scale);
            } else if (belt_on) {
                float bt = (float)(now % 10000000) * 0.001f;
                r_draw_belt(belt_x, belt_y, belt_z, bt, 1.0f);
            }
        }
        pvr_list_finish();

        pvr_list_begin(PVR_LIST_TR_POLY);
        pvr_prim(r_hdr_tr(), sizeof(pvr_poly_hdr_t));
        r_draw_beams((float)(now % 10000000) * 0.001f);
        if (mode == M_GAME) {
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->sim.out) continue;
                if (tiles_floor(&tiles, P->sim.x, P->sim.z, 0.36f * P->sim.scale))
                    r_draw_shadow(P->f->nodes, 0, 0.40f, 0x46);
            }
        }
        font_begin();
        if (mode == M_LOBBY) {
            ui_panel(16, 8, 608, 40, UI_PANEL, UI_BOR);
            ui_text(30, 15, UI_SEL, "TRES CAIDAS");
            ui_text(172, 15, UI_DIM, "BUILD 63");
            ui_text(334, 15, UI_TXT, "LOBBY: ELIGE TU JUGADOR");
            ui_panel(16, 56, 608, 60, UI_PANEL, UI_BOR_DIM);
            ui_text(52, 62, UI_TXT, "D-pad: cursor    A: unirse/editar    B: soltar");
            ui_text(118, 86, UI_DIM, "START (mando con slot): elegir modo");
            for (int s = 0; s < 3; s++) {
                float x = 16.0f + s * 208.0f, y = 338.0f, w = 192.0f, h = 112.0f;
                int claimed = slots[s].claimed >= 0;
                uint32_t col = claimed ? (0xff000000u | FIGHTER_MAIN[slots[s].ch])
                                       : 0xff4a4455;
                ui_panel(x, y, w, h, claimed ? UI_PANEL2 : UI_PANEL,
                         claimed ? UI_SEL : UI_BOR_DIM);
                ui_slot(x, y, w, 8, col);
                snprintf(line, sizeof(line), "P%d", s + 1);
                ui_text(x + 10, y + 12, claimed ? UI_SEL : UI_DIM, line);
                if (claimed) {
                    ui_text(x + 52, y + 12, UI_TXT, FIGHTER_NAMES[slots[s].ch]);
                    snprintf(line, sizeof(line), "%s", SKIN_NAMES[slots[s].skin]);
                    ui_text(x + 10, y + 36, UI_DIM, line);
                    snprintf(line, sizeof(line), "%s", FEST_NAMES[slots[s].fest]);
                    ui_text(x + 10, y + 60, UI_DIM, line);
                } else {
                    ui_text(x + 10, y + 40, UI_DIM, "(A para unirse)");
                }
                for (int c = 0; c < 3; c++) {
                    if (!ctrls[c].connected || ctrls[c].cur != s) continue;
                    ui_slot(x + w - 82, y + 84, 72, 22, 0xcc0c6f7c);
                    snprintf(line, sizeof(line), "MANDO %d", c + 1);
                    ui_text(x + w - 76, y + 84, UI_TXT, line);
                }
            }
        } else if (mode == M_CHARSEL) {
            int s = editor_slot;
            if (s >= 0) {
                float px = 356.0f, py = 36.0f, pw = 276.0f, ph = 398.0f;
                ui_panel(px, py, pw, ph, UI_PANEL, UI_BOR);
                snprintf(line, sizeof(line), "JUGADOR %d", s + 1);
                ui_text(px + 14, py + 10, UI_SEL, line);
                ui_text(px + pw - 82, py + 10, UI_DIM, "BUILD 63");
                ui_text(px + 14, py + 34, UI_TXT, "ELIGE LUCHADOR");
                for (int i = 0; i < 8; i++) {
                    int col = i % 2, row = i / 2;
                    float x = px + 10.0f + col * 130.0f, y = py + 62.0f + row * 48.0f;
                    float w = 122.0f, h = 44.0f;
                    int taken = ch_taken_by_other(i, s);
                    int sel = (i == slots[s].ch);
                    ui_card(x, y, w, h, 0xff000000u | FIGHTER_MAIN[i], sel);
                    ui_slot(x + 3, y + h - 24, w - 6, 21,
                            taken ? 0xcc33222e : 0xcc1d0b1f);
                    ui_text(x + 8, y + h - 22, taken ? UI_DIM : UI_TXT,
                            FIGHTER_NAMES[i]);
                    if (sel) ui_arrow(x + w - 20, y + 6, 12, UI_SEL);
                    if (taken) ui_text(x + w - 52, y + 4, UI_AT, "OCUP");
                }
                float ry = py + 262.0f;
                ui_text(px + 14, ry, UI_TXT, "SKIN");
                snprintf(line, sizeof(line), "%d/11 %s",
                         slots[s].skin + 1, SKIN_NAMES[slots[s].skin]);
                ui_text(px + 78, ry, UI_RO, line);
                ui_bar(px + 14, ry + 26, pw - 28, 9, (slots[s].skin + 1) / 11.0f,
                       UI_RO, 0x661d0b1f);
                ry += 46.0f;
                ui_text(px + 14, ry, UI_TXT, "FESTEJO");
                snprintf(line, sizeof(line), "%d/6 %s",
                         slots[s].fest + 1, FEST_NAMES[slots[s].fest]);
                ui_text(px + 106, ry, UI_TI, line);
                ui_bar(px + 14, ry + 26, pw - 28, 9, (slots[s].fest + 1) / 6.0f,
                       UI_TI, 0x661d0b1f);
                ry += 48.0f;
                ui_text(px + 14, ry, UI_DIM, "D-pad: luchador");
                ui_text(px + 14, ry + 22, UI_DIM, "B skin / X/Y festejo");
                ui_text(px + 14, ry + 44, UI_DIM, "A: listo");
                /* cartel del luchador actual bajo la vista 3D */
                ui_panel(16, 396, 336, 52, UI_PANEL, UI_BOR_DIM);
                ui_text(28, 402, UI_SEL, FIGHTER_NAMES[slots[s].ch]);
                ui_text(28, 424, UI_DIM, FIGHTER_NICKS[slots[s].ch]);
            }
        } else if (mode == M_MODESEL) {
            float px = 96.0f, py = 56.0f, pw = 448.0f, ph = 368.0f;
            ui_panel(px, py, pw, ph, UI_PANEL, UI_BOR);
            ui_text(px + (pw - strlen("MODO DE JUEGO") * 12.0f) * 0.5f,
                    py + 12, UI_SEL, "MODO DE JUEGO");
            for (int r = 0; r < 6; r++) {
                float ry = py + 46.0f + r * 34.0f;
                int sel = (ms_row == r);
                char val[40];
                ui_panel(px + 16, ry, pw - 32, 28, sel ? UI_PANEL2 : UI_PANEL,
                         sel ? UI_SEL : UI_BOR_DIM);
                if (sel) ui_arrow(px + 24, ry + 6, 16, UI_SEL);
                if (r < 5) {
                    ui_text(px + 48, ry + 2, sel ? UI_SEL : UI_TXT, GM_NAMES[r]);
                    if (GM_NOPTS[r] > 0)
                        snprintf(val, sizeof(val), "%d %s",
                                 GM_OPTS[r][gm_opt[r]], GM_UNITS[r]);
                    else
                        snprintf(val, sizeof(val), "%s", GM_UNITS[r]);
                } else {
                    ui_text(px + 48, ry + 2, sel ? UI_SEL : UI_TXT, "RIVAL");
                    snprintf(val, sizeof(val), "%s",
                             mode_vs_ai ? "VS AI (2 CPU)" : "VS OP (humanos)");
                }
                float vx = px + pw - 16.0f - strlen(val) * 12.0f;
                ui_text(vx, ry + 2, sel ? UI_SEL : UI_DIM, val);
                if (sel && (r == 5 || GM_NOPTS[r] > 0)) {
                    ui_text(vx - 24.0f, ry + 2, UI_DIM, "<");
                    ui_text(vx + strlen(val) * 12.0f + 2.0f, ry + 2, UI_DIM, ">");
                }
            }
            /* descripcion del modo elegido (textos del original) */
            {
                int smr = ms_row < 5 ? ms_row : gm_mode;
                float dy = py + 46.0f + 6 * 34.0f + 10.0f;
                for (int l = 0; l < 3; l++) {
                    const char *t = GM_DESC[smr][l];
                    if (!t[0]) continue;
                    ui_text(px + (pw - strlen(t) * 12.0f) * 0.5f, dy, UI_DIM, t);
                    dy += 26.0f;
                }
            }
            ui_text(px + (pw - strlen("A: jugar   B: volver") * 12.0f) * 0.5f,
                    py + ph - 52, UI_DIM, "A: jugar   B: volver");
            ui_text(px + 16, py + ph - 26, UI_DIM, "D-pad: modo / opcion");
            ui_text(px + pw - 96, py + ph - 26, UI_DIM, "BUILD 63");
        } else {
            if (gm_mode == GM_TIEMPO || gm_mode == GM_INFINITO) {
                int cs = (int)ceilf(match_clock - 0.000001f);
                if (cs < 0) cs = 0;
                snprintf(line, sizeof(line), "%d:%02d", cs / 60, cs % 60);
                ui_panel(492, 12, 136, 30, UI_PANEL, UI_BOR);
                ui_text(492.0f + (136.0f - strlen(line) * 12.0f) * 0.5f, 15,
                        UI_SEL, line);
                if (golden_point)
                    ui_text(492.0f + (136.0f - strlen("PUNTO DE ORO") * 12.0f) * 0.5f,
                            46, 0xffffc213, "PUNTO DE ORO");
            } else {
                ui_panel(492, 12, 136, 30, UI_PANEL, UI_BOR_DIM);
                ui_text(512, 15, UI_DIM, "BUILD 63");
            }
            for (int p = 0; p < nply; p++) {
                float x = 12.0f, y = 12.0f + p * 36.0f, w = 330.0f, h = 34.0f;
                uint32_t col = 0xff000000u | FIGHTER_MAIN[plys[p].ch];
                ui_panel(x, y, w, h, UI_PANEL,
                         plys[p].elim ? UI_BOR_DIM
                         : (gm_mode == GM_CINTURON && belt_holder == p)
                             ? 0xffffc213 : col);
                ui_slot(x + 6, y + 8, 18, 18, plys[p].elim ? 0xff4a4455 : col);
                snprintf(line, sizeof(line), "P%d", p + 1);
                ui_text(x + 34, y + 5, plys[p].elim ? UI_DIM : UI_SEL, line);
                ui_text(x + 70, y + 5, UI_DIM, plys[p].ctrl < 0 ? "CPU" : "HUM");
                ui_text(x + 120, y + 5, plys[p].elim ? UI_DIM : UI_TXT,
                        FIGHTER_NAMES[plys[p].ch]);
                if (gm_mode == GM_RONDAS || gm_mode == GM_VIDAS) {
                    /* pips: rondas ganadas / vidas restantes (HUD del original) */
                    int goal = gm_goal();
                    int filled = (gm_mode == GM_RONDAS) ? plys[p].wins : plys[p].lives;
                    float step = goal > 5 ? 13.0f : 17.0f;
                    float pw2 = step - 3.0f;
                    float px0 = x + w - 8.0f - goal * step;
                    float nx = x + 120.0f +
                               strlen(FIGHTER_NAMES[plys[p].ch]) * 12.0f + 10.0f;
                    if (px0 < nx) px0 = nx;
                    for (int k = 0; k < goal; k++) {
                        float px2 = px0 + k * step;
                        if (px2 + pw2 > x + w - 4.0f) break;
                        ui_quad(px2, y + 12, px2 + pw2, y + 12 + pw2,
                                k < filled ? col : 0x551d0b1f);
                    }
                } else if (gm_mode == GM_CINTURON) {
                    /* barra de segundos con el cinturon (HUD del original) */
                    float fr = gm_goal() > 0 ? plys[p].pts / (float)gm_goal() : 0.0f;
                    if (fr > 1.0f) fr = 1.0f;
                    ui_quad(x + 6, y + h - 5, x + w - 6, y + h - 1, 0x551d0b1f);
                    if (fr > 0.0f)
                        ui_quad(x + 6, y + h - 5, x + 6 + (w - 12) * fr, y + h - 1,
                                belt_holder == p ? 0xffffc213 : col);
                    if (belt_holder == p)
                        ui_text(x + w - 6 - strlen("CINTURON") * 12.0f, y + 5,
                                0xffffc213, "CINTURON");
                } else {   /* TIEMPO / INFINITO: puntos */
                    snprintf(line, sizeof(line), "%+d", (int)plys[p].pts);
                    ui_text(x + w - 16.0f - strlen(line) * 12.0f, y + 5,
                            plys[p].elim ? UI_DIM : UI_SEL, line);
                }
            }
            if (winner != -1) {
                if (banner_t > 0.8f) {
                    float bw = 300.0f, bh = 104.0f;
                    float bx = (640.0f - bw) * 0.5f, by = 176.0f;
                    ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                    if (winner >= 0) {
                        snprintf(line, sizeof(line), "P%d GANA!", winner + 1);
                        ui_text(bx + (bw - strlen(line) * 12.0f) * 0.5f, by + 14,
                                UI_SEL, line);
                        const char *gr = FIGHTER_GRITOS[plys[winner].ch];
                        ui_text(bx + (bw - strlen(gr) * 12.0f) * 0.5f, by + 40,
                                UI_TXT, gr);
                    } else {
                        ui_text(bx + (bw - strlen("EMPATE") * 12.0f) * 0.5f, by + 14,
                                UI_TXT, "EMPATE");
                    }
                    ui_text(bx + (bw - strlen("START: pausa") * 12.0f) * 0.5f,
                            by + 70, UI_DIM, "START: pausa");
                }
            } else {
                ui_panel(12, 406, 420, 36, UI_PANEL, UI_BOR_DIM);
                ui_text(24, 412, UI_TXT,
                        "A: salto/slam   B: dash   START: pausa");
            }
            if (round_over_t > 0.0f && winner == -1) {
                float bw = 360.0f, bh = 64.0f;
                float bx = (640.0f - bw) * 0.5f, by = 200.0f;
                ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                snprintf(line, sizeof(line), "RONDA PARA P%d", round_winner + 1);
                ui_text(bx + (bw - strlen(line) * 12.0f) * 0.5f, by + 12, UI_SEL, line);
                snprintf(line, sizeof(line), "P%d: %d de %d rondas",
                         round_winner + 1, plys[round_winner].wins, gm_goal());
                ui_text(bx + (bw - strlen(line) * 12.0f) * 0.5f, by + 38, UI_TXT, line);
            }
            if (paused) {
                float bw = 320.0f, bh = 150.0f;
                float bx = (640.0f - bw) * 0.5f, by = 170.0f;
                ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                ui_text(bx + (bw - strlen("PAUSA") * 12.0f) * 0.5f, by + 14, UI_SEL, "PAUSA");
                const char *popts[2] = { "REANUDAR", "SALIR DE LA LUCHA" };
                for (int k = 0; k < 2; k++) {
                    float oy = by + 52.0f + k * 30.0f;
                    if (k == pause_sel) ui_text(bx + 66.0f, oy, UI_SEL, ">");
                    ui_text(bx + 92.0f, oy, (k == pause_sel) ? UI_SEL : UI_TXT,
                            popts[k]);
                }
                ui_text(bx + (bw - strlen("D-pad + A") * 12.0f) * 0.5f, by + 122,
                        UI_DIM, "D-pad + A");
            }
            /* tags de nombre sobre la cabeza (s.tags del original) */
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->sim.out) continue;
                float sx, sy;
                float wx = P->f->nodes[N_ROOT].world.m[3];
                float wy = P->f->nodes[N_ROOT].world.m[7];
                float wz = P->f->nodes[N_ROOT].world.m[11];
                if (r_project(wx, wy + 2.25f, wz, &sx, &sy)) {
                    snprintf(line, sizeof(line), "P%d", p + 1);
                    ui_quad(sx - 9, sy - 2, sx + 19, sy + 22, 0xaa1d0b1f);
                    ui_text(sx - 6, sy, 0xff000000u | FIGHTER_MAIN[P->ch], line);
                }
            }
        }
        snprintf(line, sizeof(line), "FPS: %d  caras: %d  cpu: %dms", fps_show, caras, cpu_ms);
        ui_text(16, 454, 0xff2ee66b, line);
        fx_draw(cam.eye.x, cam.eye.y, cam.eye.z);
        ui_flush();   /* B35: ningun quad queda en el lote sin enviar */
        pvr_list_finish();
        pvr_scene_finish();
        cpu_ms = (int)(timer_ms_gettime64() - cpu_t0);

        fps_frames++;
        if (now - fps_t0 >= 1000) {
            fps_show = (int)(fps_frames * 1000 / (now - fps_t0));
            fps_frames = 0;
            fps_t0 = now;
        }
    }

    for (int i = 0; i < 8; i++) fighter_free(&fs[i]);
    fighter_free(&pv);
    audio_shutdown();
    pvr_shutdown();
    return 0;
}
