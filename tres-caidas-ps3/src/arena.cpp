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
    // Ry(atan2(-dz,dx)) * Rz(pi/2), without inverse and forward trig.
    float len=sqrtf(dx*dx+dz*dz);
    float c=len>1e-6f?dx/len:1, s=len>1e-6f?-dz/len:0;
    p->local=Mat4{{0,-c,s,x, 1,0,0,y, 0,s,c,z, 0,0,0,1}};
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
    a->nparts = np;
    rig_update(a->nodes, A_NODE_COUNT);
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
        for (int k = 0; k < A_SEGS; k++) {
            float dxk = a->rx[r][k + 1] - a->rx[r][k];
            float dzk = a->rz[r][k + 1] - a->rz[r][k];
            seg_pose(&a->parts[a->nparts - A_ROPES*A_SEGS + r * A_SEGS + k],
                     a->rx[r][k], rope_h[lvl], a->rz[r][k], dxk, dzk);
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
