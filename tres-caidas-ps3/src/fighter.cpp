/*
 * Luchador procedural — port de Pl/Ll/Lu/kE del original (Fase 3).
 *
 * Rig y pivotes REALES (Mt/Ud/BE/kE del bundle):
 *   hip (.6) -> torso (.62) -> head (1.08; centro de la bola = xt 1.42)
 *   armL/R (+-.44, 1.02) -> foreL/R (+-.545, .77)
 *   legL/R (+-.18, .5)  |  tail (0,.5,-.25)  |  cara: ojos/pupilas/brow/
 *   jaw/ears colgados de head. TODA la geometria se coloca en espacio
 *   absoluto del personaje (como en el bundle, donde las primitivas usan
 *   coords absolutas con tag de hueso) y part_abs() la convierte a
 *   local del nodo: BIND[node] - abs.
 *
 * update()/apply()/face() portados verbatim: set(k) usa slots = huesos
 * Mt (0 hip, 1 torso, 2 head, 3 armL, 4 armR, 5 legL, 6 legR, 7 cape,
 * 17/18 foreL/R = 0 en gameplay). Euler Rx*Ry*Rz = three.js XYZ.
 *
 * Paletas: las base _t (ff4b97...) son remapeadas por el shader GE del
 * original (uFr -> uTo); usamos los colores remapeados como aprox del
 * look final en pantalla.
 */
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
const char *SKIN_NAMES[9] = {
    "ORIGINAL", "RAYO", "DONA", "SARAPE", "TALAVERA",
    "MEDIANOCHE", "FLAMAS", "ALEBRIJE", "ORO MACIZO"
};
const uint32_t SKIN_C[9][3] = {
    { 0, 0, 0 },                                        /* original: usa PALS */
    { 0x1fc26a, 0xe4ffd4, 0x43163c },                   /* rayo */
    { 0x74303a, 0xffe6c9, 0x3d1420 },                   /* dona */
    { 0xd8202f, 0xfff3df, 0x0c5f6c },                   /* sarape */
    { 0xf3f6ff, 0xdbe6ff, 0x1c3fb4 },                   /* talavera */
    { 0x2b2670, 0xffe79a, 0x120e3a },                   /* medianoche */
    { 0x33202e, 0xffd9a0, 0xc4231f },                   /* flamas */
    { 0xe3177d, 0xffe98a, 0x0a8f97 },                   /* alebrije */
    { 0xffc21f, 0xfff7cf, 0xa35c06 },                   /* oro macizo */
};
const uint8_t SKIN_FULL[9] = { 1, 1, 1, 0, 1, 1, 0, 1, 1 };

/* --- FESTEJOS (port de Or, lista de festejos 24954-24995) --- */
const char *FEST_NAMES[6] = {
    "BRAZOS ARRIBA", "CUMBIA", "FORZUDO", "TROMPO", "LAGARTIJAS", "MAROMA"
};

typedef struct {
    uint32_t main, soft, deep, skin;
    float eye_x, eye_y;          /* ay.eye (angulos de ojos) */
    float ear_x, ear_y, ear_z;   /* ay.ear                   */
    float jaw_p;                 /* ay.jaw (pitch de boca)   */
} Pal;

static const Pal PALS[6] = {
    { 0xf59fc0, 0xfde7f3, 0xcd6091, 0xffe8d6,  .50f, .14f,  .42f,  .06f, -.05f, -.50f },
    { 0xfff3d6, 0xbde3d9, 0x1e8fa0, 0xeee3c8,  .42f, .20f,  .36f,  .30f, -.05f, -.50f },
    { 0xefe6d8, 0xf8f4ec, 0x3a3546, 0xe8d9be,  .40f, .10f,  .30f,  .34f, -.02f,  0.0f },
    { 0xf7f1e6, 0xc7cfdd, 0x39394a, 0x2b2320,  .40f, .11f,  .44f,  .26f,  .02f, -.54f },
    { 0x1b1f26, 0x3c4552, 0xe8c15c, 0xffe3c2,  .42f, .14f,  .32f,  .30f, -.03f,  0.0f },
    { 0x4a4e69, 0xc3cadb, 0x28282e, 0xf3d9c0,  .44f, .16f,  .34f,  .28f, -.03f,  0.0f },
};

static Fighter *B;
static float BIND[F_NODE_COUNT][3];

static V3 v(float x, float y, float z) { return v3(x, y, z); }
static const V3 ZR = { 0, 0, 0 }, UN = { 1, 1, 1 };

/* posicion de superficie de cabeza: lr(lon, lat, t) del original
   (Od = .52; escalas 1.04 / .96 / .98 de la bola) */
static void lr(float lon, float lat, float t, float out[3]) {
    float cl = cosf(lat);
    out[0] = sinf(lon) * cl * 0.541f * t;
    out[1] = 1.42f + sinf(lat) * 0.499f * t;
    out[2] = cosf(lon) * cl * 0.510f * t;
}

static void part(Mesh *m, int node, V3 pos, V3 rot, V3 scl) {
    if (B->nparts >= F_PART_COUNT || B->npool >= F_MESH_COUNT) {
        mesh_free(m);
        return;
    }
    B->pool[B->npool++] = m;
    Part *p = &B->parts[B->nparts++];
    p->mesh = m;
    p->node = node;
    p->tint = 0xffffff;
    mat4_compose(&p->local, pos, rot, scl);
}

/* parte en coordenadas ABSOLUTAS del personaje, colgada de node */
static void part_abs(Mesh *m, int node, float ax, float ay, float az, V3 rot, V3 scl) {
    part(m, node, v(ax - BIND[node][0], ay - BIND[node][1], az - BIND[node][2]), rot, scl);
}

/* esfera (we): LOD por tamano */
static void sph_a(float rad, float ax, float ay, float az, uint32_t rgb, int node,
                  V3 rot, V3 scl) {
    Mesh *m = mesh_new();
    if (rad >= .28f) mesh_uv_sphere(m, rad, 6, 5, rgb);
    else if (rad >= .09f) mesh_uv_sphere(m, rad, 6, 3, rgb);
    else mesh_uv_sphere(m, rad, 5, 3, rgb);
    part_abs(m, node, ax, ay, az, rot, scl);
}
static void sphp(float rad, float ax, float ay, float az, uint32_t rgb, int node) {
    sph_a(rad, ax, ay, az, rgb, node, ZR, UN);
}
/* tubo entre 2 puntos absolutos (Hi) */
static void tub_a(float x0, float y0, float z0, float x1, float y1, float z1,
                  float r0, float r1, uint32_t rgb, int node) {
    float p0[3] = { x0 - BIND[node][0], y0 - BIND[node][1], z0 - BIND[node][2] };
    float p1[3] = { x1 - BIND[node][0], y1 - BIND[node][1], z1 - BIND[node][2] };
    Mesh *m = mesh_new();
    mesh_seg_tube(m, p0, p1, r0, r1, 4, rgb);
    part(m, node, ZR, ZR, UN);
}
/* lathe anclado en (ax,ay,az) (so) */
static void lat_a(const float pts[][2], int np, int seg, float ax, float ay, float az,
                  uint32_t rgb, int node, V3 scl) {
    Mesh *m = mesh_new();
    mesh_lathe(m, pts, np, seg, rgb);
    part_abs(m, node, ax, ay, az, ZR, scl);
}

/* ------------------------------------------------------------ cuerpo
   port de Pl(n, e, e.main, e.deep): t = main (pantalon), i = deep
   (botas), s = skin (torso/brazos). Coords absolutas verbatim. */
static void build_body(int k, const Pal *P) {
    uint32_t mainc = P->main, soft = P->soft, deep = P->deep, skin = P->skin;

    /* pelvis (lathe, hueso hip) */
    static const float GUT[][2] = {
        { 0, -.30f }, { .19f, -.295f }, { .27f, -.27f },
        { .325f, -.20f }, { .345f, -.09f }, { .34f, 0 }
    };
    lat_a(GUT, 6, 8, 0, .62f, 0, mainc, N_HIP, v(1, 1, .86f));

    /* torso (lathe, hueso torso) */
    static const float TORSO[][2] = {
        { .32f, 0 }, { .335f, .08f }, { .385f, .18f }, { .445f, .29f },
        { .44f, .37f }, { .385f, .45f }, { .275f, .505f }, { .14f, .532f },
        { 0, .54f }
    };
    lat_a(TORSO, 9, 10, 0, .6f, 0, skin, N_TORSO, v(1, 1, .82f));

    /* ombligo: disco + emblema + bolita (abs y=.61) */
    sph_a(.095f, 0, .61f, .31f, soft, N_TORSO, v(1.5708f, 0, 0), v(1.25f, 1, .42f));
    sphp(.045f, 0, .61f, .335f, mainc, N_TORSO);

    for (int r = -1; r <= 1; r += 2) {
        int arm = r < 0 ? N_ARML : N_ARMR;
        int fore = r < 0 ? N_FORL : N_FORR;
        int leg = r < 0 ? N_LEGL : N_LEGR;

        /* pectoral (k != CATRINA) */
        if (k != 3)
            sph_a(.17f, r * .16f, .915f, .295f, skin, N_TORSO,
                  v(0, r * .3f, r * .1f), v(1.12f, .68f, .4f));

        /* brazo: hombro, tubo, codo, antebrazo, puño, guante */
        sphp(.175f, r * .455f, .995f, 0, skin, arm);
        tub_a(r * .46f, .99f, 0, r * .548f, .755f, .02f, .145f, .105f, skin, arm);
        sph_a(.122f, r * .522f, .875f, .035f, skin, arm, ZR, v(1, 1.2f, 1));
        tub_a(r * .548f, .755f, .02f, r * .582f, .62f, .038f, .108f, .138f, skin, fore);
        sph_a(.146f, r * .584f, .632f, .037f, soft, fore, v(0, 0, r * .2f), v(1, 1.04f, .68f));
        sph_a(.175f, r * .6f, .5f, .055f, mainc, fore, ZR, v(.97f, .92f, 1.04f));

        /* pierna: muslo (pantalon), rodilla, media, bota (deep), zapato */
        tub_a(r * .175f, .52f, 0, r * .18f, .44f, .008f, .168f, .138f, mainc, leg);
        sphp(.138f, r * .18f, .34f, .005f, mainc, leg);
        sph_a(.105f, r * .18f, .355f, .11f, soft, leg, ZR, v(1, 1.1f, .5f));
        static const float BOOT[][2] = { { .13f, 0 }, { .142f, .06f }, { .168f, .17f }, { .176f, .23f } };
        lat_a(BOOT, 4, 6, r * .18f, .08f, 0, deep, leg, UN);
        sph_a(.18f, r * .185f, .11f, .07f, deep, leg, ZR, v(.95f, .66f, 1.4f));

        /* extras de brazo por luchador (Pl, verbatim) */
        if (k == 0)
            for (int j = 0; j < 2; j++)
                sph_a(.05f, r * (.56f + j * .04f), 1.08f - j * .1f, -.03f, deep, arm,
                      v(0, 0, -r * (.7f + j * .35f)), v(1, 3.2f, 1));
        if (k == 1)
            for (int j = 0; j < 5; j++)
                sph_a(.02f, r * (.5f + (j % 3) * .07f), 1.15f - j * .055f,
                      (j % 2 - .5f) * .14f, 0xfff3c4, arm,
                      v((j % 2 - .5f) * .9f, 0, -r * (.4f + j * .25f)), v(1, 3, 1));
        if (k == 2)
            for (int j = 0; j < 3; j++)
                sph_a(.1f, r * (.55f + j * .045f), 1.07f - j * .095f, 0,
                      (j % 2) ? soft : mainc, arm, v(0, 0, r * .55f), v(.55f, 1.25f, 1));
        if (k == 4)
            for (int j = 0; j < 3; j++) {
                static const float PT[3][3] = { { .6f, 1.05f, .06f }, { .57f, .92f, .11f }, { .5f, 1.14f, .08f } };
                sphp(.042f, r * PT[j][0], PT[j][1], PT[j][2], deep, arm);
            }
    }

    /* CATRINA: cinturon de 12 esferas (abs y=.53) */
    if (k == 3)
        for (int j = 0; j < 8; j++) {
            float u = j / 8.0f * 6.2832f;
            sph_a(.095f, sinf(u) * .345f, .53f, cosf(u) * .3f,
                  (j % 2) ? soft : deep, N_HIP, v(0, u, 0), v(.9f, .8f, .65f));
        }
    /* TLACUACHE: flecos al frente del pecho */
    if (k == 5)
        for (int j = -3; j <= 3; j++)
            sph_a(.055f, j * .065f, 1.055f - (j < 0 ? -j : j) * .012f,
                  .27f - j * j * .008f, soft, N_TORSO,
                  v(3.49f, 0, j * .12f), v(1, 3, 1));
}

/* ------------------------------------------------------------ cabeza
   bola-mascara (Ll) + ojos (Lu) + boca/jaw + extras por luchador */
static void build_head(int k, const Pal *P) {
    uint32_t mainc = P->main, soft = P->soft, deep = P->deep, skin = P->skin;
    uint32_t gt = 0x2a2a33, white = 0xfffaf0;
    float e0[3], e1[3];

    /* bola: we(Od, 44, 32) s(1.04,.96,.98) en (0,1.42,0) */
    sph_a(.52f, 0, 1.42f, 0, mainc, N_HEAD, ZR, v(1.04f, .96f, .98f));

    /* ojos (Lu): base soft + rim gt en head; blanco en eye; pupila + brillo en pup */
    float ex = P->eye_x, ey = P->eye_y;
    lr(-ex, ey, .985f, e0); lr(-ex, ey, .992f, e1);
    sph_a(.172f, e0[0], e0[1], e0[2], soft, N_HEAD, ZR, v(1, 1.23f, .29f));
    sph_a(.147f, e1[0], e1[1], e1[2], gt, N_HEAD, ZR, v(1, 1.22f, .35f));
    lr(ex, ey, .985f, e0); lr(ex, ey, .992f, e1);
    sph_a(.172f, e0[0], e0[1], e0[2], soft, N_HEAD, ZR, v(1, 1.23f, .29f));
    sph_a(.147f, e0[0], e0[1], e0[2], gt, N_HEAD, ZR, v(1, 1.22f, .35f));
    (void)e1;
    lr(-ex, ey, 1, e0);
    sph_a(.13f, e0[0], e0[1], e0[2], white, N_EYEL, ZR, v(1, 1.23f, .46f));
    lr(ex, ey, 1, e0);
    sph_a(.13f, e0[0], e0[1], e0[2], white, N_EYER, ZR, v(1, 1.23f, .46f));
    lr(-(ex - .05f), ey - .02f, 1.055f, e0);
    sph_a(.0585f, e0[0], e0[1], e0[2], gt, N_PUPL, ZR, v(1, 1.15f, .85f));
    lr(-(ex - .05f) + .05f, ey + .07f, 1.11f, e0);
    sphp(.02f, e0[0], e0[1], e0[2], white, N_PUPL);
    lr(ex - .05f, ey - .02f, 1.055f, e0);
    sph_a(.0585f, e0[0], e0[1], e0[2], gt, N_PUPR, ZR, v(1, 1.15f, .85f));
    lr(ex - .05f + .05f, ey + .07f, 1.11f, e0);
    sphp(.02f, e0[0], e0[1], e0[2], white, N_PUPR);

    switch (k) {
    case 0: {
        /* AJOLOTE: boca + lengua + agallas con frills */
        lr(0, -.38f, .95f, e0);
        sph_a(.36f, e0[0], e0[1], e0[2], soft, N_HEAD, ZR, v(1, .55f, .19f));
        sphp(.07f, 0, 1.20f, .42f, 0x7d1030, N_JAW);
        sphp(.05f, 0, 1.16f, .46f, 0xff7fa8, N_JAW);
        for (int r = -1; r <= 1; r += 2) {
            int ear = r < 0 ? N_EARL : N_EARR;
            for (int j = 0; j < 3; j++) {
                float s = .62f - j * .52f;
                float a = 1.42f + sinf(s) * .4f;
                float l = .52f - (j < .6f ? (.6f - j) : (j - .6f)) * .06f;
                float mx = r * (P->ear_x + .12f);
                float my = 1.42f + P->ear_y;
                float mz = P->ear_z;
                float tx = r * (P->ear_x + .12f + cosf(s) * l * .5f);
                float ty = a;
                float tz = P->ear_z - .05f;
                tub_a(mx, my, mz, tx, ty, tz, .085f, .03f, mainc, ear);
                sph_a(.035f, tx, ty, tz, 0xff86b8, ear, ZR, v(1, 2.2f, 1));
            }
        }
        break;
    }
    case 1: {
        /* NOPALÓN: cresta + pico + papada */
        sph_a(.08f, 0, 1.66f, .10f, deep, N_HEAD, ZR, v(1, 1.15f, 1));
        sph_a(.08f, 0, 1.72f, 0, deep, N_HEAD, ZR, v(1, 1.15f, 1));
        sph_a(.08f, 0, 1.66f, -.10f, deep, N_HEAD, ZR, v(1, 1.15f, 1));
        tub_a(0, 1.40f, .30f, 0, 1.32f, .50f, .09f, .012f, 0x3d3b47, N_HEAD);
        tub_a(0, 1.28f, .34f, 0, 1.22f, .46f, .06f, .01f, 0x3d3b47, N_HEAD);
        sphp(.06f, 0, 1.16f, .30f, deep, N_HEAD);
        break;
    }
    case 2: {
        /* TECOLOTE: hocico en jaw + cuernos en abanico */
        sph_a(.16f, 0, 1.22f, .30f, deep, N_JAW, ZR, v(1, .75f, 1.25f));
        for (int r = -1; r <= 1; r += 2)
            for (int j = 0; j < 3; j++)
                sph_a(.1f - j * .025f, r * (.2f + j * .1f), 1.76f + j * .07f,
                      -.06f - j * .06f, 0x22c1a8, N_HEAD, ZR, v(1, 1.6f, 1));
        break;
    }
    case 3: {
        /* CATRINA: hocico rosa en jaw + fosas + cuernos crema */
        sph_a(.17f, 0, 1.24f, .34f, 0xc94c4c, N_JAW, ZR, v(1, .8f, 1.2f));
        sphp(.035f, -.06f, 1.28f, .50f, deep, N_JAW);
        sphp(.035f, .06f, 1.28f, .50f, deep, N_JAW);
        sph_a(.07f, -.2f, 1.84f, -.05f, soft, N_HEAD, ZR, v(1, 1.5f, 1));
        sph_a(.07f, .2f, 1.84f, -.05f, soft, N_HEAD, ZR, v(1, 1.5f, 1));
        break;
    }
    case 4: {
        /* JAGUAR: pico + capucha de bolitas */
        tub_a(0, 1.38f, .30f, 0, 1.26f, .52f, .11f, .02f, deep, N_HEAD);
        tub_a(0, 1.26f, .52f, 0, 1.22f, .46f, .03f, .005f, deep, N_HEAD);
        for (int j = 0; j < 7; j++) {
            float a = j / 7.0f * 6.2832f;
            sphp(.075f, sinf(a) * .32f, 1.66f + cosf(a) * .10f, cosf(a) * .32f * .87f,
                 skin, N_HEAD);
        }
        break;
    }
    default: {
        /* TLACUACHE: cuernos espiral + cola (hueso tail) */
        for (int r = -1; r <= 1; r += 2)
            for (int j = 0; j < 3; j++)
                sph_a(.12f - j * .03f, r * (.3f + j * .06f), 1.72f - j * .02f,
                      -.1f - j * .08f, 0xf4a259, N_HEAD, ZR, v(1, 1.4f, 1));
        for (int j = 0; j < 3; j++)
            sph_a(.08f - j * .015f, 0, .52f - j * .10f, -.34f - j * .05f,
                  deep, N_TAIL, ZR, UN);
        break;
    }
    }
}

void fighter_free(Fighter *f) {
    for (int i = 0; i < f->npool; i++)
        mesh_free(f->pool[i]);
    f->npool = 0;
    f->nparts = 0;
}

static void fighter_build_pal(Fighter *f, int idx, const Pal *P) {
    Mesh *old[F_MESH_COUNT];
    int nold = f->npool;
    if (nold < 0 || nold > F_MESH_COUNT) nold = 0;
    memcpy(old, f->pool, sizeof(Mesh *) * nold);
    memset(f, 0, sizeof(Fighter));
    for (int i = 0; i < nold; i++)
        mesh_free(old[i]);

    f->idx = idx;
    f->sq = 1.0f;
    f->hipCur = 0.6f;
    f->eyeCur = 1.0f;
    f->blinkT = 1.0f + (rand() % 200) / 100.0f;

    B = f;

    /* BIND = BE del original (pivotes reales) */
    static const float BE0[F_NODE_COUNT][3] = {
        { 0, 0, 0 },         /* root extra (squash/pos) */
        { 0, .6f, 0 },       /* hip   (BE0) */
        { 0, .62f, 0 },      /* torso (BE1) */
        { 0, 1.08f, 0 },     /* head  (BE2) — pivote cuello */
        { 0, 0, 0 }, { 0, 0, 0 },          /* ojos (kE) */
        { 0, 1.42f, 0 }, { 0, 1.42f, 0 },  /* pupilas (kE [0,xt,0]) */
        { 0, 1.42f, 0 },                   /* brow (kE) */
        { 0, 0, 0 },                       /* jaw (kE) */
        { 0, 0, 0 }, { 0, 0, 0 },          /* ears (kE) */
        { -.44f, 1.02f, 0 }, { .44f, 1.02f, 0 },
        { -.545f, .77f, .02f }, { .545f, .77f, .02f },
        { -.18f, .5f, 0 }, { .18f, .5f, 0 },
        { 0, .5f, -.25f },   /* tail (kE) */
    };
    static const int PAR[F_NODE_COUNT] = {
        -1, 0, 1, 2, 3, 3, 4, 5, 3, 3, 3, 3, 2, 2, 12, 13, 1, 1, 1
    };
    memcpy(BIND, BE0, sizeof(BE0));

    float e[3];
    lr(-P->eye_x, P->eye_y, 1, e);
    BIND[N_EYEL][0] = e[0]; BIND[N_EYEL][1] = e[1]; BIND[N_EYEL][2] = e[2];
    lr(P->eye_x, P->eye_y, 1, e);
    BIND[N_EYER][0] = e[0]; BIND[N_EYER][1] = e[1]; BIND[N_EYER][2] = e[2];
    if (idx == 2)      { BIND[N_JAW][1] = 1.30f; BIND[N_JAW][2] = .50f; }
    else if (idx == 4) { BIND[N_JAW][1] = 1.18f; BIND[N_JAW][2] = .42f; }
    else if (idx == 5) { BIND[N_JAW][1] = 1.16f; BIND[N_JAW][2] = .48f; }
    else {
        lr(0, P->jaw_p, 1, e);
        BIND[N_JAW][1] = e[1]; BIND[N_JAW][2] = e[2];
    }
    BIND[N_EARL][0] = -P->ear_x; BIND[N_EARL][1] = 1.42f + P->ear_y; BIND[N_EARL][2] = P->ear_z;
    BIND[N_EARR][0] =  P->ear_x; BIND[N_EARR][1] = 1.42f + P->ear_y; BIND[N_EARR][2] = P->ear_z;

    for (int i = 0; i < F_NODE_COUNT; i++) {
        int pa = PAR[i];
        if (pa < 0) rig_init(&f->nodes[i], -1, v(BIND[i][0], BIND[i][1], BIND[i][2]));
        else rig_init(&f->nodes[i], pa,
                      v(BIND[i][0] - BIND[pa][0], BIND[i][1] - BIND[pa][1],
                        BIND[i][2] - BIND[pa][2]));
    }

    build_body(idx, P);
    build_head(idx, P);

    rig_update(f->nodes, F_NODE_COUNT);
    B = 0;
}

void fighter_poke(Fighter *f, float e) {
    f->sqv += e;
}

/* ------------------------------------------------------------------
 * fighter_animate(): port verbatim de update(e,t,i,s,r,a) del bundle
 * (lineas 26090+). set(k) con k = hueso Mt; HE = [0..7,17,18].
 * ------------------------------------------------------------------ */void fighter_build_ext(Fighter *f, int idx, int skin) {
    Pal P = PALS[idx];
    if (skin > 0 && skin < 9) {
        P.main = SKIN_C[skin][0];
        P.soft = SKIN_FULL[skin] ? SKIN_C[skin][1] : P.soft;
        P.deep = SKIN_C[skin][2];
    }
    fighter_build_pal(f, idx, &P);
}

void fighter_build(Fighter *f, int idx) {
    fighter_build_ext(f, idx, 0);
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
    memset(tg, 0, sizeof(float) * F_JOINTS * 3);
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
    /* slot 7 = cape: sin malla, se ignora */
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    /* b[0].position.y = lerp exp(-24*dt) hacia g */
    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (g - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    /* squash & stretch */
    f->sqv += (1.0f - f->sq) * 260.0f * dt;
    f->sqv *= expf(-11.0f * dt);
    f->sq += f->sqv * dt;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz*s->scale, sy*s->scale, sxz*s->scale);

    /* face(a): parpadeo + expresion */
    f->blinkT -= dt;
    if (f->blinkT < 0) {
        f->blinkV = 1;
        float rn = rand() / (float)RAND_MAX;
        f->blinkT = (rn < 0.2f) ? 0.22f : 1.6f + rn * 3.4f;
    }
    f->blinkV -= dt * 7.5f;
    if (f->blinkV < 0) f->blinkV = 0;
    float bl = 1.0f - sinf(clampf(f->blinkV, 0, 1) * (float)M_PI);
    f->eyeCur += (eyeT - f->eyeCur) * (1.0f - expf(-26.0f * dt));
    float ey = f->eyeCur * bl;
    if (ey < 0.07f) ey = 0.07f;
    N[N_EYEL].scl.y = ey;
    N[N_EYER].scl.y = ey;

    f->jawCur += (jaw - f->jawCur) * (1.0f - expf(-26.0f * dt));
    N[N_JAW].scl.y = 1.0f + f->jawCur * 0.5f;
    N[N_BROW].rot.x = -brow * 0.16f;

    /* orejas: vaiven (spring aproximado de face()) */
    float gs = sinf(f->t * 3.1f) * 0.10f;
    N[N_EARL].rot.x = gs;
    N[N_EARR].rot.x = -gs;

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
void fighter_menu(Fighter *f, float dt, int celebrate, float camYaw) {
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
    float g = 0.6f, d = 9.0f;

    /* b[16] (cola) en idle de menu: (0, 0, s*.25) */
    N[N_TAIL].rot.z = s * 0.25f;
    /* antebrazos neutrales (set(17,0,0,0), set(18,0,0,0)) */

    if (celebrate) {
        /* win + fest brazos: brazos arriba, brinco con |r| */
        d = 12.0f;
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
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (g - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    f->sqv += (1.0f - f->sq) * 260.0f * dt;
    f->sqv *= expf(-11.0f * dt);
    f->sq += f->sqv * dt;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz, sy, sxz);

    /* face: en menu ojos abiertos, ceja/boca neutrales */
    float eyeT = 1.0f, brow = 0.0f, jaw = 0.0f;
    f->blinkT -= dt;
    if (f->blinkT < 0) {
        f->blinkV = 1;
        float rn = rand() / (float)RAND_MAX;
        f->blinkT = (rn < 0.2f) ? 0.22f : 1.6f + rn * 3.4f;
    }
    f->blinkV -= dt * 7.5f;
    if (f->blinkV < 0) f->blinkV = 0;
    float bl = 1.0f - sinf(clampf(f->blinkV, 0, 1) * (float)M_PI);
    f->eyeCur += (eyeT - f->eyeCur) * (1.0f - expf(-26.0f * dt));
    float ey = f->eyeCur * bl;
    if (ey < 0.07f) ey = 0.07f;
    N[N_EYEL].scl.y = ey;
    N[N_EYER].scl.y = ey;
    f->jawCur += (jaw - f->jawCur) * (1.0f - expf(-26.0f * dt));
    N[N_JAW].scl.y = 1.0f + f->jawCur * 0.5f;
    N[N_BROW].rot.x = -brow * 0.16f;
    float gs = sinf(f->t * 3.1f) * 0.10f;
    N[N_EARL].rot.x = gs;
    N[N_EARR].rot.x = -gs;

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
    /* set(7,...) = cape (sin malla: se ignora) */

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
        f->tgt[(J_TORSO)*3+1] = f->cur[(J_TORSO)*3+1] = e * 9.0f;  /* giro directo */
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
        /* fest 0: brazos (el de fighter_menu) */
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
    N[N_FORL].rot  = v3(f->cur[24], f->cur[25], f->cur[26]);
    N[N_FORR].rot  = v3(f->cur[27], f->cur[28], f->cur[29]);

    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (l - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    f->sqv += (1.0f - f->sq) * 260.0f * dt;
    f->sqv *= expf(-11.0f * dt);
    f->sq += f->sqv * dt;
    float sy = f->sq < 0.16f ? 0.16f : f->sq;
    float sxz = 1.0f / sqrtf(sy);
    N[N_ROOT].scl = v3(sxz, sy, sxz);

    /* face win: ojos abiertos, ceja 1, boca .75 */
    float eyeT = 1.0f, brow = 1.0f, jaw = 0.75f;
    f->blinkT -= dt;
    if (f->blinkT < 0) {
        f->blinkV = 1;
        float rn = rand() / (float)RAND_MAX;
        f->blinkT = (rn < 0.2f) ? 0.22f : 1.6f + rn * 3.4f;
    }
    f->blinkV -= dt * 7.5f;
    if (f->blinkV < 0) f->blinkV = 0;
    float bl = 1.0f - sinf(clampf(f->blinkV, 0, 1) * (float)M_PI);
    f->eyeCur += (eyeT - f->eyeCur) * (1.0f - expf(-26.0f * dt));
    float ey = f->eyeCur * bl;
    if (ey < 0.07f) ey = 0.07f;
    N[N_EYEL].scl.y = ey;
    N[N_EYER].scl.y = ey;
    f->jawCur += (jaw - f->jawCur) * (1.0f - expf(-26.0f * dt));
    N[N_JAW].scl.y = 1.0f + f->jawCur * 0.5f;
    N[N_BROW].rot.x = -brow * 0.16f;
    float gs = sinf(f->t * 3.1f) * 0.10f;
    N[N_EARL].rot.x = gs;
    N[N_EARR].rot.x = -gs;

    rig_update(f->nodes, F_NODE_COUNT);
}
