#include "fighter.h"
#include "mesh.h"
#include <stdlib.h>
#include <string.h>

const char *FIGHTER_NAMES[6] = {
    "AJOLOTE", "NOPALON", "TECOLOTE", "CATRINA", "JAGUAR", "TLACUACHE"
};
const char *FIGHTER_NICKS[6] = {
    "El remolino de Xochimilco",
    "La espina que no se dobla",
    "El ojo de la medianoche",
    "La elegancia eterna",
    "La garra de la selva",
    "El muertito mentiroso"
};

/* gritos del original (_t[].grito; 'i' = signo de exclamacion de apertura,
   convencion del port por la fuente) y color main del roster (_t[].main) */
const char *FIGHTER_GRITOS[6] = {
    "iYUJU!", "iAJUA!", "iUUU!", "iOLE!", "iGRRRR!", "iTARAN!"
};
const uint32_t FIGHTER_MAIN[6] = {
    0xff4b97, 0x17a34f, 0x2a4be0, 0x8b35d9, 0xf79a14, 0x14bdb4
};

/* --- SKINS (port de Fr, lista de trajes del original 24878-24949) ---
   c[0]=main c[1]=soft c[2]=deep; full=1 repinta todo el cuerpo,
   m:2 (full=0) repinta solo main+deep (sarape/flamas: telas). */
const char *SKIN_NAMES[11] = {
    "ORIGINAL", "RAYO", "DONA", "SARAPE", "TALAVERA",
    "MEDIANOCHE", "FLAMAS", "ALEBRIJE", "ORO MACIZO", "CEMPASUCHIL", "PANTEON REAL"
};
const uint32_t SKIN_C[11][3] = {
    { 0, 0, 0 },                                        /* original: usa PALS */
    { 0x1fc26a, 0xe4ffd4, 0x43163c },                   /* rayo */
    { 0x74303a, 0xffe6c9, 0x3d1420 },                   /* dona */
    { 0xd8202f, 0xfff3df, 0x0c5f6c },                   /* sarape */
    { 0xf3f6ff, 0xdbe6ff, 0x1c3fb4 },                   /* talavera */
    { 0x2b2670, 0xffe79a, 0x120e3a },                   /* medianoche */
    { 0x33202e, 0xffd9a0, 0xc4231f },                   /* flamas */
    { 0xe3177d, 0xffe98a, 0x0a8f97 },                   /* alebrije */
    { 0xffc21f, 0xfff7cf, 0xa35c06 },                   /* oro macizo */
    {0x5b1a7a,0xffd21f,0x0c7f8c}, {0x1d0b1f,0xffd21f,0xf5248c},
};
const uint8_t SKIN_FULL[11] = { 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1 };

/* --- FESTEJOS (port de Or, lista de festejos 24954-24995) --- */
const char *FEST_NAMES[6] = {
    "BRAZOS ARRIBA", "CUMBIA", "FORZUDO", "TROMPO", "LAGARTIJAS", "MAROMA"
};

#include "bind.h"

const int boneNode[19] = {1,2,3,12,13,16,17,19,4,5,6,7,8,9,10,11,18,14,15};
void fighter_free(Fighter *) {} // Shared GPU buffers live for the whole session.
void fighter_build_ext(Fighter *f, int idx, int skin) {
    memset(f,0,sizeof(*f));
    f->idx=idx;
    f->skin=skin;
    f->sq=f->eyeCur=f->eyeRight=1;
    f->blinkT=1+idx*.7f;
    f->hipCur=f->previous.y=.6f;
    static const int parent[19]={-1,0,1,1,1,0,0,1,2,2,8,9,2,2,2,2,0,3,4};
    rig_init(f->nodes,-1,v3(0,0,0));
    for(int j=0;j<19;j++){
        int pa=parent[j];
        V3 pos=bindPose[idx][j];
        if(pa>=0) pos=v3_sub(pos,bindPose[idx][pa]);
        rig_init(&f->nodes[boneNode[j]],pa<0?0:boneNode[pa],pos);
    }
    rig_update(f->nodes,F_NODE_COUNT);
}

void fighter_poke(Fighter *f,float e){ f->sqv+=e; }

void fighter_build(Fighter *f, int idx) {
    fighter_build_ext(f, idx, 0);
}

// gm.face: shared facial animation and inertial response of ears and gills.
static void face(Fighter *f,float dt,float eyeT,float brow,float jaw,float right=-1,float gaze=0){
    Node *N=f->nodes;
    f->blinkT -= dt;
    if (f->blinkT < 0) {
        f->blinkV = 1;
        float rn = rand() / (float)RAND_MAX;
        f->blinkT = (rn < 0.2f) ? 0.22f : 1.6f + (rand() / (float)RAND_MAX) * 3.4f;
    }
    f->blinkV -= dt * 7.5f;
    if (f->blinkV < 0) f->blinkV = 0;
    float bl = 1.0f - sinf(clampf(f->blinkV, 0, 1) * (float)M_PI);
    const float ease=1-expf(-26*dt);
    static const float look[]={.11f,.12f,.10f,.13f,.12f,.06f};
    f->eyeCur+=(eyeT-f->eyeCur)*ease;
    f->eyeRight+=((right<0?eyeT:right)-f->eyeRight)*ease;
    f->gaze+=(gaze-f->gaze)*ease;
    N[N_EYEL].scl.y=fmaxf(.07f,f->eyeCur*bl);
    N[N_EYER].scl.y=fmaxf(.07f,f->eyeRight*bl);
    N[N_PUPL].rot.y=N[N_PUPR].rot.y=look[f->idx]*f->gaze;

    f->jawCur += (jaw - f->jawCur) * (1.0f - expf(-26.0f * dt));
    float c=fmaxf(.001f,f->jawCur);
    N[N_JAW].scl=f->idx==4?v3(1+.15f*c,1+1.7f*c,1+.25f*c):v3(.6f+.4f*c,c,fmaxf(.05f,c));
    f->browCur+=(brow-f->browCur)*(1-expf(-26*dt));
    N[N_BROW].rot.x=-f->browCur*.16f;
    float a=clampf(dt,.0001f,.033f);
    V3 pose=v3(f->cur[6]+f->cur[3]+f->cur[0],N[N_HIP].pos.y+N[N_ROOT].pos.y,
               f->cur[8]+f->cur[5]+f->cur[2]);
    V3 delta=v3_scale(v3_sub(pose,f->previous),1/a);
    f->previous=pose;
    auto spring=[a](float &pos,float &vel,float input){
        vel+=(-190*pos-9*vel-input)*a;
        pos=clampf(pos+vel*a,-.6f,.6f);
    };
    spring(f->ear.z,f->velocity.z,clampf(delta.z,-9,9)*16);
    spring(f->ear.x,f->velocity.x,clampf(delta.y,-9,9)*22);
    float pitch=-clampf(delta.x,-9,9)*.02f;
    N[N_EARL].rot=v3(pitch,0,f->ear.z-f->ear.x);
    N[N_EARR].rot=v3(pitch,0,f->ear.z+f->ear.x);
}

void fighter_animate(Fighter *f, Sim *s, float dt) {
    f->t += dt;
    int i = f->idx;

    float l = s->yaw - f->yaw;
    l = atan2f(sinf(l), cosf(l));
    f->yaw += l * (1.0f - expf(-22.0f * dt));

    Node *N = f->nodes;
    N[N_ROOT].pos = v3(s->x, s->y, s->z);
    N[N_ROOT].rot = v3(0, f->yaw, 0);
    N[N_ROOT].scl = v3(1, 1, 1);

    float o = sqrtf(s->vx * s->vx + s->vz * s->vz);
    float c = o / 6.0f > 1 ? 1 : o / 6.0f;
    f->phase += o * dt * 2.15f;

    float *tg = f->tgt;
    memset(tg+J_FORL*3,0,6*sizeof(float));
#define S(j, x, y, z) do { tg[(j)*3+0]=(x); tg[(j)*3+1]=(y); tg[(j)*3+2]=(z); } while (0)

    /* face controller (fc) del update */
    int hurt = s->out || s->knock > 0.05f || s->stun > 0;
    float brow = hurt ? 1.0f : -0.6f;
    float jaw  = (hurt || s->dashT > 0) ? 1.0f : 0.0f;
    float eyeT = hurt ? 1.12f : (s->dashT > 0 ? 0.7f : 1.0f);

    /* b[16] (tail) rot.z */
    N[N_TAIL].rot.z = sinf(f->t * 6.0f) * 0.3f;

    float ph = sinf(f->phase);
    float g = .6f, d = 18.0f;
    S(J_CAPE,.15f+c*.75f-fminf(0,s->vy)*.05f,0,0);

    if (s->out || s->y < -0.6f) {
        /* volando / cayendo */
        float v = sinf(f->t * 22.0f);
        S(J_HIP, 0.5f, 0, 0);
        S(J_TORSO, 0, 0, v * 0.15f);
        S(J_HEAD, -0.4f, 0, 0);
        S(J_ARML, v * 0.6f, 0, -2.4f);
        S(J_ARMR, -v * 0.6f, 0, 2.4f);
        S(J_LEGL, v * 0.7f, 0, -0.2f);
        S(J_LEGR, -v * 0.7f, 0, 0.2f);
        S(J_CAPE, 1.9f, 0, 0);
    } else if (s->flat > 0) {
        // Flat retains the previous hip, torso and head targets.
        /* pancake */
        if (f->sq > 0.2f) f->sq = 0.2f;
        f->sqv = s->flat < 0.1f ? 14.0f : 0;
        S(J_ARML, 0, 0, -1.5f);
        S(J_ARMR, 0, 0, 1.5f);
        S(J_LEGL, 0, 0, -0.7f);
        S(J_LEGR, 0, 0, 0.7f);
    } else if (s->dashT > 0) {
        /* dash */
        d = 40.0f;
        S(J_HIP, 1.15f, 0, 0);
        S(J_TORSO, 0.1f, 0, 0);
        S(J_HEAD, -0.35f, 0, 0);
        S(J_ARML, -2.6f, 0, 0.15f);
        S(J_ARMR, -2.6f, 0, -0.15f);
        S(J_LEGL, 0.35f, 0, -0.1f);
        S(J_LEGR, 0.15f, 0, 0.1f);
        S(J_CAPE, 0.6f, 0, 0);
        g = 0.72f;
    } else if (s->slam) {
        /* plancha */
        d = 34.0f;
        S(J_HIP, 1.45f, 0, 0);
        S(J_TORSO, -0.1f, 0, 0);
        S(J_HEAD, -0.5f, 0, 0);
        S(J_ARML, 0, 0, -1.65f);
        S(J_ARMR, 0, 0, 1.65f);
        S(J_LEGL, 0, 0, -0.6f);
        S(J_LEGR, 0, 0, 0.6f);
        S(J_CAPE, 1.2f, 0, 0);
        g = 0.5f;
    } else if (s->knock > 0.05f || s->stun > 0) {
        /* aturdido */
        d = 26.0f;
        float v = sinf(f->t * 26.0f);
        S(J_HIP, -0.55f, 0, 0);
        S(J_TORSO, -0.2f, 0, v * 0.1f);
        S(J_HEAD, 0.45f, v * 0.2f, 0);
        S(J_ARML, -1.3f, 0, -1.0f + v * 0.3f);
        S(J_ARMR, -1.3f, 0, 1.0f + v * 0.3f);
        S(J_LEGL, -0.9f + v * 0.2f, 0, -0.2f);
        S(J_LEGR, -0.7f - v * 0.2f, 0, 0.2f);
    } else if (s->grounded) {
        /* idle / run mezclado por velocidad */
        float v = sinf(f->t * 5.0f + i);
        g = 0.6f + c * (cosf(f->phase) < 0 ? -cosf(f->phase) : cosf(f->phase)) * 0.09f
              + (1.0f - c) * v * 0.012f - 0.02f;
        S(J_HIP, c * 0.2f, 0, 0);
        S(J_TORSO, 0.06f + c * 0.08f, ph * 0.22f * c, 0);
        S(J_HEAD, -c * 0.16f, -ph * 0.16f * c, ph * 0.05f * c);
        S(J_ARML, -0.5f * (1 - c) - ph * 1.05f * c, 0, -0.38f + c * 0.12f);
        S(J_ARMR, -0.5f * (1 - c) + ph * 1.05f * c, 0, 0.38f - c * 0.12f);
        S(J_LEGL, ph * 1.0f * c, 0, -0.07f);
        S(J_LEGR, -ph * 1.0f * c, 0, 0.07f);
    } else {
        /* en el aire: subir/bajar */
        int up = s->vy > 0;
        S(J_HIP, up ? 0.1f : -0.05f, 0, 0);
        S(J_TORSO, 0.05f, 0, 0);
        S(J_HEAD, up ? -0.2f : 0.15f, 0, 0);
        S(J_ARML, up ? -2.2f : -0.6f, 0, -0.5f);
        S(J_ARMR, up ? -2.2f : -0.6f, 0, 0.5f);
        S(J_LEGL, up ? -0.9f : -0.2f, 0, -0.1f);
        S(J_LEGR, up ? 0.3f : 0.25f, 0, 0.1f);
    }
    if(s->power==Power::Silla && !s->out && s->dashT<=0 && s->flat<=0){
        S(J_ARML,-2.7f,0,.25f);
        S(J_ARMR,-2.7f,0,-.25f);
    }
#undef S

    /* apply(a, d): suavizado con rate de la pose */
    float k = 1.0f - expf(-d * dt);
    for (int j = 0; j < F_JOINTS * 3; j++)
        f->cur[j] += (tg[j] - f->cur[j]) * k;

    N[N_HIP].rot   = v3(f->cur[0],  f->cur[1],  f->cur[2]);
    N[N_TORSO].rot = v3(f->cur[3],  f->cur[4],  f->cur[5]);
    N[N_HEAD].rot  = v3(f->cur[6],  f->cur[7],  f->cur[8]);
    N[N_ARML].rot  = v3(f->cur[9],  f->cur[10], f->cur[11]);
    N[N_ARMR].rot  = v3(f->cur[12], f->cur[13], f->cur[14]);
    N[N_LEGL].rot  = v3(f->cur[15], f->cur[16], f->cur[17]);
    N[N_LEGR].rot  = v3(f->cur[18], f->cur[19], f->cur[20]);
    N[N_CAPE].rot = v3(f->cur[21],f->cur[22],f->cur[23]);
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    /* b[0].position.y = lerp exp(-24*dt) hacia g */
    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (g - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    /* squash & stretch */
    float step=fminf(dt,.033f);
    f->sqv += (1.0f - f->sq) * 260.0f * step;
    f->sqv *= expf(-11.0f * step);
    f->sq += f->sqv * step;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz*s->scale, sy*s->scale, sxz*s->scale);

    /* face(a): parpadeo + expresion */
    face(f,dt,eyeT,brow,jaw);

    /* invulnerable: parpadeo del cuerpo entero */
    if (s->inv > 0) {
        int vis = sinf(s->inv * 20.0f) > 0 ? 1 : 0;
        if (!vis) N[N_ROOT].scl = v3(0.001f, 0.001f, 0.001f);
    }

    rig_update(f->nodes, F_NODE_COUNT);
}

/*
 * Animador del menu de seleccion (port de idle(e, .06, "menu") y del
 * festejo "brazos" con mood "win" del original 26064-26082).
 * Browse: pose idle POR INDICE (cada luchador tiene su caracteristica,
 * verbatim del bundle) + respiracion sin(t*2.6+i*1.7).
 * Celebrate: brazos arriba + brinco (win && fest==="brazos").
 * La cola (apply/hip/squash/face) es la misma de fighter_animate.
 */
void fighter_menu(Fighter *f, float dt, int celebrate, float camYaw,int focus) {
    f->t += dt;
    int i = f->idx;

    /* mira a la camara con el desvio .2 del original (yaw ?? .2) */
    float ty = camYaw + 0.2f;
    float ly = ty - f->yaw;
    ly = atan2f(sinf(ly), cosf(ly));
    f->yaw += ly * (1.0f - expf(-14.0f * dt));

    Node *N = f->nodes;
    N[N_ROOT].pos = v3(0, 0, 0);
    N[N_ROOT].rot = v3(0, f->yaw, 0);
    N[N_ROOT].scl = v3(1, 1, 1);

    float *tg = f->tgt;
    memset(tg, 0, sizeof(float) * F_JOINTS * 3);
#define S(j, x, y, z) do { tg[(j)*3+0]=(x); tg[(j)*3+1]=(y); tg[(j)*3+2]=(z); } while (0)

    float s = sinf(f->t * 2.6f + (float)i * 1.7f);
    float r = sinf(f->t * 5.2f + (float)i);
    float g = 0.6f+s*.015f, d = 9.0f;

    /* b[16] (cola) en idle de menu: (0, 0, s*.25) */
    N[N_TAIL].rot.z = s * 0.25f;
    /* antebrazos neutrales (set(17,0,0,0), set(18,0,0,0)) */

    if (celebrate) {
        /* win + fest brazos: brazos arriba, brinco con |r| */
        S(J_CAPE,.5f+r*.12f,0,0);
        g = 0.6f + fabsf(r) * 0.2f;
        S(J_TORSO, -0.15f, 0, s * 0.08f);
        S(J_HEAD, -0.2f, 0, -s * 0.12f);
        S(J_ARML, 0, 0, -2.55f + r * 0.16f);
        S(J_ARMR, 0, 0,  2.55f - r * 0.16f);
        S(J_LEGL, 0, 0, -0.16f);
        S(J_LEGR, 0, 0,  0.16f);
    } else {
        /* idle "menu" per-indice (verbatim) */
        S(J_HIP, 0, 0, 0);
        switch (i) {
        case 0:  /* AJOLOTE: brazo derecho arriba (remolino) */
            S(J_TORSO, 0, 0.12f, s * 0.05f);
            S(J_HEAD, 0, 0.05f, s * 0.09f);
            S(J_ARML, 0, 0, -0.6f - s * 0.06f);
            S(J_ARMR, -0.3f, 0, 2.4f + r * 0.13f);
            break;
        case 1:  /* NOPALON: brazos cruzados firmes */
            S(J_TORSO, -0.1f + s * 0.02f, 0, 0);
            S(J_HEAD, 0.02f, s * 0.1f, 0);
            S(J_ARML, -1.0f, 1.0f, -0.35f);
            S(J_ARMR, -1.0f, -1.0f, 0.35f);
            break;
        case 2:  /* TECOLOTE: giro de cabeza de buho */
            S(J_TORSO, 0.05f, -0.15f, -s * 0.05f);
            S(J_HEAD, 0, sinf(f->t * 0.9f) > 0.55f ? 0.9f : -0.1f, s * 0.22f);
            S(J_ARML, 0.2f, 0, -1.15f + s * 0.1f);
            S(J_ARMR, 0.2f, 0, 0.7f - s * 0.08f);
            break;
        case 3:  /* CATRINA: pose elegante */
            S(J_TORSO, 0, s * 0.18f, s * 0.07f);
            S(J_HEAD, 0, -s * 0.12f, -s * 0.12f);
            S(J_ARML, 0.5f, 0, -0.95f);
            S(J_ARMR, -1.5f, 0, 1.0f + r * 0.1f);
            break;
        case 4:  /* JAGUAR: garras al frente */
            S(J_TORSO, 0.2f, 0, s * 0.04f);
            S(J_HEAD, -0.16f, s * 0.14f, 0);
            S(J_ARML, -1.7f + r * 0.12f, 0.3f, -0.35f);
            S(J_ARMR, -1.7f - r * 0.12f, -0.3f, 0.35f);
            break;
        default: /* TLACUACHE: jugarretas de cabeza */
            S(J_TORSO, 0.16f, 0, 0);
            S(J_HEAD, r * 0.04f, sinf(f->t * 1.6f) > 0 ? 0.35f : -0.35f, 0);
            S(J_ARML, -1.35f + r * 0.08f, 0.75f, -0.15f);
            S(J_ARMR, -1.35f - r * 0.08f, -0.75f, 0.15f);
            break;
        }
        S(J_LEGL, 0, 0, -0.17f);
        S(J_LEGR, 0, 0, 0.17f);
        S(J_CAPE, 0.18f + s * 0.05f, 0, 0);
    }
#undef S

    /* --- cola comun: apply + hip + squash + face (como animate) --- */
    float k = 1.0f - expf(-d * dt);
    for (int j = 0; j < F_JOINTS * 3; j++)
        f->cur[j] += (tg[j] - f->cur[j]) * k;

    N[N_HIP].rot   = v3(f->cur[0],  f->cur[1],  f->cur[2]);
    N[N_TORSO].rot = v3(f->cur[3],  f->cur[4],  f->cur[5]);
    N[N_HEAD].rot  = v3(f->cur[6],  f->cur[7],  f->cur[8]);
    N[N_ARML].rot  = v3(f->cur[9],  f->cur[10], f->cur[11]);
    N[N_ARMR].rot  = v3(f->cur[12], f->cur[13], f->cur[14]);
    N[N_LEGL].rot  = v3(f->cur[15], f->cur[16], f->cur[17]);
    N[N_LEGR].rot  = v3(f->cur[18], f->cur[19], f->cur[20]);
    N[N_CAPE].rot = v3(f->cur[21],f->cur[22],f->cur[23]);
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (g - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    float step=fminf(dt,.033f);
    f->sqv += (1.0f - f->sq) * 260.0f * step;
    f->sqv *= expf(-11.0f * step);
    f->sq += f->sqv * step;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz, sy, sxz);

    float eyeT=1, brow=celebrate?1:0, jaw=celebrate?.75f:0;
    float right=eyeT,gaze=0;
    if(!celebrate){
        if(!focus){
            brow=.5f;
            jaw=.35f;
        }else{
            gaze=focus<0?-.8f:.8f;
            if(i==1){eyeT=right=.8f;brow=.9f;}
            if(i==2){
                brow=-.35f;
                float phase=fmodf(f->t,4.8f);
                if(phase<1.2f){
                    eyeT=phase<.6f?.08f:1.1f;
                    right=phase<.6f?1.1f:.08f;
                }
            }
        }
    }
    face(f,dt,eyeT,brow,jaw,right,gaze);


    rig_update(f->nodes, F_NODE_COUNT);
}

/*
 * Festejos del menu/victoria (port verbatim de party() 26071-26085).
 * e = tiempo, fest: 0 brazos (va en fighter_menu), 1 cumbia, 2 forzudo,
 * 3 trompo, 4 lagartijas, 5 maroma (la rama else). Los set() escriben
 * targets que se suavizan con rate 9 como en idle(); en maroma el giro
 * de cadera se escribe DIRECTO (r(0,...) del original escribe cur+tgt).
 * Mood "win": ojos abiertos, ceja arriba, boca abierta (jaw .75).
 */
void fighter_party(Fighter *f, float dt, int fest, float camYaw) {
    f->t += dt;
    float e = f->t;

    float ty = camYaw + 0.2f;
    float ly = ty - f->yaw;
    ly = atan2f(sinf(ly), cosf(ly));
    f->yaw += ly * (1.0f - expf(-14.0f * dt));

    Node *N = f->nodes;
    N[N_ROOT].pos = v3(0, 0, 0);
    N[N_ROOT].rot = v3(0, f->yaw, 0);
    N[N_ROOT].scl = v3(1, 1, 1);

    float *tg = f->tgt;
    memset(tg, 0, sizeof(float) * F_JOINTS * 3);
#define S(j, x, y, z) do { tg[(j)*3+0]=(x); tg[(j)*3+1]=(y); tg[(j)*3+2]=(z); } while (0)

    /* party(e, s, r): s = sin lento, r = sin rapido */
    float s = sinf(e * 2.6f + (float)f->idx * 1.7f);
    float r = sinf(e * 5.2f + (float)f->idx);
    float a = sinf(e * 6.5f);
    float l = 0.6f;

    S(J_LEGL, 0, 0, -0.17f);
    S(J_LEGR, 0, 0, 0.17f);
    S(J_CAPE,.3f+r*.1f,0,0);
    N[N_TAIL].rot.z=s*.25f;

    if (fest == 1) {
        /* cumbia: cadera y hombros alternando, brazos ondulando */
        l += fabsf(a) * 0.07f;
        S(J_HIP, 0, a * 0.45f, a * 0.16f);
        S(J_TORSO, 0, -a * 0.3f, -a * 0.2f);
        S(J_HEAD, 0, a * 0.25f, a * 0.16f);
        S(J_ARML, -0.7f - a * 0.6f, 0, -0.75f);
        S(J_ARMR, -0.7f + a * 0.6f, 0, 0.75f);
        S(J_LEGL, a * 0.35f, 0, -0.2f);
        S(J_LEGR, -a * 0.35f, 0, 0.2f);
    } else if (fest == 2) {
        /* forzudo: doble biceps (pose 0) / flex alternado (1 y 2) */
        int o = (int)(e / 1.1f) % 3;
        float c = fabsf(a) * 0.12f;
        S(J_HIP, 0, o == 1 ? 0.55f : (o == 2 ? -0.55f : 0), 0);
        S(J_TORSO, o ? 0.12f : -0.12f, 0, 0);
        S(J_HEAD, -0.1f, o == 1 ? -0.5f : (o == 2 ? 0.5f : 0), 0);
        if (o) {
            S(J_ARML, -1.15f - c, 0.95f, -0.2f);
            S(J_ARMR, -1.15f - c, -0.95f, 0.2f);
        } else {
            S(J_ARML, 0, 0, -2.15f - c);
            S(J_ARMR, 0, 0, 2.15f + c);
        }
        S(J_LEGL, 0, 0, -0.28f);
        S(J_LEGR, 0, 0, 0.28f);
    } else if (fest == 3) {
        /* trompo: pirueta sobre un pie con brazos en T */
        S(J_HIP, 0, 0, 0);
        tg[1]=f->cur[1]=fmodf(e*9,2.f*(float)M_PI);
        S(J_CAPE,1.1f,0,0);
        S(J_TORSO, 0, 0, r * 0.06f);
        S(J_HEAD, 0.1f, 0, 0);
        S(J_ARML, 0, 0, -1.55f);
        S(J_ARMR, 0, 0, 1.55f);
        S(J_LEGL, 0, 0, -0.05f);
        S(J_LEGR, -0.7f, 0, 0.1f);
        l = 0.62f + fabsf(s) * 0.05f;
    } else if (fest == 4) {
        /* lagartijas: flexiones (hip baja y sube) */
        float o = 0.5f + 0.5f * sinf(e * 5.0f);
        l = 0.33f + o * 0.2f;
        S(J_CAPE,.1f,0,0);
        S(J_HIP, 1.32f - o * 0.12f, 0, 0);
        S(J_TORSO, 0, 0, 0);
        S(J_HEAD, -1.05f, 0, 0);
        S(J_ARML, -1.45f + (1.0f - o) * 0.5f, 0, -0.35f - (1.0f - o) * 0.5f);
        S(J_ARMR, -1.45f + (1.0f - o) * 0.5f, 0, 0.35f + (1.0f - o) * 0.5f);
        S(J_LEGL, 0.1f, 0, -0.1f);
        S(J_LEGR, 0.1f, 0, 0.1f);
    } else if (fest == 5) {
        /* maroma: salto mortal — giro de cadera directo mientras vuela */
        float o = fmodf(e, 1.7f) / 1.7f;
        float c = clampf((o - 0.22f) / 0.5f, 0, 1);
        float u = c * c * (3.0f - 2.0f * c);
        int h = (c > 0 && c < 1);
        l = 0.6f + sinf(c * (float)M_PI) * 1.05f
              - (o < 0.22f ? sinf(o / 0.22f * (float)M_PI) * 0.16f : 0);
        f->tgt[(J_HIP)*3+0] = f->cur[(J_HIP)*3+0] = fmodf(-2.0f * (float)M_PI * u, 2.0f * (float)M_PI);
        S(J_TORSO, h ? 0.35f : (o < 0.22f ? 0.3f : -0.1f), 0, 0);
        S(J_HEAD, h ? 0.3f : -0.1f, 0, 0);
        S(J_ARML, h ? -1.3f : 0, 0, h ? -0.3f : (o < 0.22f ? -0.4f : -2.3f));
        S(J_ARMR, h ? -1.3f : 0, 0, h ? 0.3f : (o < 0.22f ? 0.4f : 2.3f));
        S(J_LEGL, h ? -1.5f : 0, 0, -0.15f);
        S(J_LEGR, h ? -1.5f : 0, 0, 0.15f);
    } else {
        l=.6f+fabsf(r)*.2f;
        S(J_CAPE,.5f+r*.12f,0,0);
        S(J_LEGL,0,0,-.16f);
        S(J_LEGR,0,0,.16f);
        S(J_TORSO, -0.15f, 0, s * 0.08f);
        S(J_HEAD, -0.2f, 0, -s * 0.12f);
        S(J_ARML, 0, 0, -2.55f + r * 0.16f);
        S(J_ARMR, 0, 0, 2.55f - r * 0.16f);
    }
#undef S

    /* --- cola comun: apply rate 9 + hip + squash + face win --- */
    float k = 1.0f - expf(-9.0f * dt);
    for (int j = 0; j < F_JOINTS * 3; j++)
        f->cur[j] += (tg[j] - f->cur[j]) * k;

    N[N_HIP].rot   = v3(f->cur[0],  f->cur[1],  f->cur[2]);
    N[N_TORSO].rot = v3(f->cur[3],  f->cur[4],  f->cur[5]);
    N[N_HEAD].rot  = v3(f->cur[6],  f->cur[7],  f->cur[8]);
    N[N_ARML].rot  = v3(f->cur[9],  f->cur[10], f->cur[11]);
    N[N_ARMR].rot  = v3(f->cur[12], f->cur[13], f->cur[14]);
    N[N_LEGL].rot  = v3(f->cur[15], f->cur[16], f->cur[17]);
    N[N_LEGR].rot  = v3(f->cur[18], f->cur[19], f->cur[20]);
    N[N_CAPE].rot = v3(f->cur[21],f->cur[22],f->cur[23]);
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    f->hipCur=l;
    N[N_HIP].pos.y = f->hipCur;

    float step=fminf(dt,.033f);
    f->sqv += (1.0f - f->sq) * 260.0f * step;
    f->sqv *= expf(-11.0f * step);
    f->sq += f->sqv * step;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz, sy, sxz);

    /* face win: ojos abiertos, ceja 1, boca .75 */
    float eyeT = 1.0f, brow = 1.0f, jaw = 0.75f;
    face(f,dt,eyeT,brow,jaw);

    rig_update(f->nodes, F_NODE_COUNT);
}
