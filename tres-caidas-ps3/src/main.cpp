/*
 * Tres Caídas — PS3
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
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <io/pad.h>
#include <rsx/rsx.h>
#include <sysutil/video.h>
#include <sysutil/sysutil.h>

static bool finished;
static void system_event(u64 status, u64, void *) {
    if (status == SYSUTIL_EXIT_GAME) finished = true;
}
#include "render.h"
#include "fighter.h"
#include "presentation.h"
#include "arena.h"
#include "tiles.h"
#include "font.h"
#include "world.h"
#include "account.h"
static Account account;
void loadProps();
void drawChair(const Node &);
void drawBelt(float,float,float,float);
void drawProps(const World&);
#include "audio.h"
#include "fx.h"
#include "ui.h"
#include "gpu.h"
#include "compat.h"

/* PS3 input mapping to KOS-style constants */
#define CONT_DPAD_LEFT  0x01
#define CONT_DPAD_DOWN  0x02
#define CONT_DPAD_RIGHT 0x04
#define CONT_DPAD_UP    0x08
#define CONT_L1 0x200
#define CONT_R1 0x400
#define CONT_START      0x10
#define CONT_SQUARE          0x20
#define CONT_CROSS          0x40
#define CONT_CIRCLE          0x80
#define CONT_TRIANGLE          0x100

typedef struct { int joyx, joyy; } cont_state_t;


static Arena arena;   /* global: el hook de cuerdas lo necesita */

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
static Slot slots[3] = { { -1, 0, 0, 0 }, { -1, 1, 0, 0 }, { -1, 2, 0, 0 } };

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

    float pts;            /* puntos (tiempo/infinito) o segundos (cinturon) */
    int lives;            /* vidas restantes (VIDAS; -1 = sin limite) */
    int wins;             /* rondas ganadas (RONDAS) */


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
static int gm_mode = 0;                     /* modo elegido (lo fija MODESEL) */
static int gm_opt[5] = { 1, 1, 0, 1, 0 };   /* opcion por modo (def del original) */
static int ms_row = 0;                      /* cursor MODESEL: 0-4 modos, 5 = rival */
static int gm_goal(void) {
    return GM_NOPTS[gm_mode] ? GM_OPTS[gm_mode][gm_opt[gm_mode]] : 0;
}
/* estado de la partida segun el modo */
static float match_clock;       /* tiempo: cuenta atras; infinito: hacia arriba */
static int golden_point;        /* contrarreloj empatado al 0:00: vale el proximo punto */
static int paused_inf;          /* pausa de TIEMPO INFINITO (Terminar lucha) */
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
static const char *powerName(Power p) {
    return p==Power::Chile ? "CHILE" : p==Power::Tamal ? "TAMAL" : "SILLA";
}

static World world;
static bool cameraCut=true;
static int stageIndex;
static const char *rules[]={
    "Tres cuerdas y tres orillas abiertas",
    "Cruza los canales por los puentes",
    "Evita el crater y las marcas rojas",
    "La lona congelada dificulta frenar",
    "Gravedad baja y sin cuerdas",
    "Corre contra las rafagas de viento",
    "Salta las tumbas y embiste calacas"
};
static const char *stageNames[] = {"LA ARENA", "LA TRAJINERA", "EL VOLCAN", "EL NEVADO",
                                   "LA LUNA",  "LA AZOTEA",    "EL PANTEON"};
static int knockouts;
static double played;
static void worldHud() {
    for (const auto &rock : world.rocks)
        if (rock.on) {
            float u, v;
            for (int k = 0; k < 32; k++) {
                float a = k * .19634954f;
                if (r_project(rock.x + 1.9f * cosf(a), .04f, rock.z + 1.9f * sinf(a), &u, &v))
                    ui_quad(u - 2, v - 2, u + 2, v + 2, 0xffff2727);
            }
        }
    if (world.gust) {
        float x, y, u, v;
        if (r_project(0, 0, 0, &x, &y) && r_project(world.gx, 0, world.gz, &u, &v)) {
            float a = atan2f(v - y, u - x);
            ui_text(230, 110, world.gust == 1 ? UI_SEL : UI_TI, "VIENTO");
            for (int i = 0; i <= 26; i++) {
                float dx = 336 + i * cosf(a), dy = 120 + i * sinf(a);
                ui_quad(dx - 1, dy - 1, dx + 2, dy + 2, UI_SEL);
                if (i > 16)
                    for (int side = -1; side <= 1; side += 2) {
                        float d = (26 - i) * side;
                        ui_quad(dx + d * sinf(a) - 1, dy - d * cosf(a) - 1, dx + d * sinf(a) + 2,
                                dy - d * cosf(a) + 2, UI_SEL);
                    }
            }
        }
    }
    if (world.warning && !world.falling)
        ui_text(223, 90, UI_SEL, "SE VAN LAS CUERDAS");
    for (int j = 0; j < nply; ++j) {
        const Sim &s = plys[j].sim;
        float x, y;
        if (plys[j].elim && s.outT >= .9f && r_project(s.ax, .1f, s.az, &x, &y)) {
            unsigned color = s.tomCd > 0 ? UI_DIM : 0xff000000u | FIGHTER_MAIN[plys[j].ch];
            ui_quad(x - 10, y - 1, x + 10, y + 1, color);
            ui_quad(x - 1, y - 8, x + 1, y + 8, color);
            ui_text(x + 10, y - 10, color, j == 0 ? "J1" : j == 1 ? "J2" : "J3");
        }
    }
}

static void hit_hook(int atk_i, int vic_i, float power) {
    if (gm_mode == GM_CINTURON && belt_holder == vic_i && winner == -1) {
        belt_holder = atk_i;
        audio_sfx(A_BELL, atk_i, 0);
    }
    Sim *vs = &plys[vic_i].sim;
    Sim *as = &plys[atk_i].sim;
    audio_sfx(as->power==Power::Silla?A_CHAIR:A_HIT,plys[atk_i].ch,clampf(power,.2f,1.2f));
    float dx = vs->x - as->x, dz = vs->z - as->z;
    float d = sqrtf(dx * dx + dz * dz) + 1e-5f;
    uint32_t col = FIGHTER_MAIN[plys[atk_i].ch];
    fx_splat(vs->x, vs->y + 1.0f, vs->z, dx / d, dz / d, col,
             power, (int)(vs->x * 91 + vs->z * 57 + power * 13));
    fighter_poke(plys[vic_i].f, -4.5f - power * 2.0f);   /* aplastar */
    fighter_poke(plys[atk_i].f, 2.5f);                   /* estirar */
}

/* los 6 luchadores preconstruidos (skin original); los slots CPU pueden
   reconstruir el suyo con la skin elegida/aleatoria */
static Fighter fs[6];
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
    for (int k = 0; k < 6; k++) {
        ch = (ch + dir + 6) % 6;
        if (!ch_taken_by_other(ch, myslot)) return ch;
    }
    return ch;
}

/* IA de los 2 CPU: persigue al rival vivo mas cercano; salta y pega
   dash con probabilidades por segundo; no actua mientras cae. */
static void ai_input(Ply *P, float dt, float *ix, float *iz, int *jump, int *dash) {
    Sim *S = &P->sim;
    *ix = *iz = 0; *jump = *dash = 0;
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
    if (gm_mode == GM_CINTURON && belt_holder >= 0 && &plys[belt_holder] != P)
        tgt = belt_holder;
    if (tgt < 0) return;
    float dx = plys[tgt].sim.x - S->x, dz = plys[tgt].sim.z - S->z;
    if (gm_mode == GM_CINTURON && belt_on) {
        dx=belt_x-S->x; dz=belt_z-S->z;
    } else if(S->power==Power::None&&gm_mode!=GM_CINTURON&&bd>9){
        for(const auto &item:world.items) if(item.kind!=Power::None){
            dx=item.x-S->x; dz=item.z-S->z;break;
        }
    }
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
    if(stageIndex==6)account.data.bump(7);
    account.gain=account.data.finish(w>=0?plys[w].ch:-1,knockouts,played);
    account.save();
    winner = w;
    banner_t = 0;
    if (w >= 0) audio_sfx(A_FANFARE, plys[w].ch, 0);
}

static void trigger_ko(Ply *P) {   /* KO vertical (el clasico de las 3 caidas) */
    P->elim=1;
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
        if (belt_y < 0.8f && belt_y > -0.6f && tiles_floor(tiles, belt_x, belt_z, 0)) {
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
            Tile *target=world.elapsed<2?nearestTile(*tiles,0,0):randomTile(*tiles);
            if(!target)return;
            float bx=target->x,bz=target->z;
            belt_on = 1;
            belt_x = bx; belt_y = 9.0f; belt_z = bz; belt_vy = 0;
        }
    }
}

/* HT(): el jugador p acaba de caer fuera del ring */
static void on_fall(int p) {
    Ply *P = &plys[p];
    int atk = P->sim.lastHit;
    crowdRipple(P->sim.x,P->sim.z,world.elapsed);
    audio_sfx(A_ROAR,0,.8f);
    if(atk>=0)++knockouts;
    if (gm_mode == GM_TIEMPO || gm_mode == GM_INFINITO) {
        if (atk >= 0) plys[atk].pts += 1.0f;   /* tumbaron a alguien: +1 */
        else P->pts -= 1.0f;                    /* caida propia: -1 */
        if (golden_point && winner == -1) {
            int w = leader_by_pts();
            if (w >= 0) match_end(w);
        }
    } else if (gm_mode == GM_VIDAS) {
        if (P->lives > 0) P->lives--;
        if (P->lives <= 0 && !P->elim) {
            trigger_ko(P);
            alive_left--;
            if (alive_left == 1 && winner == -1) {
                for (int q = 0; q < nply; q++)
                    if (q != p && plys[q].lives > 0) { match_end(q); break; }
            }
        }
    } else if (gm_mode == GM_CINTURON) {
        if (belt_holder == p) {
            if (atk >= 0 && !plys[atk].elim && !plys[atk].sim.out)
                belt_holder = atk;   /* lo tumbaron: el cinturon pasa al agresor */
            else
                belt_reset();
        }
    } else {   /* RONDAS: una caida = fuera de la ronda */
        if (nply >= 2 && !P->elim) trigger_ko(P);
    }
    P->sim.lastHit=-1;
}

static void reset_round(Tiles *tiles) {
    crowdReset();
    cameraCut=true;
    alive_left=nply;
    tiles_reset(tiles,stageIndex);
    for (int p = 0; p < nply; p++) {
        Ply *P = &plys[p];
        spawnFighter(P->sim,p,nply);
        Sim &s=P->sim;
        if(!tiles_floor(tiles,s.x,s.z,0)){
            Tile*t=nearestTile(*tiles,s.x,s.z);
            if(t){s.px=s.x=t->x;s.pz=s.z=t->z;s.yaw=atan2f(-s.x,-s.z);}
        }
        P->elim = 0; P->stretch = 0;

    }
    world.reset();
}

static void start_game(int vs_ai,Tiles&ring) {
    knockouts=0; played=0;
    nply = 0;
    winner = -1;
    banner_t = 0;
    acc = 0.0f;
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
                        P->ch = rand() % 6;
                        ok = !ch_dup(P->ch, nply - 1) && !ch_taken_by_other(P->ch,s);
                    }
                    if (!ok) {
                        for (P->ch = 0; P->ch < 6; P->ch++)
                            if (!ch_dup(P->ch, nply - 1) && !ch_taken_by_other(P->ch,s))
                                break;
                    }
                    slots[s].ch = P->ch;
                    slots[s].skin = rand() % 9;
                    fighter_build_ext(&fs[P->ch], P->ch, slots[s].skin);
                }
            }
            P->f = &fs[P->ch];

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

        }
    }
    /* estado de partida segun el modo elegido (F9) */
    {
        int goal = gm_goal();
        match_clock = (gm_mode == GM_TIEMPO) ? (float)goal * 60.0f : 0.0f;
        golden_point = 0;
        paused_inf = 0;
        round_over_t = 0;
        round_winner = -1;
        belt_reset();
        belt_in = 0.6f;
        alive_left = nply;
        for (int p = 0; p < nply; p++) {
            plys[p].pts = 0;
            plys[p].wins = 0;
            plys[p].lives = (gm_mode == GM_VIDAS) ? goal : -1;


        }
    }
    reset_round(&ring);
    mode = M_GAME;
    audio_sfx(A_BELL, 0, 0);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;

    /* PS3 init */
    ioPadInit(7);
    /* video */
    videoState vstate;
    videoGetState(0, 0, &vstate);
    videoResolution vres;
    videoGetResolution(VIDEO_RESOLUTION_720, &vres);
    videoConfiguration vcfg;
    memset(&vcfg, 0, sizeof(vcfg));
    vcfg.resolution = VIDEO_RESOLUTION_720;
    vcfg.format = VIDEO_BUFFER_FORMAT_XRGB;
    vcfg.aspect = VIDEO_ASPECT_16_9;
    vcfg.pitch = vres.width * 4;
    videoConfigure(0, &vcfg, NULL, 0);

    /* RSX */
    size_t ioSize = 1 * 1024 * 1024;
    void *ioBuffer = NULL;
    ioBuffer = memalign(0x100000, ioSize);
    gcmContextData *context = NULL;
    if(!ioBuffer || vres.width!=1280 || vres.height!=720)return 1;
    rsxInit(&context, 0x40000, ioSize, ioBuffer);
    if(!context)return 1;
    gGcmContext = context;
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    gcmResetFlipStatus();

    int width = vres.width;   /* 1280 */
    int height = vres.height; /* 720 */
    void *colorBuffer[2];
    u32 colorOffset[2];
    colorBuffer[0] = rsxMemalign(64, width * height * 4);
    colorBuffer[1] = rsxMemalign(64, width * height * 4);
    for(int i=0;i<2;i++)if(!colorBuffer[i] || rsxAddressToOffset(colorBuffer[i],&colorOffset[i])!=0)return 1;
    for(int i=0;i<2;i++)if(gcmSetDisplayBuffer(i,colorOffset[i],width*4,width,height)!=0)return 1;

    u32 sourceOffset=0;
#ifdef RSX_COMPAT
    const u32 layerSize=3*1024*1024;
#else
    u32 layerSize=FrameBytes;
#endif
    u8 *staging=(u8*)memalign(0x100000,layerSize*2);
    static_assert(960*720*4<=3*1024*1024,"DMA staging size");
    if(!staging || gcmMapMainMemory(staging,layerSize*2,&sourceOffset)!=0){
#ifdef RSX_COMPAT
        return 1;
#else
        free(staging);
        layerSize=3*1024*1024;
        staging=(u8*)memalign(0x100000,layerSize*2);
        if(!staging || gcmMapMainMemory(staging,layerSize*2,&sourceOffset)!=0)return 1;
#endif
    }
    memset(colorBuffer[0],0,width*height*4);
    memset(colorBuffer[1],0,width*height*4);
    if(!compat_init())return 1;
    r_set_framebuffer(nullptr);
    // RPCS3 can freeze on the first vertex program, before a fallback is possible.
    bool accelerated=false,choosing=false;
#ifndef RSX_COMPAT
    choosing=layerSize==FrameBytes;
    bool gpuAttempted=false,gpuReady=false,hybrid=true;
    auto selectRoute=[&](bool rsx,bool ppu){
        if(rsx && !gpuAttempted){
            gpuAttempted=true;
            gpuReady=layerSize==FrameBytes && gpu_init(context);
        }
        hybrid=ppu;
        accelerated=rsx && gpuReady;
        gpu_reset_stage();
        choosing=false;
    };
#endif

    sysUtilRegisterCallback(0,system_event,nullptr);
    struct timeval tv;
    gettimeofday(&tv, NULL);
    unsigned long last_ms = (unsigned long)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
    unsigned long fps_t0 = last_ms;
    int fps_frames = 0, fps_show = 0;
    char line[112];
    uint32_t prev_btn[3] = { 0, 0, 0 };
    padData pdata[3];
    cont_state_t myst[3];
    memset(myst, 0, sizeof(myst));
    memset(pdata, 0, sizeof(pdata));

    sim_seed(unsigned(last_ms));
    srand((unsigned)(last_ms & 0xffffffu) ^ 0x9e3779b9u);
    r_init();
    font_init();
    audio_init();
    fx_init();
    ui_init();
    audio_music(1, 98.0f);
    sim_hit_hook = hit_hook;

    arena_build(&arena);
    loadProps();
    sim_rope_hook = rope_hook;

    Tiles tiles;
    tiles_build(&tiles);

    account.data.load();
    for (int i = 0; i < 6; i++)
        fighter_build_ext(&fs[i],i,account.data.skin[i]);

    Fighter photo={};
    int catalogItem=-1;
    int pv_ch = -1, pv_skin = -1;

    float cam_yaw = 0, cam_radius = 11.5f;
    Camera tracked={};
    Draw draw={};
    int option=-1;
    bool music=true,sound=true,reduced=false,swapButtons=false;

    const float FIXED_DT = 1.0f / 120.0f;
    int caras = 0;
    bool diagnostics = false;
    float myaw = 0;
    int featured = 0;
    int display[3] = {0, 1, 2};
    int curBuf = 0;
    bool submitted=false;
    unsigned frameAvg=0,renderUs=0,waitUs=0,renderAvg=0,waitAvg=0,samples=0;
    auto micros=[]()->unsigned{
        struct timeval t;
        gettimeofday(&t,nullptr);
        return unsigned(t.tv_sec)*1000000u+unsigned(t.tv_usec);
    };

    while (!finished) {
        sysUtilCheckCallback();
        audio_frame();
        gettimeofday(&tv, NULL);
        unsigned long now = (unsigned long)(tv.tv_sec * 1000 + tv.tv_usec / 1000);
        float frame_dt = (now - last_ms) / 1000.0f;
        last_ms = now;
        if (frame_dt > 0.1f) frame_dt = 0.1f;
        if (frame_dt <= 0.0f) frame_dt = FIXED_DT;
        myaw = reduced?0:(float)(now % 10000000) * 0.001f * 0.22f;

        /* --- input de los 3 mandos --- */
        int in_jump[3] = { 0, 0, 0 }, in_dash[3] = { 0, 0, 0 };
        float in_ix[3] = { 0, 0, 0 }, in_iz[3] = { 0, 0, 0 };
        cont_state_t *st = NULL;
        padInfo pinfo{};
        ioPadGetInfo(&pinfo);
        for (int c = 0; c < 3; c++) {
            uint32_t btn = 0;
            int connected = 0;
            if (pinfo.status[c]) {
                padData sample{};
                if (ioPadGetData(c, &sample) == 0 && sample.len > 0) pdata[c] = sample;
                if (pdata[c].BTN_SELECT) btn |= 0x800;
                myst[c].joyx = (int)pdata[c].ANA_L_H - 128;
                myst[c].joyy = (int)pdata[c].ANA_L_V - 128;
                st = &myst[c];
                /* build btn mask from padData bitfields */
                if (pdata[c].BTN_LEFT) btn |= CONT_DPAD_LEFT;
                if (pdata[c].BTN_DOWN) btn |= CONT_DPAD_DOWN;
                if (pdata[c].BTN_RIGHT) btn |= CONT_DPAD_RIGHT;
                if (pdata[c].BTN_UP) btn |= CONT_DPAD_UP;
                if (pdata[c].BTN_START) btn |= CONT_START;
                if (pdata[c].BTN_SQUARE) btn |= CONT_SQUARE;
                if (pdata[c].BTN_CROSS) btn |= CONT_CROSS;
                if (pdata[c].BTN_CIRCLE) btn |= CONT_CIRCLE;
                if (pdata[c].BTN_TRIANGLE) btn |= CONT_TRIANGLE;
                if (pdata[c].BTN_L1) btn |= CONT_L1;
                if (pdata[c].BTN_R1) btn |= CONT_R1;
                connected = 1;
            }
            ctrls[c].connected = connected;
            uint32_t press = btn & ~prev_btn[c];
#ifndef RSX_COMPAT
            if(choosing){
                if(press&CONT_CIRCLE)selectRoute(false,false);
                else if(press&CONT_CROSS)selectRoute(true,true);
                else if(press&CONT_TRIANGLE)selectRoute(true,false);
                prev_btn[c]=btn;
                continue;
            }
#endif
            if (press & 0x800) {
#ifndef RSX_COMPAT
                if(mode==M_LOBBY && (btn&CONT_L1) && (btn&CONT_R1)){
                    selectRoute(!accelerated || hybrid,!accelerated);
                    diagnostics=true;
                } else
#endif
                diagnostics=!diagnostics;
            }

            if(draw.active){
                if(c==starter_ctrl){
                    if((press&CONT_CIRCLE) || !connected){draw.active=false;mode=M_MODESEL;}
                    else if(press&CONT_CROSS)draw.skip();
                }
                prev_btn[c]=btn;continue;
            }
            if(mode==M_LOBBY && !account.page && (option>=0 || (press&CONT_R1 && !(btn&CONT_L1)))){
                if(option<0)option=0;
                else if(press&CONT_CIRCLE)option=-1;
                else if(press&CONT_DPAD_UP)option=(option+3)%4;
                else if(press&CONT_DPAD_DOWN)option=(option+1)%4;
                else if(press&(CONT_CROSS|CONT_DPAD_LEFT|CONT_DPAD_RIGHT)){
                    bool *options[]={&music,&sound,&reduced,&swapButtons};
                    *options[option]=!*options[option];
                    audio_music(music,98);
                    audio_effects(sound);
                }
                prev_btn[c]=btn;continue;
            }
            if(mode==M_LOBBY&&account.page){
                if(press&CONT_CIRCLE){
                    if(account.modal)account.modal=false;
                    else account.page=0;
                }
                else if(press&CONT_SQUARE)audio_sfx(account.collect()?A_FANFARE:A_TICK,0,0);
                else if(press&CONT_CROSS)audio_sfx(account.accept()?(account.page==1?A_JOIN:A_FANFARE):A_TICK,0,0);
                else if(press)account.move(!!(press&CONT_DPAD_RIGHT)-!!(press&CONT_DPAD_LEFT),
                                           !!(press&CONT_DPAD_DOWN)-!!(press&CONT_DPAD_UP));
                prev_btn[c]=btn;
                continue;
            }
            if(mode==M_LOBBY&&(press&(CONT_SQUARE|CONT_TRIANGLE))){
                account.open(press&CONT_SQUARE?1:2);
                prev_btn[c]=btn;continue;
            }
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
                if (press & (CONT_DPAD_LEFT | CONT_DPAD_RIGHT | CONT_DPAD_UP |
                             CONT_DPAD_DOWN | CONT_CROSS)) featured = ctrls[c].cur;
                if (press & CONT_CROSS) {
                    int s = ctrls[c].cur;
                    if (slots[s].claimed == c || (slots[s].claimed == -1 && slot_of(c)<0)) {
                        if (ch_taken_by_other(slots[s].ch,s))
                            slots[s].ch=ch_step(slots[s].ch,1,s);
                        slots[s].skin=account.data.skin[slots[s].ch];
                        slots[s].fest=account.data.fest[slots[s].ch];
                        slots[s].claimed = c;
                        editor_ctrl = c;
                        editor_slot = s;
                        mode = M_CHARSEL;
                        audio_sfx(A_JOIN, s, 0);
                    }
                }
                if (press & CONT_CIRCLE) {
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
                        ms_row = gm_mode;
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
                if(press&(CONT_DPAD_LEFT|CONT_DPAD_RIGHT|CONT_DPAD_UP|CONT_DPAD_DOWN)){
                    slots[s].skin=account.data.skin[slots[s].ch];
                    slots[s].fest=account.data.fest[slots[s].ch];
                }
                if(press&CONT_START){
                    slots[s].skin=account.data.skin[slots[s].ch];
                    slots[s].fest=account.data.fest[slots[s].ch];
                    fighter_build_ext(&fs[slots[s].ch],slots[s].ch,slots[s].skin);
                    mode=M_LOBBY;editor_ctrl=editor_slot=-1;
                    prev_btn[c]=btn;continue;
                }
                if (press & CONT_SQUARE)  slots[s].fest = (slots[s].fest + 1) % 6;
                if (press & CONT_TRIANGLE)  slots[s].fest = (slots[s].fest + 5) % 6;
                if (press & CONT_CIRCLE) slots[s].skin = (slots[s].skin + 1) % 11;
                if (press & CONT_CROSS) {
                    if(!account.data.owned(slots[s].skin)||!account.data.owned(11+slots[s].fest)){
                        audio_sfx(A_TICK,0,0);prev_btn[c]=btn;continue;
                    }
                    account.data.equip(slots[s].ch,slots[s].skin,slots[s].fest);
                    account.save();
                    fighter_build_ext(&fs[slots[s].ch], slots[s].ch, slots[s].skin);
                    editor_ctrl = -1;
                    editor_slot = -1;
                    mode = M_LOBBY;
                }
            } else if (mode == M_MODESEL) {
                if (c == starter_ctrl && !ctrls[c].connected) mode = M_LOBBY;
                if (c != starter_ctrl || !ctrls[c].connected) {
                    prev_btn[c] = btn;
                    continue;
                }
                if(press&CONT_L1)stageIndex=(stageIndex+6)%7;
                if(press&CONT_R1)stageIndex=(stageIndex+1)%7;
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
                if (press & (CONT_CROSS|CONT_TRIANGLE)) {
                    if (ms_row < 5) gm_mode = ms_row;
                    int count=0;
                    for (const Slot &slot : slots) if (slot.claimed>=0) ++count;
                    if (mode_vs_ai || count>=2){
                        if(press&CONT_TRIANGLE)stageIndex=rand()%7;
                        draw.start(stageIndex,reduced || !(press&CONT_TRIANGLE));
                    }
                    else ms_row=5;
                }
                if (press & CONT_CIRCLE) mode = M_LOBBY;
            } else if (mode == M_GAME && ctrls[c].connected) {
                if (paused_inf) {
                    /* pausa de TIEMPO INFINITO: X termina la lucha */
                    if (press & CONT_CROSS) {
                        int w = leader_by_pts();
                        paused_inf = 0;
                        match_end(w>=0?w:-2);
                    } else if (press & (CONT_CIRCLE | CONT_START)) {
                        paused_inf = 0;
                    }
                    prev_btn[c] = btn;
                    continue;
                }
                // A spare pad can take over a disconnected local player.
                if((press&CONT_START) && slot_of(c)<0){
                    bool joined=false;
                    for(int p=0;p<nply;p++){
                        Ply &q=plys[p];
                        if(q.ctrl<0 || pinfo.status[q.ctrl])continue;
                        q.ctrl=c;
                        slots[q.slot].claimed=c;
                        if(q.slot==starter_slot)starter_ctrl=c;
                        joined=true;
                        break;
                    }
                    if(joined){prev_btn[c]=btn;continue;}
                }
                /* START vuelve al lobby para CUALQUIER jugador conectado,
                   aunque este eliminado (B35: antes el bucle por ply lo
                   saltaba y P1 no podia salir al perder). En infinito
                   abre la pausa si la partida sigue viva. */
                if (press & CONT_START) {
                    if (gm_mode == GM_INFINITO && winner == -1) {
                        paused_inf = 1;
                    } else {
                        mode = M_LOBBY;
                        tiles_reset(&tiles);
                        banner_t = 0;
                    }
                    prev_btn[c] = btn;
                    continue;
                }
                for (int p = 0; p < nply; p++) {
                    if (plys[p].ctrl != c) continue;
                    if (press & (swapButtons?CONT_CIRCLE:CONT_CROSS)) {
                        in_jump[p] = 1;

                    }
                    if (press & (swapButtons?CONT_CROSS:CONT_CIRCLE)) {
                        in_dash[p] = 1;

                    }
                    if (btn & CONT_DPAD_LEFT)  in_ix[p] -= 1;
                    if (btn & CONT_DPAD_RIGHT) in_ix[p] += 1;
                    if (btn & CONT_DPAD_UP)    in_iz[p] -= 1;
                    if (btn & CONT_DPAD_DOWN)  in_iz[p] += 1;
                    if (st->joyx > 40 || st->joyx < -40) in_ix[p] += st->joyx / 126.0f;
                    if (st->joyy > 40 || st->joyy < -40) in_iz[p] += st->joyy / 126.0f;
                    if (btn & CONT_L1) cam_radius -= frame_dt * 6.0f;
                    if (btn & CONT_R1) cam_radius += frame_dt * 6.0f;
                    cam_radius = clampf(cam_radius, 8.0f, 18.0f);
                }
            }
            prev_btn[c] = btn;
        }

        /* --- actualizacion por modo --- */
        acc += frame_dt;
        if(draw.active){
            float old=draw.t;
            draw.t+=frame_dt;
            auto crossed=[&](float edge){return old<edge && draw.t>=edge;};
            if(crossed(.02f))audio_sfx(A_CARD,0,0);
            if(draw.t<draw.reveal && int(draw.position(old)+.5f)!=int(draw.position(draw.t)+.5f))
                audio_sfx(A_TOCK,0,clampf((draw.t-.3f)/4.7f,0,1));
            if(crossed(draw.reveal)){audio_sfx(A_CHAIR,0,0);audio_sfx(A_ROAR,0,.8f);}
            if(crossed(draw.reveal+.35f))audio_sfx(A_BELL,0,1);
            if(crossed(draw.reveal+2.3f))audio_sfx(A_THROW,0,0);
            if(draw.t>=draw.reveal+2.9f){draw.active=false;start_game(mode_vs_ai,tiles);}
        }
        if (mode == M_GAME) {
            int frozen = (winner != -1 || paused_inf || round_over_t > 0.0f);
            for (int p = 0; p < nply; p++)
                if (plys[p].ctrl < 0 && !plys[p].elim && !frozen) {
                    ai_input(&plys[p], frame_dt, &in_ix[p], &in_iz[p], &in_jump[p], &in_dash[p]);
                }
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (frozen)
                    continue;
                float ix = in_ix[p], iz = in_iz[p];
                if (P->ctrl >= 0) {
                    float c = cosf(cam_yaw), s = sinf(cam_yaw);
                    ix = c * in_ix[p] + s * in_iz[p];
                    iz = c * in_iz[p] - s * in_ix[p];
                }
                sim_input(&P->sim, ix, iz, in_jump[p], in_dash[p]);
            }
            if (frozen)
                acc = 0.0f;
            while (!frozen && acc >= FIXED_DT) {
                acc -= FIXED_DT;
                played += FIXED_DT;
                Sim all[3];
                for (int p = 0; p < nply; p++)
                    all[p] = plys[p].sim;
                int first = int(sim_random() * 3);
                for (int k = 0; k < 3; k++) {
                    int p = (first + k) % 3;
                    if (p >= nply)
                        continue;
                    Sim &s = all[p];
                    if (plys[p].elim) {
                        world.eliminated(s, FIXED_DT);
                        continue;
                    }
                    if (s.out) {
                        s.jump = s.dash = 0;
                        s.outT += FIXED_DT;
                        if (s.outT > RESPAWN_T)
                            respawnFighter(tiles, s, all, nply);
                        continue;
                    }
                    s.holder = belt_holder == p;
                    int topes = s.topes;
                    bool canJump = s.coyote > 0;
                    float landingSpeed=-s.vy;
                    sim_update(&s, FIXED_DT, &tiles);
                    if (s.topes != topes)
                        audio_sfx(A_DASH, plys[p].ch, 0);
                    if (canJump && s.coyote == 0 && !s.grounded && s.vy > 0)
                        audio_sfx(A_JUMP, plys[p].ch, 0);
                    if (s.landT == 0 && !s.slamLanded)
                        audio_sfx(A_LAND, plys[p].ch, fmaxf(0,landingSpeed));
                    if (s.out) {
                        plys[p].sim = s;
                        on_fall(p);
                        if (gm_mode == GM_RONDAS && --alive_left == 1) {
                            frozen = 1;
                            break;
                        }
                        if (winner != -1)
                            break;
                    }
                    if (s.slamLanded) {
                        audio_sfx(A_SLAM, plys[p].ch, 1);
                        fighter_poke(plys[p].f, -9);
                        for (int j = 0; j < nply; j++)
                            s.resolveSlam(all[j]);
                        for (auto &b : world.bombs)
                            if (b.on) {
                                float x = b.x - s.x, z = b.z - s.z, d = hypotf(x, z);
                                if (!d)
                                    d = .01f;
                                if (d < (s.power == Power::Tamal ? 3.7f : 2.7f)) {
                                    b.vx += x / d * 8;
                                    b.vz += z / d * 8;
                                    b.vy = 6;
                                    b.last = p;
                                }
                            }
                        s.slamLanded = false;
                    }
                }
                if (frozen || winner != -1) {
                    for (int j = 0; j < nply; j++)
                        plys[j].sim = all[j];
                    break;
                }
                sim_pair_pass(all, nply, FIXED_DT);
                for (const auto &b : world.bombs)
                    if (b.on && b.fuse <= FIXED_DT && b.y >= -11) {
                        fx_ko_burst(b.x, b.y, b.z, int(now));
                        audio_sfx(A_BOOM, 0, 1);
                    }
                int oldGust=world.gust;
                world.tick(tiles, all, nply, FIXED_DT, gm_mode != GM_RONDAS);
                if(world.gust && world.gust!=oldGust)audio_sfx(A_WIND,0,world.gust==2);
                for (int p = 0; p < nply; p++) {
                    plys[p].sim = all[p];
                    if (world.collected & (1 << p))
                        audio_sfx(A_JOIN, plys[p].ch, 0);
                }
                /* --- estado de partida segun el modo (F9) --- */
                if (winner == -1 && !paused_inf && round_over_t <= 0) {
                    if (gm_mode == GM_TIEMPO && !golden_point) {
                        int prior=int(ceilf(match_clock));
                        match_clock -= FIXED_DT;
                        if(prior<=11 && prior>1 && ceilf(match_clock)<prior)audio_sfx(A_CLOCK,0,0);
                        if (match_clock <= 0.0f) {
                            match_clock = 0;
                            audio_sfx(A_BELL, 0, 0); /* suena la campana */
                            int w = leader_by_pts();
                            if (w >= 0)
                                match_end(w);
                            else
                                golden_point = 1; /* empate: vale el proximo punto */
                        }
                    } else if (gm_mode == GM_INFINITO) {
                        match_clock += FIXED_DT;
                    } else if (gm_mode == GM_CINTURON) {
                        if (belt_holder < 0)
                            belt_update(&tiles, FIXED_DT);
                        if (belt_holder >= 0) {
                            plys[belt_holder].pts += FIXED_DT;
                            if (plys[belt_holder].pts >= (float)gm_goal()) {
                                plys[belt_holder].pts = (float)gm_goal();
                                match_end(belt_holder);
                            }
                        }
                    }
                }
                if (winner != -1)
                    break;
            }
            if(tiles.ropes && !paused_inf)arena_update(&arena, frame_dt);
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim)
                    continue;
                if (P->sim.dashT > 0 && !P->stretch) {
                    fighter_poke(P->f, 3.2f);
                    P->stretch = 1;
                }
                if (P->sim.dashT <= 0) P->stretch = 0;
                if ((winner == p && banner_t > .8f) || (round_over_t>0 && round_winner==p)) {
                    fighter_party(P->f,frame_dt,slots[P->slot].fest,cam_yaw);
                    P->f->nodes[N_ROOT].pos = v3(P->sim.x,0,P->sim.z);
                    rig_update(P->f->nodes,F_NODE_COUNT);
                } else if (!paused_inf) fighter_animate(P->f, &P->sim, frame_dt);
            }
            if (gm_mode == GM_RONDAS && winner == -1 && nply >= 2) {
                if (round_over_t > 0.0f) {
                    round_over_t -= frame_dt;
                    if (round_over_t <= 0.0f) reset_round(&tiles);
                } else {
                    int ec = 0, last = -1;
                    for (int p = 0; p < nply; p++)
                        if (plys[p].elim) ec++; else last = p;
                    if (ec == nply) reset_round(&tiles);
                    else if (ec == nply - 1 && last >= 0) {
                        round_winner = last;
                        plys[last].wins++;
                        if (plys[last].wins >= gm_goal()) match_end(last);
                        else { round_over_t = 2.4f; audio_sfx(A_BELL, 0, 0); }
                    }
                }
            }
            if(winner>=0&&plys[winner].sim.out){
                Sim group[3];
                for(int j=0;j<nply;j++)group[j]=plys[j].sim;
                respawnFighter(tiles,group[winner],group,nply);
                plys[winner].sim=group[winner];
            }
            if (winner != -1) {
                banner_t += frame_dt;
                if (!reduced && winner >= 0 && banner_t > 0.8f && banner_t < 5.0f) {
                    fx_confetti();
                    fx_confetti();
                }
            }
        } else {
            if (mode == M_LOBBY || mode == M_MODESEL) {
                // Reserve claimed characters first. Each podium needs a distinct rig.
                bool used[6] = {};
                for (int s = 0; s < 3; ++s)
                    if (slots[s].claimed >= 0) used[slots[s].ch] = true;
                for (int s = 0; s < 3; ++s) {
                    int ch = slots[s].ch;
                    if (slots[s].claimed < 0)
                        while (used[ch]) ch = (ch + 1) % 6;
                    used[ch] = true;
                    display[s] = ch;
                    Fighter *lf = &fs[ch];
                    fighter_menu(lf, frame_dt, 0, -.2f - (s==featured?.1f:.26f)*(s-1),featured-s);
                    const float px[]={-1.309477f,.000809f,1.717523f};
                    lf->nodes[N_ROOT].pos=v3(px[s],s==0?.03f:0,s==0?.35f:-1);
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
                    fighter_party(&pv, frame_dt, slots[s].fest, myaw);
                } else {
                    editor_ctrl = -1;
                    editor_slot = -1;
                    mode = M_LOBBY;
                }
            }
        }

        bool shop=mode==M_LOBBY && account.page==1;
        if(shop){
            int item=account.preview(),ch=display[featured];
            int skin=item==17?(int(now/2000)%2?3:7):item<11?item:account.data.skin[ch];
            if(catalogItem!=item || photo.idx!=ch || photo.skin!=skin){
                fighter_build_ext(&photo,ch,skin);
                catalogItem=item;
                // photos._poseForPhoto, settle the menu pose at t=.4.
                if(item<11){
                    photo.blinkT=99;
                    for(int k=0;k<26;k++){
                        photo.t=.34f;
                        fighter_menu(&photo,.06f,0,0,0);
                    }
                    photo.nodes[N_HIP].pos.y=.6f+sinf(.4f*2.6f+ch*1.7f)*.015f;
                    for(int j=8;j<=16;j++){
                        Node &part=photo.nodes[boneNode[j]];
                        part.rot=v3(0,0,0);
                        part.scl=v3(1,1,1);
                    }
                    if(ch!=4)photo.nodes[N_JAW].scl=v3(1,.001f,.05f);
                    photo.nodes[N_ROOT].rot.y=.2f;
                    rig_update(photo.nodes,F_NODE_COUNT);
                }
            }
            if(item>=11)fighter_party(&photo,frame_dt,item==17?3:item-11,0);
        }else catalogItem=-1;
        /* --- camara --- */
        Camera cam;
        if (mode == M_GAME) {
            Subject subjects[3];
            for(int p=0;p<nply;p++){
                const Ply &q=plys[p];
                subjects[p]={q.sim.x,q.sim.z,bool(q.sim.out||q.elim),bool(q.elim)};
            }
            bool end=winner>=0 || round_over_t>0;
            bool close=end && (winner>=0?banner_t>.25f:round_over_t<2.15f);
            if(close && winner>=0)for(int p=0;p<nply;p++)subjects[p].out=p!=winner;
            Camera goal=frameRing(subjects,nply,close);
            goal.eye=v3_add(goal.center,v3_scale(v3_sub(goal.eye,goal.center),cam_radius/11.5f));
            if(cameraCut || reduced){tracked=goal;cameraCut=false;}
            float k=1-expf(-(end?4.5f:3.4f)*frame_dt);
            tracked.eye=v3_add(tracked.eye,v3_scale(v3_sub(goal.eye,tracked.eye),k));
            tracked.center=v3_add(tracked.center,v3_scale(v3_sub(goal.center,tracked.center),k));
            cam=tracked;
            cam_yaw=atan2f(cam.eye.x-cam.center.x,cam.eye.z-cam.center.z);
        } else if(shop){
            cam.center=v3(1.35f,1.4f,0);
            cam.eye=v3(1.35f,1.6f,6.6f);
            cam.fovy=34*(float)M_PI/180;
        } else if (mode == M_LOBBY || mode == M_MODESEL) {
            cam.center = v3(-.00746f, 1.196f, 0);
            cam.fovy = 34.0f * (float)M_PI / 180.0f;
            cam.eye = v3(-.053372f, 1.25663f, 9.10809f);
        } else {
            cam.center = v3(cosf(myaw) * 0.95f, 1.05f, -sinf(myaw) * 0.95f);
            cam.fovy = 34.0f * (float)M_PI / 180.0f;
            cam.eye = v3(sinf(myaw) * 5.2f, 1.55f, cosf(myaw) * 5.2f);
        }
        r_set_camera(&cam);
        r_set_sky_mode(shop?2:mode == M_LOBBY || mode == M_MODESEL ? 1
                       : (mode == M_CHARSEL ? 2 : 0));
        audio_crowd(mode == M_GAME ? 0.8f : 0.0f);

        fx_update(frame_dt);


        unsigned beginRender=diagnostics?micros():0;
        r_budget_begin(90000);
        const bool lobby=(mode==M_LOBBY && !shop) || mode==M_MODESEL;
        if(lobby && !accelerated)compat_begin(mode==M_LOBBY?display[featured]:-1);
        u32 offset=curBuf*layerSize;
#ifndef RSX_COMPAT
        if(accelerated)gpu_scene(staging+offset,hybrid);
#endif
        if(!lobby) r_draw_sky(mode==M_GAME?stageIndex:0);
        if (mode == M_GAME) {
            r_draw_parts(arena.nodes, arena.parts, tiles.ropes?arena.nparts:arena.nparts-A_ROPES*A_SEGS);
            tiles_draw(&tiles);
            drawProps(world);
            for(int p=0;p<nply;p++){
                const Ply &q=plys[p];
                if(!q.elim && !q.sim.out && q.sim.power==Power::Silla && winner==-1)
                    drawChair(q.f->nodes[N_TORSO]);
            }
            drawCrowd(stageIndex,world.elapsed+banner_t,winner>=0?.9f:world.warning?.5f:0);
        }
        if (mode == M_GAME && gm_mode == GM_CINTURON && winner == -1) {
            if (belt_holder >= 0) {
                Ply *H = &plys[belt_holder];
                if (!H->sim.out)
                    r_draw_belt(H->sim.x, H->sim.y + 1.05f, H->sim.z,
                                H->sim.yaw, H->sim.scale);
            } else if (belt_on) {
                float bt = (float)(now % 10000000) * 0.001f;
                drawBelt(belt_x, belt_y, belt_z, bt);
            }
        }

#ifndef RSX_COMPAT
        if(accelerated)gpu_transparent();
#endif
        if(!lobby && !reduced) r_draw_beams((float)(now % 10000000) * 0.001f);
        if (mode == M_GAME) {
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->sim.out) continue;
                if (tiles_floor(&tiles, P->sim.x, P->sim.z, 0.36f * P->sim.scale))
                    r_draw_shadow(P->f->nodes, 0, .48f*P->sim.scale, 0x58);
            }
        }
        if(!lobby && !shop) fx_draw(cam.eye.x,cam.eye.y,cam.eye.z);
        auto drawModel=compat_draw;
#ifndef RSX_COMPAT
        if(accelerated){
            drawModel=gpu_fighter;
            gpu_begin(colorOffset[curBuf],lobby,mode==M_LOBBY?display[featured]:-1,
                      curBuf,(u32*)(staging+offset),sourceOffset+offset);
        }
#endif
        caras=0;
        if(mode==M_GAME){
            for(int p=0;p<nply;p++) if(!plys[p].elim&&!plys[p].sim.out&&!(plys[p].sim.safe>0&&sinf(plys[p].sim.safe*34)>.35f))
                caras+=drawModel(*plys[p].f,0,0,cam.eye);
        } else if(shop)caras=drawModel(photo,0,.7f,cam.eye);
        else if(lobby && !choosing){
            for(int s=0;s<3;s++)
                caras+=drawModel(fs[display[s]],s==featured?0:.74f,s==featured?.7f:.885f,cam.eye);
        } else if(mode==M_CHARSEL && pv_ch>=0) caras=drawModel(pv,0,.6f,cam.eye);


#ifndef RSX_COMPAT

        if(accelerated)gpu_effects();
        if(accelerated) memset(r_fb(),0,640*480*4);
#endif
        font_begin();
        if(choosing){
            ui_panel(62,146,516,180,0xf51d0b1f,UI_BOR);
            ui_text(86,160,UI_SEL,"TRES CAIDAS   01.05   /   VIDEO");
            ui_text(86,197,UI_TXT,"X           PPU + RSX");
            ui_text(86,224,UI_TXT,"Triangulo   RSX + skinning GPU");
            ui_text(86,251,UI_TXT,"Circulo     PPU + DMA");
            ui_text(86,289,UI_SEL,"Intel HD 5500 con error mix: Circulo");
        }
        if(mode==M_GAME && winner==-1)worldHud();
        if(mode==M_LOBBY && !shop && !choosing){
            for(int s=0;s<3;s++){
                int x=160+s*111;
                if(slots[s].claimed>=0){
                    ui_quad(x-4,390,x+106,419,UI_PANEL);
                    ui_text(x-3,392,UI_SEL,FIGHTER_NAMES[display[s]]);
                }
                if(featured==s)ui_quad(x+6,421,x+94,424,UI_SEL);
            }
        } else if (mode == M_CHARSEL) {
            int s = editor_slot;
            if (s >= 0) {
                float px = 356.0f, py = 36.0f, pw = 276.0f, ph = 398.0f;
                ui_panel(px, py, pw, ph, UI_PANEL, UI_BOR);
                snprintf(line, sizeof(line), "JUGADOR %d", s + 1);
                ui_text(px + 14, py + 10, UI_SEL, line);

                ui_text(px + 14, py + 34, UI_TXT, "ELIGE LUCHADOR");
                for (int i = 0; i < 6; i++) {
                    int col = i % 2, row = i / 2;
                    float x = px + 10.0f + col * 130.0f, y = py + 62.0f + row * 52.0f;
                    float w = 122.0f, h = 46.0f;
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
                float ry = py + 228.0f;
                snprintf(line,sizeof(line),"T %d/11",slots[s].skin+1);
                ui_text(px+12,ry,UI_TXT,line);
                ui_text(px+108,ry,UI_RO,SKIN_NAMES[slots[s].skin]);
                ui_bar(px + 14, ry + 26, pw - 28, 9, (slots[s].skin + 1) / 11.0f,
                       UI_RO, 0x661d0b1f);
                ry += 46.0f;
                snprintf(line,sizeof(line),"FEST %d/6",slots[s].fest+1);
                ui_text(px+8,ry,UI_TXT,line);
                ui_text(px+110,ry,UI_TI,FEST_NAMES[slots[s].fest]);
                ui_bar(px + 14, ry + 26, pw - 28, 9, (slots[s].fest + 1) / 6.0f,
                       UI_TI, 0x661d0b1f);
                ry += 48.0f;
                ui_text(px + 14, ry, UI_DIM, "D-pad: luchador");
                ui_text(px + 14, ry + 22, UI_DIM, "O: skin  []/Tr: baile");
                bool owned=account.data.owned(slots[s].skin)&&account.data.owned(11+slots[s].fest);
                ui_text(px + 14, ry + 44, UI_SEL, owned?"X: listo":"VISTA PREVIA");
                ui_text(26,362,UI_SEL,"START: cancelar");
                /* cartel del luchador actual bajo la vista 3D */
                ui_panel(16, 396, 336, 52, UI_PANEL, UI_BOR_DIM);
                ui_text(28, 402, UI_SEL, FIGHTER_NAMES[slots[s].ch]);
                ui_text(28, 424, UI_DIM, FIGHTER_NICKS[slots[s].ch]);
            }
        } else if (mode == M_MODESEL) {
            float px = 96.0f, py = 36.0f, pw = 448.0f, ph = 408.0f;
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
                int joined=0;
                for (const Slot &slot : slots) if (slot.claimed>=0) ++joined;
                if (!mode_vs_ai && joined<2)
                    ui_text(px+32,py+332,UI_SEL,"Se necesitan dos mandos unidos");
                float dy = py + 46.0f + 6 * 34.0f + 10.0f;
                for (int l = 0; l < 3; l++) {
                    const char *t = GM_DESC[smr][l];
                    if (!t[0]) continue;
                    ui_text(px + (pw - strlen(t) * 12.0f) * 0.5f, dy, UI_DIM, t);
                    dy += 26.0f;
                }
            }
            ui_text(px + (pw - strlen("X jugar   Tr sorteo   O volver") * 12.0f) * 0.5f,
                    py + ph - 52, UI_DIM, "X jugar   Tr sorteo   O volver");
            snprintf(line,sizeof(line),"L1 / R1    %s",stageNames[stageIndex]);
            ui_text(px+42,py+ph-28,UI_SEL,line);

        } else if(mode==M_GAME){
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
                ui_text(504, 15, UI_DIM, GM_NAMES[gm_mode]);
            }
            for (int p = 0; p < nply; p++) {
                float x = 12.0f, y = 12.0f + p * 36.0f, w = 354.0f, h = 34.0f;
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
                    float bw = 320.0f, bh = 104.0f;
                    float bx = (640.0f - bw) * 0.5f, by = 322.0f;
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
                    ui_text(bx + (bw - strlen("START: volver al lobby") * 12.0f) * 0.5f,
                            by + 70, UI_DIM, "START: volver al lobby");
                }
            } else {
                ui_panel(12, 406, 520, 36, UI_PANEL, UI_BOR_DIM);
                snprintf(line,sizeof(line),"%c salto/plancha   %c dash   START %s",
                         swapButtons?'O':'X',swapButtons?'X':'O',gm_mode==GM_INFINITO?"pausa":"lobby");
                ui_text(24,412,UI_TXT,line);
            }
            if (round_over_t > 0.0f && winner == -1) {
                float bw = 360.0f, bh = 64.0f;
                float bx = (640.0f - bw) * 0.5f, by = 322.0f;
                ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                snprintf(line, sizeof(line), "RONDA PARA P%d", round_winner + 1);
                ui_text(bx + (bw - strlen(line) * 12.0f) * 0.5f, by + 12, UI_SEL, line);
                snprintf(line, sizeof(line), "P%d: %d de %d rondas",
                         round_winner + 1, plys[round_winner].wins, gm_goal());
                ui_text(bx + (bw - strlen(line) * 12.0f) * 0.5f, by + 38, UI_TXT, line);
            }
            if (paused_inf) {
                float bw = 320.0f, bh = 110.0f;
                float bx = (640.0f - bw) * 0.5f, by = 185.0f;
                ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                ui_text(bx + (bw - strlen("PAUSA") * 12.0f) * 0.5f, by + 12, UI_SEL, "PAUSA");
                ui_text(bx + (bw - strlen("X: Terminar lucha") * 12.0f) * 0.5f, by + 46, UI_TXT, "X: Terminar lucha");
                ui_text(bx + (bw - strlen("O/START: seguir") * 12.0f) * 0.5f, by + 76, UI_DIM, "O/START: seguir");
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
                    sx=clampf(sx,54,586);
                    sy=clampf(sy,52,454);
                    if(P->sim.pan>0){
                        snprintf(line,sizeof(line),"PAN %d",int(ceilf(P->sim.pan)));
                        ui_text(sx-38,sy-50,UI_SEL,line);
                    }
                    if (P->sim.power != Power::None) {
                        snprintf(line,sizeof(line),"%s %d",powerName(P->sim.power),int(ceilf(P->sim.remaining)));
                        ui_slot(sx-52,sy-26,104,24,UI_PANEL);
                        ui_text(sx-48,sy-26,UI_SEL,line);
                    }
                    snprintf(line, sizeof(line), "P%d", p + 1);
                    ui_quad(sx - 9, sy - 2, sx + 19, sy + 22, 0xaa1d0b1f);
                    ui_text(sx - 6, sy, 0xff000000u | FIGHTER_MAIN[P->ch], line);
                }
            }
        }
        if(draw.active){
            ui_panel(40,36,560,408,0xff1d0b1f,UI_SEL);
            ui_text(230,68,UI_SEL,"SORTEO DEL RING");
            float pos=draw.position(draw.t);
            int nearest=int(pos+.5f);
            for(int i=nearest-1;i<=nearest+1;i++){
                int map=draw.order[(i+7)%7];
                float x=320+216*(i-pos);
                if(x<98 || x>542)continue;
                ui_card(x-94,160,188,116,0xff000000|FIGHTER_MAIN[map%6],i==nearest);
                ui_text(x-6*strlen(stageNames[map]),206,UI_TXT,stageNames[map]);
            }
            if(draw.t>=draw.reveal){
                ui_text(320-6*strlen(rules[stageIndex]),309,UI_TXT,rules[stageIndex]);
                ui_text(320-6*strlen(GM_NAMES[gm_mode]),344,UI_SEL,GM_NAMES[gm_mode]);
            }
            ui_text(181,395,UI_DIM,"X SALTAR    O VOLVER");
        }
        if (diagnostics) {
            const char *route="PPU+DMA";
            unsigned draws=0;
#ifndef RSX_COMPAT
            if(accelerated){route=hybrid?"PPU+RSX":"GPU+RSX";draws=gpu_draws+1;} // panel adds one batch
            else if(gpuAttempted && !gpuReady)route="DMA ERR";
#endif
            snprintf(line,sizeof(line),"%s  %d FPS  %u.%u ms  %d tri  %u DC",route,fps_show,
                     frameAvg/1000,(frameAvg/100)%10,caras,draws);
            ui_quad(6,4,634,54,0xe01d0b1f);
            ui_text(12,5,0xff2ee66b,line);
            snprintf(line,sizeof(line),"PPU %u.%u ms   flip %u.%u ms",
                     renderAvg/1000,(renderAvg/100)%10,waitAvg/1000,(waitAvg/100)%10);
            ui_text(12,28,0xff2ee66b,line);
        }
        if(mode==M_LOBBY&&!choosing){
            account.draw(display[featured]);
            if(option>=0){
                const char *labels[]={"MUSICA","EFECTOS Y PUBLICO","MOVIMIENTO REDUCIDO","INTERCAMBIAR X Y O"};
                bool values[]={music,sound,reduced,swapButtons};
                ui_panel(94,75,452,330,0xff1d0b1f,UI_SEL);
                ui_text(126,92,UI_SEL,"AJUSTES DE SESION");
                for(int i=0;i<4;i++){
                    if(i==option)ui_panel(112,141+i*43,416,36,UI_PANEL2,UI_SEL);
                    ui_text(128,147+i*43,UI_TXT,labels[i]);
                    ui_text(466,147+i*43,UI_TI,values[i]?"SI":"NO");
                }
                ui_text(126,348,UI_DIM,"X CAMBIAR    O VOLVER");
            }
        }
#ifndef RSX_COMPAT
        if(accelerated && (gpu_dropped() || gpu_ui_lost)){
            snprintf(line,sizeof(line),"LIMITE  TRI %u  UI %u",gpu_dropped(),gpu_ui_lost);
            ui_text(12,54,UI_AT,line);
        }
#endif
        if(mode==M_GAME&&winner!=-1&&banner_t>.8f){
            snprintf(line,sizeof(line),"%d TUMBADOS   +%d XP   %d FICHAS",knockouts,account.gain,account.data.coins);
            ui_panel(58,432,524,38,UI_PANEL,UI_SEL);
            ui_text(70,439,UI_SEL,line);
        }
        ui_flush();
#ifndef RSX_COMPAT
        if(accelerated){
            gpu_ui(staging+offset+SceneBytes+SkinBytes,sourceOffset+offset+SceneBytes+SkinBytes);
        } else
#endif
        {
            compat_safe((u32*)(staging+offset),lobby);
            __asm__ volatile("sync" ::: "memory");
            rsxSetTransferData(context,GCM_TRANSFER_MAIN_TO_LOCAL,
                               colorOffset[curBuf]+(18*1280+184)*4,width*4,sourceOffset+offset,912*4,912*4,684);
        }
        unsigned beforeWait=diagnostics?micros():0;
        /* flip */
        if(submitted){
            while(gcmGetFlipStatus()!=0)usleep(200);
            gcmResetFlipStatus();
        }
        if(diagnostics){
            renderUs+=beforeWait-beginRender;
            waitUs+=micros()-beforeWait;
            samples++;
        }
        if(gcmSetFlip(context,curBuf)!=0)break;
        gcmSetWaitFlip(context);
        rsxFlushBuffer(context);
        submitted=true;
        curBuf ^= 1;

        fps_frames++;
        if (now - fps_t0 >= 1000) {
            frameAvg=unsigned(now-fps_t0)*1000u/fps_frames;
            fps_show = (int)(fps_frames * 1000 / (now - fps_t0));
            if(samples){
                renderAvg=renderUs/samples;
                waitAvg=waitUs/samples;
                renderUs=waitUs=samples=0;
            }
            fps_frames = 0;
            fps_t0 = now;
        }
    }

    if(submitted)while(gcmGetFlipStatus()!=0)usleep(200);
    for (int i = 0; i < 6; i++) fighter_free(&fs[i]);
    fighter_free(&pv);
    audio_shutdown();
    sysUtilUnregisterCallback(0);
    ioPadEnd();
    return 0;
}
