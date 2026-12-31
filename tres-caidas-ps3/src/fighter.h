#ifndef FIGHTER_H
#define FIGHTER_H

#include "rig.h"
#include "render.h"
#include "sim.h"

/* Rig real del original (Mt/Ud/BE/kE):
   0 hip, 1 torso, 2 head, 3 armL, 4 armR, 5 legL, 6 legR, 7 cape,
   8 eyeL, 9 eyeR, 10 pupL, 11 pupR, 12 brow, 13 jaw, 14 earL, 15 earR,
   16 tail, 17 foreL, 18 foreR.
   Pivotes reales (BE): cadera .6, torso .62, cabeza 1.08 (el centro de
   la bola-cabeza es xt=1.42), hombros +-44/1.02, caderas piernas +-18/.5,
   antebrazos +-545/.77, cola (0,.5,-.25). + root squash. */
#define F_NODE_COUNT 20
#define N_CAPE 19
/* joints animados (set() del original usa indices de hueso Mt):
   slots: 0 hip, 1 torso, 2 head, 3 armL, 4 armR, 5 legL, 6 legR,
   7 cape, 8 foreL, 9 foreR */
#define F_JOINTS 10

#define J_HIP   0
#define J_TORSO 1
#define J_HEAD  2
#define J_ARML  3
#define J_ARMR  4
#define J_LEGL  5
#define J_LEGR  6
#define J_CAPE  7
#define J_FORL  8
#define J_FORR  9

/* indices de NODOS */
#define N_ROOT  0
#define N_HIP   1
#define N_TORSO 2
#define N_HEAD  3
#define N_EYEL  4
#define N_EYER  5
#define N_PUPL  6
#define N_PUPR  7
#define N_BROW  8
#define N_JAW   9
#define N_EARL  10
#define N_EARR  11
#define N_ARML  12
#define N_ARMR  13
#define N_FORL  14
#define N_FORR  15
#define N_LEGL  16
#define N_LEGR  17
#define N_TAIL  18

typedef struct Fighter {
    int idx;
    Node nodes[F_NODE_COUNT];
    int skin;
    float t;
    float cur[F_JOINTS * 3], tgt[F_JOINTS * 3];
    /* face() del original */
    float blinkT, blinkV, eyeCur, eyeRight, gaze, jawCur;
    float sq, sqv;
    float yaw, phase;
    float hipCur,browCur;
    V3 previous,ear,velocity;
} Fighter;

void fighter_build(Fighter *f, int idx);
/* construir con skin (0=original): repinta la paleta antes de generar mallas */
void fighter_build_ext(Fighter *f, int idx, int skin);
void fighter_free(Fighter *f);
/* festejo continuo (port de party() del original, para preview de menu):
   fest 0..5 (brazos lo maneja fighter_menu con celebrate) */
void fighter_party(Fighter *f, float dt, int fest, float camYaw);
/* animador de gameplay: port de update()+apply()+face() del original */
void fighter_animate(Fighter *f, Sim *s, float dt);
void fighter_poke(Fighter *f, float e);

extern const char *FIGHTER_NAMES[6];
extern const char *FIGHTER_NICKS[6];
extern const char *FIGHTER_GRITOS[6];
extern const uint32_t FIGHTER_MAIN[6];
extern const char *SKIN_NAMES[11];
extern const uint32_t SKIN_C[11][3];
extern const uint8_t SKIN_FULL[11];
extern const char *FEST_NAMES[6];

/* animador del menu de seleccion: port de idle(e,t,"menu") con las poses
   por indice del original; celebrate=1 hace la festejo "brazos" (win).
   camYaw: yaw de camara para que el luchador mire al frente. */
void fighter_menu(Fighter *f, float dt, int celebrate, float camYaw,int focus=0);

/* State for the base idle used by the shop's detail scene.  This is the
   animation.fa/lE path, not the lobby's fighter_menu idle. */
struct DetailAnim {
    /* The reference uses a 19-bone cur/tgt array.  Keep that layout here;
       Fighter's ten-joint array is only a destination for the rig. */
    float cur[57], tgt[57];
    float time, hy, y, x, sp, lx, rx, wing, tail;
    float sn, headY, headZ, gx, gy, px, py;
    float eyeL, eyeR, brow, jaw;
    float cL, cR, cx, cy, cb, cj;
    float blink, blinkTimer, look;
    float ez, ex, vz, vx, lz, ly, lxFace;
    float air, lie;
    /* JavaScript accumulates these clocks in double precision.  In particular,
       branch thresholds at .5/.8 and clip durations must not move a tick. */
    double clipT, clipPreviousT, clipDuration, wait;
    int gestureCount, gestureSlot;
    int snap;
    bool fly, initialized;
    bool clipActive, clipGesture;
    /* z3() in the reference: false means use the fighter's look value. */
    bool hasGaze;
    float gazeX, gazeY;
    DetailAnim();
};
/* Devuelve air: el loop del detalle lo suma a la altura del grupo, como
   hace el llamada a animation.fa en la referencia. */
float fighter_detail(Fighter *f, DetailAnim &anim, double dt, float yaw, bool still=false, bool free=true);

extern const int boneNode[19];
#endif
