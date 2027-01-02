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
#include "timing.h"
#include "vest_overlay.h"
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
#include "pad_map.h"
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
    int kos,topes,slams,throws;
    int wins;             /* rondas ganadas (RONDAS) */


} Ply;
static Ply plys[3];

/* --- F9: modos de juego del original (array Ci de logica_del_juego.js) --- */
#include "falls.h"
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
static double round_over_t;      /* transicion entre rondas (cuenta atras) */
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
static float impulse;
static bool quietCamera;
static void cameraImpact(float strength){
    impulse=clampf(impulse+strength*(quietCamera?.25f:1.f),0.f,1.f);
}
static int stageIndex;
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
    cameraImpact(as->power==Power::Silla?.8f:.42f*power);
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
    account.gain=account.data.finish(w>=0?plys[w].ch:-1,knockouts,played,stageIndex==6);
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

static void reset_round(Tiles *tiles) {
    crowdReset();
    memset(arena.waves,0,sizeof(arena.waves));
    cameraCut=true;
    impulse=0;
    alive_left=nply;
    tiles_reset(tiles,stageIndex);
    for (int p = 0; p < nply; p++) {
        Ply *P = &plys[p];
        P->topes+=P->sim.topes;
        P->slams+=P->sim.planchas;
        P->throws+=P->sim.jitomates;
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

#include "screens.h"
#include "preferences.h"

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
    const u32 layerSize=4*1024*1024;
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
        layerSize=4*1024*1024;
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
    double animationClock = 0;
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
    if(!loadScenery() || !art::load())return 1;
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
    DetailAnim photoDetail={};
    int catalogItem=-1;
    Fighter vestPhoto={};
    DetailAnim vestDetail={};
    int vestCatalogItem=-1;
    int pv_ch = -1, pv_skin = -1;

    float cam_yaw = 0, cam_radius = 11.5f;
    Camera tracked={};
    Draw draw={};
    int option=-1;
    Preferences prefs={true,true,false,false,true};
    prefs.sync(false);
    bool &music=prefs.music,&sound=prefs.sound,&reduced=prefs.reduced,&swapButtons=prefs.swap;
    audio_music(music,98);
    audio_effects(sound);
    int mannequin=-1;
    Slot beforeEditor={};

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
        quietCamera=reduced;
        double frame_dt = (now - last_ms) / 1000.0;
        last_ms = now;
        if (frame_dt > 0.1) frame_dt = 0.1;
        if (frame_dt <= 0.0) frame_dt = FIXED_DT;
        animationClock += frame_dt;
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
                btn = pad_button_mask(pdata[c]);
                myst[c].joyx = (int)pdata[c].ANA_L_H - 128;
                myst[c].joyy = (int)pdata[c].ANA_L_V - 128;
                st = &myst[c];
                connected = 1;
            }
            ctrls[c].connected = connected;
            uint32_t press = btn & ~prev_btn[c];
#ifndef RSX_COMPAT
            if(choosing){
                if(press&CONT_SQUARE){selectRoute(false,false);scale_start();}
                else if(press&CONT_CIRCLE)selectRoute(false,false);
                else if(press&CONT_CROSS){selectRoute(true,false);if(accelerated)scale_start();}
                else if(press&CONT_TRIANGLE)selectRoute(true,true);
                prev_btn[c]=btn;
                continue;
            }
#endif
            // L2 is a dedicated Vestidor entry; SELECT and the 01.07
            // shoulder-button shortcuts keep their original behavior.
            if(mode==M_LOBBY && !account.page && (press&CONT_L2)){
                account.open(6,display[featured]);
                prev_btn[c]=btn;
                continue;
            }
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
                else if(press&CONT_DPAD_UP)option=(option+5)%6;
                else if(press&CONT_DPAD_DOWN)option=(option+1)%6;
                else if(press&(CONT_CROSS|CONT_DPAD_LEFT|CONT_DPAD_RIGHT)){
                    if(option==5){
#ifndef RSX_COMPAT
                        selectRoute(!accelerated || hybrid,!accelerated);
#endif
                        prev_btn[c]=btn;continue;
                    }
                    bool *options[]={&music,&sound,&reduced,&swapButtons,&prefs.beams};
                    *options[option]=!*options[option];
                    if(!prefs.sync(true))account.failed=true;
                    audio_music(music,98);
                    audio_effects(sound);
                }
                prev_btn[c]=btn;continue;
            }
            if(mode==M_LOBBY && !account.page && (press&CONT_L1) && !(btn&CONT_R1)){
                account.open(4);
                prev_btn[c]=btn;continue;
            }
            if(mode==M_LOBBY&&account.page){
                if(account.page==1 && (press&(CONT_L1|CONT_R1))){
                    int direction=press&CONT_L1?-1:1;
                    if(account.detail)account.navigate(direction,0);
                    else account.cycleShelf(direction);
                    prev_btn[c]=btn;continue;
                }
                if(press&CONT_CIRCLE){
                    int previousPage=account.page;
                    account.back();
                    if(account.page!=previousPage)mannequin=-1;
                }
                else if(press&CONT_TRIANGLE && (account.page==2 || account.page==3 || account.page==6)){
                    if(account.page==6)account.cycleDressChar(1);
                    else account.cyclePassCast(1);
                    audio_sfx(A_TICK,0,0);
                }
                else if(press&CONT_SQUARE)audio_sfx(account.collect()?A_FANFARE:A_TICK,0,0);
                else if(press&CONT_CROSS){
                    if(account.page==1 && !account.detail && !account.modal){
                        account.openDetail();audio_sfx(A_TICK,0,0);
                    }else audio_sfx(account.accept()?(account.page==1?A_JOIN:A_FANFARE):A_TICK,0,0);
                }
                else if(press&(CONT_L1|CONT_R1))account.move(press&CONT_L1?-1:1,0);
                else if(press)account.navigate(!!(press&CONT_DPAD_RIGHT)-!!(press&CONT_DPAD_LEFT),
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
                        beforeEditor=slots[s];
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
                        slots[editor_slot]=beforeEditor;
                        slots[editor_slot].claimed=-1;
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
                    slots[s]=beforeEditor;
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
                        if(press&CONT_TRIANGLE)stageIndex=(stageIndex+1+rand()%6)%7;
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
                if(winner!=-1 && banner_t>.8f && c==starter_ctrl &&
                   (press&(CONT_CROSS|CONT_SQUARE))){
                    ms_row=gm_mode;
                    mode=M_MODESEL;
                    tiles_reset(&tiles);
                    if(press&CONT_CROSS){
                        // Original g0 draws another map, excluding the last one.
                        stageIndex=(stageIndex+1+rand()%6)%7;
                        draw.start(stageIndex,reduced);
                    }
                    prev_btn[c]=btn;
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
            draw.advance(frame_dt);
            auto crossed=[&](float edge){return old<edge && draw.t>=edge;};
            if(crossed(.02f))audio_sfx(A_CARD,0,0);
            if(draw.t<draw.reveal && int(draw.position(old)+.5f)!=int(draw.position(draw.t)+.5f))
                audio_sfx(A_TOCK,0,clampf((draw.t-.3f)/4.7f,0,1));
            if(crossed(draw.reveal)){audio_sfx(A_CHAIR,0,0);audio_sfx(A_ROAR,0,.8f);}
            if(crossed(draw.reveal+.35f))audio_sfx(A_BELL,0,1);
            if(crossed(draw.reveal+2.3f))audio_sfx(A_THROW,0,0);
            if(draw.t>=draw.reveal+2.9f){draw.active=false;draw.fade=reduced?0:.35f;start_game(mode_vs_ai,tiles);}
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
                FallStep falls;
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
                        s.tomCd-=FIXED_DT;
                        s.jump = s.dash = 0;
                        s.outT += FIXED_DT;
                        if (s.outT > RESPAWN_T && falls.won<0)
                            falls.back(p,tiles,all,nply);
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
                        int oldHolder=belt_holder;
                        falls.fall(p,gm_mode,golden_point,alive_left,belt_holder,tiles,all,plys,nply);
                        if(oldHolder==p && belt_holder<0)belt_reset();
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
                sim_pair_pass(all, nply, FIXED_DT);
                for(int j=0;j<falls.used;j++){
                    const FallStep::Event &e=falls.events[j];
                    if(e.kind==FallStep::Out){
                        if(e.b>=0)knockouts++;
                        crowdRipple(e.x,e.z,world.elapsed);
                        audio_sfx(A_ROAR,0,.8f);
                        if(gm_mode==GM_RONDAS || (gm_mode==GM_VIDAS && !plys[e.a].lives)){
                            plys[e.a].sim=all[e.a];
                            trigger_ko(&plys[e.a]);
                        }
                    }else if(e.kind==FallStep::Belt)audio_sfx(A_BELL,plys[e.a].ch,0);
                    else if(e.kind==FallStep::Back)audio_sfx(A_JOIN,plys[e.a].ch,0);
                }
                if(falls.won>=0){
                    for(int j=0;j<nply;j++)plys[j].sim=all[j];
                    if(gm_mode==GM_RONDAS && plys[falls.won].wins<gm_goal()){
                        round_winner=falls.won;
                        round_over_t=3.3;
                        audio_sfx(A_BELL,0,0);
                    }else match_end(falls.won);
                    break;
                }
                for (const auto &b : world.bombs)
                    if (b.on && b.fuse <= FIXED_DT && b.y >= -11) {
                        cameraImpact(1.f);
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
            if(tiles.ropes && !paused_inf)arena_update(&arena,frame_dt,world.warning,world.elapsed);
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim)
                    continue;
                if (P->sim.dashT > 0 && !P->stretch) {
                    fighter_poke(P->f, 3.2f);
                    P->stretch = 1;
                }
                if (P->sim.dashT <= 0) P->stretch = 0;
                if (((winner == p && banner_t > .9f) || (round_over_t>0 && 3.3-round_over_t>.9 && round_winner==p)) && P->sim.grounded) {
                    fighter_party(P->f,frame_dt,slots[P->slot].fest,cam_yaw);
                    P->f->nodes[N_ROOT].pos = v3(P->sim.x,0,P->sim.z);
                    rig_update(P->f->nodes,F_NODE_COUNT);
                } else if (!paused_inf) fighter_animate(P->f, &P->sim, frame_dt);
            }
            // loop.js advances the end clock starting on the following frame.
            if(frozen && round_over_t>0 && (round_over_t-=frame_dt)<=0){
                round_over_t=0;
                reset_round(&tiles);
            }
            if(winner!=-1)FallStep::restore(tiles);
            if(winner>=0 && plys[winner].sim.out){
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
                    if(lf->skin!=account.data.skin[ch])fighter_build_ext(lf,ch,account.data.skin[ch]);
                    fighter_menu(lf, frame_dt, 0, -.2f - (s==featured?.1f:.26f)*(s-1),featured-s);
                    const float px[]={-1.309477f,.000809f,1.717523f};
                    lf->nodes[N_ROOT].pos=v3(px[s]*(!account.page && mode==M_LOBBY?4.f/3.f:1.f),s==0?.03f:0,s==0?.35f:-1);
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

        art::frame(now,reduced);
        bool shop=mode==M_LOBBY && account.page==1;
        bool vestidor=mode==M_LOBBY && account.page==6;
        const bool shopDetail=shop && account.detail;
        const int lobbyStage=mode==M_LOBBY?(vestidor?-5:shop?(shopDetail?-4:-3):display[featured]):-1;
        if(shop){
            const float photoCamYaw=account.detail?-.06f:0.f;
            int item=account.selectedItem(),ch=account.detail?account.detailChar:
                (mannequin<0?display[featured]:mannequin);
            int skin=item==17?(int(now/2000)%2?3:7):item<11?item:account.data.skin[ch];
            const bool newPhoto=catalogItem<0 || photo.idx!=ch;
            if(catalogItem!=item || photo.idx!=ch || photo.skin!=skin){
                if(newPhoto){
                    fighter_build_ext(&photo,ch,skin);
                    photoDetail=DetailAnim{};
                    // photos._poseForPhoto, settle the menu pose at t=.4.
                    if(item<11){
                        photo.blinkT=99;
                        for(int k=0;k<26;k++){
                            photo.t=.34f;
                            fighter_menu(&photo,.06f,0,photoCamYaw,0);
                        }
                        photo.nodes[N_HIP].pos.y=.6f+sinf(.4f*2.6f+ch*1.7f)*.015f;
                        for(int j=8;j<=16;j++){
                            Node &part=photo.nodes[boneNode[j]];
                            part.rot=v3(0,0,0);
                            part.scl=v3(1,1,1);
                        }
                        if(ch!=4)photo.nodes[N_JAW].scl=v3(1,.001f,.05f);
                        photo.nodes[N_ROOT].rot.y=account.detail?.14f:.2f;
                        rig_update(photo.nodes,F_NODE_COUNT);
                        // _poseForPhoto restores a short blink timer after
                        // posing; leaving blinkT=99 would suppress detail blinks.
                        photo.blinkT=1.0f+(float)rand()/RAND_MAX*3.0f;
                    }
                }else{
                    // dress() changes only the palette in the reference.  Keep
                    // the rig and its animation state when just the skin moves.
                    photo.skin=skin;
                }
                catalogItem=item;
            }
            if(item>=11)fighter_party(&photo,frame_dt,item==17?3:item-11,photoCamYaw);
            else if(account.detail){
                photoDetail.time=animationClock;
                const float detailAir=fighter_detail(&photo,photoDetail,frame_dt,.14f);
                photo.nodes[N_ROOT].pos.y+=detailAir;
                rig_update(photo.nodes,F_NODE_COUNT);
            }
            else if(!reduced){
                photo.nodes[N_ROOT].rot.y=.2f+.42f*sinf((now%8000)*.000785398f);
                rig_update(photo.nodes,F_NODE_COUNT);
            }
        }else catalogItem=-1;
        if(vestidor){
            int ch=account.dressChar;
            int item=account.dressCat==1?account.row:account.dressCat==2?11+account.row:account.data.skin[ch];
            int skin=item<11?item:account.data.skin[ch];
            int party=item>=11?item-11:account.data.fest[ch];
            if(vestCatalogItem!=item || vestPhoto.idx!=ch || vestPhoto.skin!=skin){
                fighter_build_ext(&vestPhoto,ch,skin);
                vestDetail=DetailAnim{};
                if(item<11){
                    // Settle the same menu pose used by photos._poseForPhoto,
                    // then let the native rig animate it in the Vestidor.
                    vestPhoto.blinkT=99;
                    for(int k=0;k<26;k++){
                        vestPhoto.t=.34f;
                        fighter_menu(&vestPhoto,.06f,0,0,0);
                    }
                    vestPhoto.nodes[N_ROOT].rot.y=.14f;
                    rig_update(vestPhoto.nodes,F_NODE_COUNT);
                    vestPhoto.blinkT=1.0f+(float)rand()/RAND_MAX*3.0f;
                }
                vestCatalogItem=item;
            }
            if(item>=11)fighter_party(&vestPhoto,frame_dt,party,0);
            else if(account.dressCat==1){
                vestDetail.time=animationClock;
                const float detailAir=fighter_detail(&vestPhoto,vestDetail,frame_dt,.14f);
                vestPhoto.nodes[N_ROOT].pos.y+=detailAir;
            }else if(!reduced){
                vestPhoto.nodes[N_ROOT].rot.y=.14f+.18f*sinf((now%8000)*.000785398f);
            }
            {
                // Yv.fit uses the measured width, with no extra shelf scaling.
                const float dollScale=1.f;
                vestPhoto.nodes[N_ROOT].scl=v3(dollScale,dollScale,dollScale);
                rig_update(vestPhoto.nodes,F_NODE_COUNT);
            }
        }else vestCatalogItem=-1;
        /* --- camara --- */
        Camera cam;
        if (mode == M_GAME) {
            Subject subjects[3];
            for(int p=0;p<nply;p++){
                const Ply &q=plys[p];
                subjects[p]={q.sim.x,q.sim.z,bool(q.sim.out||q.elim),bool(q.elim)};
            }
            bool end=winner>=0 || round_over_t>0;
            bool close=end && (winner>=0?banner_t>.25f:3.3-round_over_t>.25);
            if(close && winner>=0)for(int p=0;p<nply;p++)subjects[p].out=p!=winner;
            Camera goal=frameRing(subjects,nply,close,!end && !reduced && world.elapsed<2?world.elapsed:-1);
            goal.eye=v3_add(goal.center,v3_scale(v3_sub(goal.eye,goal.center),cam_radius/11.5f));
            if(cameraCut || reduced){tracked=goal;cameraCut=false;}
            float k=1-expf(-(end?4.5f:world.elapsed<2?2.8f:3.4f)*frame_dt);
            tracked.eye=v3_add(tracked.eye,v3_scale(v3_sub(goal.eye,tracked.eye),k));
            tracked.center=v3_add(tracked.center,v3_scale(v3_sub(goal.center,tracked.center),k));
            cam=tracked;
            // runtime.jy adds displacement after interpolation, never to the target.
            impulse=fmaxf(0.f,impulse-float(frame_dt)*2.1f);
            if(impulse>0){
                float amplitude=impulse*impulse*.55f;
                double seconds=now*.001;
                cam.eye.x+=sin(seconds*61)*amplitude;
                cam.eye.y+=sin(seconds*73+1)*amplitude;
                cam.eye.z+=sin(seconds*67+2)*amplitude*.6f;
            }
            cam_yaw=atan2f(cam.eye.x-cam.center.x,cam.eye.z-cam.center.z);
        } else if(shopDetail || vestidor){
            // presentation.js Yv.fit(), measured at the native 640x480
            // #vdoll/#doll rectangles.  B/X are sin/cos(.075), in that order.
            const float left=vestidor?(account.dressCat<0?51.1875f:25.59375f):12.796875f;
            const float top=74.796875f;
            const float width=vestidor?(account.dressCat<0?256.f:185.59375f):243.1875f;
            const float height=280.40625f;
            const float bottom=top+height;
            const float b=tanf(30.f*(float)M_PI/360.f);
            const float aspect=640.f/480.f;
            const float fitWidth=width;
            const float R=fmaxf(40.f,fminf(height,fitWidth*1.5f));
            const float A=2.62f*480.f/(2.f*b*R);
            const float C=(left+width*.5f)/640.f*2.f-1.f;
            const float L=1.f-2.f*bottom/480.f;
            const float B=sinf(.075f),X=cosf(.075f);
            cam.eye=v3(-C*b*aspect*A,B*A-L*b*A*X,X*A+L*b*A*B);
            cam.center=v3(cam.eye.x,cam.eye.y-B*A,cam.eye.z-X*A);
            cam.fovy=30.f*(float)M_PI/180.f;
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
        r_set_sky_mode(shopDetail?2:mode == M_LOBBY || mode == M_MODESEL ? 1
                       : (mode == M_CHARSEL ? 2 : 0));
        audio_crowd(mode == M_GAME ? 0.8f : 0.0f);

        fx_update(frame_dt);


        auto &meter=timing::meter();
        meter.active=diagnostics;
        unsigned beginRender=diagnostics?micros():0;
        r_budget_begin(90000);
        const bool lobby=mode==M_LOBBY || mode==M_MODESEL;
        screens::prepare(mode==M_LOBBY && !account.page && !choosing,featured,swapButtons,display[featured],now,reduced);
        if(lobby && !accelerated)compat_begin(lobbyStage);
        u32 offset=curBuf*layerSize;
#ifndef RSX_COMPAT
        if(accelerated)gpu_scene(staging+offset,hybrid,mode==M_GAME?stageIndex:-1,
            world.elapsed+banner_t,winner>=0?.9f:world.warning?.5f:0);
#endif
        r_room_slot(curBuf,accelerated && vestidor);
        if(vestidor) r_dressing(account.dressChar,reduced?0.f:float(animationClock));
        if(vestidor && !accelerated)
            r_draw_shadow(vestPhoto.nodes,N_ROOT,.55f,0x58);
        auto visibleFighter=[&](int p){
            const Ply &q=plys[p];
            return !q.elim && !q.sim.out &&
                !(winner<0 && round_over_t<=0 && q.sim.safe>0 && sinf(q.sim.safe*34)>.35f);
        };
        int prepared=-1;
        if(mode==M_GAME && !accelerated){
            for(int p=0;p<nply;p++)if(visibleFighter(p)){
                if(compat_prepare_fighter(*plys[p].f,cam.eye))prepared=p;
                break;
            }
        }
        unsigned sceneStart=meter.now();
        if(!lobby) r_draw_sky(mode==M_GAME?stageIndex:0);
        if (mode == M_GAME) {
            r_draw_parts(arena.nodes, arena.parts, tiles.ropes?arena.nparts:arena.nparts-A_ROPES*A_SEGS);
            tiles_draw(&tiles);
            drawScenery(stageIndex,reduced?0:world.elapsed);
            meter.end(timing::Env,sceneStart);
            sceneStart=meter.now();
            drawProps(world);
            for(int p=0;p<nply;p++){
                const Ply &q=plys[p];
                if(!q.elim && !q.sim.out && q.sim.power==Power::Silla && winner==-1)
                    drawChair(q.f->nodes[N_TORSO]);
            }
            meter.end(timing::Objects,sceneStart);
            sceneStart=meter.now();
            drawCrowd(stageIndex,world.elapsed+banner_t,winner>=0?.9f:world.warning?.5f:0);
            meter.end(timing::Crowd,sceneStart);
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
        if(!lobby && !reduced && prefs.beams) r_draw_beams((float)(now % 10000000) * 0.001f);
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
            gpu_begin(colorOffset[curBuf],lobby,lobbyStage,
                      curBuf,(u32*)(staging+offset),sourceOffset+offset);
        }
#endif
        meter.end(timing::Room,beginRender);
        caras=0;
        if(mode==M_GAME){
            for(int p=0;p<nply;p++)if(visibleFighter(p))
                caras+=p==prepared?compat_commit_fighter():drawModel(*plys[p].f,0,0,cam.eye);
        } else if(shopDetail)caras=drawModel(photo,0,.7f,cam.eye);
        else if(vestidor)caras=drawModel(vestPhoto,0,.7f,cam.eye);
        else if(lobby && !choosing && !draw.active && (!account.page || (shop && !account.detail))){
            if(drawModel==compat_draw)
                caras=compat_trio(fs[display[0]],fs[display[1]],fs[display[2]],featured,cam.eye);
            else for(int s=0;s<3;s++)
                caras+=drawModel(fs[display[s]],s==featured?0:.74f,s==featured?.7f:.885f,cam.eye);
        } else if(mode==M_CHARSEL && pv_ch>=0) caras=drawModel(pv,0,.6f,cam.eye);


        unsigned uiStart=meter.now();
#ifndef RSX_COMPAT
        // A flip slot keeps its own transparent UI. Invalidate on overlays,
        // profile changes, selection changes and every exit from the room.
        static Account cachedVest[2]={};
        static bool validVest[2]={};
        bool reuseVest=false;
        if(accelerated){
            bool stable=vestidor && !choosing && !diagnostics && option<0 &&
                        !draw.active && !art::celebrating() && !gpu_dropped() && !gpu_ui_lost;
            reuseVest=stable && validVest[curBuf] && !memcmp(&cachedVest[curBuf],&account,sizeof(Account));
            validVest[curBuf]=stable;
            if(stable && !reuseVest)memcpy(&cachedVest[curBuf],&account,sizeof(Account));
        }
        static bool needsClear[2]={true,true};
        if(accelerated)gpu_effects();
        if(accelerated){
            r_set_framebuffer((u32*)(staging+offset+SceneBytes+SkinBytes));
            uiDirty=reuseVest;
            if(!reuseVest && needsClear[curBuf])memset(r_fb(),0,640*480*4);
        }
#endif
        bool arranged=false;
        font_begin();
        if(choosing){
            art::card(72,100,496,280,art::ink);
            art::label(90,116,460,"TRES CAÍDAS   01.21   /   VÍDEO",art::yellow,art::Display);
            const char *routes[]={"X    RSX + SPU + SKINNING GPU","TRIÁNGULO    PPU + RSX","CÍRCULO    PPU + DMA"};
            for(int i=0;i<3;i++){
                art::card(100,170+51*i,440,40,i?UI_RO:art::pink);
                art::label(115,180+51*i,410,routes[i],art::white,art::Slab);
            }
            art::label(90,320,460,"CUADRADO    PPU + SPU + DMA   /   PRUEBA");
            art::label(90,355,460,"Intel HD 5500 OpenGL   /   Círculo o Cuadrado");
        }
        if(mode==M_GAME && winner==-1)worldHud();
        if(mode==M_LOBBY && !account.page && !choosing){
            screens::lobby(display,featured);
        }else if(mode==M_CHARSEL && editor_slot>=0){
            screens::editor(editor_slot);
        }else if(mode==M_MODESEL && !draw.active){
            screens::modes();
        } else if(mode==M_GAME){
            screens::hud(swapButtons);
            if(winner==-1)for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->sim.out) continue;
                float sx, sy;
                float wx = P->f->nodes[N_ROOT].world.m[3];
                float wy = P->f->nodes[N_ROOT].world.m[7];
                float wz = P->f->nodes[N_ROOT].world.m[11];
                if (r_project(wx, wy + 2.25f, wz, &sx, &sy)) {
                    sx=clampf(sx,54,586);
                    sy=clampf(sy,102,401);
                    if(P->sim.pan>0){
                        snprintf(line,sizeof(line),"PAN %d",int(ceilf(P->sim.pan)));
                        art::label(sx-45,sy-50,90,line,art::yellow);
                    }
                    if (P->sim.power != Power::None) {
                        snprintf(line,sizeof(line),"%s %d",powerName(P->sim.power),int(ceilf(P->sim.remaining)));
                        ui_slot(sx-52,sy-26,104,24,UI_PANEL);
                        art::label(sx-48,sy-26,96,line,art::yellow);
                    }
                    snprintf(line, sizeof(line), "P%d", p + 1);
                    ui_quad(sx - 9, sy - 2, sx + 19, sy + 22, 0xaa1d0b1f);
                    art::label(sx-9,sy,28,line,art::white);
                }
            }
        }
        if(draw.active)screens::roulette(draw);
        if(draw.fade>0 && mode==M_GAME){
            art::photograph(stageIndex,0,0,640,480,0,640,unsigned(255*draw.fade/.35f));
            draw.fade-=frame_dt;
        }
        if(mode==M_LOBBY&&!choosing){
            if(!accelerated && vestidor && !art::celebrating()){
                arranged=option<0 && !draw.active;
                vestOverlay(account,vestPhoto.idx,arranged);
            }
#ifndef RSX_COMPAT
            else if(!reuseVest)
#else
            else
#endif
                account.draw(vestidor?vestPhoto.idx:shop?photo.idx:display[featured]);
            if(option>=0){
                const char *labels[]={"Música","Efectos y público","Movimiento reducido","Intercambiar X y O","Luces del escenario","Ruta de vídeo"};
                bool values[]={music,sound,reduced,swapButtons,prefs.beams};
                const char *route="PPU + DMA";
#ifndef RSX_COMPAT
                if(accelerated)route=hybrid?"PPU + RSX":"GPU + RSX";
#endif
                art::card(68,45,504,390,art::ink);
                art::image(art::navBase+5,100,62,34,34);
                art::label(145,56,305,"AJUSTES",art::yellow,art::Display);
                for(int i=0;i<6;i++){
                    int y=111+i*44;
                    art::card(91,y,458,36,i==option?art::pink:UI_RO,i==option);
                    art::label(110,y+7,265,labels[i],art::white,art::Slab,false);
                    art::label(394,y+7,136,i==5?route:values[i]?"SÍ":"NO",art::yellow);
                }
                art::label(95,381,450,"X   Cambiar     O   Volver");
                art::label(95,404,450,"La ruta de vídeo se elige en cada inicio",UI_TXT,art::Light);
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
            art::card(58,432,524,38,art::ink);
            art::label(70,439,500,line,art::yellow,art::Slab);
        }
        if (diagnostics) {
            const char *route=scale_status();
            unsigned draws=0;
#ifndef RSX_COMPAT
            if(accelerated){route=hybrid?"PPU+RSX":"GPU+RSX";draws=gpu_draws+1;} // panel adds one batch
            else if(gpuAttempted && !gpuReady)route="DMA ERR";
#endif
            snprintf(line,sizeof(line),"%s  %d FPS  %u.%u ms  %d tri  %u DC",route,fps_show,
                     frameAvg/1000,(frameAvg/100)%10,caras,draws);
            ui_quad(6,4,634,170,0xe01d0b1f);
            ui_text(12,5,0xff2ee66b,line);
            snprintf(line,sizeof(line),"PPU %u.%u ms  flip %u.%u ms  H2 %u us",
                     renderAvg/1000,(renderAvg/100)%10,waitAvg/1000,(waitAvg/100)%10,meter.avg[timing::Worker]);
            ui_text(12,28,0xff2ee66b,line);
            const unsigned *t=meter.avg;
            snprintf(line,sizeof(line),"us SALA %u SKIN %u LUZ %u RAST %u",t[0],t[1],t[2],t[3]);
            ui_text(12,51,0xff2ee66b,line);
            snprintf(line,sizeof(line),"B %u UI %u ESC %u DMA %u SPU %u",t[4],t[5],t[6],t[7],t[8]);
            ui_text(12,74,0xff2ee66b,line);
            snprintf(line,sizeof(line),"E%u P%u O%u X~%u C~%u R~%u",t[9],t[11],t[10],t[12],t[13],t[14]);
            ui_text(12,97,0xff2ee66b,line);
            scale_report(line,sizeof(line));
            ui_text(12,120,0xff2ee66b,line);
            scale_work(line,sizeof(line));
            ui_text(12,143,0xff2ee66b,line);
        }
        ui_flush();
        // The DMA source is retained per flip. Only reuse it for flat
        // account pages on the same background and with no RSX writes.
        static unsigned priorUI[2][480][640];
        static bool validUI[2];
        static int priorStage[2];
        static unsigned priorRevision[2];
        bool flat=lobby && account.page && !caras && !accelerated && !vestidor && !lobbyLayer;
        bool reuse=flat && validUI[curBuf] && priorStage[curBuf]==lobbyStage &&
                   priorRevision[curBuf]==lobbyRevision;
        validUI[curBuf]=flat;
#ifndef RSX_COMPAT
        if(accelerated){
            r_set_framebuffer(nullptr);
            needsClear[curBuf]=uiDirty;
            if(uiDirty)gpu_ui(staging+offset+SceneBytes+SkinBytes,sourceOffset+offset+SceneBytes+SkinBytes);
            meter.end(timing::UI,uiStart);
        } else
#endif
        {
            meter.end(timing::UI,uiStart);
            unsigned scaleStart=meter.now();
            bool dirty[480]={};
            if(flat){
                priorStage[curBuf]=lobbyStage;
                priorRevision[curBuf]=lobbyRevision;
                for(int y=0;y<480;y++){
                    unsigned *old=priorUI[curBuf][y],*row=r_fb()+640*y;
                    if(reuse && !memcmp(old,row,2560))continue;
                    memcpy(old,row,2560);
                    dirty[y]=true;
                    if(y)dirty[y-1]=true;
                    if(y<479)dirty[y+1]=true;
                }
            }
            compat_safe((u32*)(staging+offset),lobby,reuse?dirty:nullptr);
            meter.end(timing::Scale,scaleStart);
            unsigned dmaStart=meter.now();
            __asm__ volatile("sync" ::: "memory");
            // Preserve each flip independently. Include the one-row ink halo
            // already marked above and bridge short gaps to bound FIFO traffic.
            auto changed=[&](int y){return !reuse || dirty[(2*y+1)*480/1368];};
            for(int y=0;y<684;){
                if(!changed(y)){++y;continue;}
                int end=y+1;
                for(int j=end;j<684 && j-end<8;j++)if(changed(j))end=j+1;
                rsxSetTransferData(context,GCM_TRANSFER_MAIN_TO_LOCAL,
                    colorOffset[curBuf]+((18+y)*1280+184)*4,width*4,
                    sourceOffset+offset+y*912*4,912*4,912*4,end-y);
                y=end;
            }
            meter.end(timing::Dma,dmaStart);
        }
        // Spare space after the UI quad, owned by this flip. Restore
        // black pillars exactly once when a buffer leaves wide mode.
        constexpr unsigned sideBytes=152*684*4;
#ifndef RSX_COMPAT
        static_assert(UiBytes>=640*480*4+64+2*sideBytes,"panorama staging");
#endif
        static unsigned sideVersion[2]={};
        const bool wideLobby=lobbyLayer!=nullptr;
        static bool wasLobby[2]={};
        if(accelerated && !wideLobby)sideVersion[curBuf]=0;
        static bool wide[2]={};
        static unsigned sideHud[2]={};
        const bool panoramic=wideLobby || (vestidor && !accelerated && layerSize>=4*1024*1024);
        if((panoramic || wide[curBuf]) && !(accelerated && mode==M_GAME)){
            unsigned sideStart=meter.now();
            unsigned base=offset+layerSize-2*sideBytes;
            unsigned previous=sideVersion[curBuf];
            unsigned hud=arranged?vestSides().generation:0;
            bool changed=hud!=sideHud[curBuf] || wasLobby[curBuf]!=wideLobby;
            wasLobby[curBuf]=wideLobby;
            sideHud[curBuf]=hud;
            static unsigned baseRevision[2];
            const bool nameOnly=wideLobby && !changed && baseRevision[curBuf]==lobbyBase;
            baseRevision[curBuf]=lobbyBase;
            if(wideLobby){
                sideVersion[curBuf]=lobbyRevision;
                if(nameOnly && previous!=lobbyRevision)
                    memcpy(staging+base+sideBytes+80*152*4,art::lobbySides+(684+80)*152,152*152*4);
                else if(!nameOnly)
                    memcpy(staging+base,art::lobbySides,sizeof(art::lobbySides));
            }else if(panoramic){
                unsigned *outer=(unsigned*)(staging+base);
                sideVersion[curBuf]=r_room_wings(outer,changed?0:previous);
                if(arranged && (changed || previous!=sideVersion[curBuf]))
                    vestSides().composite(outer);
            }else{
                memset(staging+base,0,2*sideBytes);
                sideVersion[curBuf]=0;
            }
            __asm__ volatile("sync" ::: "memory");
            if(!panoramic || changed || previous!=sideVersion[curBuf])for(unsigned side=nameOnly?1:0;side<2;side++)
                rsxSetTransferData(context,GCM_TRANSFER_MAIN_TO_LOCAL,
                    colorOffset[curBuf]+((nameOnly?98:18)*1280+32+side*1064)*4,width*4,
                    sourceOffset+base+side*sideBytes+(nameOnly?80*152*4:0),152*4,152*4,nameOnly?152:684);
            meter.end(timing::Dma,sideStart);
        }
        wide[curBuf]=panoramic;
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
                meter.finish(samples);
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
    scale_stop();
    compat_shutdown();
    audio_shutdown();
    sysUtilUnregisterCallback(0);
    ioPadEnd();
    return 0;
}
