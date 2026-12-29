/*
 * La Arena: hexagono de losas con cuerdas en 3 lados alternos y 3
 * orillas abiertas ("tres cuerdas que rebotan y tres orillas abiertas").
 * Cuerdas a US=8.35 con normales ca[] del original; un poste en cada
 * extremo de cuerda (6 postes). Piso decorativo muy abajo.
 *
 * Cuerdas DINAMICAS: cada cuerda es una polilinea de 9 puntos (Verlet
 * en XZ, extremos pineados en los postes) dibujada con 8 segmentos de
 * tubo. El choque del jugador las hace ondear (ver arena_rope_impact).
 *
 * ESPECTADORES (BUILD 50): persona plana gris repetida (cuerpo/brazos/
 * cabeza de cajas delgadas), 2 filas en arco detras del ring visto
 * desde la camara fija del juego (0.7f + PI). Sin detalles, solo gris.
 *
 * MAPA NEVADO (BUILD 56): terreno uniforme de nieve en niveles
 * escalonados (discos a distintas alturas + dunas), pinos altos
 * planos con nieve encima y personitas abajo. Mapa simple, sin
 * peligros ni huecos.
 *
 * MAPA VOLCAN (BUILD 55): disco de costra oscura bajo el plano de
 * lava texturada (render.c), picos de roca volcanica filosos,
 * rocas semisumergidas y conos lejanos al fondo. Las rocas flotantes
 * y los meteoros viven en main.c (mapa 5).
 *
 * MAPA DIA DE MUERTOS (BUILD 54): piso oscuro con petalos naranjas,
 * pinos planos, lápidas, papel picado entre mastiles, flores y gente
 * (con tint naranja). El esqueleto que emerge en la arena vive en
 * main.c (mapa 4).
 *
 * MAPA AZOTEA (BUILD 53): edificios con ventanas alrededor del ring
 * (algunos con antena plana de TV, tendero con ropa de colores o
 * tinaco cilindrico; otros vacios), personitas en las azoteas mas
 * cercanas y en la calle de abajo.
 *
 * MAPA TRAJINERIA (BUILD 52): agua texturizada animada (render.c),
 * trajineras con personitas a bordo y arboles planos de cara a la
 * camara fija metidos en el agua. Ver el bloque tj0..tj1.
 *
 * MAPA LUNA (BUILD 51): mismo ring, otro entorno — superficie clara
 * con crateres oscuros, bandera de Mexico y espectadores alien con
 * antenitas. Los dos entornos conviven en el struct y se muestran/
 * ocultan por escala de nodo (arena_set_map). El mapa se elige al
 * azar al empezar cada partida (main.c).
 *
 * OJO: todas las partes llevan tint=0xffffff — el render multiplica el
 * color de cara por el tint, y con tint=0 salen NEGRAS (bug BUILD 14+).
 */
#include "arena.h"
#include <string.h>
#include <math.h>

/* normales de cuerda (port de ca[]) */
static const float CA[3][2] = {
    {  0.0f, -1.0f },
    {  0.8660254038f,  0.5f },
    { -0.8660254038f,  0.5f }
};
#define US 8.35f
#define GL (US / 1.732050808f)
#define ROPE_LEN (GL * 2.0f)
#define SEG_LEN (ROPE_LEN / A_SEGS)
#define ROPE_DAMP 0.90f       /* inercia conservada por frame */
#define ROPE_REST 0.08f       /* resorte hacia la recta de reposo */
#define ROPE_ITERS 3          /* iteraciones del constraint */

static const float rope_h[3] = { 1.02f, 0.72f, 0.42f };
static const uint32_t rope_c[3] = { 0xd8202f, 0xffc213, 0x0c6f7c };

/* rotacion que lleva el eje -Y del tubo a (dx,0,dz) en euler XYZ
   (Rz primero: -Y -> +X; luego Ry: +X -> (dx,0,dz)) */
static void seg_pose(Part *p, float x, float y, float z, float dx, float dz) {
    mat4_compose(&p->local, v3(x, y, z),
                 v3(0.0f, atan2f(-dz, dx), (float)M_PI / 2.0f), v3(1, 1, 1));
}

static void seg_part(Part *p, Mesh *m, int node, float x, float y, float z,
                     float dx, float dz) {
    p->mesh = m;
    p->node = node;
    p->tint = 0xffffff;
    seg_pose(p, x, y, z, dx, dz);
}

void arena_build(Arena *a) {
    memset(a, 0, sizeof(Arena));
    int np = 0;

    /* 0: piso decorativo profundo */
    rig_init(&a->nodes[0], -1, v3(0, -9.6f, 0));
    /* 1..6: postes en los extremos de las cuerdas */
    int pn = 1;
    for (int u = 0; u < 3; u++) {
        float hx = CA[u][0], hz = CA[u][1];
        float px = US * hx, pz = US * hz;
        float dx = -hz, dz = hx;             /* direccion de la cuerda */
        for (int k = 0; k < 2; k++) {
            float e = k ? GL : -GL;
            rig_init(&a->nodes[pn++], -1, v3(px + dx * e, 0.55f, pz + dz * e));
        }
    }
    /* 16..87: segmentos de cuerda (nodos en origen; el local lleva la pose) */
    for (int i = 16; i < 16 + A_ROPES * A_SEGS; i++)
        rig_init(&a->nodes[i], -1, v3(0, 0, 0));
    /* 7..15: sin uso desde las cuerdas dinamicas */
    for (int i = 7; i < 16; i++)
        rig_init(&a->nodes[i], -1, v3(0, 0, 0));

    Mesh *m;

    m = mesh_new();
    mesh_box(m, 18.0f, 0.2f, 18.0f, 0x120816);
    a->parts[np].mesh = m; a->parts[np].node = 0;
    a->parts[np].tint = 0xffffff;
    mat4_compose(&a->parts[np++].local, v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1));

    m = mesh_new();
    mesh_box(m, 0.14f, 1.15f, 0.14f, 0x8fa3b8);
    for (int i = 1; i <= 6; i++) {
        a->parts[np].mesh = m; a->parts[np].node = i;
        a->parts[np].tint = 0xffffff;
        mat4_compose(&a->parts[np++].local, v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1));
    }

    /* CARTELERA del original: 6 postes-totem alrededor del ring (4
       esquinas + 2 en orillas abiertas) con pantalla-luz arriba
       (Xn(.17,.22,2.3,12) #2a1030 + we(.28) Nr del bundle) */
    a->tote0 = 88;
    Mesh *totem = mesh_new();
    mesh_taper(totem, 0.17f, 0.22f, 2.3f, 8, 0x2a1030, 0, 0);
    Mesh *lamp = mesh_new();
    mesh_uv_sphere(lamp, 0.26f, 6, 4, 0xffd9a0);
    for (int k = 0; k < 6; k++) {
        float ang = (float)k * (float)M_PI / 3.0f;
        float px = cosf(ang) * 11.8f, pz = sinf(ang) * 11.8f;
        int nid = 88 + k;
        rig_init(&a->nodes[88 + k], -1, v3(px, 0, pz));
        a->parts[np].mesh = totem; a->parts[np].node = nid;
        a->parts[np].tint = 0xffffff;
        mat4_compose(&a->parts[np++].local, v3(0, 2.3f, 0), v3(0, 0, 0), v3(1, 1, 1));
        a->parts[np].mesh = lamp; a->parts[np].node = nid;
        a->parts[np].tint = 0xffffff;
        mat4_compose(&a->parts[np++].local, v3(0, 2.42f, 0), v3(0, 0, 0), v3(1, 1, 1));
    }

    /* un mesh de segmento por nivel (compartido por las 3 cuerdas del nivel) */
    Mesh *seg_mesh[3];
    for (int lvl = 0; lvl < 3; lvl++) {
        seg_mesh[lvl] = mesh_new();
        mesh_taper(seg_mesh[lvl], 0.03f, 0.03f, SEG_LEN, 6, rope_c[lvl], 0, 0);
    }

    /* 9 cuerdas: puntos iniciales en linea recta entre postes */
    for (int u = 0; u < 3; u++) {
        float hx = CA[u][0], hz = CA[u][1];
        float dx = -hz, dz = hx;
        for (int lvl = 0; lvl < 3; lvl++) {
            int r = u * 3 + lvl;
            float ax = US * hx - dx * GL, az = US * hz - dz * GL;
            for (int k = 0; k < A_RP; k++) {
                float t = (float)k / (A_RP - 1);
                a->rx[r][k] = ax + dx * ROPE_LEN * t;
                a->rz[r][k] = az + dz * ROPE_LEN * t;
                a->px[r][k] = a->rx[r][k];
                a->pz[r][k] = a->rz[r][k];
            }
            for (int k = 0; k < A_SEGS; k++) {
                float sx = a->rx[r][k], sz = a->rz[r][k];
                seg_part(&a->parts[np++], seg_mesh[lvl], 16 + r * A_SEGS + k,
                         sx, rope_h[lvl], sz, dx, dz);
            }
        }
    }
    /* ESPECTADORES: modelo plano unico repetido (2 tonos de gris por
       variante), mirando al centro. Arco trasero respecto a la camara
       fija (yaw 0.7f): sin espectadores entre la camara y el ring. */
    {
        static const uint32_t SPB[2] = { 0x8b93a3, 0x79818f };
        static const uint32_t SPA[2] = { 0x6d7484, 0x5d6474 };
        static const uint32_t SPH[2] = { 0xaeb6c6, 0x9aa2b2 };
        Mesh *sp_body[2], *sp_arm[2], *sp_head[2];
        for (int v = 0; v < 2; v++) {
            sp_body[v] = mesh_new(); mesh_box(sp_body[v], .46f, 1.02f, .07f, SPB[v]);
            sp_arm[v]  = mesh_new(); mesh_box(sp_arm[v],  .80f,  .13f, .07f, SPA[v]);
            sp_head[v] = mesh_new(); mesh_box(sp_head[v], .34f,  .34f, .08f, SPH[v]);
        }
        float back_ang = 0.7f + 3.14159265f;
        int spn = 94;
        a->sp0 = spn;
        for (int row = 0; row < 2; row++) {
            int cnt = row ? 11 : 13;
            float rad = row ? 14.9f : 12.7f;
            float yy  = row ? 0.75f : 0.0f;
            float half = row ? 1.25f : 1.45f;
            for (int i = 0; i < cnt; i++) {
                float ang = back_ang - half + 2.0f * half * (float)i / (float)(cnt - 1);
                float x = sinf(ang) * rad, z = cosf(ang) * rad;
                float yaw = atan2f(-x, -z);   /* +Z local hacia el centro */
                int var = (i + row) & 1;
                rig_init(&a->nodes[spn], -1, v3(x, yy, z));
                Mesh *mm[3] = { sp_body[var], sp_arm[var], sp_head[var] };
                float oy[3] = { .51f, .88f, 1.20f };
                for (int q = 0; q < 3; q++) {
                    a->parts[np].mesh = mm[q];
                    a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                 v3(0, yaw, 0), v3(1, 1, 1));
                }
                spn++;
            }
        }
        /* ALIENS de la luna: misma persona plana + antenitas con bola,
           en grises lavanda palidos, sobre la superficie lunar. */
        a->alm0 = spn;
        {
            static const uint32_t ALB[2] = { 0xb8bdd6, 0xa8adc6 };
            static const uint32_t ALA[2] = { 0x8f96b4, 0x7e86a4 };
            static const uint32_t ALH[2] = { 0xd9dcea, 0xc6cbdf };
            Mesh *al_body[2], *al_arm[2], *al_head[2], *al_stem[2], *al_ball[2];
            for (int v = 0; v < 2; v++) {
                al_body[v] = mesh_new(); mesh_box(al_body[v], .46f, 1.02f, .07f, ALB[v]);
                al_arm[v]  = mesh_new(); mesh_box(al_arm[v],  .80f,  .13f, .07f, ALA[v]);
                al_head[v] = mesh_new(); mesh_box(al_head[v], .34f,  .34f, .08f, ALH[v]);
                al_stem[v] = mesh_new(); mesh_taper(al_stem[v], .02f, .012f, .36f, 4, ALA[v], ALA[v], 0);
                al_ball[v] = mesh_new(); mesh_uv_sphere(al_ball[v], .062f, 5, 4, ALH[v]);
            }
            for (int row = 0; row < 2; row++) {
                int cnt = row ? 11 : 13;
                float rad = row ? 14.9f : 12.7f;
                float yy  = row ? -0.65f : -1.4f;
                float half = row ? 1.25f : 1.45f;
                for (int i = 0; i < cnt; i++) {
                    float ang = back_ang - half + 2.0f * half * (float)i / (float)(cnt - 1);
                    float x = sinf(ang) * rad, z = cosf(ang) * rad;
                    float yaw = atan2f(-x, -z);
                    int var = (i + row) & 1;
                    rig_init(&a->nodes[spn], -1, v3(x, yy, z));
                    Mesh *mm[3] = { al_body[var], al_arm[var], al_head[var] };
                    float oy[3] = { .51f, .88f, 1.20f };
                    for (int q = 0; q < 3; q++) {
                        a->parts[np].mesh = mm[q];
                        a->parts[np].node = spn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                     v3(0, yaw, 0), v3(1, 1, 1));
                    }
                    for (int r = -1; r <= 1; r += 2) {
                        float lx = r * .16f;
                        float ox = cosf(yaw) * lx, oz = -sinf(yaw) * lx;
                        a->parts[np].mesh = al_stem[var];
                        a->parts[np].node = spn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local, v3(ox, 1.62f, oz),
                                     v3(0, yaw, -r * .38f), v3(1, 1, 1));
                        float bx = r * .23f;
                        a->parts[np].mesh = al_ball[var];
                        a->parts[np].node = spn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(cosf(yaw) * bx, 1.68f, -sinf(yaw) * bx),
                                     v3(0, yaw, 0), v3(1, 1, 1));
                    }
                    /* la antena usa 2 partes por lado (stem+bola): el
                       bucle de arriba ya agrego ambas */
                    spn++;
                }
            }
        }
        /* EXTRAS DE LA LUNA: superficie clara, crateres oscuros y la
           bandera de Mexico (visible desde la camara fija). */
        a->moon0 = spn;
        {
            Mesh *gnd = mesh_new(); mesh_disc(gnd, 18.0f, 0xeef0fa);
            rig_init(&a->nodes[spn], -1, v3(0, -1.42f, 0));
            a->parts[np].mesh = gnd; a->parts[np].node = spn;
            a->parts[np].tint = 0xffffff;
            mat4_ident(&a->parts[np++].local);
            spn++;
            Mesh *crt[2];
            crt[0] = mesh_new(); mesh_disc(crt[0], 1.0f, 0xc3c8e2);
            crt[1] = mesh_new(); mesh_disc(crt[1], 1.0f, 0xa9aed0);
            static const float CR[10][3] = {
                { -9, -9, 2.4f }, { 9, -11, 1.8f }, { -13, -4, 2.8f },
                { 13, -3, 2.2f }, { -8, 10, 2.0f }, { 10, 9, 2.6f },
                { 0, -14, 3.0f }, { -14, 6, 1.7f }, { 14, 6, 1.6f },
                { -4, -13, 1.5f }
            };
            for (int k = 0; k < 10; k++) {
                rig_init(&a->nodes[spn], -1, v3(CR[k][0], -1.38f, CR[k][1]));
                a->parts[np].mesh = crt[0]; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 0, 0), v3(0, 0, 0),
                             v3(CR[k][2], 1, CR[k][2]));
                a->parts[np].mesh = crt[1]; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .015f, 0), v3(0, 0, 0),
                             v3(CR[k][2] * .62f, 1, CR[k][2] * .62f));
                spn++;
            }
            /* BANDERA DE MEXICO: palo + 3 franjas verticales + escudo
               (cajita cafe sobre la franja blanca), mirando a la camara */
            rig_init(&a->nodes[spn], -1, v3(4.2f, -1.4f, -10.8f));
            a->nodes[spn].rot = v3(0, 0.7f, 0);
            int flagn = spn++;
            Mesh *pole = mesh_new();
            mesh_taper(pole, .05f, .03f, 5.0f, 6, 0xc9a06a, 0xc9a06a, 0);
            a->parts[np].mesh = pole; a->parts[np].node = flagn;
            a->parts[np].tint = 0xffffff;
            mat4_compose(&a->parts[np++].local, v3(0, 5.0f, 0), v3(0, 0, 0), v3(1, 1, 1));
            static const uint32_t FCL[3] = { 0x006847, 0xffffff, 0xce1126 };
            for (int s2 = 0; s2 < 3; s2++) {
                Mesh *fm = mesh_new();
                mesh_box(fm, .62f, 1.05f, .05f, FCL[s2]);
                a->parts[np].mesh = fm; a->parts[np].node = flagn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(.36f + s2 * .62f, 4.35f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
            }
            Mesh *emb = mesh_new();
            mesh_box(emb, .30f, .38f, .06f, 0x9c6b30);
            a->parts[np].mesh = emb; a->parts[np].node = flagn;
            a->parts[np].tint = 0xffffff;
            mat4_compose(&a->parts[np++].local, v3(.98f, 4.35f, .04f), v3(0, 0, 0), v3(1, 1, 1));
        }
        a->moon1 = spn;
        /* TRAJINERIA: 5 trajineras (casco/deck/techo/postes) con 3
           personitas grises a bordo + arboles planos en el agua. */
        a->tj0 = spn;
        {
            static const float BA[5] = { 2.09f, 2.88f, 3.84f, 4.80f, 5.59f };
            static const uint32_t BCOL[5][2] = {
                { 0xe7549c, 0xffc21f }, { 0xffc21f, 0xe7549c },
                { 0x17a34f, 0xffc21f }, { 0x2a4be0, 0xe7549c },
                { 0xff6b1a, 0x17a34f }
            };
            Mesh *post_m = mesh_new();
            mesh_box(post_m, .07f, 1.3f, .07f, 0x3a2a1c);
            Mesh *deck_m = mesh_new();
            mesh_box(deck_m, 3.0f, .12f, .95f, 0xf6ead0);
            for (int b = 0; b < 5; b++) {
                float ang = BA[b];
                float bx = sinf(ang) * 12.8f, bz = cosf(ang) * 12.8f;
                rig_init(&a->nodes[spn], -1, v3(bx, -1.15f, bz));
                a->nodes[spn].rot = v3(0, ang, 0);
                int bn = spn++;
                Mesh *hull = mesh_new();
                mesh_box(hull, 3.4f, .55f, 1.15f, BCOL[b][0]);
                Mesh *roof = mesh_new();
                mesh_box(roof, 2.9f, .10f, 1.7f, BCOL[b][1]);
                a->parts[np].mesh = hull; a->parts[np].node = bn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .28f, 0), v3(0, 0, 0), v3(1, 1, 1));
                a->parts[np].mesh = deck_m; a->parts[np].node = bn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .62f, 0), v3(0, 0, 0), v3(1, 1, 1));
                a->parts[np].mesh = roof; a->parts[np].node = bn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 2.0f, 0), v3(0, 0, 0), v3(1, 1, 1));
                for (int qx = -1; qx <= 1; qx += 2)
                    for (int qz = -1; qz <= 1; qz += 2) {
                        a->parts[np].mesh = post_m; a->parts[np].node = bn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(qx * 1.3f, 1.32f, qz * .75f),
                                     v3(0, 0, 0), v3(1, 1, 1));
                    }
                /* personitas a bordo del deck, mirando al ring */
                for (int j = 0; j < 3; j++) {
                    float lx = (j - 1) * 1.05f;
                    float sx = bx + cosf(ang) * lx, sz = bz - sinf(ang) * lx;
                    rig_init(&a->nodes[spn], -1, v3(sx, -0.47f, sz));
                    float yaw = atan2f(-sx, -sz);
                    int var = (b + j) & 1;
                    Mesh *mm[3] = { sp_body[var], sp_arm[var], sp_head[var] };
                    float oy[3] = { .51f, .88f, 1.20f };
                    for (int q = 0; q < 3; q++) {
                        a->parts[np].mesh = mm[q];
                        a->parts[np].node = spn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                     v3(0, yaw, 0), v3(1, 1, 1));
                    }
                    spn++;
                }
            }
            /* ARBOLES en el agua: figura plana (tronco + pisos de caja
               delgada) siempre de cara a la camara fija (yaw 0.7). */
            static const float TA[7][2] = {
                { 1.66f, 12.0f }, { 2.44f, 13.5f }, { 3.14f, 12.0f },
                { 3.84f, 14.5f }, { 4.54f, 12.0f }, { 5.41f, 13.0f },
                { 0.35f, 12.5f }
            };
            Mesh *trk = mesh_new(); mesh_box(trk, .16f, .7f, .06f, 0x7a4a1f);
            Mesh *fo1 = mesh_new(); mesh_box(fo1, 1.25f, .55f, .06f, 0x1e7a3c);
            Mesh *fo2 = mesh_new(); mesh_box(fo2, .95f, .5f, .06f, 0x17a34f);
            Mesh *fo3 = mesh_new(); mesh_box(fo3, .62f, .5f, .06f, 0x2fa84f);
            Mesh *fo4 = mesh_new(); mesh_box(fo4, .30f, .35f, .06f, 0x3cb85c);
            Mesh *fm[5] = { trk, fo1, fo2, fo3, fo4 };
            float fy[5] = { .35f, .95f, 1.35f, 1.72f, 2.05f };
            for (int t2 = 0; t2 < 7; t2++) {
                float tx = sinf(TA[t2][0]) * TA[t2][1];
                float tz = cosf(TA[t2][0]) * TA[t2][1];
                rig_init(&a->nodes[spn], -1, v3(tx, -1.4f, tz));
                a->nodes[spn].rot = v3(0, 0.7f, 0);
                for (int q = 0; q < 5; q++) {
                    a->parts[np].mesh = fm[q];
                    a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, fy[q], 0),
                                 v3(0, 0, 0), v3(1, 1, 1));
                }
                spn++;
            }
        }
        a->tj1 = spn;
        /* AZOTEA: anillo de edificios (sin el sector de la camara),
           calle oscura abajo a y=-7 y props de techo segun el indice. */
        a->az0 = spn;
        {
            Mesh *gnd2 = mesh_new(); mesh_disc(gnd2, 24.0f, 0x241636);
            rig_init(&a->nodes[spn], -1, v3(0, -7.05f, 0));
            a->parts[np].mesh = gnd2; a->parts[np].node = spn;
            a->parts[np].tint = 0xffffff;
            mat4_ident(&a->parts[np++].local);
            spn++;
            static const uint32_t WCOL[6] = { 0xc96f4a, 0x7a5fd0, 0x2a9db8,
                                              0xe0a83c, 0xb84a7a, 0x4a7ad0 };
            static const float BRAD[11] = { 15.5f, 18, 16, 19, 15, 18.5f,
                                            16.5f, 19, 15.5f, 18, 16 };
            static const float BTOP[11] = { 0.8f, 2.0f, 0.2f, 2.6f, 1.2f, 2.2f,
                                            0.0f, 2.8f, 1.0f, 2.4f, 0.6f };
            Mesh *win_lit = mesh_new(); mesh_box(win_lit, .55f, .4f, .06f, 0xffd98a);
            Mesh *win_drk = mesh_new(); mesh_box(win_drk, .55f, .4f, .06f, 0x2a2440);
            Mesh *antp_m = mesh_new(); mesh_box(antp_m, .06f, 1.6f, .06f, 0x1c2440);
            Mesh *antb_m[3];
            antb_m[0] = mesh_new(); mesh_box(antb_m[0], 1.2f, .05f, .05f, 0x1c2440);
            antb_m[1] = mesh_new(); mesh_box(antb_m[1], .9f, .05f, .05f, 0x1c2440);
            antb_m[2] = mesh_new(); mesh_box(antb_m[2], .6f, .05f, .05f, 0x1c2440);
            Mesh *line_m = mesh_new(); mesh_box(line_m, 3.2f, .03f, .03f, 0x1c2440);
            Mesh *cloth_m[4];
            static const uint32_t CCL[4] = { 0xe7549c, 0x2ac8d8, 0x3cb85c, 0xf5f2ea };
            for (int q = 0; q < 4; q++) {
                cloth_m[q] = mesh_new(); mesh_box(cloth_m[q], .55f, .7f, .04f, CCL[q]);
            }
            Mesh *tank_m = mesh_new();
            mesh_taper(tank_m, .55f, .55f, 1.15f, 8, 0x23232b, 0x23232b, 1);
            Mesh *tbase_m = mesh_new(); mesh_box(tbase_m, 1.25f, .25f, 1.25f, 0x8b93a3);
            for (int b = 0; b < 11; b++) {
                float ang = (105.0f + b * 23.0f) * 0.0174533f;
                float bx = sinf(ang) * BRAD[b], bz = cosf(ang) * BRAD[b];
                float top = BTOP[b];
                float yaw = atan2f(-bx, -bz);
                rig_init(&a->nodes[spn], -1, v3(bx, 0, bz));
                a->nodes[spn].rot = v3(0, yaw, 0);
                int bn = spn++;
                float hh = top + 7.0f;
                Mesh *body = mesh_new();
                mesh_box(body, 5.0f, hh, 5.0f, WCOL[b % 6]);
                a->parts[np].mesh = body; a->parts[np].node = bn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, top - hh * 0.5f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                Mesh *roof_m = mesh_new();
                mesh_box(roof_m, 5.4f, .18f, 5.4f, 0xa84a32);
                a->parts[np].mesh = roof_m; a->parts[np].node = bn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, top + .09f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                for (int wy = 0; wy < 2; wy++)
                    for (int wx2 = -1; wx2 <= 1; wx2++) {
                        a->parts[np].mesh = ((wx2 + wy + b) % 3 == 0) ? win_drk : win_lit;
                        a->parts[np].node = bn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(wx2 * 1.4f, top - 1.2f - wy * 1.1f, 2.54f),
                                     v3(0, 0, 0), v3(1, 1, 1));
                    }
                int prop = b % 4;   /* 0 antena, 1 tendero, 2 tinaco, 3 vacio */
                if (prop == 0) {
                    a->parts[np].mesh = antp_m; a->parts[np].node = bn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(-1.2f, top + .9f, -1.0f),
                                 v3(0, 0, 0), v3(1, 1, 1));
                    for (int q = 0; q < 3; q++) {
                        a->parts[np].mesh = antb_m[q]; a->parts[np].node = bn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(-1.2f, top + 1.35f + q * .18f, -1.0f),
                                     v3(0, 0, 0), v3(1, 1, 1));
                    }
                } else if (prop == 1) {
                    for (int qx = -1; qx <= 1; qx += 2) {
                        a->parts[np].mesh = antp_m; a->parts[np].node = bn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(qx * 1.6f, top + .55f, -.8f),
                                     v3(0, 0, 0), v3(.8f, .65f, .8f));
                    }
                    a->parts[np].mesh = line_m; a->parts[np].node = bn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, top + 1.05f, -.8f),
                                 v3(0, 0, 0), v3(1, 1, 1));
                    for (int q = 0; q < 4; q++) {
                        a->parts[np].mesh = cloth_m[q]; a->parts[np].node = bn;
                        a->parts[np].tint = 0xffffff;
                        mat4_compose(&a->parts[np++].local,
                                     v3(-1.2f + q * .8f, top + .68f, -.8f),
                                     v3(0, 0, (q & 1) ? .08f : -.08f), v3(1, 1, 1));
                    }
                } else if (prop == 2) {
                    a->parts[np].mesh = tbase_m; a->parts[np].node = bn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(1.0f, top + .3f, -1.0f),
                                 v3(0, 0, 0), v3(1, 1, 1));
                    a->parts[np].mesh = tank_m; a->parts[np].node = bn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(1.0f, top + 1.62f, -1.0f),
                                 v3(0, 0, 0), v3(1, 1, 1));
                }
                /* personitas en las azoteas mas cercanas */
                if (BRAD[b] <= 16.5f) {
                    for (int j = 0; j < 2; j++) {
                        float lx = (j ? 1.3f : -1.3f);
                        float sx = bx + cosf(yaw) * lx, sz = bz - sinf(yaw) * lx;
                        rig_init(&a->nodes[spn], -1, v3(sx, top + .18f, sz));
                        float pyaw = atan2f(-sx, -sz);
                        int var = (b + j) & 1;
                        Mesh *mm[3] = { sp_body[var], sp_arm[var], sp_head[var] };
                        float oy[3] = { .51f, .88f, 1.20f };
                        for (int q = 0; q < 3; q++) {
                            a->parts[np].mesh = mm[q];
                            a->parts[np].node = spn;
                            a->parts[np].tint = 0xffffff;
                            mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                         v3(0, pyaw, 0), v3(1, 1, 1));
                        }
                        spn++;
                    }
                }
            }
            /* personitas en la calle, entre edificios */
            static const float SA[6] = { 2.2f, 2.9f, 3.6f, 4.3f, 5.0f, 5.7f };
            for (int si = 0; si < 6; si++) {
                float sx = sinf(SA[si]) * 12.8f, sz = cosf(SA[si]) * 12.8f;
                rig_init(&a->nodes[spn], -1, v3(sx, -7.0f, sz));
                float pyaw = atan2f(-sx, -sz);
                Mesh *mm[3] = { sp_body[si & 1], sp_arm[si & 1], sp_head[si & 1] };
                float oy[3] = { .51f, .88f, 1.20f };
                for (int q = 0; q < 3; q++) {
                    a->parts[np].mesh = mm[q];
                    a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                 v3(0, pyaw, 0), v3(1, 1, 1));
                }
                spn++;
            }
        }
        a->az1 = spn;
        /* DIA DE MUERTOS: suelo oscuro + petalos, pinos, lapidas,
           papel picado, flores y gente (cantidad reducida). */
        a->dm0 = spn;
        {
            Mesh *gnd3 = mesh_new(); mesh_disc(gnd3, 24.0f, 0x1d1033);
            Mesh *pet_m = mesh_new(); mesh_disc(pet_m, 1.0f, 0xe07820);
            rig_init(&a->nodes[spn], -1, v3(0, -1.42f, 0));
            a->parts[np].mesh = gnd3; a->parts[np].node = spn;
            a->parts[np].tint = 0xffffff;
            mat4_ident(&a->parts[np++].local);
            for (int i = 0; i < 14; i++) {
                float ang = i * 2.39996f;
                float rad = 10.5f + ((i * 53) % 70) / 10.0f;
                float sc = 0.7f + ((i * 29) % 10) / 10.0f;
                a->parts[np].mesh = pet_m; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local,
                             v3(sinf(ang) * rad, .03f, cosf(ang) * rad),
                             v3(0, i * 1.3f, 0), v3(sc * 1.5f, 1, sc));
            }
            spn++;
            /* pinos planos (misma tecnica que la trajinera) */
            Mesh *dm_trk = mesh_new(); mesh_box(dm_trk, .16f, .7f, .06f, 0x5d3a17);
            Mesh *dm_fo[4];
            dm_fo[0] = mesh_new(); mesh_box(dm_fo[0], 1.25f, .55f, .06f, 0x14532e);
            dm_fo[1] = mesh_new(); mesh_box(dm_fo[1], .95f, .5f, .06f, 0x1e7a3c);
            dm_fo[2] = mesh_new(); mesh_box(dm_fo[2], .62f, .5f, .06f, 0x2fa84f);
            dm_fo[3] = mesh_new(); mesh_box(dm_fo[3], .30f, .35f, .06f, 0x3cb85c);
            static const float DA[6] = { 1.9f, 2.6f, 3.3f, 4.0f, 4.7f, 5.4f };
            for (int t2 = 0; t2 < 6; t2++) {
                float tx = sinf(DA[t2]) * 13.5f, tz = cosf(DA[t2]) * 13.5f;
                rig_init(&a->nodes[spn], -1, v3(tx, -1.4f, tz));
                a->nodes[spn].rot = v3(0, 0.7f, 0);
                float fy2[5] = { .35f, .95f, 1.35f, 1.72f, 2.05f };
                a->parts[np].mesh = dm_trk; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, fy2[0], 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                for (int q = 0; q < 4; q++) {
                    a->parts[np].mesh = dm_fo[q]; a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, fy2[q + 1], 0),
                                 v3(0, 0, 0), v3(1, 1, 1));
                }
                spn++;
            }
            /* gente (reducida) con tint naranja sobre el gris */
            for (int i = 0; i < 12; i++) {
                float ang = back_ang - 1.3f + 2.6f * (float)i / 11.0f;
                float x = sinf(ang) * 13.2f, z = cosf(ang) * 13.2f;
                rig_init(&a->nodes[spn], -1, v3(x, -1.4f, z));
                float yaw = atan2f(-x, -z);
                Mesh *mm[3] = { sp_body[i & 1], sp_arm[i & 1], sp_head[i & 1] };
                float oy[3] = { .51f, .88f, 1.20f };
                for (int q = 0; q < 3; q++) {
                    a->parts[np].mesh = mm[q];
                    a->parts[np].node = spn;
                    a->parts[np].tint = 0xffa04a;
                    mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                 v3(0, yaw, 0), v3(1, 1, 1));
                }
                spn++;
            }
            /* lapidas alrededor */
            Mesh *st_m = mesh_new(); mesh_box(st_m, .75f, .95f, .18f, 0x9a93ad);
            Mesh *stt_m = mesh_new(); mesh_uv_sphere(stt_m, .38f, 6, 4, 0xa8a1bd);
            static const float STA[8] = { 0.85f, 1.45f, 2.05f, 2.75f,
                                          3.45f, 4.15f, 4.85f, 5.55f };
            for (int i = 0; i < 8; i++) {
                float x = sinf(STA[i]) * 12.2f, z = cosf(STA[i]) * 12.2f;
                rig_init(&a->nodes[spn], -1, v3(x, -1.4f, z));
                a->nodes[spn].rot = v3(0, atan2f(-x, -z), 0);
                a->parts[np].mesh = st_m; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .48f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                a->parts[np].mesh = stt_m; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .98f, 0),
                             v3(0, 0, 0), v3(1, .55f, .24f));
                spn++;
            }
            /* papel picado: 2 mastiles + sarta de rectangulos de colores */
            Mesh *pp_post = mesh_new(); mesh_box(pp_post, .09f, 3.4f, .09f, 0x4a2a3a);
            Mesh *pp_line = mesh_new(); mesh_box(pp_line, 6.4f, .04f, .04f, 0x2a1a2e);
            Mesh *pp_cl[8];
            static const uint32_t PPC[8] = { 0xe7549c, 0x2ac8d8, 0xffc21f, 0x3cb85c,
                                             0xff6b1a, 0xb46ae8, 0xe63b3b, 0xf5f2ea };
            for (int q = 0; q < 8; q++) {
                pp_cl[q] = mesh_new(); mesh_box(pp_cl[q], .34f, .45f, .03f, PPC[q]);
            }
            static const float PPA[3] = { 2.6f, 3.84f, 5.1f };
            for (int bi = 0; bi < 3; bi++) {
                float rad = (bi == 1) ? 16.5f : 15.0f;
                float x = sinf(PPA[bi]) * rad, z = cosf(PPA[bi]) * rad;
                rig_init(&a->nodes[spn], -1, v3(x, -1.4f, z));
                a->nodes[spn].rot = v3(0, atan2f(-x, -z), 0);
                for (int qx = -1; qx <= 1; qx += 2) {
                    a->parts[np].mesh = pp_post; a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(qx * 3.2f, 1.7f, 0),
                                 v3(0, 0, 0), v3(1, 1, 1));
                }
                a->parts[np].mesh = pp_line; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 3.3f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                for (int q = 0; q < 8; q++) {
                    a->parts[np].mesh = pp_cl[q]; a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local,
                                 v3(-2.8f + q * .8f, 3.02f, 0),
                                 v3(0, 0, (q & 1) ? .05f : -.05f), v3(1, 1, 1));
                }
                spn++;
            }
            /* flores de cempasuchil en las esquinas */
            Mesh *fl_stem = mesh_new(); mesh_box(fl_stem, .14f, .8f, .14f, 0x1e7a3c);
            Mesh *fl_o = mesh_new(); mesh_uv_sphere(fl_o, .3f, 6, 4, 0xff8a1a);
            Mesh *fl_y = mesh_new(); mesh_uv_sphere(fl_y, .24f, 6, 4, 0xffc21f);
            static const float FLA[4] = { 2.2f, 3.2f, 4.4f, 5.3f };
            for (int i = 0; i < 4; i++) {
                float x = sinf(FLA[i]) * 11.3f, z = cosf(FLA[i]) * 11.3f;
                rig_init(&a->nodes[spn], -1, v3(x, -1.4f, z));
                a->nodes[spn].rot = v3(0, atan2f(-x, -z), 0);
                a->parts[np].mesh = fl_stem; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .4f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                a->parts[np].mesh = fl_o; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .95f, 0),
                             v3(0, 0, 0), v3(1, 1, 1));
                for (int q = -1; q <= 1; q += 2) {
                    a->parts[np].mesh = fl_y; a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(q * .28f, .82f, .1f),
                                 v3(0, 0, 0), v3(1, 1, 1));
                }
                spn++;
            }
        }
        a->dm1 = spn;
        /* VOLCAN: costra oscura + picos filosos + rocas en la lava. */
        a->lv0 = spn;
        {
            Mesh *lv_gnd = mesh_new(); mesh_disc(lv_gnd, 24.0f, 0x160409);
            rig_init(&a->nodes[spn], -1, v3(0, -1.46f, 0));
            a->parts[np].mesh = lv_gnd; a->parts[np].node = spn;
            a->parts[np].tint = 0xffffff;
            mat4_ident(&a->parts[np++].local);
            spn++;
            /* picos: cono de 6 lados con pivot arriba (mesh_taper) */
            Mesh *lv_spk = mesh_new();
            mesh_taper(lv_spk, 1.0f, 0.05f, 1.0f, 6, 0x2e1b26, 0x2e1b26, 0);
            Mesh *lv_spk2 = mesh_new();
            mesh_taper(lv_spk2, 1.0f, 0.05f, 1.0f, 6, 0x472635, 0x472635, 0);
            for (int i = 0; i < 16; i++) {
                float ang = 0.4f + i * 2.39996f;
                float rad = 11.0f + ((i * 37) % 60) / 10.0f;
                float H = 1.8f + ((i * 53) % 30) / 10.0f;
                float wd = 0.8f + ((i * 29) % 10) / 10.0f;
                float x = sinf(ang) * rad, z = cosf(ang) * rad;
                rig_init(&a->nodes[spn], -1, v3(x, -1.45f, z));
                a->parts[np].mesh = (i & 1) ? lv_spk2 : lv_spk;
                a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, H, 0),
                             v3(((i % 5) - 2) * 0.06f, i * 1.1f,
                                  ((i % 3) - 1) * 0.08f),
                             v3(wd, H, wd));
                spn++;
            }
            /* rocas semisumergidas */
            Mesh *lv_rk = mesh_new();
            mesh_uv_sphere(lv_rk, 1.0f, 7, 5, 0x3a2028);
            for (int i = 0; i < 8; i++) {
                float ang = 1.1f + i * 2.39996f;
                float rad = 10.5f + ((i * 41) % 65) / 10.0f;
                float sc = 0.8f + ((i * 31) % 12) / 10.0f;
                float x = sinf(ang) * rad, z = cosf(ang) * rad;
                rig_init(&a->nodes[spn], -1, v3(x, -1.32f, z));
                a->parts[np].mesh = lv_rk; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 0, 0),
                             v3(0, i * 0.9f, 0), v3(sc * 1.4f, sc * 0.45f, sc));
                spn++;
            }
            /* conos volcanicos lejanos (siluetas al fondo) */
            Mesh *lv_big = mesh_new();
            mesh_taper(lv_big, 1.0f, 0.08f, 1.0f, 7, 0x241118, 0x241118, 0);
            static const float LVA[3] = { 3.1f, 3.85f, 4.6f };
            static const float LVH[3] = { 5.5f, 8.0f, 6.5f };
            static const float LVW[3] = { 4.0f, 5.0f, 4.5f };
            for (int i = 0; i < 3; i++) {
                float x = sinf(LVA[i]) * 20.5f, z = cosf(LVA[i]) * 20.5f;
                rig_init(&a->nodes[spn], -1, v3(x, -1.45f, z));
                a->parts[np].mesh = lv_big; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, LVH[i], 0),
                             v3(0, i * 0.7f, 0), v3(LVW[i], LVH[i], LVW[i]));
                spn++;
            }
        }
        a->lv1 = spn;
        /* NEVADO: nieve en niveles escalonados + pinos con nieve
           encima + personitas abajo. */
        a->sn0 = spn;
        {
            float sn_y[4] = { -1.48f, -1.24f, -1.0f, -0.8f };
            float sn_r[4] = { 24.0f, 19.0f, 15.5f, 12.5f };
            uint32_t sn_c[4] = { 0xb9d9ee, 0xcfe8f6, 0xe4f4fc, 0xf6fcfe };
            rig_init(&a->nodes[spn], -1, v3(0, 0, 0));
            for (int q = 0; q < 4; q++) {
                Mesh *gm = mesh_new(); mesh_disc(gm, sn_r[q], sn_c[q]);
                a->parts[np].mesh = gm; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, sn_y[q], 0),
                             v3(0, 0, 0), v3(1, 1, 1));
            }
            /* dunas: elipses a la altura de su nivel de nieve */
            Mesh *sn_dune = mesh_new(); mesh_disc(sn_dune, 1.0f, 0xe2f1fa);
            for (int i = 0; i < 10; i++) {
                float ang = 0.7f + i * 2.4f;
                float rad = 12.0f + ((i * 37) % 70) / 10.0f;
                float gy = (rad <= 12.5f) ? -0.8f : (rad <= 15.5f) ? -1.0f
                         : (rad <= 19.0f) ? -1.24f : -1.48f;
                float x = sinf(ang) * rad, z = cosf(ang) * rad;
                a->parts[np].mesh = sn_dune; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(x, gy + 0.04f, z),
                             v3(0, i * 0.8f, 0),
                             v3(3.0f + (i % 3), 1, 1.0f + (i % 2) * 0.5f));
            }
            spn++;
            /* pinos altos planos (yaw 0.7, siempre de cara a la
               camara) con capita y polvo de nieve encima */
            Mesh *sn_trk = mesh_new(); mesh_box(sn_trk, .18f, .8f, .06f, 0x5d3a17);
            Mesh *sn_leaf[4];
            static const float SNW[4] = { 1.5f, 1.2f, .9f, .62f };
            static const uint32_t SNC[4] = { 0x14532e, 0x1a6b3a, 0x247f42, 0x2fa84f };
            for (int q = 0; q < 4; q++) {
                sn_leaf[q] = mesh_new();
                mesh_box(sn_leaf[q], SNW[q], .55f, .06f, SNC[q]);
            }
            Mesh *sn_cap = mesh_new(); mesh_box(sn_cap, .44f, .36f, .07f, 0xf5fafd);
            Mesh *sn_dust[2];
            sn_dust[0] = mesh_new(); mesh_box(sn_dust[0], 1.3f, .09f, .07f, 0xf0f8fc);
            sn_dust[1] = mesh_new(); mesh_box(sn_dust[1], 1.0f, .09f, .07f, 0xf0f8fc);
            static const float SNPA[7] = { 1.55f, 2.25f, 2.95f, 3.65f,
                                           4.35f, 5.05f, 5.75f };
            static const float SNPR[7] = { 13, 15.5f, 12, 16, 13.5f, 15, 12.5f };
            static const float SNPF[7] = { 1.25f, 1.45f, 1.15f, 1.5f,
                                           1.3f, 1.4f, 1.2f };
            static const float SLY[4] = { 0.95f, 1.4f, 1.85f, 2.25f };
            for (int i = 0; i < 7; i++) {
                float rad = SNPR[i];
                float gy = (rad <= 12.5f) ? -0.8f : (rad <= 15.5f) ? -1.0f
                         : (rad <= 19.0f) ? -1.24f : -1.48f;
                float pf = SNPF[i];
                float x = sinf(SNPA[i]) * rad, z = cosf(SNPA[i]) * rad;
                rig_init(&a->nodes[spn], -1, v3(x, gy, z));
                a->nodes[spn].rot = v3(0, 0.7f, 0);
                a->parts[np].mesh = sn_trk; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, .4f * pf, 0),
                             v3(0, 0, 0), v3(pf, pf, pf));
                np++;
                for (int q = 0; q < 4; q++) {
                    a->parts[np].mesh = sn_leaf[q]; a->parts[np].node = spn;
                    a->parts[np].tint = 0xffffff;
                    mat4_compose(&a->parts[np++].local, v3(0, SLY[q] * pf, 0),
                                 v3(0, 0, 0), v3(pf, pf, pf));
                    np++;
                }
                a->parts[np].mesh = sn_dust[0]; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 1.7f * pf, 0),
                             v3(0, 0, 0), v3(pf, pf, pf));
                np++;
                a->parts[np].mesh = sn_dust[1]; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 2.12f * pf, 0),
                             v3(0, 0, 0), v3(pf, pf, pf));
                np++;
                a->parts[np].mesh = sn_cap; a->parts[np].node = spn;
                a->parts[np].tint = 0xffffff;
                mat4_compose(&a->parts[np++].local, v3(0, 2.6f * pf, 0),
                             v3(0, 0, 0), v3(pf, pf, pf));
                np++;
                spn++;
            }
            /* personitas abajo (2 filas en arco, tint celeste) */
            for (int i = 0; i < 16; i++) {
                int row = (i < 9) ? 0 : 1;
                int idx = row ? i - 9 : i;
                int cnt = row ? 7 : 9;
                float rad = row ? 14.2f : 11.8f;
                float ang = back_ang - 1.15f + 2.3f * (float)idx / (float)(cnt - 1);
                float gy = row ? -1.0f : -0.8f;
                float x = sinf(ang) * rad, z = cosf(ang) * rad;
                rig_init(&a->nodes[spn], -1, v3(x, gy, z));
                float yaw = atan2f(-x, -z);
                Mesh *mm[3] = { sp_body[i & 1], sp_arm[i & 1], sp_head[i & 1] };
                float oy[3] = { .51f, .88f, 1.20f };
                for (int q = 0; q < 3; q++) {
                    a->parts[np].mesh = mm[q];
                    a->parts[np].node = spn;
                    a->parts[np].tint = 0xe8f2fa;
                    mat4_compose(&a->parts[np++].local, v3(0, oy[q], 0),
                                 v3(0, yaw, 0), v3(1, 1, 1));
                    np++;
                }
                spn++;
            }
        }
        a->sn1 = spn;
    }
    a->nparts = np;
    rig_update(a->nodes, A_NODE_COUNT);
    arena_set_map(a, 0);   /* arranca en el mapa de lucha */
}

static void node_vis(Arena *a, int i, int vis) {
    a->nodes[i].scl = vis ? v3(1, 1, 1) : v3(0, 0, 0);
}

void arena_set_map(Arena *a, int map) {
    a->map = (map < 0) ? 0 : (map > 6) ? 6 : map;
    for (int i = a->tote0; i < a->tote0 + 6; i++) node_vis(a, i, a->map == 0);
    for (int i = a->sp0; i < a->alm0; i++) node_vis(a, i, a->map == 0);
    for (int i = a->alm0; i < a->moon0; i++) node_vis(a, i, a->map == 1);
    for (int i = a->moon0; i < a->moon1; i++) node_vis(a, i, a->map == 1);
    for (int i = a->tj0; i < a->tj1; i++) node_vis(a, i, a->map == 2);
    for (int i = a->az0; i < a->az1; i++) node_vis(a, i, a->map == 3);
    for (int i = a->dm0; i < a->dm1; i++) node_vis(a, i, a->map == 4);
    for (int i = a->lv0; i < a->lv1; i++) node_vis(a, i, a->map == 5);
    for (int i = a->sn0; i < a->sn1; i++) node_vis(a, i, a->map == 6);
    /* BUILD 70: el mapa luna no tiene cuerdas (nodos 16..87) */
    for (int i = 16; i < 16 + A_ROPES * A_SEGS; i++)
        node_vis(a, i, a->map != 1);
    rig_update(a->nodes, A_NODE_COUNT);
}

void arena_set_rope_drop(Arena *a, float f) {
    a->rope_drop = clampf(f, 0.0f, 1.0f);
}

void arena_update(Arena *a, float dt) {
    (void)dt;
    /* Verlet XZ: inercia + resorte de reposo + constraints, extremos
       pineados. El resorte garantiza que la cuerda VUELVA a su recta
       (el constraint solo mantiene distancias, no la forma). */
    for (int r = 0; r < A_ROPES; r++) {
        float ax = a->rx[r][0], az = a->rz[r][0];
        float bx = a->rx[r][A_RP - 1], bz = a->rz[r][A_RP - 1];
        for (int k = 1; k < A_RP - 1; k++) {
            float vx = (a->rx[r][k] - a->px[r][k]) * ROPE_DAMP;
            float vz = (a->rz[r][k] - a->pz[r][k]) * ROPE_DAMP;
            a->px[r][k] = a->rx[r][k];
            a->pz[r][k] = a->rz[r][k];
            float tx = ax + (bx - ax) * (float)k / (A_RP - 1);
            float tz = az + (bz - az) * (float)k / (A_RP - 1);
            a->rx[r][k] += vx + (tx - a->rx[r][k]) * ROPE_REST;
            a->rz[r][k] += vz + (tz - a->rz[r][k]) * ROPE_REST;
        }
        for (int it = 0; it < ROPE_ITERS; it++) {
            for (int k = 0; k < A_SEGS; k++) {
                int k2 = k + 1;
                float dx = a->rx[r][k2] - a->rx[r][k];
                float dz = a->rz[r][k2] - a->rz[r][k];
                float d = sqrtf(dx * dx + dz * dz);
                if (d < 1e-5f) continue;
                float diff = (d - SEG_LEN) / d;
                int p1 = (k == 0), p2 = (k2 == A_RP - 1);
                if (!p1) { a->rx[r][k] += dx * diff * 0.5f; a->rz[r][k] += dz * diff * 0.5f; }
                if (!p2) { a->rx[r][k2] -= dx * diff * 0.5f; a->rz[r][k2] -= dz * diff * 0.5f; }
            }
        }
        /* reposicionar los segmentos de tubo: cada uno con SU direccion
           local (P[k] -> P[k+1]) para que el doblez se vea suave */
        int lvl = r % 3;
        int uu = r / 3;
        float drop = a->rope_drop;
        float fy = (lvl == 0) ? 0.30f : (lvl == 1) ? 0.20f : 0.10f;
        float yy = rope_h[lvl] + (fy - rope_h[lvl]) * drop;
        for (int k = 0; k < A_SEGS; k++) {
            /* al caer, la cuerda se afloja hacia el centro del ring */
            float sg0 = drop * 1.4f *
                        sinf((float)M_PI * (float)k / (float)(A_RP - 1));
            float sg1 = drop * 1.4f *
                        sinf((float)M_PI * (float)(k + 1) / (float)(A_RP - 1));
            float x0v = a->rx[r][k] - CA[uu][0] * sg0;
            float z0v = a->rz[r][k] - CA[uu][1] * sg0;
            float x1v = a->rx[r][k + 1] - CA[uu][0] * sg1;
            float z1v = a->rz[r][k + 1] - CA[uu][1] * sg1;
            seg_pose(&a->parts[19 + r * A_SEGS + k],
                     x0v, yy, z0v, x1v - x0v, z1v - z0v);
        }
    }
}

void arena_rope_impact(Arena *a, int u, float x, float z, float nx, float nz, float power) {
    float hx = CA[u][0], hz = CA[u][1];
    float f = x * hx + z * hz;
    if (f < US - 1.0f || f > US + 1.0f) return;
    float g = -x * hz + z * hx;          /* -GL..GL a lo largo de la cuerda */
    float t = (g + GL) / (2.0f * GL);    /* 0..1 a lo largo */
    if (t < 0.0f || t > 1.0f) return;
    float kc = t * (A_RP - 1);           /* punto mas cercano (float) */
    for (int lvl = 0; lvl < 3; lvl++) {
        int r = u * 3 + lvl;
        for (int k = 1; k < A_RP - 1; k++) {
            float w = 1.0f - fabsf((float)k - kc) / 2.5f;   /* peso campana */
            if (w <= 0.0f) continue;
            float push = power * w * 0.10f;
            a->rx[r][k] += nx * push;
            a->rz[r][k] += nz * push;
            a->px[r][k] -= nx * push * 1.2f;   /* velocidad inducida: wobble */
            a->pz[r][k] -= nz * push * 1.2f;
        }
    }
}
