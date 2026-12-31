#ifndef SIM_H
#define SIM_H

/* Simulacion del jugador — port de BT/GT/HT/kT del original.
   Constantes extraidas del bundle: st.g=25, st.jump=9.2, CT=6.7,
   IT=17, rv=.2, PT=.72, to=.55, LT=-9. */

#define ST_G      25.0f
#define ST_JUMP   9.2f
#define ST_PUSH   1.0f
#define RUN_VX    6.5f     /* S3.run.vx */
#define DASH_V    17.0f    /* IT */
#define DASH_T    0.2f     /* rv */
#define DASH_CD   0.72f    /* PT */
#define DASH_CUT  0.42f
#define HIT_TO     0.55f   /* to */
#define LT_OUT    -9.0f    /* LT: caida -> out */
#define RESPAWN_T  1.6f    /* NT aprox: tiempo de caida antes de volver */
#define INV_TIME   2.6f
#define GOAL_FALLS 3       /* st.goal: TRES CAIDAS */

struct Tiles;   /* tiles.h completa el tipo */

typedef struct {
    int i;
    float x, y, z, px, py, pz;
    float vx, vy, vz;
    float yaw;
    int grounded;
    float coyote, jumpBuf, dashBuf, dashT, dashCd;
    float dashX, dashZ;
    int airDash, slam;
    float slamHang;
    float knock, stun, flat;
    float ioIv;              /* invulnerabilidad de golpe entre luchadores */
    float landT, runT, inv, safe;
    float outT, tomCd;
    int out;
    int caidas;
    float scale;
    /* input (edge-trigger como el original: set por input, consume sim) */
    int jump, dash;
    /* golpe X (BUILD 62): temporizadores que main.c dispara y consume */
    float punchT, punchCd, punchDur;
    int punchDone;
    /* power-ups (BUILD 64): boost de jalapeño y silla en mano */
    float boostT;
    int chair;
    float ix, iz;
    int active;
} Sim;

void sim_reset(Sim *n, float x, float z);
void sim_input(Sim *n, float ix, float iz, int jump, int dash);
void sim_update(Sim *n, float dt, struct Tiles *tiles);

/* interaccion luchador-vs-luchador (port de io: stun .22 / inv .75):
   un luchador en dash/plancha que toca a otro lo manda con knock;
   si ambos van "limpios" se separan. all = arreglo de sims, np = 1..3. */
void sim_pair_pass(Sim *all, int np, float dt);

/* hook opcional: llamado en cada rebote contra cuerda para el detalle
   gelatinoso (main.c lo conecta a arena_rope_impact) */
extern void (*sim_rope_hook)(int u, float x, float z, float nx, float nz, float power);
/* cuerdas activas (BUILD 70): 0 = sin rebote (mapa luna, o cuerdas
   caidas en la fase final); lo maneja main.c */
extern int sim_ropes_on;
/* viento del mapa azotea (BUILD 61): velocidad de viento en mundo
   que la sim suma al objetivo del servo de movimiento (y como
   aceleracion extra en knock). 0 = sin viento. Lo maneja main.c. */
extern float sim_wind_vx, sim_wind_vz;

/* hook del golpe io (fase 6: SFX con el pitch del luchador victima) */
/* impacto de embestida: indices de agresor y victima + poder */
extern void (*sim_hit_hook)(int atk_i, int vic_i, float power);
/* hook de la plancha al caer: indice del jugador + si rompio la baldosa */
extern void (*sim_slam_hook)(int i, int broke_tile);

#endif
