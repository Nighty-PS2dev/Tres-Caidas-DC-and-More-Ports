/*
 * Tres Caídas — Dreamcast
 * FASE 5: DOS MODOS DE JUEGO con 3 luchadores en el ring.
 *
 *   VS AI — 1 humano + 1 CPU (persiguen al mas cercano: saltan, pegan
 *           dash y se atacan entre ellos, port del io del original).
 *   VS OP — 2 humanos solos (sin CPU; 3 solo si reclaman 3 mandos).
 *
 * Flujo: LOBBY (reclamar J1/J2/J3) -> CHARSEL (personaje/skin/festejo)
 * -> MODOSEL (VS AI / VS OP) -> CARGA del escenario -> GAME -> PODIO.
 * io() del bundle (stun .22 / inv .75). TRES CAIDAS = eliminacion;
 * gana el ultimo en pie.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <kernel.h>
#include <sifrpc.h>
#include <libpad.h>
#include <loadfile.h>
#include <timer.h>
#include <math.h>
#include "render.h"
#define timer_ms_gettime64() ((uint64_t)(GetTimerSystemTime() / (kBUSCLK / 1000)))
#include "fighter.h"
#include "arena.h"
#include "tiles.h"
#include "font.h"
#include "sim.h"
#include "audio.h"
#include "fx.h"
#include "ui.h"


static Arena arena;   /* global: el hook de cuerdas lo necesita */
static Tiles tiles;     /* global: start_game elige el mapa (BUILD 62) */

static void rope_hook(int u, float x, float z, float nx, float nz, float power) {
    arena_rope_impact(&arena, u, x, z, nx, nz, power);
    audio_sfx(A_ROPE, 0, 0);
}

/* ---- estado F4/F5 ---- */
enum { M_LOBBY = 0, M_CHARSEL, M_MODESEL, M_GAME, M_PODIUM, M_LOADING,
       M_SETTINGS };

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
    /* estadisticas de la tabla final (BUILD 73, como el original) */
    int tumbados;         /* rivales tumbados fuera del ring */
    int topes;            /* embestidas (dash) lanzadas */
    int planchas;         /* planchas (slam) lanzadas */
    int golpes;           /* golpes X conectados */
    int prev_dash_on;     /* flancos para contar topes/planchas */
    int prev_slam_on;
} Ply;
static Ply plys[3];

/* --- F9: modos de juego del original (array Ci de logica_del_juego.js) --- */
enum { GM_RONDAS = 0, GM_TIEMPO, GM_VIDAS, GM_CINTURON, GM_INFINITO };
static const char *GM_NAMES[5] = { "RONDAS", "CONTRARRELOJ", "VIDAS",
                                   "CINTURON", "TIEMPO INFINITO" };
static const int GM_OPTS[5][4] = { {1,3,5,0}, {1,2,3,5}, {3,5,7,0},
                                   {20,30,60,0}, {0,0,0,0} };
static const int GM_NOPTS[5] = { 3, 4, 3, 3, 0 };
static const float GM_SPAWN[3][2] = { { -3.464f, 3.0f }, { 5.196f, 0 }, { -1.732f, 6.0f } };
static int gm_mode = 0;                     /* modo elegido (lo fija MODESEL) */
static int gm_opt[5] = { 1, 1, 0, 1, 0 };   /* opcion por modo (def del original) */
static int cur_map = 0;   /* 0 lucha, 1 luna, 2 trajinera, 3 azotea, 4 muertos, 5 volcan, 6 nevado */
/* tarjeta de la pantalla de carga (BUILD 74; card/rule de Ln del orig) */
static const char *MAP_CARD[7] = { "LA ARENA", "LA LUNA", "LA TRAJINERA",
                                   "LA AZOTEA", "DIA DE MUERTOS", "EL VOLCAN",
                                   "EL NEVADO" };
static const char *MAP_RULE[7] = {
    "El ring de siempre: las cuerdas rebotan.",
    "Sin cuerdas y con huecos por todas partes.",
    "Chinampas y canales: brinquen por los puentes.",
    "Pega el viento: corran en contra al soplar.",
    "El esqueleto sale de su tumba a tirarte.",
    "Y llueven rocas: quitense de las marcas rojas.",
    "La lona esta congelada: el hielo se rompe.",
};
static int ms_row = 0;                      /* modo apuntado (MODESEL) */
static float ms_sel_f = 0.0f;               /* posicion animada del carrusel (BUILD 68) */
static int rival_stage = 0, rival_sel = 0;  /* paso VS CPU/VS OP tras elegir modo */
static float modo_camx = 2.45f;             /* encuadre X animado de la escena */
static int gm_goal(void) {
    return GM_NOPTS[gm_mode] ? GM_OPTS[gm_mode][gm_opt[gm_mode]] : 0;
}
/* estado de la partida segun el modo */
static float match_clock;       /* tiempo: cuenta atras; infinito: hacia arriba */
static int golden_point;        /* contrarreloj empatado al 0:00: vale el proximo punto */
static int paused;              /* pausa de partida (START, BUILD 62) */
static int pause_sel;           /* 0 seguir, 1 como se juega, 2 salir (B73) */
static int pause_help = 0;      /* en pausa: pantalla "Como se juega" */
static int podium_sel = 0;      /* podio: 0 revancha, 1 cambiar modo, 2 luchador */
static int pod_order[3];        /* orden de la tabla final (ganador 1o) */
static float podium_conf_t = 0.0f;  /* confeti periodico del podio */
static float load_t = 0.0f;       /* reloj de la pantalla de carga (B74) */
#define LOAD_TIME 2.8f            /* duracion de la carga del escenario */
/* ajustes (BUILD 75) */
static int set_sel = 0;         /* 0 sonido 1 musica 2 controles 3 como 4 volver */
static int set_view = 0;        /* panel inferior: 0 controles, 1 como se juega */
static int set_return = 0;      /* pantalla al salir de ajustes */
static int belt_holder = -1;    /* ply con el cinturon (-1 nadie) */
static int belt_on;             /* cinturon suelto cayendo/en el piso */
static float belt_x, belt_y, belt_z, belt_vy, belt_in;
static float round_over_t;      /* transicion entre rondas (cuenta atras) */
static int round_winner = -1;   /* ganador de la ultima ronda */
static int alive_left;          /* VIDAS: jugadores con vidas restantes */
/* fase final de ronda (BUILD 70): a los 30 s caen las cuerdas (en luna
   no hay cuerdas: "SE CAE LA LONA") y cada 10 s cae una baldosa que no
   regenera hasta la siguiente ronda */
static float match_elapsed = 0.0f;
static int phase_down = 0;
static float phase_next = 40.0f;
static float rope_drop_anim = 0.0f;   /* 0 arriba, 1 en el piso */
static float banner_phase_t = 0.0f;

static int nply = 0;
static int winner = -1;   /* indice de plys que gana; -2 empate total */

/* impacto de embestida: salpicadura del color del agresor + gelatina
   (la victima se aplasta, el agresor rebota estirado) */
static void power_drop_chair(int vic);   /* power-ups (BUILD 64) */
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
    /* la silla se suelta solo ante una embestida de dash (BUILD 64) */
    if (plys[vic_i].sim.chair && plys[atk_i].sim.dashT > 0) {
        plys[vic_i].sim.chair = 0;
        power_drop_chair(vic_i);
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
static int ai_tick = 0;   /* la IA corre cada 3 frames (BUILD 66) */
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


/* ===== Menu en 3 pantallas (BUILD 67): helpers y props ===== */
static int vest_tab = 0;   /* vestidor: 0 luchador, 1 trajes, 2 festejos */
static const uint32_t SLOT_COL[3] = { 0xffe31266u, 0xff17a34fu, 0xff2a7de1u };
static const char *FIGHTER_ABBR[8] = { "AJO", "NOP", "TEC", "CAT",
                                       "JAG", "TLA", "COY", "MAR" };
static const char *SKIN_ABBR[11] = { "ORIG.", "RAYO", "DONA", "SARAPE",
    "TALAV.", "MEDIAN.", "FLAMAS", "ALEBR.", "ORO", "CEMPA.", "PANTEON" };
static const char *SKIN_MENU[11] = { "ORIGINAL", "RAYO", "DONA", "SARAPE",
    "TALAVERA", "MEDIANOCHE", "FLAMAS", "ALEBRIJE", "ORO MACIZO",
    "CEMPASUCHIL", "PANTEON REAL" };
static const char *SKIN_FLAVOR[11] = { "Es tuyo", "Es tuyo", "La clasica",
    "De colores", "Azulejo fino", "De medianoche", "En llamas",
    "Alebrige puro", "Oro macizo", "De cempasuchil", "Pase Nv. 12" };
static const char *FEST_ABBR[6] = { "BRAZOS", "CUMBIA", "FORZUDO",
                                    "TROMPO", "LAGART.", "MAROMA" };
static const char *FEST_FLAVOR[6] = { "Comun", "Con ritmo",
    "A puro musculo", "Como trompo", "Al piso", "Por el aire" };
static const uint32_t FEST_COL[6] = { 0xffffc213u, 0xff12b5a5u, 0xffff7417u,
                                      0xffa855f7u, 0xffe31266u, 0xff2a7de1u };
static const uint32_t GM_COL[5] = { 0xffd8202fu, 0xffff7417u, 0xffa855f7u,
                                    0xff2a7de1u, 0xff12b5a5u };
static const char *GM_DESC_SHORT[5][2] = {
    { "Ultimo en pie gana la ronda.", "Primero en juntarlas gana." },
    { "Tumba rivales: +1 punto.", "Si caes solo: -1 punto." },
    { "Cada caida cuesta una vida.", "Gana el ultimo que quede." },
    { "De cinturon sumas segundos.", "Te lo quitan de un golpe." },
    { "Sin reloj ni final: vuelves.", "START pausa la lucha." }
};
static const int GM_SKY[5] = { 1, 1, 6, 4, 4 };   /* cielo por modo (BUILD 68) */
static const float MODE_CAMX[5] = { 2.45f, 1.22f, 0.75f, 0.34f, -2.40f };
static const uint32_t PCOL[6] = { 0xffe31266u, 0xff12b5a5u, 0xffff7417u,
                                  0xffa855f7u, 0xff2a7de1u, 0xffffc213u };

/* rectangulo de un panel del carrusel: el elegido mide 330 y el resto
   77.5; entre selecciones se interpola (puerta corrediza, BUILD 68) */
static void panel_rect_int(int i, int k, float *x, float *w) {
    const float Ws = 330.0f, Wn = 77.5f;
    *w = (i == k) ? Ws : Wn;
    *x = (i < k) ? i * Wn
         : (i == k) ? k * Wn : k * Wn + Ws + (i - k - 1) * Wn;
}
static void mode_panel_rect(int i, float *x, float *w) {
    float s = ms_sel_f;
    float x0, w0, x1, w1;
    int k0, k1;
    float fr;
    if (s < 0.0f) s = 0.0f;
    if (s > 4.0f) s = 4.0f;
    k0 = (int)s; fr = s - (float)k0;
    k1 = k0 + 1; if (k1 > 4) k1 = 4;
    panel_rect_int(i, k0, &x0, &w0);
    panel_rect_int(i, k1, &x1, &w1);
    *x = x0 + (x1 - x0) * fr;
    *w = w0 + (w1 - w0) * fr;
}
static float modo_x(int seq, int count) {
    return 0.1f - (count - 1) * 0.9f + seq * 1.8f;
}
static void tcen(float cx, float y, uint32_t c, const char *s) {
    ui_text(cx - (float)strlen(s) * 6.0f, y, c, s);
}
static void tright(float xr, float y, uint32_t c, const char *s) {
    ui_text(xr - (float)strlen(s) * 12.0f, y, c, s);
}
static void tbold(float x, float y, uint32_t c, const char *s) {
    ui_text(x - 1.0f, y, c, s); ui_text(x + 1.0f, y, c, s);
    ui_text(x, y - 1.0f, c, s); ui_text(x, y + 1.0f, c, s);
    ui_text(x, y, c, s);
}
static void tcenb(float cx, float y, uint32_t c, const char *s) {
    tbold(cx - (float)strlen(s) * 6.0f, y, c, s);
}
/* titulo centrado (BUILD 76: la fuente escalada se veia bugueada en
   Flycast - glifos solapados; vuelve a tamano normal en negrita.
   El parametro scale se ignora y se conserva la firma) */
static void tbig(float cx, float y, uint32_t c, const char *s, float scale) {
    (void)scale;
    tcenb(cx, y, c, s);
}
/* panel con esquinas recortadas (bgcut = color del fondo detras) */
static void rrect(float x, float y, float w, float h,
                  uint32_t fill, uint32_t bor, uint32_t bgcut) {
    ui_panel(x, y, w, h, fill, bor);
    if (bgcut) {
        float k = 5.0f;
        ui_quad(x, y, x + k, y + k, bgcut);
        ui_quad(x + w - k, y, x + w, y + k, bgcut);
        ui_quad(x, y + h - k, x + k, y + h, bgcut);
        ui_quad(x + w - k, y + h - k, x + w, y + h, bgcut);
    }
}
/* parte un apodo en dos lineas por el espacio central */
static void nick2(const char *t, char *a, char *b) {
    int n = (int)strlen(t), mid = n / 2, best = -1, bd = 1000;
    for (int i = 1; i < n; i++) {
        if (t[i] != ' ') continue;
        int d = i - mid; if (d < 0) d = -d;
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0) { snprintf(a, 32, "%s", t); b[0] = 0; }
    else {
        snprintf(a, 32, "%.*s", best, t);
        snprintf(b, 32, "%s", t + best + 1);
    }
}
static int vest_ch_move(int cur, int delta, int myslot) {
    int step = ((delta % 8) + 8) % 8, c = cur;
    for (int k = 0; k < 8; k++) {
        c = (c + step) % 8;
        if (!ch_taken_by_other(c, myslot)) return c;
    }
    return cur;
}

/* barra superior comun de las 3 pantallas (BUILD 67) */
static void top_bar(int active, const char *title) {
    /* BUILD 69: solo existen 3 pantallas (lobby, vestidor, modo); los
       iconos de tienda/correo/ajustes y las pildoras de monedas/corona
       se quitaron porque no hay tales sistemas en el juego */
    const uint32_t bar = 0xff1d0b1fu;
    ui_quad(0, 0, 640, 42, bar);
    ui_quad(0, 42, 640, 45, 0xffffc213);
    ui_text(14, 9, 0xffffffff, title);
    for (int i = 0; i < 4; i++) {
        float x = 262.0f + i * 40.0f, y = 6.0f, cx = x + 18.0f, cy = 21.0f;
        uint32_t fill = (i == active) ? 0xffe31266u : 0xff2496d8u;
        uint32_t ic = 0xffffffffu;
        rrect(x, y, 36, 30, fill, 0xffffffffu, bar);
        switch (i) {
        case 0: /* play (lobby) */
            ui_tri(cx - 6, cy - 8, cx - 6, cy + 8, cx + 9, cy, ic); break;
        case 1: /* perchero (vestidor) */
            ui_line(cx - 11, cy + 7, cx, cy - 4, 2.5f, ic);
            ui_line(cx, cy - 4, cx + 11, cy + 7, 2.5f, ic);
            ui_line(cx - 11, cy + 7, cx + 11, cy + 7, 2.5f, ic);
            ui_line(cx, cy - 4, cx, cy - 9, 2.5f, ic);
            ui_line(cx, cy - 9, cx + 5, cy - 9, 2.5f, ic);
            break;
        case 2: /* trofeo (modo de juego) */
            ui_quad4(cx - 8, cy - 9, cx + 8, cy - 9,
                     cx - 6, cy + 3, cx + 6, cy + 3, ic);
            ui_line(cx - 8, cy - 8, cx - 12, cy - 4, 2.0f, ic);
            ui_line(cx - 12, cy - 4, cx - 7, cy - 1, 2.0f, ic);
            ui_line(cx + 8, cy - 8, cx + 12, cy - 4, 2.0f, ic);
            ui_line(cx + 12, cy - 4, cx + 7, cy - 1, 2.0f, ic);
            ui_quad(cx - 2, cy + 3, cx + 2, cy + 7, ic);
            ui_quad(cx - 6, cy + 7, cx + 6, cy + 10, ic);
            break;
        case 3: /* engrane (ajustes, BUILD 75) */
            ui_quad(cx - 2, cy - 12, cx + 2, cy + 12, ic);
            ui_quad(cx - 12, cy - 2, cx + 12, cy + 2, ic);
            ui_disc(cx, cy, 8.0f, ic);
            ui_disc(cx, cy, 3.5f, fill);
            break;
        }
    }
}

/* props 3D de los menus (BUILD 67): podios de colores por slot y el
   gong-sol con su martillo de la pantalla de modo */
static Node pod_nodes[3];
static Part pod_parts[3];
static Node gong_node[1];
static Part gong_parts[16];
static int gong_nparts = 0;
static Node timer_node[1];
static Part timer_parts[4];
static int timer_nparts = 0;
static Node heart_node[1];
static Part heart_parts[3];
static int heart_nparts = 0;
static Node belt_node[1];
static Part belt_parts[5];
static int belt_nparts = 0;
static Node inf_node[1];
static Part inf_parts[24];
static int inf_nparts = 0;
static void build_menu_props(void) {
    static const float prof[][2] = {
        { 0.0f, 0.0f }, { 1.02f, 0.0f }, { 1.02f, 0.12f }, { 0.86f, 0.24f },
        { 0.86f, 0.42f }, { 1.0f, 0.52f }, { 1.0f, 0.58f }, { 0.0f, 0.58f }
    };
    for (int s = 0; s < 3; s++) {
        Mesh *pm = mesh_new();
        mesh_lathe(pm, prof, 8, 16, SLOT_COL[s] & 0xffffffu);
        rig_init(&pod_nodes[s], -1, v3((s - 1) * 1.85f, 0, 0));
        pod_parts[s].mesh = pm; pod_parts[s].node = s;
        pod_parts[s].tint = 0xffffff;
        mat4_ident(&pod_parts[s].local);
        rig_update(&pod_nodes[s], 1);
    }
    {
        static const float gprof[][2] = {
            { 0.0f, 0.0f }, { 1.28f, 0.0f }, { 1.38f, 0.10f },
            { 1.18f, 0.20f }, { 0.6f, 0.28f }, { 0.0f, 0.30f }
        };
        Mesh *gm = mesh_new();
        mesh_lathe(gm, gprof, 6, 20, 0xd88f26);
        Mesh *boss = mesh_new();
        mesh_uv_sphere(boss, 0.34f, 10, 7, 0xb84a12);
        Mesh *spk[2];
        spk[0] = mesh_new(); mesh_taper(spk[0], 0.02f, 0.20f, 0.62f, 8,
                                        0xe31266, 0xe31266, 0);
        spk[1] = mesh_new(); mesh_taper(spk[1], 0.02f, 0.20f, 0.62f, 8,
                                        0xff7417, 0xff7417, 0);
        Mesh *hdl = mesh_new(); mesh_box(hdl, 0.09f, 1.15f, 0.09f, 0x7a4a22);
        Mesh *head = mesh_new(); mesh_uv_sphere(head, 0.26f, 9, 7, 0x9a6a35);
        rig_init(&gong_node[0], -1, v3(-0.7f, 2.15f, -3.2f));
        Part *p = &gong_parts[gong_nparts++];
        p->mesh = gm; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, -0.15f),
                     v3((float)M_PI * 0.5f, 0, 0), v3(1, 1, 1));
        p = &gong_parts[gong_nparts++];
        p->mesh = boss; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, 0.22f), v3(0, 0, 0),
                     v3(1, 1, 0.55f));
        for (int k = 0; k < 12; k++) {
            float a = (float)k * (float)M_PI / 6.0f;
            p = &gong_parts[gong_nparts++];
            p->mesh = spk[k & 1]; p->node = 0; p->tint = 0xffffff;
            mat4_compose(&p->local,
                         v3(cosf(a) * 1.30f, sinf(a) * 1.30f, -0.05f),
                         v3(0, 0, a + (float)M_PI * 0.5f), v3(1, 1, 1));
        }
        p = &gong_parts[gong_nparts++];
        p->mesh = hdl; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(1.55f, 0.95f, 0.25f),
                     v3(0, 0, -0.7f), v3(1, 1, 1));
        p = &gong_parts[gong_nparts++];
        p->mesh = head; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(1.95f, 1.42f, 0.25f), v3(0, 0, 0),
                     v3(1, 1, 1));
        rig_update(gong_node, 1);
    }
    /* cronometro de CONTRARRELOJ: disco dorado + caratula + perilla */
    {
        static const float tprof[][2] = {
            { 0.0f, 0.0f }, { 1.05f, 0.0f }, { 1.15f, 0.08f },
            { 1.0f, 0.16f }, { 0.0f, 0.18f }
        };
        Mesh *tm = mesh_new(); mesh_lathe(tm, tprof, 5, 20, 0xd88f26);
        Mesh *face = mesh_new(); mesh_disc(face, 0.88f, 0xf6ead0);
        Mesh *stem = mesh_new(); mesh_box(stem, 0.18f, 0.32f, 0.18f, 0xd8202f);
        Mesh *knob = mesh_new(); mesh_uv_sphere(knob, 0.17f, 8, 6, 0xd8202f);
        rig_init(&timer_node[0], -1, v3(-0.7f, 2.45f, -3.2f));
        Part *p = &timer_parts[timer_nparts++];
        p->mesh = tm; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, -0.09f),
                     v3((float)M_PI * 0.5f, 0, 0), v3(1, 1, 1));
        p = &timer_parts[timer_nparts++];
        p->mesh = face; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, 0.10f),
                     v3((float)M_PI * 0.5f, 0, 0), v3(1, 1, 1));
        p = &timer_parts[timer_nparts++];
        p->mesh = stem; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 1.28f, 0), v3(0, 0, 0), v3(1, 1, 1));
        p = &timer_parts[timer_nparts++];
        p->mesh = knob; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 1.52f, 0), v3(0, 0, 0), v3(1, 1, 1));
        rig_update(timer_node, 1);
    }
    /* corazon de VIDAS: dos lobulos + cono hacia abajo */
    {
        Mesh *hm = mesh_new(); mesh_uv_sphere(hm, 0.58f, 10, 7, 0xe83a8c);
        Mesh *cone = mesh_new();
        mesh_taper(cone, 0.03f, 0.95f, 1.45f, 10, 0xe83a8c, 0xff8ac2, 1);
        rig_init(&heart_node[0], -1, v3(-0.7f, 2.5f, -3.2f));
        Part *p = &heart_parts[heart_nparts++];
        p->mesh = hm; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(-0.44f, 0.42f, 0), v3(0, 0, 0),
                     v3(1, 1, 1));
        p = &heart_parts[heart_nparts++];
        p->mesh = hm; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0.44f, 0.42f, 0), v3(0, 0, 0),
                     v3(1, 1, 1));
        p = &heart_parts[heart_nparts++];
        p->mesh = cone; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0.55f, 0), v3(0, 0, 0), v3(1, 1, 1));
        rig_update(heart_node, 1);
    }
    /* cinturon-medalla de CINTURON: correa + medallon central */
    {
        static const float bprof[][2] = {
            { 0.0f, 0.0f }, { 0.55f, 0.0f }, { 0.62f, 0.08f },
            { 0.5f, 0.16f }, { 0.0f, 0.18f }
        };
        Mesh *strap = mesh_new();
        mesh_box(strap, 2.3f, 0.42f, 0.10f, 0x8a5a12);
        Mesh *rim = mesh_new(); mesh_lathe(rim, bprof, 5, 18, 0xffc213);
        Mesh *cen = mesh_new(); mesh_uv_sphere(cen, 0.34f, 10, 7, 0xd8202f);
        Mesh *stud = mesh_new(); mesh_uv_sphere(stud, 0.14f, 8, 6, 0xffc213);
        rig_init(&belt_node[0], -1, v3(-0.7f, 2.55f, -3.05f));
        Part *p = &belt_parts[belt_nparts++];
        p->mesh = strap; p->node = 0; p->tint = 0xffffff;
        mat4_ident(&p->local);
        p = &belt_parts[belt_nparts++];
        p->mesh = rim; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, 0.08f),
                     v3((float)M_PI * 0.5f, 0, 0), v3(1, 1, 1));
        p = &belt_parts[belt_nparts++];
        p->mesh = cen; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0, 0, 0.24f), v3(0, 0, 0),
                     v3(1, 1, 0.5f));
        p = &belt_parts[belt_nparts++];
        p->mesh = stud; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(-0.95f, 0, 0.06f), v3(0, 0, 0),
                     v3(1, 1, 1));
        p = &belt_parts[belt_nparts++];
        p->mesh = stud; p->node = 0; p->tint = 0xffffff;
        mat4_compose(&p->local, v3(0.95f, 0, 0.06f), v3(0, 0, 0),
                     v3(1, 1, 1));
        rig_update(belt_node, 1);
    }
    /* infinito de TIEMPO INFINITO: dos aros de esferas alternas */
    {
        Mesh *im[2];
        im[0] = mesh_new(); mesh_uv_sphere(im[0], 0.21f, 8, 6, 0xe31266);
        im[1] = mesh_new(); mesh_uv_sphere(im[1], 0.21f, 8, 6, 0xffc213);
        rig_init(&inf_node[0], -1, v3(-0.7f, 2.5f, -3.2f));
        for (int ring = 0; ring < 2; ring++) {
            float ccx = -0.62f + ring * 1.24f;
            for (int k = 0; k < 12; k++) {
                float a = (float)k * (float)M_PI / 6.0f;
                Part *p = &inf_parts[inf_nparts++];
                p->mesh = im[(k + ring) & 1]; p->node = 0;
                p->tint = 0xffffff;
                mat4_compose(&p->local,
                             v3(ccx + cosf(a) * 0.62f, sinf(a) * 0.62f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
            }
        }
        rig_update(inf_node, 1);
    }
}

/* BUILD 78: una posicion es mala para caminar si cae sobre un hueco
   del mapa, una baldosa caida / en temblor / restaurandose, o hielo
   (se rompe al pisarlo). */
static int ai_bad_at(float x, float z) {
    int i = tiles_at(&tiles, x, z);
    if (i < 0) return 1;
    Tile *tl = &tiles.tiles[i];
    return tl->hole || tl->state != T_XI || tl->ice;
}

/* sondea en la direccion (dx,dz) a `dist` metros, con margen lateral
   de cuerpo (+-0.38 perpendicular): 1 si hay baldosa mala ahi */
static int ai_bad_dir(float x, float z, float dx, float dz, float dist) {
    float px = -dz, pz = dx;
    if (ai_bad_at(x + dx * dist, z + dz * dist)) return 1;
    if (ai_bad_at(x + dx * dist + px * 0.38f, z + dz * dist + pz * 0.38f)) return 1;
    if (ai_bad_at(x + dx * dist - px * 0.38f, z + dz * dist - pz * 0.38f)) return 1;
    return 0;
}

/* IA de la CPU: persigue al rival vivo mas cercano; salta y pega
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

    /* BUILD 78: la CPU intenta no caminar sobre baldosas vacias ni a
       punto de caer. Si esta parada sobre una mala (temblando, hielo
       recien agrietado...), huye a la baldosa sana mas cercana. Si
       no, prueba giros de hasta 180 grados sobre la direccion al
       rival y elige el que menos piso malo tenga delante (sondeos a
       0.8 / 1.45 / 2.1 m); si todas las salidas cercanas estan
       cortadas, frena en vez de entrar a un hueco. El dash arranca
       en esta direccion ya corregida (y no frenado). */
    float chx = mx, chz = mz;
    int cur_i = tiles_at(&tiles, S->x, S->z);
    int cur_bad = (cur_i < 0) || tiles.tiles[cur_i].hole ||
                  tiles.tiles[cur_i].state != T_XI || tiles.tiles[cur_i].ice;
    if (cur_bad && S->y < 0.5f) {
        int bi = tiles_nearest_safe(&tiles, S->x, S->z, 0, 0);
        if (bi >= 0) {
            float ex = tiles.tiles[bi].x - S->x, ez = tiles.tiles[bi].z - S->z;
            float el = sqrtf(ex * ex + ez * ez);
            if (el > 1e-3f) { chx = ex / el; chz = ez / el; }
        }
    } else {
        static const float TURN[10] = { 0.0f, 0.52f, -0.52f, 1.05f, -1.05f,
                                        1.57f, -1.57f, 2.27f, -2.27f, 3.14159f };
        float best_score = -1e9f;
        int best_near_bad = 0;
        for (int k = 0; k < 10; k++) {
            float ca = cosf(TURN[k]), sa = sinf(TURN[k]);
            float dx2 = mx * ca - mz * sa, dz2 = mx * sa + mz * ca;
            float penalty = 0.0f;
            int near_bad = 0;
            if (ai_bad_dir(S->x, S->z, dx2, dz2, 0.8f)) { penalty += 2.2f; near_bad = 1; }
            if (ai_bad_dir(S->x, S->z, dx2, dz2, 1.45f)) penalty += 1.3f;
            if (ai_bad_dir(S->x, S->z, dx2, dz2, 2.1f)) penalty += 0.7f;
            float score = (dx2 * mx + dz2 * mz) - penalty;
            if (score > best_score) {
                best_score = score; chx = dx2; chz = dz2; best_near_bad = near_bad;
            }
        }
        if (best_near_bad) { chx = 0; chz = 0; }   /* frenar: no entrar al hueco */
    }
    *ix = chx; *iz = chz;
    if (dist < 3.6f && S->dashCd <= 0 && (chx * chx + chz * chz) > 0.04f &&
        (rand() % 1000) < 1400.0f * dt)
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

static int ply_col2(int p) {   /* 2a columna de la tabla final (l() del orig) */
    if (gm_mode == GM_RONDAS) return plys[p].wins;
    if (gm_mode == GM_VIDAS) return plys[p].lives;
    return (int)plys[p].pts;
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
    if (atk >= 0) plys[atk].tumbados++;   /* BUILD 73: rival tumbado */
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

/* BUILD 78: posicion de generacion segura. Devuelve por ox/oz un
   punto sobre una baldosa presente e intacta (no hueco del mapa, no
   caida ni temblando, no hielo) lo mas cercana posible al punto
   preferido, y distinta de las ya asignadas a los jugadores
   0..upto-1. Asi nadie nace ni reaparece sobre una baldosa vacia
   aunque el punto fijo caiga en un hueco del mapa. */
static void spawn_pos(int upto, float px, float pz, float *ox, float *oz) {
    int taken[3];
    int nt = 0;
    for (int q = 0; q < upto && q < nply; q++) {
        int ti = tiles_at(&tiles, plys[q].sim.x, plys[q].sim.z);
        if (ti >= 0) taken[nt++] = ti;
    }
    int ti = tiles_at(&tiles, px, pz);
    int dup = 0;
    for (int q = 0; q < nt; q++)
        if (taken[q] == ti) dup = 1;
    if (ti < 0 || dup || tiles_safe_idx(&tiles, ti) != ti)
        ti = tiles_nearest_safe(&tiles, px, pz, taken, nt);
    if (ti >= 0) { *ox = tiles.tiles[ti].x; *oz = tiles.tiles[ti].z; }
    else { *ox = px; *oz = pz; }
}

static void sim_reset_spawn(Sim *s, int idx) {
    float ox, oz;
    spawn_pos(idx, GM_SPAWN[idx][0], GM_SPAWN[idx][1], &ox, &oz);
    sim_reset(s, ox, oz);
}

static void reset_round(Tiles *tiles) {
    /* BUILD 78: el ring vuelve ANTES de recolocar a los luchadores,
       para validar las generaciones contra el piso ya restaurado */
    tiles_reset(tiles);
    for (int p = 0; p < nply; p++) {
        Ply *P = &plys[p];
        sim_reset_spawn(&P->sim, p);
        P->sim.i = p;
        P->elim = 0; P->ko = 0; P->ko_t = 0; P->stretch = 0;
        P->lastHit = -1; P->lastHitT = 0; P->prev_caidas = 0;
        P->prev_dash_on = 0; P->prev_slam_on = 0;
    }
    match_elapsed = 0.0f; phase_down = 0; phase_next = 40.0f;
    banner_phase_t = 0.0f;   /* las cuerdas vuelven solas al subir (anim) */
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
        float ef = skel_t / 1.2f; if (ef > 1) ef = 1;
        R->pos.y = -2.0f + 2.0f * ef;   /* sale de la tumba con la lápida (BUILD 65) */
        R->rot = v3(0, 0, 0); R->scl = v3(1, 1, 1);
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

/* --- Power-ups (BUILD 64): jalapeño (velocidad) y silla de metal
   (sillazo muy fuerte; se suelta al recibir una embestida de dash).
   Caen del cielo con aviso pulsante como los meteoros, flotan
   girando sobre la arena y duran 30 s. Máximo 2 en el mapa. --- */
typedef struct {
    int active, type, state;   /* type 0=jalapeño 1=silla; state 1=aviso 2=caída 3=flotando */
    float x, z, t;
} Power;
static Power powers[2];
static Node pow_nodes[2];
static Node pow_warn_nodes[2];
static Part pow_parts[2][20];
static int pow_nparts[2];
static Part pow_warn_parts[1];
static Mesh *pow_pool[40];
static int pow_npool = 0;
static float power_spawn_t = 6.0f;

static int power_count(void) {
    int n = 0;
    for (int i = 0; i < 2; i++) if (powers[i].active) n++;
    return n;
}
static void power_reset(void) {
    for (int i = 0; i < 2; i++) {
        powers[i].active = 0; powers[i].t = 0;
        pow_nodes[i].pos = v3(0, -50, 0);
        pow_warn_nodes[i].scl = v3(0, 0, 0);
    }
    power_spawn_t = 6.0f;
}
/* la silla cae al suelo como power-up recogible (máx 2 en el mapa) */
static void power_drop_chair(int vic) {
    if (power_count() >= 2) return;
    for (int i = 0; i < 2; i++) if (!powers[i].active) {
        powers[i].active = 1; powers[i].type = 1; powers[i].state = 3;
        powers[i].x = plys[vic].sim.x; powers[i].z = plys[vic].sim.z;
        powers[i].t = 0;
        return;
    }
}
static void pp_sph(int type, float rad, float x, float y, float z, uint32_t rgb, V3 rot, V3 scl) {
    if (pow_nparts[type] >= 20 || pow_npool >= 40) return;
    Mesh *m = mesh_new();
    mesh_uv_sphere(m, rad, rad >= .12f ? 7 : 5, 5, rgb);
    pow_pool[pow_npool++] = m;
    Part *p = &pow_parts[type][pow_nparts[type]++];
    p->mesh = m; p->node = 0; p->tint = 0xffffff;
    mat4_compose(&p->local, v3(x, y, z), rot, scl);
}
static void pp_tub(int type, float x0, float y0, float z0, float x1, float y1, float z1,
                   float r0, float r1, uint32_t rgb) {
    if (pow_nparts[type] >= 20 || pow_npool >= 40) return;
    float p0[3] = { x0, y0, z0 }, p1[3] = { x1, y1, z1 };
    Mesh *m = mesh_new();
    mesh_seg_tube(m, p0, p1, r0, r1, 5, rgb);
    pow_pool[pow_npool++] = m;
    Part *p = &pow_parts[type][pow_nparts[type]++];
    p->mesh = m; p->node = 0; p->tint = 0xffffff;
    mat4_compose(&p->local, v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1));
}
static void powers_build(void) {
    /* jalapeño: cuerpo curvo de esferas verdes + tallo */
    pp_sph(0, .13f, 0, -.18f, 0, 0x27843a, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .155f, .03f, -.05f, .01f, 0x2f9e44, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .145f, .05f, .07f, .02f, 0x2f9e44, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .12f, .06f, .18f, .01f, 0x27843a, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .09f, .05f, .27f, -.02f, 0x2f9e44, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .06f, .03f, .34f, -.04f, 0x27843a, v3(0, 0, 0), v3(1, 1, 1));
    pp_sph(0, .05f, 0, -.28f, 0, 0x1e6b2a, v3(0, 0, 0), v3(.7f, 1.2f, .7f));
    pp_sph(0, .055f, -.01f, .41f, -.04f, 0x7a8f3a, v3(0, 0, .5f), v3(.6f, 1.5f, .6f));
    pp_sph(0, .07f, 0, .36f, -.03f, 0x2f7d34, v3(0, 0, 0), v3(1.1f, .5f, 1.1f));
    /* silla de metal plegable (la del suelo, centrada en el origen) */
    pp_sph(1, .18f, 0, .05f, 0, 0xaebec3, v3(-.08f, 0, 0), v3(1.2f, .22f, 1.1f));
    pp_sph(1, .19f, 0, .40f, -.09f, 0xbcc9cd, v3(.16f, 0, 0), v3(1.15f, 1.3f, .22f));
    pp_tub(1, -.13f, .02f, -.07f, -.13f, .34f, -.13f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, .13f, .02f, -.07f, .13f, .34f, -.13f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, -.13f, 0, .16f, -.13f, -.34f, .22f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, .13f, 0, .16f, .13f, -.34f, .22f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, -.13f, 0, -.08f, -.15f, -.32f, -.16f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, .13f, 0, -.08f, .15f, -.32f, -.16f, .022f, .022f, 0x9fb2b8);
    pp_tub(1, -.13f, -.24f, .20f, .13f, -.24f, .20f, .016f, .016f, 0x9fb2b8);
    /* disco de aviso al caer */
    {
        Mesh *dm = mesh_new();
        mesh_uv_sphere(dm, .5f, 8, 3, 0x241a26);
        pow_pool[pow_npool++] = dm;
        pow_warn_parts[0].mesh = dm; pow_warn_parts[0].node = 0;
        pow_warn_parts[0].tint = 0xffffff;
        mat4_compose(&pow_warn_parts[0].local, v3(0, 0, 0), v3(0, 0, 0),
                     v3(1.2f, .12f, 1.2f));
    }
    for (int i = 0; i < 2; i++) {
        rig_init(&pow_nodes[i], -1, v3(0, -50, 0));
        rig_init(&pow_warn_nodes[i], -1, v3(0, -50, 0));
        pow_warn_nodes[i].scl = v3(0, 0, 0);
    }
}
static void power_update(float dt) {
    if (mode != M_GAME || paused || round_over_t > 0.0f) return;
    /* quien sale de la arena pierde la silla; el jalapeño deja estela */
    for (int i = 0; i < nply; i++) {
        Ply *P = &plys[i];
        if (!P->elim && P->sim.out) P->sim.chair = 0;
        if (P->elim || P->ko || P->sim.out || P->sim.boostT <= 0) continue;
        if ((rand() & 1) == 0)
            fx_burst(P->sim.x, P->sim.y + 0.3f, P->sim.z, FX_BOOM, 2, rand() & 0xffff);
    }
    /* aparición: cada 7-13 s si hay menos de 2 (cae sobre baldosa viva) */
    power_spawn_t -= dt;
    if (power_spawn_t <= 0) {
        power_spawn_t = 7.0f + (rand() % 60) / 10.0f;
        if (power_count() < 2) {
            int pick = -1, tries = 0;
            do { pick = rand() % tiles.count; tries++; }
            while (tiles.tiles[pick].state != T_XI && tries < 40);
            if (tiles.tiles[pick].state == T_XI) {
                for (int i = 0; i < 2; i++) if (!powers[i].active) {
                    Tile *tl = &tiles.tiles[pick];
                    powers[i].active = 1;
                    powers[i].type = rand() & 1;
                    powers[i].state = 1; powers[i].t = 0;
                    powers[i].x = tl->x; powers[i].z = tl->z;
                    audio_sfx(A_TICK, 0, 0);
                    break;
                }
            }
        }
    }
    for (int i = 0; i < 2; i++) {
        Power *pw = &powers[i];
        Node *nd = &pow_nodes[i];
        Node *wn = &pow_warn_nodes[i];
        if (!pw->active) {
            nd->pos = v3(0, -50, 0);
            wn->scl = v3(0, 0, 0);
            continue;
        }
        pw->t += dt;
        nd->scl = v3(1, 1, 1);
        if (pw->state == 1) {           /* aviso pulsante en el suelo */
            float pulse = 1.15f + 0.18f * sinf(pw->t * 16.0f);
            wn->pos = v3(pw->x, 0.06f, pw->z);
            wn->rot = v3(0, pw->t * 2.0f, 0);
            wn->scl = v3(pulse, pulse, pulse);
            nd->pos = v3(pw->x, -50, pw->z);
            if (pw->t >= 0.8f) { pw->state = 2; pw->t = 0; }
        } else if (pw->state == 2) {    /* caída del cielo */
            float f = pw->t / 1.05f; if (f > 1.0f) f = 1.0f;
            float yy = 13.0f * (1.0f - f * f * f) + 1.05f;
            wn->scl = v3(1.2f, 1.2f, 1.2f);
            nd->pos = v3(pw->x, yy, pw->z);
            nd->rot = v3(pw->t * 3.0f, pw->t * 9.0f, 0);
            if (f >= 1.0f) {
                pw->state = 3; pw->t = 0;
                wn->scl = v3(0, 0, 0);
                fx_burst(pw->x, 0.4f, pw->z, FX_PUFF, 10, rand() & 0xffff);
                audio_sfx(A_LAND, 0, 0);
            }
        } else {                        /* flotando y girando (30 s) */
            float bob = sinf(pw->t * 2.6f + i * 1.7f) * 0.10f;
            nd->pos = v3(pw->x, 1.05f + bob, pw->z);
            nd->rot = v3(0, pw->t * 2.4f + i, 0);
            if (pw->t > 26.0f) {        /* parpadea antes de expirar */
                float bs = ((int)(pw->t * 7.0f) & 1) ? 1.0f : 0.35f;
                nd->scl = v3(bs, bs, bs);
            }
            /* recoger al colisionar */
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->ko || P->sim.out) continue;
                float dx = P->sim.x - pw->x, dz = P->sim.z - pw->z;
                if (dx * dx + dz * dz > 0.90f ||
                    fabsf(P->sim.y + 0.9f - 1.05f) > 1.25f)
                    continue;
                if (pw->type == 0) {
                    P->sim.boostT = 7.0f;
                    audio_sfx(A_JUMP, P->ch, 0);
                    /* llamarada al recogerlo (BUILD 65) */
                    fx_burst(P->sim.x, P->sim.y + 0.8f, P->sim.z, FX_BOOM, 18, rand() & 0xffff);
                    fx_splat(P->sim.x, P->sim.y + 0.4f, P->sim.z, 0.0f, 0.0f, 0xff8a29, 1.8f, rand() & 0xffff);
                } else {
                    if (P->sim.chair) continue;
                    P->sim.chair = 1;
                    audio_sfx(A_BELL, P->ch, 0);
                    fx_burst(P->sim.x, P->sim.y + 0.9f, P->sim.z, FX_STAR, 10, rand() & 0xffff);
                }
                fighter_poke(P->f, 3.0f);
                fx_burst(pw->x, 1.1f, pw->z, FX_PUFF, 10, rand() & 0xffff);
                pw->active = 0;
                nd->pos = v3(0, -50, 0);
                break;
            }
            if (pw->active && pw->t >= 30.0f) {
                fx_burst(pw->x, 1.0f, pw->z, FX_PUFF, 12, rand() & 0xffff);
                pw->active = 0;
                nd->pos = v3(0, -50, 0);
            }
        }
    }
    rig_update(&pow_nodes[0], 1);
    rig_update(&pow_nodes[1], 1);
    rig_update(&pow_warn_nodes[0], 1);
    rig_update(&pow_warn_nodes[1], 1);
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
        /* estela de fuego mientras cae (BUILD 65) */
        fx_burst(met_node[0].pos.x, met_node[0].pos.y + 0.25f, met_node[0].pos.z,
                 FX_BOOM, 2, rand() & 0xffff);
        if ((rand() & 3) == 0)
            fx_splat(met_node[0].pos.x, met_node[0].pos.y + 0.3f, met_node[0].pos.z,
                     0.0f, 0.0f, 0xff8a29, 0.9f, rand() & 0xffff);
        if (met_t >= 0.38f) {
            audio_sfx(A_BOOM, 0, 0);
            fx_burst(met_x, 0.5f, met_z, FX_BOOM, 44, rand() & 0xffff);
            fx_burst(met_x, 0.9f, met_z, FX_STAR, 12, rand() & 0xffff);
            fx_splat(met_x, 0.7f, met_z, 0.6f, 0.8f, 0xff7a18, 2.2f, 11);
            fx_splat(met_x, 0.4f, met_z, -0.3f, 0.5f, 0xffd8202f, 1.6f, 23);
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
    /* sombra COMPLETA (BUILD 68): el corte LOD por radio dejaba la
       sombra incompleta (sin orejas/pompones) y se veia mal */
    int ns = 0;
    for (int i = 0; i < f->nparts; i++) {
        Mesh *m = f->parts[i].mesh;
        if (!m) continue;
        sh_parts[ns] = f->parts[i];
        sh_parts[ns].tint = 0x000000;
        ns++;
    }
    Node *R = &sh_nodes[N_ROOT];
    float sxz = R->scl.x * 1.05f;
    R->scl.x = sxz; R->scl.z *= 1.05f; R->scl.y = sxz * 0.03f;
    R->pos.x = x; R->pos.z = z; R->pos.y = 0.05f;
    rig_update(sh_nodes, F_NODE_COUNT);
    r_draw_parts(sh_nodes, sh_parts, ns);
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

/* BUILD 74: la pantalla de carga termina y empieza la lucha (campana) */
static void begin_match(void) {
    float pyaw = 0.7f + sinf(load_t * 0.35f) * 0.18f;
    for (int p = 0; p < nply; p++) plys[p].sim.yaw = pyaw;
    mode = M_GAME;
    audio_sfx(A_BELL, 0, 0);
}

/* BUILD 73: al terminar el momento campeon (banner_t >= 3 en GAME) se
   pasa a M_PODIUM: el ring vuelve entero y todos los luchadores se
   recolocan para la foto final (ganador al frente festejando, los
   demas cansados atras; la posesion/animacion va en el update). */
static void setup_podium(void) {
    tiles_reset(&tiles);
    arena_set_rope_drop(&arena, 0.0f);
    rope_drop_anim = 0.0f;
    sim_ropes_on = 1;
    met_state = 0; wind_state = 0; wind_vx = wind_vz = 0.0f;
    sim_wind_vx = sim_wind_vz = 0.0f;
    power_reset();
    belt_on = 0; belt_holder = -1;
    for (int p = 0; p < nply; p++) {
        Ply *P = &plys[p];
        P->elim = 0; P->ko = 0; P->ko_t = 0; P->stretch = 0;
        P->sim.out = 0; P->sim.active = 1;
        P->sim.x = 0; P->sim.y = 0; P->sim.z = 0;
        P->sim.vx = P->sim.vy = P->sim.vz = 0;
        P->sim.stun = 0; P->sim.dashT = 0; P->sim.slam = 0;
        P->prev_dash_on = 0; P->prev_slam_on = 0;
        pod_order[p] = p;
    }
    /* orden de la tabla: ganador primero; luego 2a columna y tumbados */
    for (int i = 0; i < nply; i++)
        for (int j = i + 1; j < nply; j++) {
            int a = pod_order[i], b = pod_order[j], swap = 0;
            if (a != winner && b == winner) swap = 1;
            else if ((a == winner) == (b == winner)) {
                if (ply_col2(b) > ply_col2(a)) swap = 1;
                else if (ply_col2(b) == ply_col2(a) &&
                         plys[b].tumbados > plys[a].tumbados) swap = 1;
            }
            if (swap) { pod_order[i] = b; pod_order[j] = a; }
        }
    podium_sel = 0;
    podium_conf_t = 0.0f;
    paused = 0; pause_help = 0;
    banner_t = 0.0f;
    mode = M_PODIUM;
}

static void start_game(int vs_ai) {
    nply = 0;
    winner = -1;
    banner_t = 0;
    acc = 0.0f;
    match_elapsed = 0.0f; phase_down = 0; phase_next = 40.0f;
    banner_phase_t = 0.0f; rope_drop_anim = 0.0f;
    arena_set_rope_drop(&arena, 0.0f);
    sim_ropes_on = 1;
    cur_map = rand() % 7;   /* el mapa se elige al azar (los 7 mapas) */
    arena_set_map(&arena, cur_map);
    tiles_set_map(&tiles, cur_map);
    skel_state = 0; skel_t = 0.0f; skel_next = 10.0f; skel_cd = 0.0f;
    met_state = 0; met_t = 0.0f; met_next = 6.0f;
    wind_state = 0; wind_t = 0.0f; wind_next = 7.0f;
    wind_vx = wind_vz = 0.0f; sim_wind_vx = sim_wind_vz = 0.0f;
    power_reset();
    if (vs_ai) {
        /* BUILD 72: VS AI = 1 humano (el titular) + 1 CPU, duelo 1v1
           (minimo 2 luchadores). La CPU usa el personaje/skin del
           primer slot reclamado que no sea el titular; si no hay
           ninguno, sortea un personaje libre en un slot sin reclamar. */
        Ply *P = &plys[nply++];
        memset(P, 0, sizeof(Ply));
        P->slot = starter_slot;
        P->ch = slots[starter_slot].ch;
        P->ctrl = starter_ctrl;
        P->f = &fs[P->ch];
        sim_reset_spawn(&P->sim, nply - 1);
        P->sim.i = nply - 1;
        int cs = -1;
        for (int s = 0; s < 3; s++)
            if (s != starter_slot && slots[s].claimed >= 0) { cs = s; break; }
        if (cs < 0)
            for (int s = 0; s < 3; s++)
                if (s != starter_slot) { cs = s; break; }
        P = &plys[nply++];
        memset(P, 0, sizeof(Ply));
        P->slot = cs;
        P->ch = slots[cs].ch;
        P->ctrl = -1;   /* CPU */
        if (slots[cs].claimed < 0) {
            int ok = 0;
            for (int tries = 0; tries < 12 && !ok; tries++) {
                P->ch = rand() % 8;
                ok = !ch_dup(P->ch, nply - 1);
            }
            if (!ok) {
                for (P->ch = 0; P->ch < 8; P->ch++)
                    if (!ch_dup(P->ch, nply - 1)) break;
            }
            slots[cs].ch = P->ch;
            slots[cs].skin = rand() % 11;
            fighter_build_ext(&fs[P->ch], P->ch, slots[cs].skin);
        }
        P->f = &fs[P->ch];
        sim_reset_spawn(&P->sim, nply - 1);
        P->sim.i = nply - 1;
    } else {
        for (int s = 0; s < 3; s++) {
            if (slots[s].claimed < 0) continue;
            Ply *P = &plys[nply++];
            memset(P, 0, sizeof(Ply));
            P->slot = s;
            P->ch = slots[s].ch;
            P->ctrl = slots[s].claimed;
            /* BUILD 71: jamas dos humanos con el mismo mando (se moverian
               sincronizados); el duplicado queda como CPU */
            for (int q = 0; q < nply - 1; q++)
                if (P->ctrl >= 0 && plys[q].ctrl == P->ctrl) P->ctrl = -1;
            P->f = &fs[P->ch];
            sim_reset_spawn(&P->sim, nply - 1);
            P->sim.i = nply - 1;
        }
        /* BUILD 72: minimo 2 luchadores en OP. Con 2+ humanos no entra
           ninguna CPU (dos humanos y nada mas; el tercero solo entra si
           un tercer mando reclamo su slot); con 1 solo humano se
           rellena 1 CPU con personaje libre de un slot sin reclamar. */
        if (nply == 1) {
            for (int s = 0; s < 3; s++) {
                if (slots[s].claimed >= 0) continue;
                Ply *P = &plys[nply++];
                memset(P, 0, sizeof(Ply));
                P->slot = s;
                P->ch = slots[s].ch;
                P->ctrl = -1;   /* CPU de relleno */
                int ok = 0;
                for (int tries = 0; tries < 12 && !ok; tries++) {
                    P->ch = rand() % 8;
                    ok = !ch_dup(P->ch, nply - 1);
                }
                if (!ok) {
                    for (P->ch = 0; P->ch < 8; P->ch++)
                        if (!ch_dup(P->ch, nply - 1)) break;
                }
                slots[s].ch = P->ch;
                slots[s].skin = rand() % 11;
                fighter_build_ext(&fs[P->ch], P->ch, slots[s].skin);
                P->f = &fs[P->ch];
                sim_reset_spawn(&P->sim, nply - 1);
                P->sim.i = nply - 1;
                break;
            }
        }
    }
    /* estado de partida segun el modo elegido (F9) */
    {
        int goal = gm_goal();
        match_clock = (gm_mode == GM_TIEMPO) ? (float)goal * 60.0f : 0.0f;
        golden_point = 0;
        paused = 0;
        pause_help = 0;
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
            plys[p].tumbados = 0; plys[p].topes = 0;
            plys[p].planchas = 0; plys[p].golpes = 0;
            plys[p].prev_dash_on = 0; plys[p].prev_slam_on = 0;
        }
    }
    /* BUILD 74: primero la pantalla de carga del escenario */
    load_t = 0.0f;
    mode = M_LOADING;
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;

    int finished = 0;
    uint64_t last_ms = timer_ms_gettime64();
    uint64_t fps_t0 = last_ms;
    int fps_frames = 0, fps_show = 0;
    char line[112];
    uint32_t prev_btn[3] = { 0, 0, 0 };
    static int analog_x[3] = { 128, 128, 128 };
    static int analog_y[3] = { 128, 128, 128 };

    SifInitRpc(0);
    StartTimerSystemTime();
    srand((unsigned)(timer_ms_gettime64() & 0xffffffu) ^ 0x9e3779b9u);
    FILE *logf = fopen("host:ps2log.txt", "w");
    if (logf) { fputs("sif ok", logf); fputc(10, logf); fflush(logf); }
    {
        int _r = SifLoadModule("rom0:SIO2MAN", 0, NULL);
        if (logf) { fprintf(logf, "sio2man ret=%d", _r); fputc(10, logf); fflush(logf); }
        _r = SifLoadModule("rom0:PADMAN", 0, NULL);
        if (logf) { fprintf(logf, "padman ret=%d", _r); fputc(10, logf); fflush(logf); }
    }
    padInit(0);
    if (logf) { fputs("padInit ok", logf); fputc(10, logf); fflush(logf); }
    static char padBuf0[256] __attribute__((aligned(64)));
    static char padBuf1[256] __attribute__((aligned(64)));
    static char padBuf2[256] __attribute__((aligned(64)));
    padPortOpen(0, 0, padBuf0);
    padPortOpen(1, 0, padBuf1);
    padPortOpen(0, 1, padBuf2);
    if (logf) { fprintf(logf, "before r_init\n"); fflush(logf); }
    r_init();
    if (logf) { fprintf(logf, "r_init ok\n"); fflush(logf); }
    font_init();
    if (logf) { fprintf(logf, "font_init ok\n"); fflush(logf); }
    audio_init();
    if (logf) { fprintf(logf, "audio_init ok\n"); fflush(logf); }
    fx_init();
    if (logf) { fprintf(logf, "fx_init ok\n"); fflush(logf); }
    ui_init();
    if (logf) { fprintf(logf, "ui_init ok\n"); fflush(logf); }
    audio_music(1, 98.0f);          /* el tema del juego (QE del original) */
    sim_hit_hook = hit_hook;

    if (logf) { fprintf(logf, "before arena_build\n"); fflush(logf); }
    arena_build(&arena);
    if (logf) { fprintf(logf, "arena_build ok nparts=%d\n", arena.nparts); fflush(logf); }
    sim_rope_hook = rope_hook;

    if (logf) { fprintf(logf, "before tiles_build\n"); fflush(logf); }
    tiles_build(&tiles);
    if (logf) { fprintf(logf, "tiles_build ok count=%d\n", tiles.count); fflush(logf); }

    if (logf) { fprintf(logf, "before fighter_build\n"); fflush(logf); }
    for (int i = 0; i < 8; i++) fighter_build(&fs[i], i);
    if (logf) { fprintf(logf, "fighter_build ok\n"); fflush(logf); }
    if (logf) { fprintf(logf, "before powers_build\n"); fflush(logf); }
    powers_build();
    if (logf) { fprintf(logf, "powers_build ok\n"); fflush(logf); }
    build_menu_props();
    if (logf) { fprintf(logf, "build_menu_props ok\n"); fflush(logf); }
    /* esqueleto del mapa dia de muertos (malla calavera de la Catrina)
       + su lapida emergente */
    if (logf) { fprintf(logf, "before skel fighter_build_ext\n"); fflush(logf); }
    fighter_build_ext(&skel_f, 3, 0);
    if (logf) { fprintf(logf, "skel ok\n"); fflush(logf); }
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
    float cam_rad_cur = 13.5f;   /* radio suave de camara (BUILD 76) */
    V3 cam_look = v3(0, 0.75f, 0);

    const float FIXED_DT = 1.0f / 60.0f;
    int caras = 0;
    int cpu_ms = 0;
    float water_t = 0.0f;   /* reloj de la animacion del agua */

    if (logf) { fprintf(logf, "enter loop\n"); fflush(logf); }
    while (!finished) {
        audio_frame();
        uint64_t now = timer_ms_gettime64();
        float frame_dt = (now - last_ms) / 1000.0f;
        last_ms = now;
        if (frame_dt > 0.1f) frame_dt = 0.1f;
        if (frame_dt <= 0.0f) frame_dt = FIXED_DT;
        water_t += frame_dt;
        float sway = sinf(water_t * 0.45f) * 0.16f;

        /* --- input de los 3 mandos --- */
        int in_jump[3] = { 0, 0, 0 }, in_dash[3] = { 0, 0, 0 };
        int in_punch[3] = { 0, 0, 0 };
        static float in_ix[3] = { 0, 0, 0 }, in_iz[3] = { 0, 0, 0 };   /* persistentes: la IA mantiene rumbo entre ticks */
        for (int c = 0; c < 3; c++) {
            static const int PP[3] = { 0, 1, 0 };
            static const int SS[3] = { 0, 0, 1 };
            int port = PP[c], slot = SS[c];
            struct padButtonStatus ps;
            int pad_ok = 0;
            uint32_t btn = 0;
            if (padGetState(port, slot) == PAD_STATE_STABLE) {
                if (padRead(port, slot, &ps) == 1) { pad_ok = 1; btn = ~ps.btns & 0xffff; }
            }
            ctrls[c].connected = pad_ok;
            if (pad_ok) { analog_x[c] = ps.ljoy_h; analog_y[c] = ps.ljoy_v; }
            /* el stick analogico tambien mueve los menus */
            uint32_t sbtn = btn;
            if (pad_ok) {
                int jx = (int)ps.ljoy_h - 128;
                int jy = (int)ps.ljoy_v - 128;
                if (jx > 40) sbtn |= PAD_RIGHT;
                else if (jx < -40) sbtn |= PAD_LEFT;
                if (jy > 40) sbtn |= PAD_DOWN;
                else if (jy < -40) sbtn |= PAD_UP;
            }
            uint32_t press = sbtn & ~prev_btn[c];

            if (mode == M_LOBBY) {
                if (!ctrls[c].connected) {
                    for (int i = 0; i < 3; i++)
                        if (slots[i].claimed == c) slots[i].claimed = -1;
                    prev_btn[c] = sbtn;
                    continue;
                }
                if (press & PAD_UP)
                    { ctrls[c].cur = (ctrls[c].cur + 2) % 3; audio_sfx(A_TICK, 0, 0); }
                if (press & PAD_DOWN)
                    { ctrls[c].cur = (ctrls[c].cur + 1) % 3; audio_sfx(A_TICK, 0, 0); }
                if (press & (PAD_LEFT | PAD_RIGHT)) {
                    /* IZQ/DER: cambiar el luchador del slot bajo el cursor
                       (si es tuyo o esta libre); el podio se actualiza */
                    int dir = (press & PAD_RIGHT) ? 1 : -1;
                    int sc = ctrls[c].cur;
                    if (slots[sc].claimed == -1 ||
                        slots[sc].claimed == c) {
                        slots[sc].ch = vest_ch_move(slots[sc].ch, dir, sc);
                        if (slots[sc].claimed == c)
                            fighter_build_ext(&fs[slots[sc].ch],
                                              slots[sc].ch, slots[sc].skin);
                        audio_sfx(A_TICK, 0, 0);
                    }
                }
                if (press & PAD_CROSS) {
                    int s = ctrls[c].cur;
                    if (slots[s].claimed == c || slots[s].claimed == -1) {
                        /* un mando = un jugador (BUILD 71): si ya tenia
                           otro slot, lo suelta al reclamar este */
                        int prev = slot_of(c);
                        if (prev >= 0 && prev != s) slots[prev].claimed = -1;
                        slots[s].claimed = c;
                        editor_ctrl = c;
                        editor_slot = s;
                        vest_tab = 0;
                        mode = M_CHARSEL;
                        audio_sfx(A_JOIN, s, 0);
                    }
                }
                if (press & PAD_CIRCLE) {
                    int s = ctrls[c].cur;
                    if (slots[s].claimed == c) slots[s].claimed = -1;
                }
                if (press & PAD_TRIANGLE) {
                    /* BUILD 75: Y abre los ajustes (icono de engrane) */
                    set_return = M_LOBBY;
                    set_sel = 0;
                    set_view = 0;
                    mode = M_SETTINGS;
                    audio_sfx(A_JOIN, 0, 0);
                }
                if (press & PAD_START) {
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
                        ms_sel_f = (float)gm_mode;
                        modo_camx = MODE_CAMX[gm_mode];
                        rival_stage = 0;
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
                    prev_btn[c] = sbtn;
                    continue;
                }
                int s = editor_slot;
                if (s < 0 || s > 2 || slots[s].claimed != c) { editor_ctrl = -1; editor_slot = -1; mode = M_LOBBY; prev_btn[c] = sbtn; continue; }
                /* rejilla por pestana: IZQ/DER +-1, ARR/ABA +-filas */
                int moved = 0;
                if (press & PAD_LEFT) moved = -1;
                if (press & PAD_RIGHT) moved = 1;
                if (press & PAD_UP) moved = (vest_tab == 0) ? -2 : -3;
                if (press & PAD_DOWN) moved = (vest_tab == 0) ? 2 : 3;
                if (moved) {
                    if (vest_tab == 0)
                        slots[s].ch = vest_ch_move(slots[s].ch, moved, s);
                    else if (vest_tab == 1)
                        slots[s].skin = (slots[s].skin + moved + 11) % 11;
                    else
                        slots[s].fest = (slots[s].fest + moved + 12) % 6;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & PAD_SQUARE) {
                    vest_tab = (vest_tab + 2) % 3;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & PAD_TRIANGLE) {
                    vest_tab = (vest_tab + 1) % 3;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & (PAD_CROSS | PAD_START)) {
                    fighter_build_ext(&fs[slots[s].ch], slots[s].ch, slots[s].skin);
                    ctrls[c].cur = s;
                    editor_ctrl = -1;
                    editor_slot = -1;
                    mode = M_LOBBY;
                } else if (press & PAD_CIRCLE) {
                    if (vest_tab > 0) {
                        vest_tab--;
                        audio_sfx(A_TICK, 0, 0);
                    } else {
                        fighter_build_ext(&fs[slots[s].ch], slots[s].ch, slots[s].skin);
                        ctrls[c].cur = s;
                        editor_ctrl = -1;
                        editor_slot = -1;
                        mode = M_LOBBY;
                    }
                }
            } else if (mode == M_MODESEL) {
                if (c != starter_ctrl || !ctrls[c].connected) {
                    prev_btn[c] = sbtn;
                    continue;
                }
                if (press & PAD_TRIANGLE) {
                    /* BUILD 75: ajustes sin perder el modo apuntado */
                    set_return = M_MODESEL;
                    set_sel = 0;
                    set_view = 0;
                    mode = M_SETTINGS;
                    audio_sfx(A_JOIN, 0, 0);
                } else if (rival_stage) {
                    /* paso 2 (BUILD 68): contra la maquina o contra amigos */
                    if (press & (PAD_LEFT | PAD_RIGHT)) {
                        rival_sel ^= 1;
                        audio_sfx(A_TICK, 0, 0);
                    }
                    if (press & PAD_CROSS || press & PAD_START) {
                        mode_vs_ai = (rival_sel == 0);
                        rival_stage = 0;
                        gm_mode = ms_row;
                        start_game(mode_vs_ai);
                    } else if (press & PAD_CIRCLE) {
                        rival_stage = 0;
                    }
                } else {
                    if (press & (PAD_LEFT | PAD_RIGHT)) {
                        ms_row = (ms_row + ((press & PAD_RIGHT) ? 1 : 4)) % 5;
                        audio_sfx(A_TICK, 0, 0);
                    }
                    if (press & (PAD_UP | PAD_DOWN)) {
                        int no = GM_NOPTS[ms_row];
                        if (no > 0) {
                            int dir = (press & PAD_DOWN) ? 1 : -1;
                            gm_opt[ms_row] = (gm_opt[ms_row] + dir + no) % no;
                            audio_sfx(A_TICK, 0, 0);
                        }
                    }
                    if (press & PAD_CROSS || press & PAD_START) {
                        rival_sel = mode_vs_ai ? 0 : 1;
                        rival_stage = 1;
                        audio_sfx(A_JOIN, 0, 0);
                    }
                    if (press & PAD_CIRCLE) mode = M_LOBBY;
                }
            } else if (mode == M_SETTINGS && ctrls[c].connected) {
                /* BUILD 75: ajustes - cualquier mando navega (0..4);
                   A/START activa; B vuelve a la pantalla anterior */
                if (press & (PAD_LEFT | PAD_UP)) {
                    set_sel = (set_sel + 4) % 5;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & (PAD_RIGHT | PAD_DOWN)) {
                    set_sel = (set_sel + 1) % 5;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & (PAD_CROSS | PAD_START)) {
                    if (set_sel == 0) {                  /* SONIDO */
                        audio_set_sfx(!audio_sfx_on());
                        if (audio_sfx_on()) audio_sfx(A_TICK, 0, 0);
                    } else if (set_sel == 1) {           /* MUSICA */
                        audio_music(audio_music_on() ? 0 : 1, 98.0f);
                        audio_sfx(A_TICK, 0, 0);
                    } else if (set_sel == 2) {           /* CONTROLES */
                        set_view = 0;
                        audio_sfx(A_TICK, 0, 0);
                    } else if (set_sel == 3) {           /* COMO SE JUEGA */
                        set_view = 1;
                        audio_sfx(A_TICK, 0, 0);
                    } else {                             /* VOLVER */
                        mode = set_return;
                    }
                } else if (press & PAD_CIRCLE) {
                    mode = set_return;
                }
                prev_btn[c] = sbtn;
            } else if (mode == M_PODIUM && ctrls[c].connected) {
                /* podio final (BUILD 73): cualquier mando elige; A/START
                   confirma (revancha / cambiar modo / cambiar luchador) */
                if (press & PAD_UP) {
                    podium_sel = (podium_sel + 2) % 3;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & PAD_DOWN) {
                    podium_sel = (podium_sel + 1) % 3;
                    audio_sfx(A_TICK, 0, 0);
                }
                if (press & (PAD_CROSS | PAD_START)) {
                    audio_sfx(A_JOIN, 0, 0);
                    if (podium_sel == 0) {
                        start_game(mode_vs_ai);       /* revancha */
                    } else if (podium_sel == 1) {     /* cambiar modo */
                        ms_row = gm_mode;
                        ms_sel_f = (float)gm_mode;
                        modo_camx = MODE_CAMX[gm_mode];
                        rival_stage = 0;
                        mode = M_MODESEL;
                    } else {                          /* cambiar luchador */
                        banner_t = 0;
                        mode = M_LOBBY;
                    }
                }
                prev_btn[c] = sbtn;
            } else if (mode == M_LOADING && ctrls[c].connected) {
                /* BUILD 74: A/START salta la carga (pasado 1 s); B vuelve
                   a rival/modo ("Cambiar modo" de la captura original) */
                if (load_t > 1.0f && (press & (PAD_CROSS | PAD_START))) {
                    begin_match();
                } else if (press & PAD_CIRCLE) {
                    ms_row = gm_mode;
                    ms_sel_f = (float)gm_mode;
                    modo_camx = MODE_CAMX[gm_mode];
                    rival_stage = 0;
                    mode = M_MODESEL;
                    /* el mismo pulso de B no debe rebotar en MODESEL */
                    prev_btn[0] = prev_btn[1] = prev_btn[2] = 0xFFFFFFFFu;
                }
                prev_btn[c] = sbtn;
            } else if (mode == M_GAME && ctrls[c].connected) {
                if (paused) {
                    /* menu de pausa (BUILD 73): titulo grande + 3 botones
                       (Seguir luchando / Como se juega / Salir al menu);
                       D-pad elige, A confirma; B/START reanuda directo. */
                    if (pause_help) {
                        if (press & (PAD_CROSS | PAD_CIRCLE | PAD_START)) {
                            pause_help = 0;
                            audio_sfx(A_TICK, 0, 0);
                        }
                    } else {
                        if (press & PAD_UP) {
                            pause_sel = (pause_sel + 2) % 3;
                            audio_sfx(A_TICK, 0, 0);
                        }
                        if (press & PAD_DOWN) {
                            pause_sel = (pause_sel + 1) % 3;
                            audio_sfx(A_TICK, 0, 0);
                        }
                        if (press & PAD_CROSS) {
                            if (pause_sel == 0) {
                                paused = 0;           /* Seguir luchando */
                            } else if (pause_sel == 1) {
                                pause_help = 1;       /* Como se juega */
                                audio_sfx(A_TICK, 0, 0);
                            } else {                  /* Salir al menu */
                                paused = 0;
                                pause_help = 0;
                                mode = M_LOBBY;
                                tiles_reset(&tiles);
                                banner_t = 0;
                            }
                        } else if (press & (PAD_CIRCLE | PAD_START)) {
                            paused = 0;
                        }
                    }
                    prev_btn[c] = sbtn;
                    continue;
                }
                /* START abre la pausa para CUALQUIER jugador conectado,
                   aunque este eliminado (B35), en todos los modos. */
                if ((press & PAD_START) && winner == -1) {
                    paused = 1;
                    pause_sel = 0;
                    pause_help = 0;
                    audio_sfx(A_TICK, 0, 0);
                    prev_btn[c] = sbtn;
                    continue;
                }
                for (int p = 0; p < nply; p++) {
                    if (plys[p].ctrl != c || plys[p].elim) continue;
                    in_ix[p] = in_iz[p] = 0.0f;   /* humano: parte de cero cada frame */
                    if ((btn & PAD_CROSS) && !(prev_btn[c] & PAD_CROSS)) {
                        in_jump[p] = 1;
                        audio_sfx(A_JUMP, plys[p].ch, 0);
                    }
                    if ((btn & PAD_CIRCLE) && !(prev_btn[c] & PAD_CIRCLE)) {
                        in_dash[p] = 1;
                        audio_sfx(A_DASH, plys[p].ch, 0);
                    }
                    if ((btn & PAD_SQUARE) && !(prev_btn[c] & PAD_SQUARE))
                        in_punch[p] = 1;   /* golpe X (BUILD 62) */
                    if (btn & PAD_LEFT)  in_ix[p] -= 1;
                    if (btn & PAD_RIGHT) in_ix[p] += 1;
                    if (btn & PAD_UP)    in_iz[p] -= 1;
                    if (btn & PAD_DOWN)  in_iz[p] += 1;
                    { int _jx = analog_x[c] - 128; int _jy = analog_y[c] - 128;
                      if (_jx > 40 || _jx < -40) in_ix[p] += _jx / 126.0f;
                      if (_jy > 40 || _jy < -40) in_iz[p] += _jy / 126.0f; }
                }
            }
            prev_btn[c] = sbtn;
        }

        /* --- actualizacion por modo --- */
        acc += frame_dt;
        float alive = 0;
        for (int p = 0; p < nply; p++)
            if (!plys[p].elim) alive += 1;

        if (mode == M_GAME) {
            int frozen = (paused || round_over_t > 0.0f || winner != -1);  /* B73 */
            if (!paused && winner == -1 && round_over_t <= 0.0f) {
                /* BUILD 77: la fase final (riendas abajo + baldosa cada
                   10 s) es SOLO del modo Rondas; en los demas modos las
                   cuerdas quedan arriba y no cae ninguna baldosa */
                if (gm_mode == GM_RONDAS) {
                    match_elapsed += frame_dt;
                    float rtarget = phase_down ? 1.0f : 0.0f;
                    rope_drop_anim += clampf(rtarget - rope_drop_anim,
                                             -frame_dt / 1.2f, frame_dt / 1.2f);
                    arena_set_rope_drop(&arena, rope_drop_anim);
                    sim_ropes_on = (cur_map != 1 && rope_drop_anim < 0.35f);
                    if (!phase_down && match_elapsed >= 30.0f) {
                        phase_down = 1;
                        phase_next = match_elapsed + 10.0f;
                        banner_phase_t = 2.6f;
                        audio_sfx(A_BELL, 0, 0);
                    }
                    if (phase_down && match_elapsed >= phase_next) {
                        int bi;
                        phase_next += 10.0f;
                        bi = tiles_phase_break(&tiles);
                        if (bi >= 0) {
                            fx_burst(tiles.tiles[bi].x, 0.3f,
                                     tiles.tiles[bi].z, FX_PUFF, 10,
                                     rand() & 0xffff);
                            audio_sfx(A_CRACK, 0, 0);
                        }
                    }
                    if (banner_phase_t > 0.0f) banner_phase_t -= frame_dt;
                } else {
                    sim_ropes_on = (cur_map != 1);
                }
            }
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
            ai_tick++;
            for (int p = 0; p < nply; p++)
                if (plys[p].ctrl < 0 && !plys[p].elim && !frozen) {
                    int j0 = in_jump[p], d0 = in_dash[p];
                    if ((ai_tick + p) % 3 == 0)   /* 20 Hz con dt x3 (BUILD 66) */
                        ai_input(&plys[p], frame_dt * 3.0f, &in_ix[p], &in_iz[p],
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
                if (P->sim.boostT > 0) { ix *= 1.45f; iz *= 1.45f; }  /* jalapeño (BUILD 64) */
                /* golpe X (BUILD 62): dispara el temporizador de la sim */
                if (in_punch[p] && P->sim.punchCd <= 0 && !P->sim.out &&
                    P->sim.stun <= 0 && P->sim.dashT <= 0 && !P->sim.slam &&
                    P->sim.flat <= 0) {
                    int kind = P->sim.chair ? 3 : (P->ch == 6) ? 1 : (P->ch == 7) ? 2 : 0;
                    P->sim.punchDur = kind == 3 ? 0.40f : kind == 1 ? 0.42f : kind == 2 ? 0.38f : 0.30f;
                    P->sim.punchT = P->sim.punchDur;
                    P->sim.punchCd = kind == 3 ? 0.60f : kind == 1 ? 0.62f : kind == 2 ? 0.68f : 0.50f;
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
                int kind = A->sim.chair ? 3 : (A->ch == 6) ? 1 : (A->ch == 7) ? 2 : 0;
                float range = kind == 3 ? 1.95f : kind == 1 ? 1.75f : kind == 2 ? 1.85f : 1.45f;
                float pw = kind == 3 ? 19.0f : kind == 1 ? 13.0f : kind == 2 ? 15.0f : 11.0f;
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
                    T->vy = kind == 3 ? 7.0f : kind == 2 ? 6.5f : kind == 1 ? 5.5f : 5.0f;
                    T->stun = kind == 3 ? 0.55f : kind == 2 ? 0.42f : kind == 1 ? 0.34f : 0.28f;
                    T->knock = kind == 3 ? 0.65f : kind == 2 ? 0.58f : kind == 1 ? 0.50f : 0.45f;
                    T->ioIv = 0.75f;
                    T->grounded = 0;
                    S->punchDone = 1;
                    sim_hit_hook(p, q, pw);
                    A->golpes++;                    /* BUILD 73: golpe X */
                    audio_sfx(A_HIT, A->ch, 0);
                    break;
                }
            }
            tiles_update(&tiles, frame_dt);
            arena_update(&arena, frame_dt);
            skel_update(frame_dt);
            lava_update(frame_dt);
            power_update(frame_dt);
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
                /* BUILD 73: contar embestidas/planchas lanzadas (flancos
                   de dashT/slam, como topes++/planchas++ del original) */
                if (P->sim.dashT > 0 && !P->prev_dash_on) P->topes++;
                P->prev_dash_on = P->sim.dashT > 0;
                if (P->sim.slam && !P->prev_slam_on) P->planchas++;
                P->prev_slam_on = P->sim.slam;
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
                if (!P->ko && !P->sim.out &&
                    (winner != -1 ||
                     (round_over_t > 0.0f && p == round_winner))) {
                    /* BUILD 73/76 (momento campeon / ronda ganada): el
                       ganador festeja con su festejo mirando a la camara;
                       solo en el momento campeon los demas quedan
                       cansados en su sitio (la sim esta congelada). */
                    if (p == winner || winner == -2 ||
                        (winner == -1 && p == round_winner))
                        fighter_party(P->f, frame_dt, slots[P->slot].fest,
                                      cam_yaw);
                    else
                        fighter_tired(P->f, frame_dt, cam_yaw);
                    P->f->nodes[N_ROOT].pos = v3(P->sim.x, 0.0f, P->sim.z);
                    rig_update(P->f->nodes, F_NODE_COUNT);
                } else {
                    fighter_animate(P->f, &P->sim, frame_dt);
                }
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
            if (winner != -1 && !paused) {
                /* BUILD 73: momento campeon ~3 s (titulo arriba sin tapar
                   al ganador, confeti) y luego el podio final */
                banner_t += frame_dt;
                if (banner_t > 0.2f && banner_t < 2.9f) {
                    fx_confetti();
                    fx_confetti();
                }
                if (banner_t >= 3.0f) setup_podium();
            }
        } else if (mode == M_LOADING) {
            /* BUILD 74: vista previa del escenario - los luchadores en
               formacion miran a la camara mientras "carga" el mapa */
            float pyaw = 0.7f + sinf(load_t * 0.35f) * 0.18f;
            load_t += frame_dt;
            arena_update(&arena, frame_dt);
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                fighter_menu(P->f, frame_dt, 0, pyaw);
                P->f->nodes[N_ROOT].pos = v3(P->sim.x, 0.0f, P->sim.z);
                rig_update(P->f->nodes, F_NODE_COUNT);
            }
            if (load_t >= LOAD_TIME) begin_match();
        } else if (mode == M_PODIUM) {
            /* BUILD 73: foto final sobre el anillo de la partida: el
               ganador al frente festejando; los demas atras, cansados. */
            arena_update(&arena, frame_dt);
            podium_conf_t -= frame_dt;
            if (podium_conf_t <= 0.0f) {
                podium_conf_t = 0.5f;
                fx_confetti();
            }
            {
                const float LX[3] = { -2.6f, 0.4f, 2.8f };
                const float LZ[3] = { -1.4f, -1.8f, -1.4f };
                int li = 0;
                int pod_taken[3];
                int pod_nt = 0;
                for (int p = 0; p < nply; p++) {
                    Ply *P = &plys[p];
                    int iswin = (p == winner || winner == -2);
                    float sx, sz;
                    if (winner >= 0 && iswin) { sx = -1.7f; sz = 2.7f; }
                    else if (winner == -2) {
                        const float TX[3] = { -2.2f, 0.4f, 2.6f };
                        sx = TX[p]; sz = 2.0f;
                    } else {
                        sx = LX[li]; sz = LZ[li]; li++;
                    }
                    {   /* BUILD 78: la foto nunca sobre un hueco;
                           si el sitio cae en baldosa vacia, a la
                           sana mas cercana (mapas normales intactos) */
                        int pti = tiles_at(&tiles, sx, sz);
                        int ptaken = 0;
                        for (int q = 0; q < pod_nt; q++)
                            if (pod_taken[q] == pti) ptaken = 1;
                        if (pti < 0 || ptaken || tiles_safe_idx(&tiles, pti) != pti) {
                            int si2 = tiles_nearest_safe(&tiles, sx, sz, pod_taken, pod_nt);
                            if (si2 >= 0) {
                                pti = si2;
                                sx = tiles.tiles[si2].x;
                                sz = tiles.tiles[si2].z;
                            }
                        }
                        if (pti >= 0 && pod_nt < 3) pod_taken[pod_nt++] = pti;
                    }
                    P->sim.x = sx; P->sim.z = sz; P->sim.y = 0.0f;
                    if (iswin)
                        fighter_party(P->f, frame_dt, slots[P->slot].fest,
                                      0.35f);
                    else
                        fighter_tired(P->f, frame_dt, 0.35f);
                    P->f->nodes[N_ROOT].pos = v3(sx, 0.0f, sz);
                    rig_update(P->f->nodes, F_NODE_COUNT);
                }
            }
        } else {
            if (cur_map != 0) {   /* fuera de la partida: lobby en mapa lucha */
                cur_map = 0;
                arena_set_map(&arena, 0);
                tiles_set_map(&tiles, 0);
            }
            tiles_reset(&tiles);
            arena_set_rope_drop(&arena, 0.0f);
            arena_update(&arena, frame_dt);

            ms_sel_f += ((float)ms_row - ms_sel_f) *
                        (1.0f - expf(-6.0f * frame_dt));
            if (fabsf((float)ms_row - ms_sel_f) < 0.002f)
                ms_sel_f = (float)ms_row;
            /* podios (BUILD 67): en el lobby los 3, en el vestidor solo
               el del slot editado bajo el preview */
            for (int s = 0; s < 3; s++) {
                int show = (mode == M_LOBBY) || mode == M_SETTINGS ||
                           (mode == M_CHARSEL && s == editor_slot);
                pod_nodes[s].scl = show ? v3(1, 1, 1) : v3(0, 0, 0);
                pod_nodes[s].pos = (mode == M_CHARSEL)
                    ? v3(0, 0, 0) : v3((s - 1) * 1.85f, 0, 0);
                rig_update(&pod_nodes[s], 1);
            }
            if (mode == M_LOBBY || mode == M_MODESEL || mode == M_SETTINGS) {
                int cnt = 0;
                for (int s = 0; s < 3; s++)
                    if (slots[s].claimed >= 0) cnt++;
                int seq = 0;
                for (int s = 0; s < 3; s++) {
                    if (slots[s].claimed < 0) continue;
                    Fighter *lf = &fs[slots[s].ch];
                    fighter_menu(lf, frame_dt, 0, sway);
                    if (mode == M_LOBBY || mode == M_SETTINGS)
                        lf->nodes[N_ROOT].pos = v3((s - 1) * 1.85f, 0.58f, 0);
                    else
                        lf->nodes[N_ROOT].pos =
                            v3(modo_x(seq++, cnt), 0, 0);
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
                        fighter_menu(&pv, frame_dt, 1, sway);
                    else
                        fighter_party(&pv, frame_dt, slots[s].fest, sway);
                    pv.nodes[N_ROOT].pos.y = 0.58f;
                    rig_update(pv.nodes, F_NODE_COUNT);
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
            if (winner >= 0) {
                /* BUILD 73: en el momento campeon la camara sigue al ganador */
                target = v3(plys[winner].sim.x * 0.7f, 0.75f,
                            plys[winner].sim.z * 0.7f);
            } else if (round_over_t > 0.0f && round_winner >= 0) {
                /* BUILD 76: al ganar la ronda, la camara se acerca a el */
                target = v3(plys[round_winner].sim.x * 0.8f, 0.75f,
                            plys[round_winner].sim.z * 0.8f);
            } else if (alive > 0) {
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
            float rad_t = winner != -1 ? cam_radius - 2.0f
                        : (round_over_t > 0.0f ? cam_radius - 4.5f
                        : (nply >= 3 ? cam_radius + 2.5f : cam_radius));
            cam_rad_cur += (rad_t - cam_rad_cur) *
                           (1.0f - expf(-3.5f * frame_dt));
            float rad = cam_rad_cur;
            cam.eye = v3(cam_look.x + sinf(cam_yaw) * rad,
                         cam_look.y + rad * 0.78f,
                         cam_look.z + cosf(cam_yaw) * rad);
        } else if (mode == M_LOBBY || mode == M_SETTINGS) {
            cam.center = v3(-0.55f, 1.05f, 0);
            cam.fovy = 40.0f * (float)M_PI / 180.0f;
            cam.eye = v3(-0.55f + sinf(sway) * 10.5f, 2.9f,
                         cosf(sway) * 10.5f);
        } else if (mode == M_MODESEL) {
            modo_camx += (MODE_CAMX[ms_row] - modo_camx) *
                         (1.0f - expf(-5.0f * frame_dt));
            cam.center = v3(modo_camx, 1.05f, -0.3f);
            cam.fovy = 40.0f * (float)M_PI / 180.0f;
            cam.eye = v3(modo_camx + sinf(sway) * 10.0f, 2.7f,
                         cosf(sway) * 10.0f);
        } else if (mode == M_LOADING) {
            /* BUILD 74: encuadre de la vista previa, paneo suave */
            float pyaw = 0.7f + sinf(load_t * 0.35f) * 0.18f;
            cam.center = v3(0, 0.9f, 0.3f);
            cam.fovy = 47.0f * (float)M_PI / 180.0f;
            cam.eye = v3(sinf(pyaw) * 14.5f, 8.6f, 0.3f + cosf(pyaw) * 14.5f);
        } else if (mode == M_PODIUM) {
            cam.center = v3(0.2f, 1.0f, 0.4f);
            cam.fovy = 42.0f * (float)M_PI / 180.0f;
            cam.eye = v3(0.2f + sinf(0.35f) * 10.5f, 2.1f,
                         0.4f + cosf(0.35f) * 10.5f);
        } else {
            cam.center = v3(1.05f, 1.05f, 0);
            cam.fovy = 34.0f * (float)M_PI / 180.0f;
            cam.eye = v3(1.05f + sinf(sway) * 5.6f, 1.7f,
                         cosf(sway) * 5.6f);
        }
        r_set_camera(&cam);
        r_set_sky_mode((mode == M_LOBBY || mode == M_SETTINGS) ? 1 : mode == M_MODESEL ? GM_SKY[ms_row]
                       : (mode == M_CHARSEL ? 4
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 1) ? 3
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 2) ? 4
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 3) ? 5
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 4) ? 6
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 5) ? 7
                       : ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 6) ? 8 : 0));
        audio_crowd((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) ? 0.8f : 0.0f);

        fx_update(frame_dt);

        uint64_t cpu_t0 = timer_ms_gettime64();
        gsKit_clear(gsGlobal, GS_SETREG_RGBA(0x1d, 0x0b, 0x1f, 0xff));
        r_budget_begin(100000);
        r_draw_sky();
        if ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 2) r_draw_water(water_t);
        if ((mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) && cur_map == 5) r_draw_lava(water_t);
        r_draw_parts(arena.nodes, arena.parts, arena.nparts);
        tiles_draw(&tiles);
        caras = 0;
        if (mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) {
            r_set_lod_off(1);   /* luchadores y su sombra: sin LOD (BUILD 68) */
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (!P->elim && !P->sim.out && P->sim.y > -1.0f)
                    draw_shadow(P->f, P->sim.x, P->sim.z);
            }
            for (int p = 0; p < nply; p++)
                if (!plys[p].elim)
                    caras += r_draw_parts(plys[p].f->nodes, plys[p].f->parts,
                                          plys[p].f->nparts);
            r_set_lod_off(0);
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
        /* power-ups (BUILD 64): item en caída/flotación + disco de aviso */
        if (mode == M_GAME) {
            for (int i = 0; i < 2; i++) {
                if (!powers[i].active) continue;
                if (powers[i].state <= 2)
                    r_draw_parts(&pow_warn_nodes[i], pow_warn_parts, 1);
                r_draw_parts(&pow_nodes[i], pow_parts[powers[i].type],
                             pow_nparts[powers[i].type]);
            }
        }
        r_set_lod_off(1);   /* previews de menu: completos (BUILD 68) */
        if (mode == M_LOBBY || mode == M_MODESEL || mode == M_SETTINGS) {
            for (int s = 0; s < 3; s++) {
                if (slots[s].claimed < 0) continue;
                Fighter *lf = &fs[slots[s].ch];
                caras += r_draw_parts(lf->nodes, lf->parts, lf->nparts);
            }
        } else if (mode == M_CHARSEL) {
            if (pv_ch >= 0)
                caras += r_draw_parts(pv.nodes, pv.parts, pv.nparts);
        }
        r_set_lod_off(0);
        if (mode == M_LOBBY || mode == M_CHARSEL || mode == M_SETTINGS)
            r_draw_parts(pod_nodes, pod_parts, 3);
        if (mode == M_MODESEL) {
            if (ms_row == 0)
                r_draw_parts(gong_node, gong_parts, gong_nparts);
            else if (ms_row == 1)
                r_draw_parts(timer_node, timer_parts, timer_nparts);
            else if (ms_row == 2)
                r_draw_parts(heart_node, heart_parts, heart_nparts);
            else if (ms_row == 3) {
                r_draw_parts(gong_node, gong_parts, 2);
                r_draw_parts(belt_node, belt_parts, belt_nparts);
            } else
                r_draw_parts(inf_node, inf_parts, inf_nparts);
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

        r_draw_beams((float)(now % 10000000) * 0.001f);
        if (mode == M_GAME || mode == M_PODIUM || mode == M_LOADING) {
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (P->elim || P->sim.out) continue;
                if (tiles_floor(&tiles, P->sim.x, P->sim.z, 0.36f * P->sim.scale))
                    r_draw_shadow(P->f->nodes, 0, 0.40f, 0x46);
            }
        }
        font_begin();
        if (mode == M_LOBBY) {
            /* ===== LOBBY (captura 1): cartel, barras, podios 3D,
               iconos del roster, tarjetas P1-P3 y boton JUGAR ===== */
            top_bar(0, "LOBBY");
            tbold(18, 50, 0xff29b6f6, "TRES");
            tbold(18, 76, 0xffe31266, "CAIDAS");
            /* ficha de la esquina destacada (derecha) */
            {
                int spot = 0;
                for (int s = 0; s < 3; s++)
                    if (slots[s].claimed >= 0) { spot = s; break; }
                char n1[32], n2[32];
                ui_panel(436, 48, 192, 112, 0xe61d0b1f, SLOT_COL[spot]);
                tright(620, 54, 0xff8f8596, "EN ESTA ESQUINA");
                tcenb(532, 80,
                      0xff000000u | FIGHTER_MAIN[slots[spot].ch],
                      FIGHTER_NAMES[slots[spot].ch]);
                nick2(FIGHTER_NICKS[slots[spot].ch], n1, n2);
                tright(620, 106, 0xfff6ead0, n1);
                if (n2[0]) tright(620, 130, 0xfff6ead0, n2);
            }
            /* ayudas del lobby sobre panel oscuro (BUILD 69): sin la
               rejilla de retratos ni las barras de nivel decorativas */
            ui_panel(16, 282, 220, 114, 0xd81d0b1f, 0xff6b5a70);
            ui_text(24, 288, 0xfff6ead0, "A: UNIRSE/EDITAR");
            ui_text(24, 309, 0xff8f8596, "IZQ/DER: LUCHADOR");
            ui_text(24, 330, 0xff8f8596, "ARR/ABA: JUGADOR");
            ui_text(24, 351, 0xff8f8596, "B: SOLTAR");
            ui_text(24, 372, 0xff8f8596, "Y: AJUSTES");
            /* tarjetas de jugador + cursores de mando */
            {
                int any = 0;
                for (int s = 0; s < 3; s++) {
                    float x = 16.0f + s * 158.0f, y = 396.0f;
                    int cl = slots[s].claimed >= 0;
                    if (cl) any = 1;
                    ui_panel(x, y, 150, 52, cl ? 0xf01d0b1f : 0xd81d0b1f,
                             cl ? SLOT_COL[s] : 0xff6b5a70);
                    ui_quad(x, y, x + 150, y + 6,
                            cl ? SLOT_COL[s] : 0xff4a4455);
                    tcenb(x + 75, y + 8, cl ? 0xffffffff : 0xff8f8596,
                          s == 0 ? "JUGADOR 1" : s == 1 ? "JUGADOR 2"
                                 : "JUGADOR 3");
                    if (cl)
                        tcen(x + 75, y + 30, 0xfff6ead0,
                             FIGHTER_NAMES[slots[s].ch]);
                    else
                        tcen(x + 75, y + 30, 0xff8f8596, "(A UNIRSE)");
                    for (int c = 0; c < 3; c++) {
                        if (!ctrls[c].connected || ctrls[c].cur != s)
                            continue;
                        float tx = x + 26.0f + c * 52.0f;
                        uint32_t cc = c == 0 ? 0xffffffffu
                                      : c == 1 ? 0xffffc213u : 0xff29b6f6u;
                        ui_tri(tx - 8, 380, tx + 8, 380, tx, 393, cc);
                    }
                }
                ui_panel(492, 396, 136, 52,
                         any ? (((int)(water_t * 2.0f) & 1)
                                ? 0xffe31266u : 0xffc2185bu)
                             : 0xff6b1a3au,
                         0xffffffff);
                tcenb(560, 400, 0xffffffff, "JUGAR!");
                tcen(560, 424, 0xfff6ead0, any ? "START" : "UNETE CON A");
            }
            ui_text(532, 454, 0xff8f8596, "BUILD 78");

        } else if (mode == M_CHARSEL) {
            /* ===== VESTIDOR (capturas 2-5): luchador grande a la
               izquierda sobre su podio; panel derecho con pestanas
               LUCHADOR / TRAJES / FESTEJOS y tarjeta destacada ===== */
            int s = editor_slot;
            top_bar(1, "VESTIDOR");
            if (s >= 0 && s <= 2) {
                /* papel picado sobre el fondo teal */
                for (int i = 0; i < 7; i++) {
                    float fx = (float)i * 42.0f;
                    float fh = 20.0f + (i % 3) * 2.0f;
                    ui_quad(fx, 45, fx + 40, 45 + fh, PCOL[i % 6]);
                    ui_quad(fx, 45 + fh - 4, fx + 40, 45 + fh,
                            0x661d0b1f);
                }
                /* pestanas de jugador (izquierda) */
                for (int j = 0; j < 3; j++) {
                    float y = 78.0f + j * 42.0f;
                    int ed = (j == s), cl = slots[j].claimed >= 0;
                    ui_panel(12, y, 56, 34,
                             ed ? SLOT_COL[j] : 0xd81d0b1f,
                             ed ? 0xffffffffu : 0xff6b5a70);
                    snprintf(line, sizeof(line), "J%d%s", j + 1,
                             cl ? "" : " +");
                    tcen(40, y + 5, ed ? 0xffffffffu : 0xff8f8596, line);
                }
                /* cartel del luchador bajo la vista 3D */
                {
                    char n1[32], n2[32];
                    ui_panel(16, 372, 284, 80, 0xe61d0b1f, SLOT_COL[s]);
                    tbold(28, 380, 0xffffffff, FIGHTER_NAMES[slots[s].ch]);
                    nick2(FIGHTER_NICKS[slots[s].ch], n1, n2);
                    ui_text(28, 404, 0xff8f8596, n1);
                    if (n2[0]) ui_text(28, 426, 0xff8f8596, n2);
                }
                /* panel derecho */
                ui_panel(296, 56, 332, 368, 0xe81d0b1f, 0xffffffff);
                {
                    const char *tabs[3] = { "LUCHADOR", "TRAJES",
                                            "FESTEJOS" };
                    float txs[3] = { 312, 416, 492 };
                    for (int k = 0; k < 3; k++) {
                        if (k == vest_tab) {
                            tbold(txs[k], 68, 0xffe31266, tabs[k]);
                            ui_quad(txs[k], 94,
                                    txs[k] + strlen(tabs[k]) * 12.0f, 98,
                                    0xffe31266);
                        } else {
                            ui_text(txs[k], 68, 0xff8f8596, tabs[k]);
                        }
                    }
                }
                if (vest_tab == 0) {
                    /* rejilla 2x4 de luchadores */
                    for (int i = 0; i < 8; i++) {
                        float x = 304.0f + (i % 2) * 158.0f;
                        float y = 102.0f + (i / 2) * 64.0f;
                        int sel = (i == slots[s].ch);
                        int taken = ch_taken_by_other(i, s);
                        if (sel)
                            ui_quad(x - 3, y - 3, x + 153, y + 59,
                                    0xffffc213);
                        ui_panel(x, y, 150, 56,
                                 0xff000000u | FIGHTER_MAIN[i],
                                 sel ? 0xffffc213u : 0xffffffffu);
                        tcenb(x + 75, y + 2, 0xffffffff, FIGHTER_ABBR[i]);
                        ui_quad(x + 2, y + 28, x + 148, y + 54,
                                0xcc1d0b1f);
                        tcen(x + 75, y + 30,
                             taken ? 0xff8f8596 : 0xfff6ead0,
                             FIGHTER_NAMES[i]);
                        if (taken) {
                            int ow = 0;
                            for (int j = 0; j < 3; j++)
                                if (j != s && slots[j].claimed >= 0 &&
                                    slots[j].ch == i) ow = j;
                            ui_quad(x + 114, y + 2, x + 146, y + 24,
                                    0xcc1d0b1f);
                            snprintf(line, sizeof(line), "P%d", ow + 1);
                            tcen(x + 130, y + 2, SLOT_COL[ow], line);
                        }
                    }
                } else if (vest_tab == 1) {
                    /* trajes: tarjeta destacada + rejilla 3x4 */
                    int sk = slots[s].skin;
                    uint32_t skcol = sk
                        ? (0xff000000u | SKIN_C[sk][0])
                        : (0xff000000u | FIGHTER_MAIN[slots[s].ch]);
                    ui_panel(304, 100, 312, 58, skcol, 0xffffffff);
                    tbold(316, 106, 0xffffffff, SKIN_MENU[sk]);
                    ui_text(316, 132, 0xffffffff, SKIN_FLAVOR[sk]);
                    ui_quad(520, 102, 614, 156, 0xcc1d0b1f);
                    tcenb(567, 114, 0xffffffff,
                          FIGHTER_ABBR[slots[s].ch]);
                    snprintf(line, sizeof(line), "J%d", s + 1);
                    tcen(567, 138, SLOT_COL[s], line);
                    for (int i = 0; i < 11; i++) {
                        float x = 304.0f + (i % 3) * 107.0f;
                        float y = 166.0f + (i / 3) * 50.0f;
                        int sel = (i == sk);
                        uint32_t ccol = i
                            ? (0xff000000u | SKIN_C[i][0])
                            : (0xff000000u | FIGHTER_MAIN[slots[s].ch]);
                        if (sel)
                            ui_quad(x - 3, y - 3, x + 101, y + 47,
                                    0xffffc213);
                        ui_panel(x, y, 98, 44, ccol,
                                 sel ? 0xffffc213u : 0xffffffffu);
                        ui_quad4(x + 49, y + 3, x + 56, y + 10,
                                 x + 49, y + 17, x + 42, y + 10,
                                 0xffffffff);
                        ui_quad(x + 2, y + 20, x + 96, y + 42,
                                0xcc1d0b1f);
                        tcen(x + 49, y + 20, 0xffffffff, SKIN_ABBR[i]);
                    }
                } else {
                    /* festejos: tarjeta destacada + rejilla 3x2 */
                    int fe = slots[s].fest;
                    ui_panel(304, 100, 312, 58, FEST_COL[fe], 0xffffffff);
                    tbold(316, 106, 0xffffffff, FEST_NAMES[fe]);
                    ui_text(316, 132, 0xffffffff, FEST_FLAVOR[fe]);
                    ui_quad(520, 102, 614, 156, 0xcc1d0b1f);
                    snprintf(line, sizeof(line), "%d/6", fe + 1);
                    tcenb(567, 114, 0xffffffff, line);
                    snprintf(line, sizeof(line), "J%d", s + 1);
                    tcen(567, 138, SLOT_COL[s], line);
                    for (int i = 0; i < 6; i++) {
                        float x = 304.0f + (i % 3) * 107.0f;
                        float y = 170.0f + (i / 3) * 88.0f;
                        int sel = (i == fe);
                        if (sel)
                            ui_quad(x - 3, y - 3, x + 101, y + 83,
                                    0xffffc213);
                        ui_panel(x, y, 98, 80, FEST_COL[i],
                                 sel ? 0xffffc213u : 0xffffffffu);
                        snprintf(line, sizeof(line), "%d", i + 1);
                        tcenb(x + 49, y + 6, 0xffffffff, line);
                        ui_quad(x + 2, y + 36, x + 96, y + 78,
                                0xcc1d0b1f);
                        tcen(x + 49, y + 42, 0xffffffff, FEST_ABBR[i]);
                    }
                }
                ui_text(312, 368, 0xff8f8596, "DPAD: ELEGIR  B: VOLVER");
                ui_text(312, 394, 0xff8f8596, "XY: PESTANA  A: LISTO");
            }
            ui_text(532, 454, 0xff8f8596, "BUILD 78");

        } else if (mode == M_MODESEL) {
            /* ===== MODO DE JUEGO (BUILD 68): carrusel de puertas
               corredizas. El modo elegido se abre como ventana con la
               escena 3D (fondo y color propios); los demas quedan como
               columnas verticales con icono, nombre, miniatura (orden
               P1,P2,P3,P1...) y etiqueta de duracion. IZQ/DER cambian el
               modo, ARR/ABA la duracion y A abre el paso de rival. ===== */
            int m = ms_row;
            const float slant = 12.0f;
            top_bar(2, "MODO DE JUEGO");
            /* etiquetas J1/J2/J3 sobre los luchadores de la escena */
            {
                int cnt = 0, seq = 0;
                for (int s = 0; s < 3; s++)
                    if (slots[s].claimed >= 0) cnt++;
                for (int s = 0; s < 3; s++) {
                    if (slots[s].claimed < 0) continue;
                    float sx, sy;
                    float wx = modo_x(seq++, cnt);
                    if (r_project(wx, 2.55f, 0, &sx, &sy)) {
                        ui_panel(sx - 16, sy - 2, 34, 28, 0xcc1d0b1f,
                                 SLOT_COL[s]);
                        snprintf(line, sizeof(line), "J%d", s + 1);
                        tcen(sx + 1, sy, SLOT_COL[s], line);
                    }
                }
            }
            /* pantalla del cronometro: duracion elegida sobre la campana */
            if (m == 1) {
                float sx, sy;
                if (r_project(-0.7f, 2.45f, -2.95f, &sx, &sy)) {
                    ui_panel(sx - 36, sy - 15, 72, 30, 0xcc1d0b1f,
                             0xffffc213);
                    snprintf(line, sizeof(line), "%d:00",
                             GM_OPTS[1][gm_opt[1]]);
                    tcenb(sx, sy - 3, 0xffffc213, line);
                }
            }
            /* paneles del carrusel */
            {
                int open_i = (int)(ms_sel_f + 0.5f);
                float ox, ow;
                if (open_i < 0) open_i = 0;
                if (open_i > 4) open_i = 4;
                for (int i = 0; i < 5; i++) {
                    float x, w;
                    float y0 = 45.0f, y1 = 412.0f;
                    mode_panel_rect(i, &x, &w);
                    if (i == open_i) {
                        /* ventana abierta: franja inferior del modo */
                        ui_quad4(x + slant - 2, 342, x + w + slant + 2,
                                 342, x - 2, 414, x + w + 2, 414,
                                 0xffffffff);
                        ui_quad4(x + slant, 346, x + w + slant, 346, x,
                                 412, x + w, 412, GM_COL[i]);
                        tbold(x + 18, 362, 0xffffffff, GM_NAMES[i]);
                        if (GM_NOPTS[i] > 0) {
                            int no = GM_NOPTS[i];
                            for (int k = 0; k < no; k++) {
                                float dcx = x + w - 24.0f -
                                            (no - 1 - k) * 46.0f;
                                int sel = (k == gm_opt[i]);
                                ui_disc(dcx, 378, 16,
                                        sel ? 0xffffc213u : 0xffffffffu);
                                ui_disc(dcx, 378, 12.5f,
                                        sel ? 0xffffc213u : 0xcc1d0b1fu);
                                snprintf(line, sizeof(line), "%d",
                                         GM_OPTS[i][k]);
                                tcen(dcx, 366,
                                     sel ? 0xff1d0b1fu : 0xffffffffu, line);
                            }
                        } else {
                            tright(x + w - 18, 366, 0xffffffff,
                                   "SIN FINAL");
                        }
                    } else {
                        /* columna cerrada del modo */
                        float cx = x + w * 0.5f + slant * 0.6f;
                        float cy = 78.0f;
                        uint32_t colr = GM_COL[i];
                        ui_quad4(x + slant, y0, x + w + slant, y0, x, y1,
                                 x + w, y1, 0xff12060f);
                        ui_quad4(x + slant + 3, y0 + 3, x + w + slant - 3,
                                 y0 + 3, x + 3, y1 - 3, x + w - 3, y1 - 3,
                                 colr);
                        for (int gy = 0; gy < 6; gy++)
                            for (int gx = 0; gx < 3; gx++) {
                                float dy = 252.0f + gy * 17.0f;
                                float dx = x + 16.0f + gx * 24.0f +
                                           (gy & 1) * 8.0f;
                                float lx = x + slant * (y1 - dy) /
                                           (y1 - y0);
                                if (dx > lx + 6.0f && dx < x + w - 8.0f)
                                    ui_disc(dx, dy, 2.5f, 0x55ffffff);
                            }
                        switch (i) {
                        case 0: /* campana */
                            ui_disc(cx, cy - 12, 3.5f, 0xffffffff);
                            ui_disc(cx, cy - 3, 10, 0xffffffff);
                            ui_quad4(cx - 12, cy - 2, cx + 12, cy - 2,
                                     cx + 14, cy + 9, cx - 14, cy + 9,
                                     0xffffffff);
                            ui_disc(cx, cy + 12, 3, 0xffffffff);
                            break;
                        case 1: /* cronometro */
                            ui_disc(cx, cy, 13, 0xffffffff);
                            ui_disc(cx, cy, 9, colr);
                            ui_line(cx, cy, cx, cy - 7, 2.5f, 0xffffffff);
                            ui_quad(cx - 3, cy - 18, cx + 3, cy - 12,
                                    0xffffffff);
                            break;
                        case 2: /* corazon */
                            ui_disc(cx - 6, cy - 3, 7, 0xffffffff);
                            ui_disc(cx + 6, cy - 3, 7, 0xffffffff);
                            ui_tri(cx - 12, cy - 1, cx + 12, cy - 1, cx,
                                   cy + 13, 0xffffffff);
                            break;
                        case 3: /* cinturon */
                            ui_quad(cx - 17, cy - 7, cx + 17, cy + 7,
                                    0xffffffff);
                            ui_disc(cx, cy, 6, colr);
                            ui_quad4(cx, cy - 5, cx + 5, cy, cx, cy + 5,
                                     cx - 5, cy, 0xffffffff);
                            break;
                        default: /* infinito */
                            ui_disc(cx - 8, cy, 9, 0xffffffff);
                            ui_disc(cx + 8, cy, 9, 0xffffffff);
                            ui_disc(cx - 8, cy, 5, colr);
                            ui_disc(cx + 8, cy, 5, colr);
                            break;
                        }
                        /* nombre en vertical (letras apiladas) */
                        if (i == 4) {
                            const char *st[2] = { "TIEMPO", "INFINITO" };
                            float vxs[2] = { cx - 14.0f, cx + 9.0f };
                            for (int p2 = 0; p2 < 2; p2++) {
                                float vy = 100.0f;
                                for (const char *pp = st[p2]; *pp; pp++) {
                                    char ch[2] = { *pp, 0 };
                                    ui_text(vxs[p2] - 6, vy, 0xffffffff,
                                            ch);
                                    vy += 20.0f;
                                }
                            }
                        } else {
                            float vy = 100.0f;
                            for (const char *pp = GM_NAMES[i]; *pp; pp++) {
                                if (*pp != ' ') {
                                    char ch[2] = { *pp, 0 };
                                    ui_text(cx - 6, vy, 0xffffffff, ch);
                                }
                                vy += 20.0f;
                            }
                        }
                        /* miniatura del personaje + duracion elegida */
                        {
                            int slotm = (i + 2) % 3;
                            int fch = slots[slotm].ch;
                            float mx = x + (w - 65.0f) * 0.5f;
                            ui_panel(mx, 346, 65, 28, 0xcc1d0b1f,
                                     SLOT_COL[slotm]);
                            ui_quad(mx + 3, 350, mx + 21, 370,
                                    0xff000000u | FIGHTER_MAIN[fch]);
                            tcen(mx + 43, 348, 0xffffffff,
                                 FIGHTER_ABBR[fch]);
                            if (i == 0)
                                snprintf(line, sizeof(line), "%d RND",
                                         GM_OPTS[0][gm_opt[0]]);
                            else if (i == 1)
                                snprintf(line, sizeof(line), "%d MIN",
                                         GM_OPTS[1][gm_opt[1]]);
                            else if (i == 2)
                                snprintf(line, sizeof(line), "%d VID",
                                         GM_OPTS[2][gm_opt[2]]);
                            else if (i == 3)
                                snprintf(line, sizeof(line), "%d SEG",
                                         GM_OPTS[3][gm_opt[3]]);
                            else
                                snprintf(line, sizeof(line), "SIN FIN");
                            tcen(x + w * 0.5f, 378, 0xffffffff, line);
                        }
                    }
                }
                mode_panel_rect(open_i, &ox, &ow);
                ui_text(ox + slant + 10, 52, 0xff8f8596, "BUILD 78");
            }
            /* paso 2: elegir rival (tras elegir el modo) */
            if (rival_stage) {
                ui_panel(140, 150, 360, 170, 0xe81d0b1f, 0xffffc213);
                tcenb(320, 166, 0xffffc213, "CONTRA QUIEN?");
                for (int k = 0; k < 2; k++) {
                    float bx = k == 0 ? 156.0f : 324.0f;
                    int sel = (rival_sel == k);
                    if (sel)
                        ui_quad(bx - 3, 203, bx + 163, 273, 0xffffc213);
                    ui_panel(bx, 206, 160, 64,
                             sel ? (k == 0 ? 0xffd8202fu : 0xff2a7de1u)
                                 : 0xff2a1030u,
                             sel ? 0xffffc213u : 0xff6b5a70u);
                    if (k == 0) {
                        tcenb(bx + 80, 214, 0xffffffff, "VS CPU");
                        tcen(bx + 80, 240, 0xff8f8596, "LA MAQUINA");
                    } else {
                        tcenb(bx + 80, 214, 0xffffffff, "VS OP");
                        tcen(bx + 80, 240, 0xff8f8596, "CON AMIGOS");
                    }
                }
                tcen(320, 284, 0xff8f8596, "IZQ/DER: ELEGIR  A: JUGAR");
            }
            /* barra inferior: Volver, descripcion, ayudas y sortear */
            ui_quad(0, 412, 640, 480, 0xe61d0b1f);
            ui_quad(0, 412, 640, 415, 0xffffc213);
            ui_panel(12, 426, 76, 36, 0xff2a1030, 0xffffffff);
            tcenb(50, 432, 0xffffffff, "Volver");
            ui_text(100, 420, 0xfff6ead0, GM_DESC_SHORT[m][0]);
            ui_text(100, 444, 0xff8f8596, GM_DESC_SHORT[m][1]);
            ui_tri(447, 428, 447, 444, 438, 436, 0xffffffff);
            ui_tri(453, 428, 453, 444, 462, 436, 0xffffffff);
            ui_text(466, 424, 0xfff6ead0, "MODO");
            ui_tri(447, 460, 459, 460, 453, 453, 0xffffffff);
            ui_tri(447, 463, 459, 463, 453, 470, 0xffffffff);
            ui_text(466, 448, 0xfff6ead0, "DURAC.");
            ui_panel(544, 420, 88, 52, 0xffe31266, 0xffffffff);
            tcenb(588, 424, 0xffffffff, "SORTEAR");
            tcenb(588, 446, 0xffffffff, rival_stage ? "RIVAL?" : "MAPA!");

        } else if (mode == M_SETTINGS) {
            /* BUILD 75: AJUSTES (como la captura): tarjetas arriba
               (Sonido/Musica/Controles/Como se juega), panel crema
               abajo con controles o ayuda, y boton Volver */
            top_bar(3, "AJUSTES");
            {
                const char *ct[4] = { "SONIDO", "MUSICA", "CONTROLES",
                                      "COMO JUGAR" };
                const char *cs[4];
                cs[0] = audio_sfx_on() ? "Encendido" : "Apagado";
                cs[1] = audio_music_on() ? "Encendida" : "Apagada";
                cs[2] = "Ver";
                cs[3] = "Ver";
                for (int k = 0; k < 4; k++) {
                    float bx3 = 16.0f + (float)k * 156.0f;
                    int sel = (k == set_sel);
                    ui_panel(bx3, 54, 148, 62,
                             sel ? 0xffe31266u : 0xff2496d8u, 0xffffffffu);
                    ui_text(bx3 + 12, 62, 0xffffffffu, ct[k]);
                    ui_text(bx3 + 12, 90, 0xfff6ead0, cs[k]);
                }
            }
            ui_panel(16, 124, 608, 304, 0xfff6ead0, 0xff1d0b1fu);
            if (set_view == 0) {
                tbold(36, 138, 0xff2a1030, "Controles");
                ui_text(36, 166, 0xff6b5a70,
                        "Un mando por jugador en la Dreamcast.");
                for (int j = 0; j < 3; j++) {
                    float cxp = 117.0f + (float)j * 203.0f;
                    char jn[16];
                    snprintf(jn, sizeof(jn), "Jugador %d", j + 1);
                    tcenb(cxp, 196, 0xff2a1030, jn);
                    /* cruceta D-PAD */
                    ui_panel(cxp - 17, 232, 34, 34, 0xff2a1030, 0xff1d0b1f);
                    ui_tri(cxp - 8, 258, cxp + 8, 258, cxp, 240, 0xffffffff);
                    ui_panel(cxp - 56, 270, 34, 34, 0xff2a1030, 0xff1d0b1f);
                    ui_tri(cxp - 31, 278, cxp - 31, 290, cxp - 47, 284,
                           0xffffffff);
                    ui_panel(cxp - 17, 270, 34, 34, 0xff2a1030, 0xff1d0b1f);
                    ui_tri(cxp - 8, 278, cxp + 8, 278, cxp, 290, 0xffffffff);
                    ui_panel(cxp + 22, 270, 34, 34, 0xff2a1030, 0xff1d0b1f);
                    ui_tri(cxp + 31, 278, cxp + 31, 290, cxp + 47, 284,
                           0xffffffff);
                    tcen(cxp, 310, 0xff6b5a70, "D-PAD / STICK");
                    tcen(cxp, 330, 0xff2a1030, "A: SALTO-PLANCHA");
                    tcen(cxp, 354, 0xff2a1030, "B: DASH (TOPE)");
                    tcen(cxp, 378, 0xff2a1030, "X: GOLPE");
                    tcen(cxp, 402, 0xff2a1030, "START: PAUSA");
                }
            } else {
                tbold(36, 138, 0xff2a1030, "Como se juega");
                {
                    const char *goal;
                    float hy = 180.0f;
                    if (gm_mode == GM_RONDAS) goal = "El ultimo en pie gana la ronda";
                    else if (gm_mode == GM_TIEMPO) goal = "Tumba rivales: +1 punto.";
                    else if (gm_mode == GM_VIDAS) goal = "Cada caida cuesta una vida.";
                    else if (gm_mode == GM_CINTURON) goal = "Suma segundos con el cinturon.";
                    else goal = "Sin final: acumula puntos.";
                    ui_text(40, hy, 0xff6b5a70, goal); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Mover: D-PAD / stick"); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Salto y plancha: A (en el aire)"); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Dash (tope): B"); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Golpe normal: X"); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Pausa: START"); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Ojo: pisos rotos y cuerdas que caen."); hy += 30.0f;
                    ui_text(40, hy, 0xff2a1030, "Todo se cambia desde el podio final.");
                }
            }
            {
                int sel = (set_sel == 4);
                float tw2 = 6.0f * FONT_ADV_PX;
                ui_panel(512, 438, 112, 36,
                         sel ? 0xffe31266u : 0xff2a1030u,
                         sel ? 0xffffffffu : 0xff6b5a70u);
                ui_text(512 + (112.0f - tw2) * 0.5f, 444,
                        sel ? 0xffffffffu : 0xfff6ead0u, "Volver");
            }
        } else if (mode == M_LOADING) {
            /* BUILD 74: pantalla de carga del escenario (como la captura
               del original): titulo, previa enmarcada en dorado, nombre
               del mapa, su regla, el modo y la barra de carga */
            float fx0 = 70.0f, fy0 = 74.0f, fw = 500.0f, fh = 264.0f;
            ui_quad(0, 0, 640, fy0, 0x881d0b1f);
            ui_quad(0, fy0 + fh, 640, 480, 0x881d0b1f);
            ui_quad(0, fy0, fx0, fy0 + fh, 0x881d0b1f);
            ui_quad(fx0 + fw, fy0, 640, fy0 + fh, 0x881d0b1f);
            ui_quad(fx0, fy0, fx0 + fw, fy0 + 6, 0xffffc213);
            ui_quad(fx0, fy0 + fh - 6, fx0 + fw, fy0 + fh, 0xffffc213);
            ui_quad(fx0, fy0, fx0 + 6, fy0 + fh, 0xffffc213);
            ui_quad(fx0 + fw - 6, fy0, fx0 + fw, fy0 + fh, 0xffffc213);
            tbig(320, 22, 0xfff6ead0, "El siguiente mapa es...", 1.8f);
            tbig(320, fy0 + fh + 6, 0xfff6ead0, MAP_CARD[cur_map], 2.4f);
            tcen(320, fy0 + fh + 40, 0xfff6ead0, MAP_RULE[cur_map]);
            {
                const char *mtxt;
                if (gm_mode == GM_RONDAS)
                    mtxt = gm_goal() == 1 ? "Rondas. Una sola ronda."
                                          : "Rondas. A ganar rondas.";
                else if (gm_mode == GM_TIEMPO)
                    mtxt = "Contrarreloj. Contra el reloj.";
                else if (gm_mode == GM_VIDAS)
                    mtxt = "Vidas. Cada caida cuesta una.";
                else if (gm_mode == GM_CINTURON)
                    mtxt = "Cinturon. Suma segundos.";
                else
                    mtxt = "Tiempo infinito. Sin final.";
                tcen(320, fy0 + fh + 64, 0xffffc213, mtxt);
            }
            {
                float frac = load_t / LOAD_TIME;
                float by = fy0 + fh + 88.0f;
                if (frac > 1.0f) frac = 1.0f;
                ui_panel(170, by, 300, 14, 0xe61d0b1f, 0xff6b5a70);
                if (frac > 0.0f)
                    ui_quad(174, by + 4, 174 + 292 * frac, by + 10,
                            0xffffc213);
            }
            ui_panel(492, 446, 136, 30, 0xe61d0b1f, 0xff6b5a70);
            tcen(560, 450, 0xfff6ead0, "B: CAMBIAR MODO");
        } else if (mode == M_PODIUM) {
            /* BUILD 73: tabla final a la derecha (como #champ del
               original): nombre grande del campeon, estadisticas por
               jugador y los botones revancha/modo/luchador */
            float tx = 272.0f, twd = 356.0f, tcx = tx + twd * 0.5f;
            float ty = 168.0f;
            float th = 40.0f + (float)nply * 32.0f + 8.0f;
            if (winner >= 0) {
                char sub[48];
                if (gm_mode == GM_RONDAS)
                    snprintf(sub, sizeof(sub),
                             gm_goal() == 1 ? "a una sola ronda"
                                            : "con %d rondas", gm_goal());
                else if (gm_mode == GM_TIEMPO)
                    snprintf(sub, sizeof(sub), "a los %d minutos", gm_goal());
                else if (gm_mode == GM_VIDAS)
                    snprintf(sub, sizeof(sub), "con %d vidas", gm_goal());
                else if (gm_mode == GM_CINTURON)
                    snprintf(sub, sizeof(sub), "con %d segundos", gm_goal());
                else
                    snprintf(sub, sizeof(sub), "tras %d:%02d",
                             (int)match_clock / 60, (int)match_clock % 60);
                snprintf(line, sizeof(line), "J%d campeon %s",
                         winner + 1, sub);
                tcen(tcx, 78, 0xfff6ead0, line);
                tcenb(tcx, 110, 0xfff6ead0, FIGHTER_NAMES[plys[winner].ch]);
            } else {
                tcen(tcx, 78, 0xfff6ead0, "Nadie se despego en la lucha");
                tcenb(tcx, 110, 0xfff6ead0, "EMPATE");
            }
            ui_panel(tx, ty, twd, th, 0xfff3e5cf, 0xff1d0b1fu);
            {
                const float colx[5] = { tx + 178, tx + 220, tx + 262,
                                        tx + 304, tx + 340 };
                /* BUILD 76: encabezados de 3 letras (RON= ronda segun
                   modo, ABT=abatidos, EMB=embestidas, PLA=planchas,
                   GOL=golpes) para que no se peguen entre columnas */
                const char *h2 = gm_mode == GM_RONDAS ? "RON"
                               : gm_mode == GM_VIDAS  ? "VID"
                               : gm_mode == GM_CINTURON ? "SEG" : "PTS";
                tcen(colx[0], ty + 10, 0xff6b5a70, h2);
                tcen(colx[1], ty + 10, 0xff6b5a70, "ABT");
                tcen(colx[2], ty + 10, 0xff6b5a70, "EMB");
                tcen(colx[3], ty + 10, 0xff6b5a70, "PLA");
                tcen(colx[4], ty + 10, 0xff6b5a70, "GOL");
                ui_quad(tx + 10, ty + 34, tx + twd - 10, ty + 35, 0xff2a1030);
                for (int r = 0; r < nply; r++) {
                    int p = pod_order[r];
                    float ry = ty + 44.0f + (float)r * 32.0f;
                    uint32_t col = 0xff000000u | FIGHTER_MAIN[plys[p].ch];
                    if (p == winner)
                        ui_quad(tx + 6, ry - 4, tx + twd - 6, ry + 28,
                                0x33e31266);
                    ui_quad(tx + 12, ry + 2, tx + 20, ry + 22, col);
                    snprintf(line, sizeof(line), "J%d %s", p + 1,
                             FIGHTER_NAMES[plys[p].ch]);
                    if (p == winner)
                        tbold(tx + 28, ry + 2, 0xff2a1030, line);
                    else
                        ui_text(tx + 28, ry + 2, 0xff2a1030, line);
                    {
                        int vals[5];
                        char nb[8];
                        vals[0] = ply_col2(p);
                        vals[1] = plys[p].tumbados;
                        vals[2] = plys[p].topes;
                        vals[3] = plys[p].planchas;
                        vals[4] = plys[p].golpes;
                        for (int k2 = 0; k2 < 5; k2++) {
                            snprintf(nb, sizeof(nb), "%d", vals[k2]);
                            tcen(colx[k2], ry + 2, 0xff2a1030, nb);
                        }
                    }
                }
            }
            {
                const char *bopts[3] = { "REVANCHA", "CAMBIAR MODO",
                                         "CAMBIAR LUCHADOR" };
                float byy = ty + th + 14.0f;
                for (int k = 0; k < 3; k++) {
                    int sel = (k == podium_sel);
                    ui_panel(tx + 25, byy, twd - 50, 36,
                             sel ? 0xffe31266u : 0xff2a1030u,
                             sel ? 0xffffffffu : 0xff6b5a70u);
                    float tw2 = (float)strlen(bopts[k]) * FONT_ADV_PX;
                    ui_text(tx + 25 + (twd - 50.0f - tw2) * 0.5f, byy + 6,
                            sel ? 0xffffffffu : 0xfff6ead0u, bopts[k]);
                    byy += 46.0f;
                }
            }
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
                ui_text(512, 15, UI_DIM, "BUILD 78");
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
                if (banner_t > 0.3f) {
                    /* BUILD 73: CAMPEON arriba y sin panel, como el
                       original: el ganador festeja abajo en el ring */
                    float ty = 20.0f + (float)nply * 36.0f;
                    if (winner >= 0) {
                        const char *nm = FIGHTER_NAMES[plys[winner].ch];
                        tbig(320, ty, 0xfff6ead0, "CAMPEON!", 3.5f);
                        if (gm_mode == GM_RONDAS) {
                            if (gm_goal() == 1)
                                snprintf(line, sizeof(line),
                                         "%s GANA A UNA SOLA RONDA", nm);
                            else
                                snprintf(line, sizeof(line),
                                         "%s GANA CON %d RONDAS GANADAS", nm,
                                         plys[winner].wins);
                        } else if (gm_mode == GM_VIDAS) {
                            snprintf(line, sizeof(line), "%s GANA CON %d VIDAS",
                                     nm, gm_goal());
                        } else if (gm_mode == GM_TIEMPO) {
                            snprintf(line, sizeof(line),
                                     "%s GANA A LOS %d MINUTOS", nm, gm_goal());
                        } else if (gm_mode == GM_CINTURON) {
                            snprintf(line, sizeof(line),
                                     "%s GANA CON %d SEGUNDOS", nm, gm_goal());
                        } else {
                            snprintf(line, sizeof(line),
                                     "%s GANA EN LUCHA INFINITA", nm);
                        }
                        tcenb(320, ty + 34, 0xfff6ead0, line);
                    } else {
                        tbig(320, ty, 0xfff6ead0, "EMPATE", 3.5f);
                        tcenb(320, ty + 34, 0xfff6ead0, "NADIE SE DESPEGO");
                    }
                }
            } else {
                ui_panel(12, 406, 420, 36, UI_PANEL, UI_BOR_DIM);
                ui_text(24, 412, UI_TXT,
                        "A: salto/slam   B: dash   START: pausa");
            }
            if (round_over_t > 0.0f && winner == -1) {
                /* BUILD 73: aviso de ronda arriba, sin tapar al ganador */
                snprintf(line, sizeof(line), "RONDA PARA P%d", round_winner + 1);
                tbig(320, 122, 0xfff6ead0, line, 2.0f);
                snprintf(line, sizeof(line), "%s: %d de %d rondas",
                         FIGHTER_NAMES[plys[round_winner].ch],
                         plys[round_winner].wins, gm_goal());
                tcenb(320, 152, UI_TXT, line);
            }
            if (paused) {
                /* BUILD 73: pausa como el original - fondo oscurecido,
                   "Pausa" grande y tres botones verticales */
                ui_quad(0, 0, 640, 480, 0xb01d0b1f);
                if (pause_help) {
                    ui_panel(70, 66, 500, 348, 0xf21d0b1f, 0xffffc213);
                    tbig(320, 88, 0xfff6ead0, "Como se juega", 2.5f);
                    const char *goal;
                    if (gm_mode == GM_RONDAS) goal = "El ultimo en pie gana la ronda";
                    else if (gm_mode == GM_TIEMPO) goal = "Tumba rivales: +1 punto.";
                    else if (gm_mode == GM_VIDAS) goal = "Cada caida cuesta una vida.";
                    else if (gm_mode == GM_CINTURON) goal = "Suma segundos con el cinturon.";
                    else goal = "Sin final: acumula puntos.";
                    float hy = 158.0f;  /* B76: aire para la linea de ayuda */
                    ui_text(104, hy, 0xffffc213, goal); hy += 34.0f;
                    ui_text(104, hy, 0xfff6ead0, "Mover: D-PAD / stick"); hy += 32.0f;
                    ui_text(104, hy, 0xfff6ead0, "Salto y plancha: A"); hy += 32.0f;
                    ui_text(104, hy, 0xfff6ead0, "Dash (tope): B"); hy += 32.0f;
                    ui_text(104, hy, 0xfff6ead0, "Golpe normal: X"); hy += 32.0f;
                    ui_text(104, hy, 0xfff6ead0, "Pausa: START"); hy += 32.0f;
                    ui_text(104, hy, 0xff8f8596, "Cuidado con los pisos rotos!");
                    tcen(320, 388, UI_DIM, "B / A: volver a la pausa");
                } else {
                    tbig(320, 104, 0xfff6ead0, "Pausa", 4.0f);
                    const char *popts[3] = { "Seguir luchando", "Como se juega",
                                             "Salir al menu" };
                    for (int k = 0; k < 3; k++) {
                        float by2 = 158.0f + (float)k * 56.0f;
                        int sel = (k == pause_sel);
                        ui_panel(160, by2, 320, 46,
                                 sel ? 0xffe31266u : 0xe61d0b1fu,
                                 sel ? 0xffffffffu : 0xff6b5a70u);
                        float tw2 = (float)strlen(popts[k]) * FONT_ADV_PX;
                        ui_text(160 + (320.0f - tw2) * 0.5f, by2 + 11,
                                sel ? 0xffffffffu : 0xfff6ead0u,
                                popts[k]);
                    }
                    tcen(320, 338, UI_DIM, "ARR/ABA: elegir   A: confirmar");
                }
            }
            if (banner_phase_t > 0.0f && !paused) {
                float bw = 440.0f, bh = 64.0f;
                float bx = (640.0f - bw) * 0.5f, by = 118.0f;
                ui_panel(bx, by, bw, bh, UI_PANEL, UI_SEL);
                if (cur_map == 1)
                    tcenb(320, by + 20, 0xffbfe3ff, "SE CAE LA LONA");
                else
                    tcenb(320, by + 20, 0xffff7417, "RIENDAS ABAJO");
            }
            /* tags de nombre sobre la cabeza (s.tags del original) */
            for (int p = 0; p < nply; p++) {
                Ply *P = &plys[p];
                if (paused || P->elim || P->sim.out) continue;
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
        gsKit_prim_quad_3d(gsGlobal, 10, 10, 48, 110, 10, 48, 10, 110, 48, 110, 110, 48, GS_SETREG_RGBA(255,0,0,255));
        ui_flush();
        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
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
    return 0;
}
