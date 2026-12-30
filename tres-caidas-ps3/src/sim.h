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
#define RESPAWN_T  1.9f    /* NT: tiempo de caida antes de volver */
#define INV_TIME   2.6f
#define GOAL_FALLS 3       /* st.goal: TRES CAIDAS */

double sim_random();
void sim_seed(unsigned seed);
struct Tiles;   /* tiles.h completa el tipo */

enum class Power { None, Chile, Tamal, Silla };

struct Sim {
    Power power;
    float remaining;
    void equip(Power item);
    float resistance() const { return mass > 1 ? 1.54919334f : 1.f; }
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
    int dashHit, lastHit, topes, planchas, jitomates;
    float pan,lastHitT, ax, az, mass;
    bool holder,moon;
    void impulse(float nx,float nz,float force,float lift,int by);
    float landT, runT, inv, safe;
    float outT, tomCd;
    int out;
    int caidas;
    float scale;
    /* input (edge-trigger como el original: set por input, consume sim) */
    int jump, dash;
    float ix, iz;
    int active;
    bool slamLanded;
    void resolveSlam(Sim &target) const;
};

void sim_reset(Sim *n, float x, float z);
void sim_input(Sim *n, float ix, float iz, int jump, int dash);
void sim_update(Sim *n, float dt, struct Tiles *tiles);

/* interaccion luchador-vs-luchador (port de io: stun .22 / inv .75):
   la plancha se resuelve al aterrizar y el dash al tocar a otro;
   si ambos van "limpios" se separan. all = arreglo de sims, np = 1..3. */
void sim_pair_pass(Sim *all, int np, float dt);

/* hook opcional: llamado en cada rebote contra cuerda para el detalle
   gelatinoso (main.c lo conecta a arena_rope_impact) */
extern void (*sim_rope_hook)(int u, float x, float z, float nx, float nz, float power);
/* hook del golpe io (fase 6: SFX con el pitch del luchador victima) */
/* impacto de embestida: indices de agresor y victima + poder */
extern void (*sim_hit_hook)(int atk_i, int vic_i, float power);

#endif
