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

const char *FIGHTER_NAMES[8] = {
    "AJOLOTE", "NOPALON", "TECOLOTE", "CATRINA", "JAGUAR", "TLACUACHE",
    "COYOTE", "MARIACHI"
};
const char *FIGHTER_NICKS[8] = {
    "El remolino de Xochimilco",
    "La espina que no se dobla",
    "El ojo de la medianoche",
    "La elegancia eterna",
    "La garra de la selva",
    "El muertito mentiroso",
    "La cola que nunca falla",
    "La serenata mortal"
};

/* gritos del original (_t[].grito; 'i' = signo de exclamacion de apertura,
   convencion del port por la fuente) y color main del roster (_t[].main) */
const char *FIGHTER_GRITOS[8] = {
    "iYUJU!", "iAJUA!", "iUUU!", "iOLE!", "iGRRRR!", "iTARAN!",
    "iAUUU!", "iAYAYAY!"
};
const uint32_t FIGHTER_MAIN[8] = {
    0xff4b97, 0x17a34f, 0x2a4be0, 0x8b35d9, 0xf79a14, 0x14bdb4,
    0xc65a2c, 0x37333f
};

/* --- SKINS (port de Fr, lista de trajes del original 24878-24949) ---
   c[0]=main c[1]=soft c[2]=deep; full=1 repinta todo el cuerpo,
   m:2 (full=0) repinta solo main+deep (sarape/flamas: telas). */
const char *SKIN_NAMES[11] = {
    "ORIGINAL", "RAYO", "DONA", "SARAPE", "TALAVERA",
    "MEDIANOCHE", "FLAMAS", "ALEBRIJE", "ORO MACIZO",
    "CEMPAS\332CHIL", "PANTE\323N REAL"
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
    { 0x7b2d8e, 0xffcf3f, 0x0a8f97 },                   /* cempasúchil */
    { 0x26201c, 0xffc21f, 0xe7549c },                   /* panteón real */
};
const uint8_t SKIN_FULL[11] = { 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1 };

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

static const Pal PALS[8] = {
    { 0xf59fc0, 0xfde7f3, 0xcd6091, 0xffe8d6,  .50f, .14f,  .42f,  .06f, -.05f, -.50f },
    { 0x17a34f, 0xbde3d9, 0x1e7a3c, 0xeee3c8,  .42f, .20f,  .36f,  .30f, -.05f, -.50f },
    { 0x2a4be0, 0xf8f4ec, 0x3a3546, 0xe8d9be,  .40f, .10f,  .30f,  .34f, -.02f,  0.0f },
    { 0x8b35d9, 0xc7cfdd, 0x5b21b6, 0x2b2320,  .40f, .11f,  .44f,  .26f,  .02f, -.54f },
    { 0xf79a14, 0x3c4552, 0x6e421c, 0xffe3c2,  .42f, .14f,  .32f,  .30f, -.03f,  0.0f },
    { 0x14bdb4, 0xc3cadb, 0x0d7a74, 0xf3d9c0,  .44f, .16f,  .34f,  .28f, -.03f,  0.0f },
    { 0xcf7434, 0xf3e3c3, 0x6e4525, 0xd9a768,  .44f, .14f,  .30f,  .40f, -.02f,  0.0f },
    { 0x23212b, 0xf5efdd, 0x17161d, 0xe9e2cf,  .42f, .12f,  .34f,  .28f, -.03f,  0.0f },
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
    int axo_orig = (k == 0 && mainc == 0xf59fc0);
    if (axo_orig) skin = 0x9c6b40;   /* torso cafe del Ajolote clasico */
    int tlac_orig = (k == 5 && mainc == 0x14bdb4);
    if (tlac_orig) skin = 0xb9bdc7;   /* torso gris del Tlacuache clasico */
    if (k == 5 && mainc == 0xd8202f) skin = 0xb9bdc7;   /* Sarape: pelaje gris */
    int jag_orig = (k == 4 && mainc == 0xf79a14);
    if (jag_orig) skin = 0xc07f30;   /* pelaje cafe del Jaguar clasico */
    if (k == 4 && mainc == 0xd8202f) skin = 0xd9a06a;   /* Sarape: torso tan */
    int catr_orig = (k == 3 && mainc == 0x8b35d9);
    if (catr_orig) skin = 0xd9a06a;   /* brazos descubiertos de la Catrina */
    if (k == 3 && mainc == 0xd8202f) skin = 0xc98f5f;   /* Sarape: torso tan */
    int teco_orig = (k == 2 && mainc == 0x2a4be0);
    if (teco_orig) skin = 0xd9b48f;   /* pecho descubierto del Tecolote */
    if (k == 2 && mainc == 0xd8202f) skin = 0xd9b48f;   /* Sarape: pecho tan */
    int nopal_orig = (k == 1 && mainc == 0x17a34f);
    if (nopal_orig) skin = 0xb26a35;   /* torso cafe descubierto (Original) */
    if (k == 1 && mainc == 0xd8202f) skin = 0xc98f5f;   /* Sarape: torso tan */
    uint32_t torsoc = catr_orig ? mainc : skin;
    uint32_t pantsc = jag_orig ? 0x7a4a1f : mainc;

    /* pelvis (lathe, hueso hip) */
    static const float GUT[][2] = {
        { 0, -.30f }, { .19f, -.295f }, { .27f, -.27f },
        { .325f, -.20f }, { .345f, -.09f }, { .34f, 0 }
    };
    lat_a(GUT, 6, 8, 0, .62f, 0, pantsc, N_HIP, v(1, 1, .86f));

    /* torso (lathe, hueso torso) */
    static const float TORSO[][2] = {
        { .32f, 0 }, { .335f, .08f }, { .385f, .18f }, { .445f, .29f },
        { .44f, .37f }, { .385f, .45f }, { .275f, .505f }, { .14f, .532f },
        { 0, .54f }
    };
    lat_a(TORSO, 9, 10, 0, .6f, 0, torsoc, N_TORSO, v(1, 1, .82f));

    /* ombligo: disco + emblema + bolita (abs y=.61) */
    sph_a(.095f, 0, .61f, .31f, soft, N_TORSO, v(1.5708f, 0, 0), v(1.25f, 1, .42f));
    sphp(.045f, 0, .61f, .335f, mainc, N_TORSO);

    for (int r = -1; r <= 1; r += 2) {
        int arm = r < 0 ? N_ARML : N_ARMR;
        int fore = r < 0 ? N_FORL : N_FORR;
        int leg = r < 0 ? N_LEGL : N_LEGR;

        /* pectoral (k != CATRINA) */
        if (k != 3)
            sph_a((axo_orig || k == 5 || jag_orig || k == 2) ? .185f : .17f, r * .16f, .915f, .295f, skin, N_TORSO,
                  v(0, r * .3f, r * .1f), v(1.12f, .68f, .4f));

        /* brazo: hombro, tubo, codo, antebrazo, puño, guante */
        sphp(.175f, r * .455f, .995f, 0, skin, arm);
        tub_a(r * .46f, .99f, 0, r * .548f, .755f, .02f, .145f, .105f, skin, arm);
        sph_a(.122f, r * .522f, .875f, .035f, skin, arm, ZR, v(1, 1.2f, 1));
        tub_a(r * .548f, .755f, .02f, r * .582f, .62f, .038f, .108f, .138f, skin, fore);
        sph_a(.146f, r * .584f, .632f, .037f, (k == 0 || k == 1 || k == 2 || k == 3 || k == 4 || k == 5) ? ((k == 6) ? 0xf3e9d2 : (k == 7) ? 0xf0e9d6 : (k == 5 && mainc == 0xd8202f) ? 0xf0a71c : mainc) : soft, fore, v(0, 0, r * .2f), v(1, 1.04f, .68f));
        sph_a(.175f, r * .6f, .5f, .055f, ((k == 6) ? 0xf3e9d2 : (k == 7) ? 0xf0e9d6 : (k == 5 && mainc == 0xd8202f) ? 0xf0a71c : mainc), fore, ZR, v(.97f, .92f, 1.04f));

        /* pierna: muslo (pantalon), rodilla, media, bota (deep), zapato */
        tub_a(r * .175f, .52f, 0, r * .18f, .44f, .008f, .168f, .138f, pantsc, leg);
        sphp(.138f, r * .18f, .34f, .005f, pantsc, leg);
        sph_a(.105f, r * .18f, .355f, .11f, soft, leg, ZR, v(1, 1.1f, .5f));
        static const float BOOT[][2] = { { .13f, 0 }, { .142f, .06f }, { .168f, .17f }, { .176f, .23f } };
        lat_a(BOOT, 4, 6, r * .18f, .08f, 0, deep, leg, UN);
        sph_a(.18f, r * .185f, .11f, .07f, deep, leg, ZR, v(.95f, .66f, 1.4f));
        if (k == 3) {
            static const float BAND[][2] = {
                { .170f, 0 }, { .180f, .022f }, { .180f, .048f }, { .170f, .07f }
            };
            lat_a(BAND, 4, 6, r * .18f, .185f, 0, 0xf5f2ea, leg, UN);
            lat_a(BAND, 4, 6, r * .18f, .265f, 0, 0xf5f2ea, leg, UN);
        }
        if (k == 1)
            sph_a(.145f, r * .18f, .32f, .005f, 0xf5f2ea, leg, ZR, v(1, .45f, 1));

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
        if (k == 1)
            sph_a(.135f, r * .565f, .685f, .03f, 0xf5f2ea, fore, ZR, v(1.05f, .5f, 1.05f));
        if (k == 2)
            for (int j = 0; j < 3; j++)
                sph_a(.1f, r * (.55f + j * .045f), 1.07f - j * .095f, 0,
                      (j % 2) ? soft : mainc, arm, v(0, 0, r * .55f), v(.55f, 1.25f, 1));
        if (k == 4)
            for (int j = 0; j < 3; j++) {
                static const float PT[3][3] = { { .6f, 1.05f, .06f }, { .57f, .92f, .11f }, { .5f, 1.14f, .08f } };
                sphp(.042f, r * PT[j][0], PT[j][1], PT[j][2], deep, arm);
            }
        if (k == 6)
            sph_a(.09f, r * .56f, .80f, -.02f, skin, fore, ZR, v(.7f, 1.3f, .7f));
    }

    /* CATRINA: cinturon de 12 esferas (abs y=.53) */
    if (k == 3)
        for (int j = 0; j < 8; j++) {
            float u = j / 8.0f * 6.2832f;
            sph_a(.095f, sinf(u) * .345f, .53f, cosf(u) * .3f,
                  (j % 2) ? soft : deep, N_HIP, v(0, u, 0), v(.9f, .8f, .65f));
        }
    /* NOPALON clasico: cinturon negro con hebilla clara */
    if (k == 1) {
        static const float BELT5[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT5, 4, 10, 0, .505f, 0, 0x1d1d24, N_HIP, v(1, 1, .86f));
        sph_a(.085f, 0, .565f, .30f, nopal_orig ? mainc : 0xf5f2ea, N_HIP, ZR, v(1.3f, .9f, .5f));
        sphp(.038f, 0, .565f, .335f, nopal_orig ? 0xf5f2ea : mainc, N_HIP);
    }
    /* TECOLOTE: cinturon en todos los trajes (oscuro/claro en el Original) */
    if (k == 2) {
        static const float BELT4[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT4, 4, 10, 0, .505f, 0, teco_orig ? 0x1c2440 : deep, N_HIP, v(1, 1, .86f));
        sph_a(.085f, 0, .565f, .30f,
              teco_orig ? 0xf5f2ea : (mainc == 0xd8202f ? 0xf2b134 : soft),
              N_HIP, ZR, v(1.3f, .9f, .5f));
        sphp(.038f, 0, .565f, .335f,
             (mainc == 0x26201c || mainc == 0x33202e) ? deep : mainc, N_HIP);
    }
    /* CATRINA: capa rosa detras + costillas del traje en todos los trajes */
    if (k == 3) {
        uint32_t ribc = (mainc == 0xf3f6ff) ? deep : (mainc == 0x26201c) ? soft : 0xf5f2ea;
        sph_a(.34f, 0, .68f, -.25f, 0xe7549c, N_TORSO, v(.15f, 0, 0), v(1.45f, 1.25f, .3f));
        sph_a(.16f, 0, .80f, .30f, ribc, N_TORSO, ZR, v(2.0f, .32f, .35f));
        sph_a(.16f, 0, .88f, .335f, ribc, N_TORSO, ZR, v(2.0f, .32f, .35f));
        sph_a(.16f, 0, .96f, .345f, ribc, N_TORSO, ZR, v(1.9f, .32f, .35f));
        sph_a(.08f, 0, .88f, .35f, ribc, N_TORSO, ZR, v(.5f, 1.5f, .4f));
    }
    /* JAGUAR: cinturon en todos los trajes (cafe/dorado en el Original) */
    if (k == 4) {
        static const float BELT3[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT3, 4, 10, 0, .505f, 0, jag_orig ? 0x5d3a17 : deep, N_HIP, v(1, 1, .86f));
        sph_a(.085f, 0, .565f, .30f, jag_orig ? 0xe8c15c : (mainc == 0x33202e ? deep : soft),
              N_HIP, ZR, v(1.3f, .9f, .5f));
        sphp(.038f, 0, .565f, .335f, jag_orig ? 0x5d3a17 : mainc, N_HIP);
    }
    /* AJOLOTE: cinturon negro con hebilla rosada */
    if (k == 0) {
        static const float BELT[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT, 4, 10, 0, .505f, 0, 0x1d1d24, N_HIP, v(1, 1, .86f));
        sph_a(.085f, 0, .565f, .30f, axo_orig ? 0xff6fa8 : mainc, N_HIP, ZR,
              v(1.5f, .85f, .5f));
    }
    /* TLACUACHE: cinturon en todos los trajes (teal/blanco en el Original) */
    if (k == 5) {
        static const float BELT2[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT2, 4, 10, 0, .505f, 0, deep, N_HIP, v(1, 1, .86f));
        sph_a(.085f, 0, .565f, .30f,
              tlac_orig ? 0xf5f2ea : (mainc == 0xd8202f ? 0xf2b134 : soft),
              N_HIP, ZR, v(1.3f, .9f, .5f));
        sphp(.038f, 0, .565f, .335f, (mainc == 0x26201c ? deep : mainc), N_HIP);
    }
    /* COYOTE: cola enorme que se curva hacia arriba (punta crema)
       y cinturon dorado de campeon */
    if (k == 6) {
        static const float TAILP[6][4] = {
            { 0, .56f, -.34f, .14f }, { .02f, .66f, -.50f, .18f },
            { .08f, .80f, -.62f, .21f }, { .18f, .94f, -.66f, .22f },
            { .32f, 1.06f, -.62f, .20f }, { .42f, 1.16f, -.54f, .15f }
        };
        for (int j = 0; j < 6; j++)
            sphp(TAILP[j][3], TAILP[j][0], TAILP[j][1], TAILP[j][2],
                 (j == 5) ? 0xf3e3c3 : skin, N_TAIL);
        static const float BELT8[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT8, 4, 10, 0, .505f, 0, deep, N_HIP, v(1, 1, .86f));
        sph_a(.10f, 0, .565f, .305f, 0xe8c15c, N_HIP, ZR, v(1.7f, 1.05f, .5f));
        sphp(.042f, 0, .565f, .35f, 0x8a6a1f, N_HIP);
    }
    /* MARIACHI: hombreras de chaqueta, costillas marcadas,
       moño rojo, botones dorados y cinturon con calavera */
    if (k == 7) {
        for (int r = -1; r <= 1; r += 2) {
            sph_a(.30f, r * .26f, .84f, .10f, deep, N_TORSO, v(0, -r * .3f, 0), v(.75f, 1.15f, .85f));
            sph_a(.075f, r * .105f, 1.01f, .35f, 0xd8202f, N_TORSO, v(0, 0, -r * .3f), v(1.35f, .75f, .5f));
        }
        sphp(.05f, 0, 1.01f, .40f, 0xb81f2a, N_TORSO);
        sph_a(.34f, 0, .84f, -.12f, deep, N_TORSO, ZR, v(1.05f, 1.1f, .8f));   /* chaqueta trasera */   /* nudo del moño */
        for (int j = 0; j < 3; j++)   /* costillas: lineas oscuras sobre torso hueso */
            sph_a(.16f, 0, .90f - j * .085f, .335f - j * .01f, 0x23212b, N_TORSO, ZR, v(1.3f, .28f, .35f));
        for (int j = 0; j < 3; j++)   /* botones dorados */
            for (int r = -1; r <= 1; r += 2)
                sphp(.028f, r * .13f, .80f - j * .09f, .365f - j * .02f, 0xe8c15c, N_TORSO);
        static const float BELT9[][2] = {
            { .335f, 0 }, { .352f, .04f }, { .352f, .085f }, { .332f, .12f }
        };
        lat_a(BELT9, 4, 10, 0, .505f, 0, deep, N_HIP, v(1, 1, .86f));
        sph_a(.095f, 0, .565f, .30f, 0xe8c15c, N_HIP, ZR, v(1.5f, .95f, .5f));
        sph_a(.05f, 0, .57f, .345f, 0xf5efdd, N_HIP, ZR, v(1, .9f, .4f));
        sphp(.012f, -.02f, .575f, .37f, 0x14101c, N_HIP);
        sphp(.012f, .02f, .575f, .37f, 0x14101c, N_HIP);
        static const float BAND7[][2] = {
            { .170f, 0 }, { .180f, .022f }, { .180f, .048f }, { .170f, .07f }
        };
        for (int r = -1; r <= 1; r += 2) {
            int leg = r < 0 ? N_LEGL : N_LEGR;
            lat_a(BAND7, 4, 6, r * .18f, .185f, 0, 0xe8c15c, leg, UN);
            lat_a(BAND7, 4, 6, r * .18f, .265f, 0, 0xe8c15c, leg, UN);
        }
    }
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
    float es = (k == 0 && mainc == 0xf59fc0) ? 1.16f : (k == 5) ? 1.22f : (k == 4) ? 1.18f : (k == 3) ? 1.15f : (k == 2) ? 1.25f : (k == 1) ? 1.2f : (k == 6) ? 1.15f : (k == 7) ? 1.18f : 1.0f;
    float ex = P->eye_x, ey = P->eye_y;
    lr(-ex, ey, .97f, e0); lr(-ex, ey, .995f, e1);
    sph_a(.172f * es, e0[0], e0[1], e0[2], ((k == 5) ? 0x23232b : (k == 3) ? 0x14101c : (k == 7) ? 0x14101c : (k == 0 && mainc == 0xf59fc0) ? mainc : (k == 4) ? mainc : (k == 1) ? mainc : (k == 6) ? mainc : soft), N_HEAD, ZR, v(1, 1.23f, .29f));
    sph_a(.147f * es, e1[0], e1[1], e1[2], gt, N_HEAD, ZR, v(1, 1.22f, .35f));
    lr(ex, ey, .97f, e0); lr(ex, ey, .995f, e1);
    sph_a(.172f * es, e0[0], e0[1], e0[2], ((k == 5) ? 0x23232b : (k == 3) ? 0x14101c : (k == 7) ? 0x14101c : (k == 0 && mainc == 0xf59fc0) ? mainc : (k == 4) ? mainc : (k == 1) ? mainc : (k == 6) ? mainc : soft), N_HEAD, ZR, v(1, 1.23f, .29f));
    sph_a(.147f * es, e1[0], e1[1], e1[2], gt, N_HEAD, ZR, v(1, 1.22f, .35f));
    lr(-ex, ey, 1.02f, e0);
    sph_a(((k == 3) ? .088f : .13f) * es, e0[0], e0[1], e0[2], ((k == 7) ? 0xb45cff : (k == 2) ? 0xffc21f : (k == 4) ? 0x62d840 : white), N_EYEL, ZR, v(1, 1.23f, .46f));
    lr(ex, ey, 1.02f, e0);
    sph_a(((k == 3) ? .088f : .13f) * es, e0[0], e0[1], e0[2], ((k == 7) ? 0x59ff7a : (k == 2) ? 0xffc21f : (k == 4) ? 0x62d840 : white), N_EYER, ZR, v(1, 1.23f, .46f));
    lr(-(ex - .05f), ey - .02f, 1.08f, e0);
    sph_a(.0585f * es, e0[0], e0[1], e0[2], gt, N_PUPL, ZR, v(1, 1.15f, .85f));
    lr(-(ex - .05f) + .05f, ey + .07f, 1.14f, e0);
    sphp(.02f, e0[0], e0[1], e0[2], white, N_PUPL);
    lr(ex - .05f, ey - .02f, 1.08f, e0);
    sph_a(.0585f * es, e0[0], e0[1], e0[2], gt, N_PUPR, ZR, v(1, 1.15f, .85f));
    lr(ex - .05f + .05f, ey + .07f, 1.14f, e0);
    sphp(.02f, e0[0], e0[1], e0[2], white, N_PUPR);

    switch (k) {
    case 0: {
        /* AJOLOTE (look del original): hocico rosado claro con sonrisa y
           ABANICOS branquiales grandes a los lados de la cabeza */
        int axo_orig = (mainc == 0xf59fc0);
        uint32_t muz = axo_orig ? 0xf8c6da : soft;
        uint32_t frill1 = 0xff6fa8;   /* branquias rosas en todos los trajes */
        uint32_t frill2 = 0xff8fbd;
        lr(0, -.38f, .95f, e0);
        sph_a(.36f, e0[0], e0[1], e0[2], muz, N_HEAD, ZR, v(1, .52f, .19f));
        sphp(.022f, -.065f, 1.205f, .505f, 0xc0608a, N_HEAD);
        sphp(.022f, .065f, 1.205f, .505f, 0xc0608a, N_HEAD);
        tub_a(-.13f, 1.14f, .505f, 0, 1.095f, .525f, .013f, .013f, 0x8a2f4a, N_JAW);
        tub_a(0, 1.095f, .525f, .13f, 1.14f, .505f, .013f, .013f, 0x8a2f4a, N_JAW);
        sphp(.07f, 0, 1.20f, .42f, 0x7d1030, N_JAW);
        sphp(.05f, 0, 1.16f, .46f, 0xff7fa8, N_JAW);
        /* branquias: 3 abanicos por lado (arriba / medio / abajo) */
        static const float FAN_A[3] = { .66f, .03f, -.62f };
        static const float FAN_L[3] = { .55f, .62f, .55f };
        static const float FAN_Z[3] = { -.16f, -.22f, -.16f };
        for (int r = -1; r <= 1; r += 2) {
            int ear = r < 0 ? N_EARL : N_EARR;
            float bx = r * .42f, by = 1.41f, bz = -.07f;
            for (int j = 0; j < 3; j++) {
                float dx = r * cosf(FAN_A[j]), dy = sinf(FAN_A[j]);
                float tx = bx + dx * FAN_L[j];
                float ty = by + dy * FAN_L[j];
                float tz = bz + FAN_Z[j];
                float rz = atan2f(dy, dx) - 1.5708f;
                tub_a(bx, by, bz, tx, ty, tz, .065f, .03f, deep, ear);
                sph_a(.085f, bx + dx * FAN_L[j] * .42f, by + dy * FAN_L[j] * .42f,
                      bz + FAN_Z[j] * .42f, frill1, ear, v(0, 0, rz), v(1.35f, 2.3f, .42f));
                sph_a(.08f, bx + dx * FAN_L[j] * .74f, by + dy * FAN_L[j] * .74f,
                      bz + FAN_Z[j] * .74f, frill2, ear, v(0, 0, rz), v(1.25f, 2.1f, .42f));
                sph_a(.045f, tx, ty, tz, frill1, ear, v(0, 0, rz), v(1, 1.8f, .5f));
            }
        }
        break;
    }
    case 1: {
        /* NOPALON (rediseño del traje principal): palas nopaleras con tunas
           rosas, ojos fieros y BIGOTAZO negro. Es la base de diseño de
           todos los trajes del Nopalon; solo cambia la paleta. */
        for (int r = -1; r <= 1; r += 2) {
            int ear = r < 0 ? N_EARL : N_EARR;
            sph_a(.20f, r * .40f, 1.86f, -.03f, mainc, ear,
                  v(0, 0, -r * .5f), v(.85f, 1.5f, .35f));
            sphp(.072f, r * .55f, 2.13f, -.03f, 0xe63b6e, ear);
            sph_a(.08f, r * .48f, 1.42f, .00f, mainc, N_HEAD,
                  v(0, 0, -r * .4f), v(1.3f, .7f, .4f));
        }
        sph_a(.16f, 0, 1.90f, -.06f, deep, N_HEAD, ZR, v(.8f, 1.45f, .35f));
        sphp(.068f, 0, 2.13f, -.05f, 0xe63b6e, N_HEAD);
        for (int r = -1; r <= 1; r += 2)
            tub_a(r * .33f, 1.69f, .40f, r * .09f, 1.60f, .48f, .046f, .030f, 0x14261a, N_HEAD);
        sph_a(.09f, 0, 1.25f, .48f, 0x191919, N_HEAD, ZR, v(1.6f, .7f, .5f));
        for (int r = -1; r <= 1; r += 2) {
            tub_a(r * .02f, 1.24f, .50f, r * .20f, 1.20f, .50f, .034f, .030f, 0x191919, N_HEAD);
            tub_a(r * .20f, 1.20f, .50f, r * .35f, 1.27f, .40f, .030f, .016f, 0x191919, N_HEAD);
        }
        break;
    }
    case 2: {
        /* TECOLOTE (look del original): buho de ojos dorados enormes,
           penachos puntiagudos, cejas fieras y pico naranja. Es la base
           de diseño de todos sus trajes; cambia la paleta. */
        int teco_orig = (mainc == 0x2a4be0);
        {
            uint32_t browc = teco_orig ? 0x1c2440 : deep;
            /* disco facial claro entre los ojos y el pico (soft de la
               skin en los alternativos: dorado en Medianoche/Panteon) */
            sph_a(.30f, 0, 1.36f, .30f, teco_orig ? 0xe3ecfa : soft, N_HEAD, ZR, v(.95f, .85f, .55f));
            /* penachos de las orejas: conos azules con interior claro */
            for (int r = -1; r <= 1; r += 2) {
                int ear = r < 0 ? N_EARL : N_EARR;
                tub_a(r * .30f, 1.70f, -.02f, r * .45f, 2.08f, -.05f, .105f, .012f, mainc, ear);
                tub_a(r * .30f, 1.68f, .05f, r * .43f, 2.00f, .01f, .05f, .008f, (teco_orig ? 0xbfd4ff : soft), ear);
                /* plumon de la mejilla */
                sph_a(.09f, r * .47f, 1.40f, .02f, mainc, N_HEAD,
                      v(0, 0, -r * .5f), v(1.4f, .6f, .4f));
            }
            /* cejas fieras oscuras (V enojada) */
            for (int r = -1; r <= 1; r += 2)
                tub_a(r * .35f, 1.73f, .39f, r * .07f, 1.60f, .49f, .052f, .034f, browc, N_HEAD);
            /* pico naranja apuntando abajo */
            tub_a(0, 1.33f, .53f, 0, 1.21f, .50f, .048f, .008f, 0xf5821f, N_HEAD);
            sph_a(.06f, 0, 1.33f, .52f, 0xf5821f, N_HEAD, ZR, v(1.1f, .8f, .6f));
        }
        break;
    }
    case 3: {
        /* CATRINA (look del original): capucha del color del traje, calavera
           con flores de colores alrededor de las cuencas y corona floral.
           Es la base de diseño de todos sus trajes; cambia la paleta. */
        int catr_orig = (mainc == 0x8b35d9);
        static const uint32_t FCOL[4] = { 0xe63b3b, 0xff8a29, 0xffc21f, 0xff5f9e };
        /* cara de calavera al frente de la capucha (blanco en el Original,
           en el soft de la skin en los alternativos) */
        sph_a(.50f, 0, 1.42f, .06f, catr_orig ? 0xf8f4ec : soft, N_HEAD, ZR, v(.86f, .94f, 1));
        /* cavidad nasal negra */
        sph_a(.06f, 0, 1.27f, .52f, 0x14101c, N_HEAD, ZR, v(.95f, 1.2f, .5f));
        /* flores alrededor de las cuencas de los ojos */
        for (int s = -1; s <= 1; s += 2) {
            lr(s * P->eye_x, P->eye_y, 1, e0);
            float cx = e0[0], cy = e0[1];
            for (int j = 0; j < 6; j++) {
                float a = j * 1.0472f + 0.4f;
                float x = cx + cosf(a) * .205f;
                float y = cy + sinf(a) * .235f;
                float q = 1.f - (x / .43f) * (x / .43f) -
                          ((y - 1.42f) / .47f) * ((y - 1.42f) / .47f);
                if (q <= 0.01f) continue;
                float z = .06f + .5f * sqrtf(q);
                sphp(.03f, x, y, z + .004f, FCOL[(j + (s > 0)) & 3], N_HEAD);
            }
        }
        /* corona de flores sobre la frente */
        for (int j = 0; j < 7; j++) {
            float lon = (j / 6.0f * 2.f - 1.f) * 1.15f;
            lr(lon, .68f, 1.04f, e0);
            sphp(.078f, e0[0], e0[1], e0[2], FCOL[j & 3], N_HEAD);
            sphp(.036f, e0[0], e0[1] + .02f, e0[2] + .045f, 0xfff3d6, N_HEAD);
        }
        /* hojas verdes laterales de la corona */
        for (int r = -1; r <= 1; r += 2)
            sph_a(.09f, r * .50f, 1.66f, .14f, 0x2fa84f, N_HEAD,
                  v(0, 0, -r * .8f), v(1.7f, .65f, .35f));
        /* sonrisa con dientes de calavera */
        sph_a(.085f, 0, 1.145f, .50f, 0xffffff, N_JAW, ZR, v(1.45f, .5f, .4f));
        tub_a(-.14f, 1.16f, .48f, 0, 1.10f, .525f, .013f, .013f, 0x14101c, N_JAW);
        tub_a(0, 1.10f, .525f, .14f, 1.16f, .48f, .013f, .013f, 0x14101c, N_JAW);
        break;
    }
    case 4: {
        /* JAGUAR (look del original): pelaje con manchas oscuras, ojos
           verdes fieros, hocico claro, nariz negra y colmillos. Es la
           base de diseño de todos sus trajes; cambia la paleta. */
        uint32_t spot = (mainc == 0x2b2670) ? soft : deep;
        uint32_t muzc = (mainc == 0xf79a14 || mainc == 0x33202e) ? 0xf7ead2 : soft;
        /* orejas redondas con interior claro */
        for (int r = -1; r <= 1; r += 2) {
            int ear = r < 0 ? N_EARL : N_EARR;
            sph_a(.175f, r * .38f, 1.78f, -.03f, mainc, ear, ZR, v(1, 1, .4f));
            sph_a(.10f, r * .38f, 1.78f, .03f, 0xf5cd82, ear, ZR, v(1, 1, .3f));
        }
        /* marca de la frente (flama) */
        sph_a(.055f, 0, 1.68f, .47f, spot, N_HEAD, v(-.5f, 0, 0), v(.8f, 1.5f, .45f));
        sph_a(.06f, 0, 1.78f, .39f, spot, N_HEAD, v(-.7f, 0, 0), v(.85f, 1.4f, .45f));
        sph_a(.05f, 0, 1.87f, .29f, spot, N_HEAD, v(-.9f, 0, 0), v(.8f, 1.3f, .45f));
        /* manchas en la cabeza */
        static const float SPOTS[5][3] = {
            { .34f, 1.62f, .36f }, { .46f, 1.49f, .24f }, { .26f, 1.74f, .28f },
            { .50f, 1.35f, .16f }, { .18f, 1.58f, .44f }
        };
        for (int r = -1; r <= 1; r += 2)
            for (int j = 0; j < 5; j++)
                sphp(.042f, r * SPOTS[j][0], SPOTS[j][1], SPOTS[j][2], spot, N_HEAD);
        /* cejas fieras */
        for (int r = -1; r <= 1; r += 2)
            tub_a(r * .30f, 1.62f, .42f, r * .08f, 1.54f, .48f, .024f, .018f, 0x2a1c0e, N_HEAD);
        /* hocico claro + nariz negra */
        sph_a(.21f, 0, 1.24f, .42f, muzc, N_HEAD, ZR, v(1.2f, .68f, .62f));
        sph_a(.075f, 0, 1.325f, .53f, 0x1e1a16, N_HEAD, ZR, v(1.25f, .8f, .75f));
        /* boca abierta: interior oscuro, lengua, colmillos y dientes */
        sph_a(.13f, 0, 1.13f, .47f, 0x57182a, N_JAW, ZR, v(1.25f, .75f, .5f));
        sph_a(.075f, 0, 1.095f, .505f, 0xd63d5c, N_JAW, ZR, v(1.1f, .6f, .7f));
        sph_a(.05f, 0, 1.06f, .515f, 0xffffff, N_JAW, ZR, v(1.7f, .5f, .5f));
        for (int r = -1; r <= 1; r += 2)
            sph_a(.036f, r * .088f, 1.18f, .52f, 0xffffff, N_JAW, ZR, v(.8f, 2.2f, .6f));
        break;
    }
    case 6: {
        /* COYOTE (look de la imagen): antifaz teal/naranja de luchador,
           orejas puntiagudas, hocico claro, colmillos y sonrisa abierta.
           Es la base de diseño de todos sus trajes; cambia la paleta. */
        uint32_t teal = 0x1593a8;
        /* banda del antifaz sobre la frente */
        sph_a(.34f, 0, 1.68f, .26f, teal, N_HEAD, v(-.35f, 0, 0), v(1.35f, .5f, .9f));
        for (int r = -1; r <= 1; r += 2) {
            sph_a(.16f, r * .40f, 1.52f, .28f, teal, N_HEAD, v(0, r * .5f, 0), v(.8f, 1.1f, .5f));
            /* oreja puntiaguda con interior claro */
            int ear = r < 0 ? N_EARL : N_EARR;
            sph_a(.15f, r * .30f, 1.97f, -.02f, mainc, ear, v(0, 0, -r * .22f), v(.55f, 1.6f, .5f));
            sph_a(.09f, r * .30f, 1.95f, .015f, soft, ear, v(0, 0, -r * .22f), v(.4f, 1.2f, .35f));
            /* tupé de mejilla */
            sph_a(.13f, r * .44f, 1.28f, .10f, soft, N_HEAD, v(0, 0, r * .5f), v(.55f, 1.15f, .8f));
        }
        /* hocico claro + nariz negra */
        sph_a(.20f, 0, 1.25f, .44f, soft, N_HEAD, ZR, v(1.05f, .72f, 1.15f));
        sph_a(.07f, 0, 1.315f, .60f, 0x1e1a16, N_HEAD, ZR, v(1.2f, .8f, .8f));
        /* colmillos superiores */
        for (int r = -1; r <= 1; r += 2)
            sph_a(.035f, r * .10f, 1.20f, .52f, 0xffffff, N_HEAD, ZR, v(.7f, 1.8f, .7f));
        /* sonrisa abierta con lengua (jaw) */
        sph_a(.12f, 0, 1.12f, .46f, 0x7a2233, N_JAW, ZR, v(1.3f, .8f, .5f));
        sph_a(.07f, 0, 1.09f, .50f, 0xd63d5c, N_JAW, ZR, v(1.2f, .55f, .6f));
        tub_a(-.13f, 1.16f, .48f, 0, 1.11f, .53f, .012f, .012f, 0x3a2b30, N_JAW);
        tub_a(0, 1.11f, .53f, .13f, 1.16f, .48f, .012f, .012f, 0x3a2b30, N_JAW);
        break;
    }
    case 7: {
        /* MARIACHI (look de la imagen): cara de calavera con
           flores en las cuencas y ojos brillantes, sombrero enorme con
           pompones de colores, bigote y sonrisa dentada. */
        uint32_t facec = (mainc == 0x23212b) ? 0xf5efdd : soft;
        sph_a(.50f, 0, 1.42f, .06f, facec, N_HEAD, ZR, v(.86f, .94f, 1));
        /* pétalos de colores alrededor de las cuencas */
        static const uint32_t PCOL[4] = { 0xe63b3b, 0xff8a29, 0xffc21f, 0xff5f9e };
        for (int s = -1; s <= 1; s += 2) {
            lr(s * P->eye_x, P->eye_y, 1, e0);
            float cx = e0[0], cy = e0[1];
            for (int j = 0; j < 8; j++) {
                float a = j * .7854f + .3f;
                float x = cx + cosf(a) * .20f;
                float y = cy + sinf(a) * .23f;
                float q = 1.f - (x / .43f) * (x / .43f) -
                          ((y - 1.42f) / .47f) * ((y - 1.42f) / .47f);
                if (q <= 0.01f) continue;
                float z = .06f + .5f * sqrtf(q);
                sphp(.032f, x, y, z + .004f, PCOL[(j + (s > 0)) & 3], N_HEAD);
            }
        }
        /* cavidad nasal + bigote */
        sph_a(.06f, 0, 1.27f, .52f, 0x14101c, N_HEAD, ZR, v(.95f, 1.2f, .5f));
        for (int r = -1; r <= 1; r += 2)
            sph_a(.07f, r * .13f, 1.195f, .50f, 0x23232b, N_HEAD, v(0, 0, r * .35f), v(1.7f, .45f, .4f));
        /* sonrisa dentada (jaw) */
        sph_a(.13f, 0, 1.13f, .48f, 0xffffff, N_JAW, ZR, v(1.5f, .55f, .4f));
        for (int j = -2; j <= 2; j++)
            sph_a(.016f, j * .05f, 1.135f, .525f, 0x2a2a33, N_JAW, ZR, v(.7f, 2.2f, .4f));
        /* sombrero: copa, ala ancha con ribete y pompones colgando */
        uint32_t trim = (mainc == 0x23212b) ? 0xe8c15c : soft;
        sph_a(.36f, 0, 1.88f, -.02f, mainc, N_HEAD, v(.06f, 0, 0), v(1, .72f, 1));
        sph_a(.62f, 0, 1.80f, 0, mainc, N_HEAD, v(.06f, 0, 0), v(1.42f, .13f, 1.42f));
        sph_a(.60f, 0, 1.775f, 0, trim, N_HEAD, v(.06f, 0, 0), v(1.42f, .07f, 1.42f));
        sphp(.09f, 0, 2.13f, -.02f, trim, N_HEAD);
        static const uint32_t POM[4] = { 0xe63b3b, 0x2bb3a3, 0xf5efdd, 0xffc21f };
        for (int j = 0; j < 14; j++) {
            float u = j / 14.0f * 6.2832f + .06f;
            sphp(.038f, sinf(u) * .85f, 1.71f, cosf(u) * .85f, POM[j & 3], N_HEAD);
        }
        break;
    }
    default: {
        /* TLACUACHE (look del original): cara blanca con antifaz negro
           (la base del ojo va en negro), orejas redondas negras con
           interior rosa, nariz rosa, bigotes y sonrisa con dientes */
        int tlac_orig = (mainc == 0x14bdb4);
        {
            /* Diseño del original para todos los trajes; la cara va en
               blanco en el Original y en el soft de la skin en los demás
               (crema fijo en Flamas, cuyo soft no se remapea). */
            uint32_t facec = tlac_orig ? 0xf7f3ea : (mainc == 0x33202e ? 0xf7ead2 : soft);
            uint32_t muzzc = tlac_orig ? 0xfffaf0 : facec;
            /* mascara facial al frente de la bola */
            sph_a(.50f, 0, 1.42f, .06f, facec, N_HEAD, ZR, v(.86f, .94f, 1));
            /* hocico */
            sph_a(.20f, 0, 1.24f, .44f, muzzc, N_HEAD, ZR, v(1.15f, .7f, .6f));
            /* nariz rosada */
            sph_a(.068f, 0, 1.315f, .545f, 0xef6f9f, N_HEAD, ZR, v(1.15f, .85f, .8f));
            /* bigotes */
            for (int r = -1; r <= 1; r += 2)
                for (int j = 0; j < 3; j++)
                    tub_a(r * .17f, 1.27f, .47f, r * .55f, 1.22f + j * .055f, .20f,
                          .010f, .004f, 0x22242c, N_HEAD);
            /* sonrisa + dientes */
            tub_a(-.13f, 1.17f, .505f, 0, 1.125f, .545f, .012f, .012f, 0x3a2b30, N_JAW);
            tub_a(0, 1.125f, .545f, .13f, 1.17f, .505f, .012f, .012f, 0x3a2b30, N_JAW);
            sph_a(.05f, 0, 1.125f, .53f, 0xffffff, N_JAW, ZR, v(1.7f, .55f, .5f));
            /* orejas redondas negras con interior rosado */
            for (int r = -1; r <= 1; r += 2) {
                int ear = r < 0 ? N_EARL : N_EARR;
                sph_a(.185f, r * .39f, 1.75f, -.03f, 0x23232b, ear, ZR, v(1, 1, .38f));
                sph_a(.11f, r * .39f, 1.75f, .02f, 0xf2a0b5, ear, ZR, v(1, 1, .3f));
            }
            /* mechoncito negro en la coronilla */
            sphp(.05f, 0, 1.90f, -.02f, 0x23232b, N_HEAD);
            sphp(.04f, -.07f, 1.86f, -.02f, 0x23232b, N_HEAD);
            sphp(.04f, .07f, 1.86f, -.02f, 0x23232b, N_HEAD);
        }
        for (int j = 0; j < 3; j++)
            sph_a(.08f - j * .015f, 0, .52f - j * .10f, -.34f - j * .05f,
                  0xc79aa2, N_TAIL, ZR, UN);
        break;
    }
    }
}

/* ------------------------------------------------------------ guitarra
   Mariachi (BUILD 62): dos grupos de partes intercambiables por
   escala — 0: a la espalda (colgada del torso), 1: en la mano derecha
   (antebrazo). gtr_vis muestra uno y colapsa el otro. */
static void gtr_reg(int node, V3 rot, V3 scl, float ax, float ay, float az) {
    int grp = (node == N_FORR) ? 1 : 0;
    int n = B->gtr_n[grp];
    if (n >= 10 || B->nparts <= 0 || B->nparts >= F_PART_COUNT) return;   /* al tope: no registrar la parte anterior */
    B->gtr_idx[grp][n] = B->nparts - 1;
    B->gtr_pos[grp][n][0] = ax - BIND[node][0];
    B->gtr_pos[grp][n][1] = ay - BIND[node][1];
    B->gtr_pos[grp][n][2] = az - BIND[node][2];
    B->gtr_rot[grp][n][0] = rot.x; B->gtr_rot[grp][n][1] = rot.y; B->gtr_rot[grp][n][2] = rot.z;
    B->gtr_scl[grp][n][0] = scl.x; B->gtr_scl[grp][n][1] = scl.y; B->gtr_scl[grp][n][2] = scl.z;
    B->gtr_n[grp]++;
}
static void gsph(float rad, float ax, float ay, float az, uint32_t rgb, int node, V3 rot, V3 scl) {
    sph_a(rad, ax, ay, az, rgb, node, rot, scl);
    gtr_reg(node, rot, scl, ax, ay, az);
}
static void gtub(float x0, float y0, float z0, float x1, float y1, float z1,
                 float r0, float r1, uint32_t rgb, int node) {
    tub_a(x0, y0, z0, x1, y1, z1, r0, r1, rgb, node);
    gtr_reg(node, ZR, UN, BIND[node][0], BIND[node][1], BIND[node][2]);
}
static void gtr_vis(Fighter *f, int hand) {
    for (int g = 0; g < 2; g++) {
        float vis = ((g == 1) == (hand != 0)) ? 1.0f : 0.0f;
        for (int j = 0; j < f->gtr_n[g]; j++) {
            int pi = f->gtr_idx[g][j];
            if (pi < 0 || pi >= f->nparts) continue;
            float *pp = f->gtr_pos[g][j], *rr = f->gtr_rot[g][j], *ss = f->gtr_scl[g][j];
            mat4_compose(&f->parts[pi].local, v(pp[0], pp[1], pp[2]),
                         v(rr[0], rr[1], rr[2]),
                         v(ss[0] * vis, ss[1] * vis, ss[2] * vis));
        }
    }
}
static void build_guitar(void) {
    const uint32_t wood = 0xa86a34, woodd = 0x6e4525, hole = 0x1c130e, cream = 0xf3e3c3;
    /* espalda: diagonal sobre la espalda, cabeza hacia el hombro izq. */
    gsph(.27f, .107f, .687f, -.42f, wood, N_TORSO, v(0, 0, .47f), v(1.05f, .95f, .38f));
    gsph(.17f, .035f, .829f, -.42f, wood, N_TORSO, v(0, 0, .47f), v(.95f, .85f, .36f));
    gsph(.20f, -.037f, .971f, -.42f, wood, N_TORSO, v(0, 0, .47f), v(1, .9f, .38f));
    gsph(.115f, -.020f, .949f, -.495f, cream, N_TORSO, v(0, 0, .47f), v(1, 1, .25f));
    gsph(.078f, -.020f, .949f, -.505f, hole, N_TORSO, v(0, 0, .47f), v(1, 1, .25f));
    gtub(-.091f, 1.078f, -.42f, -.307f, 1.505f, -.42f, .045f, .035f, woodd, N_TORSO);
    gsph(.075f, -.348f, 1.586f, -.42f, woodd, N_TORSO, v(0, 0, .47f), v(.8f, 1.5f, .4f));
    gsph(.05f, .102f, .696f, -.50f, woodd, N_TORSO, v(0, 0, .47f), v(1.8f, .5f, .3f));
    /* mano derecha: cuerpo al frente del puño, mástil hacia arriba */
    gsph(.26f, .616f, .698f, .256f, wood, N_FORR, v(.9f, 0, -.1f), v(1.05f, .95f, .40f));
    gsph(.165f, .627f, .761f, .380f, wood, N_FORR, v(.9f, 0, -.1f), v(.95f, .85f, .38f));
    gsph(.19f, .639f, .828f, .514f, wood, N_FORR, v(.9f, 0, -.1f), v(1, .9f, .40f));
    gsph(.105f, .638f, .819f, .566f, cream, N_FORR, v(.9f, 0, -.1f), v(1, 1, .3f));
    gsph(.072f, .638f, .819f, .581f, hole, N_FORR, v(.9f, 0, -.1f), v(1, 1, .3f));
    gtub(.649f, .882f, .620f, .686f, 1.089f, .999f, .042f, .033f, woodd, N_FORR);
    gsph(.07f, .694f, 1.134f, 1.088f, woodd, N_FORR, v(.9f, 0, -.1f), v(.8f, 1.5f, .4f));
}

/* ------------------------------------------------------------ silla
   Silla de metal plegable en la mano derecha (BUILD 64): grupo de
   partes en foreR, visible solo cuando sim.chair (escala 0/1). */
static void ch_reg(int node, V3 rot, V3 scl, float ax, float ay, float az) {
    int n = B->ch_n;
    if (n >= 12 || B->nparts <= 0 || B->nparts >= F_PART_COUNT) return;   /* al tope: no registrar la parte anterior */
    B->ch_idx[n] = B->nparts - 1;
    B->ch_pos[n][0] = ax - BIND[node][0];
    B->ch_pos[n][1] = ay - BIND[node][1];
    B->ch_pos[n][2] = az - BIND[node][2];
    B->ch_rot[n][0] = rot.x; B->ch_rot[n][1] = rot.y; B->ch_rot[n][2] = rot.z;
    B->ch_scl[n][0] = scl.x; B->ch_scl[n][1] = scl.y; B->ch_scl[n][2] = scl.z;
    B->ch_n++;
}
static void chsph(float rad, float ax, float ay, float az, uint32_t rgb, V3 rot, V3 scl) {
    sph_a(rad, ax, ay, az, rgb, N_FORR, rot, scl);
    ch_reg(N_FORR, rot, scl, ax, ay, az);
}
static void chtub(float x0, float y0, float z0, float x1, float y1, float z1,
                  float r0, float r1, uint32_t rgb) {
    tub_a(x0, y0, z0, x1, y1, z1, r0, r1, rgb, N_FORR);
    ch_reg(N_FORR, ZR, UN, BIND[N_FORR][0], BIND[N_FORR][1], BIND[N_FORR][2]);
}
static void ch_vis(Fighter *f, int held) {
    float vis = held ? 1.0f : 0.0f;
    for (int j = 0; j < f->ch_n; j++) {
        int pi = f->ch_idx[j];
        if (pi < 0 || pi >= f->nparts) continue;
        float *pp = f->ch_pos[j], *rr = f->ch_rot[j], *ss = f->ch_scl[j];
        mat4_compose(&f->parts[pi].local, v(pp[0], pp[1], pp[2]),
                     v(rr[0], rr[1], rr[2]),
                     v(ss[0] * vis, ss[1] * vis, ss[2] * vis));
    }
}
static void build_chair_held(void) {
    const uint32_t frame = 0x9fb2b8, panelc = 0xbcc9cd, seatc = 0xaebec3;
    chsph(.16f, .62f, .80f, .18f, seatc, v(-.08f, 0, 0), v(1.15f, .22f, 1.05f));  /* asiento */
    chsph(.17f, .62f, 1.08f, .06f, panelc, v(.16f, 0, 0), v(1.1f, 1.25f, .22f));  /* respaldo */
    chtub(.50f, .78f, .08f, .50f, 1.04f, .02f, .022f, .022f, frame);   /* postes del respaldo */
    chtub(.74f, .78f, .08f, .74f, 1.04f, .02f, .022f, .022f, frame);
    chtub(.50f, .76f, .30f, .50f, .44f, .36f, .022f, .022f, frame);    /* patas delanteras */
    chtub(.74f, .76f, .30f, .74f, .44f, .36f, .022f, .022f, frame);
    chtub(.50f, .76f, .06f, .52f, .46f, -.02f, .022f, .022f, frame);   /* patas traseras */
    chtub(.74f, .76f, .06f, .72f, .46f, -.02f, .022f, .022f, frame);
    chtub(.50f, .52f, .345f, .74f, .52f, .345f, .016f, .016f, frame);  /* travesaño */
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
    if (idx == 7) build_guitar();
    gtr_vis(f, 0);   /* guitarra a la espalda por defecto */
    build_chair_held();
    ch_vis(f, 0);    /* silla oculta hasta recogerla */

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
    if (skin > 0 && skin < 11) {
        P.main = SKIN_C[skin][0];
        P.soft = SKIN_FULL[skin] ? SKIN_C[skin][1] : P.soft;
        P.deep = SKIN_C[skin][2];
        /* Ajolote/Nopalon/Catrina/Jaguar/Tlacuache/Tecolote: el traje tiñe todo el cuerpo
           (torso/brazos en main), excepto el Sarape (torso descubierto) */
        if ((idx == 0 || idx == 1 || idx == 2 || idx == 3 || idx == 4 || idx == 5 || idx == 6 || idx == 7) && skin != 3) P.skin = P.main;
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
    /* golpe X (BUILD 62): pose de puñetazo / cola girando / guitarrazo.
       Se impone sobre la pose base mientras punchT > 0. */
    if (s->punchT > 0.0f && s->punchDur > 0.0f && !s->out && s->flat <= 0) {
        float pf = 1.0f - s->punchT / s->punchDur;   /* 0..1 del golpe */
        float e = sinf(pf * 3.14159f);               /* extensión */
        if (s->punchT > f->punchPrev) f->punchSide ^= 1;
        int sd = f->punchSide ? 1 : -1;              /* brazo que pega */
        d = 42.0f;
        if (s->chair) {
            /* sillazo (BUILD 64): brazo derecho con la silla, como el
               guitarrazo pero con cualquier luchador */
            S(J_ARMR, -(0.35f + 1.25f * e), 0, -0.2f * e);
            S(J_FORR, -0.3f * e, 0, 0);
            S(J_ARML, -0.9f, 0, -0.5f);
            S(J_TORSO, 0.1f + e * 0.2f, -e * 0.55f, 0);
            S(J_HEAD, -0.15f, e * 0.3f, 0);
        } else if (i == 6) {
            /* COYOTE: guardia baja y torso a punto de girar (la cola
               gira en el apply, abajo) */
            S(J_HIP, 0.2f, -e * 0.4f, 0);
            S(J_TORSO, 0.15f + e * 0.15f, e * 0.5f, 0);
            S(J_HEAD, -0.2f, -e * 0.3f, 0);
            S(J_ARML, -0.8f, 0, -0.55f);
            S(J_ARMR, -0.8f, 0, 0.55f);
            S(J_LEGL, 0.3f, 0, -0.25f);
            S(J_LEGR, -0.2f, 0, 0.25f);
        } else if (i == 7) {
            /* MARIACHI: guitarrazo con la derecha (la guitarra pasa
               a la mano automáticamente, ver gtr_vis) */
            S(J_ARMR, -(0.35f + 1.25f * e), 0, -0.2f * e);
            S(J_FORR, -0.3f * e, 0, 0);
            S(J_ARML, -0.9f, 0, -0.5f);
            S(J_TORSO, 0.1f + e * 0.2f, -e * 0.55f, 0);
            S(J_HEAD, -0.15f, e * 0.3f, 0);
        } else {
            /* puñetazo alterno con las manos */
            float ax = -(0.4f + 0.95f * e);
            S(J_ARML, sd < 0 ? ax : -0.9f, 0, sd < 0 ? 0.15f * e : -0.4f);
            S(J_ARMR, sd > 0 ? ax : -0.9f, 0, sd > 0 ? -0.15f * e : 0.4f);
            S(J_FORL, sd < 0 ? -0.15f * e : -0.7f, 0, 0);
            S(J_FORR, sd > 0 ? -0.15f * e : -0.7f, 0, 0);
            S(J_TORSO, 0.08f + e * 0.12f, -sd * e * 0.22f, 0);
            S(J_HEAD, -0.1f, sd * e * 0.25f, 0);
        }
    }
    if (s->chair && s->punchT <= 0.0f && !s->out && s->flat <= 0)
        S(J_ARMR, -0.55f, 0, 0.15f);   /* silla en mano, a media altura */
    f->punchPrev = s->punchT;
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
    if (i == 6 && s->punchT > 0.0f && s->punchDur > 0.0f && !s->out) {
        float pf = 1.0f - s->punchT / s->punchDur;
        N[N_TAIL].rot.y = pf * 9.4248f;   /* vuelta y media de látigo */
        N[N_TAIL].rot.z = 0.2f;
    } else {
        N[N_TAIL].rot.y = 0.0f;
    }
    /* BUILD 63: el puño, la cola o la guitarra CRECEN al extender el
       golpe (como el puñetazo de Mario 64): escala del nodo del
       antebrazo (mano) o de la cola segun la extension (sin^2 = pop). */
    {
        int gnode = -1;
        float gamt = 1.0f;
        if (s->punchT > 0.0f && s->punchDur > 0.0f && !s->out && s->flat <= 0) {
            float pf3 = 1.0f - s->punchT / s->punchDur;
            float e3 = sinf(pf3 * 3.14159f);
            float ep = e3 * e3;
            if (s->chair) { gnode = N_FORR; gamt = 1.0f + 1.15f * ep; }
            else if (i == 6) { gnode = N_TAIL; gamt = 1.0f + 1.2f * ep; }
            else if (i == 7) { gnode = N_FORR; gamt = 1.0f + 1.0f * ep; }
            else { gnode = f->punchSide ? N_FORR : N_FORL; gamt = 1.0f + 0.85f * ep; }
        }
        N[N_FORL].scl = v3(1, 1, 1);
        N[N_FORR].scl = v3(1, 1, 1);
        N[N_TAIL].scl = v3(1, 1, 1);
        if (gnode >= 0) N[gnode].scl = v3(gamt, gamt, gamt);
    }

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
    N[N_ROOT].scl = v3(sxz, sy, sxz);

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
    /* guitarra: en la mano solo mientras dura el golpe X */
    gtr_vis(f, (i == 7 && s->punchT > 0.0f && s->chair == 0) ? 1 : 0);
    ch_vis(f, s->chair != 0);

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
        case 6:  /* COYOTE: acecho de coyote, listo para azotar la cola */
            S(J_TORSO, 0.3f, s * 0.1f, 0);
            S(J_HEAD, -0.35f, 0, s * 0.06f);
            S(J_ARML, -0.9f, 0.4f, -0.5f);
            S(J_ARMR, -0.9f, -0.4f, 0.5f);
            S(J_HIP, 0.25f, 0, 0);
            break;
        case 7:  /* MARIACHI: mano al ala del sombrero, guitarra a la espalda */
            S(J_TORSO, 0.02f, s * 0.15f, s * 0.05f);
            S(J_HEAD, -0.12f, -s * 0.1f, -s * 0.08f);
            S(J_ARML, -0.7f, 0.9f, -0.9f - r * 0.1f);
            S(J_ARMR, -2.4f, 0, 0.7f + r * 0.12f);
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

    gtr_vis(f, 0);
    N[N_TAIL].rot.y = 0.0f;
    N[N_FORL].scl = v3(1, 1, 1);
    N[N_FORR].scl = v3(1, 1, 1);
    N[N_TAIL].scl = v3(1, 1, 1);
    ch_vis(f, 0);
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
    gtr_vis(f, 0);
    N[N_TAIL].rot.y = 0.0f;
    N[N_FORL].scl = v3(1, 1, 1);
    N[N_FORR].scl = v3(1, 1, 1);
    N[N_TAIL].scl = v3(1, 1, 1);
    ch_vis(f, 0);

    rig_update(f->nodes, F_NODE_COUNT);
}

/*
 * Pose cansado/triste (BUILD 73): port del idle "sad" del original
 * (torso inclinado .38, cabeza baja .35 con balanceo lento, brazos
 * caidos .1, cadera a .6) con respiracion pesada lenta y cara triste
 * (ojos .55, ceja .55, boca cerrada). Para los perdedores del podio.
 * El que llama coloca el root despues (como en los menus).
 */
void fighter_tired(Fighter *f, float dt, float camYaw) {
    f->t += dt;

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

    float s = sinf(f->t * 0.9f + (float)f->idx * 2.0f);          /* balanceo de cabeza */
    float br = sinf(f->t * 1.35f + (float)f->idx * 1.3f);        /* respiracion */
    float g = 0.58f + br * 0.015f;                               /* cadera baja */
    float d = 6.0f;                                              /* se desploma lento */

    S(J_HIP, 0, 0, 0);
    S(J_TORSO, 0.38f + br * 0.03f, s * 0.03f, 0);
    S(J_HEAD, 0.35f, s * 0.18f, 0);
    S(J_ARML, 0.10f, 0, -0.02f);
    S(J_ARMR, 0.10f, 0, 0.02f);
    S(J_LEGL, 0, 0, 0);
    S(J_LEGR, 0, 0, 0);
    S(J_CAPE, 0.10f, 0, 0);
#undef S

    /* --- cola comun: apply + hip + squash + cara triste --- */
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

    /* cara triste del original: ojos entrecerrados, ceja baja, boca cerrada */
    float eyeT = 0.55f, brow = 0.55f, jaw = 0.0f;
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
    gtr_vis(f, 0);
    N[N_TAIL].rot.y = 0.0f;
    N[N_FORL].scl = v3(1, 1, 1);
    N[N_FORR].scl = v3(1, 1, 1);
    N[N_TAIL].scl = v3(1, 1, 1);
    ch_vis(f, 0);

    rig_update(f->nodes, F_NODE_COUNT);
}

/* ------------------------------------------------------------------
 * Pose de manejo (BUILD 79, Carreras de Karts): el luchador va
 * SENTADO en el auto abierto, piernas estiradas al frente (dentro
 * del cockpit) y manos agarrando el volante. steer inclina el
 * torso hacia el lado del giro. celebrate: brazos arriba festejando
 * (sigue sentado, con el kart detenido o en la grilla de llegada).
 * ------------------------------------------------------------------ */
void fighter_drive(Fighter *f, float dt, float x, float y, float z,
                   float yaw, float steer, int celebrate) {
    f->t += dt;
    float ly = yaw - f->yaw;
    ly = atan2f(sinf(ly), cosf(ly));
    f->yaw += ly * (1.0f - expf(-14.0f * dt));
    if (steer > 1.0f) steer = 1.0f;
    if (steer < -1.0f) steer = -1.0f;

    Node *N = f->nodes;
    N[N_ROOT].pos = v3(x, y, z);
    N[N_ROOT].rot = v3(0, f->yaw, 0);
    N[N_ROOT].scl = v3(1, 1, 1);

    float *tg = f->tgt;
    memset(tg, 0, sizeof(float) * F_JOINTS * 3);
#define S(j, x, y, z) do { tg[(j)*3+0]=(x); tg[(j)*3+1]=(y); tg[(j)*3+2]=(z); } while (0)
    float r = sinf(f->t * 5.2f);
    float d = 18.0f;

    S(J_HIP, 0.05f, steer * 0.12f, -steer * 0.04f);
    S(J_TORSO, 0.16f, steer * 0.28f, steer * 0.10f);
    S(J_HEAD, -0.10f, steer * 0.18f, -steer * 0.06f);
    if (celebrate) {
        S(J_ARML, 0, 0, -2.55f + r * 0.16f);
        S(J_ARMR, 0, 0, 2.55f - r * 0.16f);
        S(J_FORL, 0, 0, 0);
        S(J_FORR, 0, 0, 0);
        S(J_TORSO, -0.15f, 0, r * 0.08f);
        S(J_HEAD, -0.20f, 0, -r * 0.10f);
    } else {
        /* brazos al frente y adentro: las manos llegan al volante */
        S(J_ARML, -1.28f, -steer * 0.22f, 0.38f);
        S(J_ARMR, -1.28f, -steer * 0.22f, -0.38f);
        S(J_FORL, -0.42f, 0, 0.10f);
        S(J_FORR, -0.42f, 0, -0.10f);
    }
    /* piernas estiradas al frente, dentro del cockpit */
    S(J_LEGL, -1.18f, 0, -0.10f);
    S(J_LEGR, -1.18f, 0, 0.10f);
    S(J_CAPE, 0.0f, 0, 0);
#undef S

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
    N[N_TAIL].rot.y = 0.0f;
    N[N_TAIL].rot.z = sinf(f->t * 6.0f) * 0.12f;
    N[N_FORL].scl = v3(1, 1, 1);
    N[N_FORR].scl = v3(1, 1, 1);
    N[N_TAIL].scl = v3(1, 1, 1);

    /* cadera baja: sentado en el asiento del kart */
    float kh = 1.0f - expf(-24.0f * dt);
    f->hipCur += (0.44f - f->hipCur) * kh;
    N[N_HIP].pos.y = f->hipCur;

    /* cara: parpadeo como en menu, expresion de carrera */
    f->blinkT -= dt;
    if (f->blinkT < 0) {
        f->blinkV = 1;
        float rn = rand() / (float)RAND_MAX;
        f->blinkT = (rn < 0.2f) ? 0.22f : 1.6f + rn * 3.4f;
    }
    f->blinkV -= dt * 7.5f;
    if (f->blinkV < 0) f->blinkV = 0;
    float bl = 1.0f - sinf(clampf(f->blinkV, 0, 1) * (float)M_PI);
    f->eyeCur += (1.0f - f->eyeCur) * (1.0f - expf(-26.0f * dt));
    float ey = f->eyeCur * bl;
    if (ey < 0.07f) ey = 0.07f;
    N[N_EYEL].scl.y = ey;
    N[N_EYER].scl.y = ey;
    f->jawCur += (0.15f - f->jawCur) * (1.0f - expf(-26.0f * dt));
    N[N_JAW].scl.y = 1.0f + f->jawCur * 0.5f;
    N[N_BROW].rot.x = 0.03f;
    float gs = sinf(f->t * 3.1f) * 0.10f;
    N[N_EARL].rot.x = gs;
    N[N_EARR].rot.x = -gs;

    gtr_vis(f, 0);
    ch_vis(f, 0);
    rig_update(f->nodes, F_NODE_COUNT);
}
