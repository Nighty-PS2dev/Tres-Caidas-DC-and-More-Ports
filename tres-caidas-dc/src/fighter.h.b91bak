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
#define F_NODE_COUNT 19
#define F_MESH_COUNT 160
#define F_PART_COUNT 160
/* joints animados (set() del original usa indices de hueso Mt):
   slots: 0 hip, 1 torso, 2 head, 3 armL, 4 armR, 5 legL, 6 legR,
   7 cape (sin malla: se ignora), 8 foreL, 9 foreR */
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
    Part parts[F_PART_COUNT];
    int nparts;
    Mesh *pool[F_MESH_COUNT];
    int npool;

    float t;
    float cur[F_JOINTS * 3], tgt[F_JOINTS * 3];
    /* face() del original */
    float blinkT, blinkV, eyeCur, jawCur;
    float sq, sqv;
    float yaw, phase;
    float hipCur;
    /* guitarra de Mariachi (idx 7): grupo 0 = espalda (torso),
       grupo 1 = mano (foreR); se alternan por escala (BUILD 62) */
    int gtr_n[2];
    int gtr_idx[2][10];
    float gtr_pos[2][10][3], gtr_rot[2][10][3], gtr_scl[2][10][3];
    /* golpe X: lado alterno del puñetazo y detección de borde */
    int punchSide;
    float punchPrev;
    /* silla de metal en la mano derecha (BUILD 64): grupo alternable */
    int ch_n;
    int ch_idx[12];
    float ch_pos[12][3], ch_rot[12][3], ch_scl[12][3];
} Fighter;

void fighter_build(Fighter *f, int idx);
/* construir con skin (0=original): repinta la paleta antes de generar mallas */
void fighter_build_ext(Fighter *f, int idx, int skin);
void fighter_free(Fighter *f);
/* festejo continuo (port de party() del original, para preview de menu):
   fest 0..5 (brazos lo maneja fighter_menu con celebrate) */
void fighter_party(Fighter *f, float dt, int fest, float camYaw);
/* pose cansado/triste (idle "sad" del original; BUILD 73 para los
   perdedores del podio final) */
void fighter_tired(Fighter *f, float dt, float camYaw);
/* animador de gameplay: port de update()+apply()+face() del original */
void fighter_animate(Fighter *f, Sim *s, float dt);
/* pose de manejo (BUILD 79, Carreras de Karts): sentado en el auto,
   piernas al frente y manos al volante; steer -1..1 inclina el
   torso; celebrate=1 levanta los brazos (ganador en el kart) */
void fighter_drive(Fighter *f, float dt, float x, float y, float z,
                   float yaw, float steer, int celebrate);
void fighter_poke(Fighter *f, float e);

extern const char *FIGHTER_NAMES[8];
extern const char *FIGHTER_NICKS[8];
extern const char *FIGHTER_GRITOS[8];
extern const uint32_t FIGHTER_MAIN[8];
extern const char *SKIN_NAMES[11];
extern const uint32_t SKIN_C[11][3];
extern const uint8_t SKIN_FULL[11];
extern const char *FEST_NAMES[6];

/* animador del menu de seleccion: port de idle(e,t,"menu") con las poses
   por indice del original; celebrate=1 hace la festejo "brazos" (win).
   camYaw: yaw de camara para que el luchador mire al frente. */
void fighter_menu(Fighter *f, float dt, int celebrate, float camYaw);

#endif
