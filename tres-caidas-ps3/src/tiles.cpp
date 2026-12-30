/*
 * Losas hexagonales del ring (port de Nt + _d + Cv del original).
 *
 * El piso replica el disenO de la lona del original con GEOMETRIA PURA
 * (la version texturizada quedo apartada: el hardware la mostraba
 * trizada y a distancia no se puede depurar). Losas hexagonales con
 * juntura por gap (0.93), color por anillo: crema (rings 0-3), blanco
 * (ring 4), teal (ring 5); disco rojo central (r 3.05) + cluster de
 * puntos amarillos en los anillos 2-3; faldon alto solo en los 3 lados
 * con cuerda; grietas de tinta al dano. Cielo atardecer en render.c.
 */
#include "tiles.h"
#include "mesh.h"
#include "sim.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define SQRT3 1.732050808f

void tiles_build(Tiles *t) {
    memset(t, 0, sizeof(Tiles));
    memset(t->index, -1, sizeof t->index);
    int n = 0;

    /* geometria compartida: top por color de anillo + extras */
    t->mesh_top[0] = mesh_new();
    mesh_hex_top(t->mesh_top[0], 0xf6ead0); /* crema (rings 0-3) */
    t->mesh_top[1] = mesh_new();
    mesh_hex_top(t->mesh_top[1], 0xfffaf0); /* blanco (ring 4) */
    t->mesh_top[2] = mesh_new();
    mesh_hex_top(t->mesh_top[2], 0x0c6f7c); /* teal (ring 5) */
    t->mesh_top[3] = mesh_new();
    mesh_hex_top(t->mesh_top[3], 0x0d0608);
        /* base/juntura (tamanO completo) */ /* base/juntura (tamanO completo) */ /* base/juntura (tamanO
                                                                                     completo) */
    t->mesh_dots = mesh_new();
    mesh_dots(t->mesh_dots, .13f, 0xffd253); /* puntos amarillos */
    t->mesh_disc = mesh_new();
    mesh_disc(t->mesh_disc, 3.05f, 0xd8202f); /* circulo rojo central */
    t->mesh_skirt[0] = mesh_new();
    mesh_hex_skirt(t->mesh_skirt[0], 0xf6ead0, 0x0d020d);
    t->mesh_skirt[1] = mesh_new();
    mesh_hex_skirt(t->mesh_skirt[1], 0xd8202f, 0x0d020d);
    t->mesh_crk = mesh_new();
    mesh_cracks(t->mesh_crk);

    t->center_node = -1;
    for (int r = -TILE_KI; r <= TILE_KI; r++) {
        for (int q = -TILE_KI; q <= TILE_KI; q++) {
            int s = -q - r;
            if (s < -TILE_KI || s > TILE_KI)
                continue;
            Tile *tl = &t->tiles[n];
            tl->q = q;
            tl->r = r;
            tl->live = 1;
            tl->x = SQRT3 * ((float)q + (float)r * 0.5f);
            tl->z = 1.5f * (float)r;
            tl->state = T_XI;
            tl->y = 0;
            tl->node = n;
            t->index[q + 5 + (r + 5) * 11] = n;
            if (q == 0 && r == 0)
                t->center_node = n;
            rig_init(&t->nodes[n], -1, v3(tl->x, 0, tl->z));
            n++;
        }
    }
    t->count = n;
    t->tiles_left = n;
    tiles_reset(t);
}

// Ln.sim.mask, ZT and JT
static bool included(int stage, const Tile &t) {
    int q = t.q, r = t.r, k = (abs(q) + abs(r) + abs(q + r)) / 2;
    switch (stage) {
    case 1:
        if (k <= 1)
            return true;
        if (k == 2)
            return (q == 1 && (r == -2 || r == 1)) || (q == -2 && r == 1);
        for (int j = 0; j < 3; j++) {
            float angle = 1.57079633f + 2.0943951f * j, c = cosf(angle), s = sinf(angle);
            if (t.x * c + t.z * s > 0 && fabsf(-t.x * s + t.z * c) < .95f)
                return false;
        }
        return true;
    case 2:
        return k > 1;
    case 4:
        return !(k == 5 && (!q || !r || q + r == 0)) && !(q == -1 && (r == 2 || r == -1)) &&
               !(q == 2 && r == -1);
    case 5:
        return abs(r) <= 4 && fabsf(t.x) < 6.2f;
    case 6:
        return !((q == 3 && r == 0) || (q == 2 && r == 1) || ((q == -3 || q == -2) && r == 3) ||
                 (q == 0 && r == -3) || (q == -1 && r == -2));
    default:
        return true;
    }
}
void tiles_reset(Tiles *t, int stage) {
    t->stage = stage;
    t->wx = t->wz = 0;
    t->initial = 0;
    t->ropes = stage != 4 && stage != 5;
    const unsigned mat[][3] = {{0xf6ead0, 0x0c6f7c, 0xffd253}, {0xeef2c2, 0xc81e6a, 0xa9d95e},
                               {0xe7c3ae, 0x6d1026, 0xff8648}, {0xf2fbff, 0x1f62ad, 0xa6dcf4},
                               {0xe6e6f7, 0x3a2a86, 0xbcbfe9}, {0xf0a273, 0xa33622, 0xe27f4f},
                               {0x2c1454, 0xff8a1c, 0xffd253}};
    Mesh *meshes[] = {t->mesh_top[0], t->mesh_top[2], t->mesh_dots};
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < meshes[k]->nf; j++)
            meshes[k]->f[j].rgb = mat[stage][k];
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        tl->state = included(stage, *tl) ? T_XI : T_MASK;
        if (tl->state == T_XI)
            t->initial++;
        tl->dmg = 0;
        tl->y = 0;
        tl->tilt = 0;
        tl->t = 0;
        t->nodes[i].pos = v3(tl->x, 0, tl->z);
        t->nodes[i].rot = v3(0, 0, 0);
    }
    t->tiles_left = t->initial;
    rig_update(t->nodes, t->count);
}

void tiles_crack(Tiles *t, float x, float z, float e) {
    int i = tiles_at(t, x, z);
    if (i < 0)
        return;
    Tile *tl = &t->tiles[i];
    if (tl->state != T_XI)
        return;
    tl->dmg += e;
    if (tl->dmg >= 2) {
        if (t->tiles_left > 1) {
            tl->state = T_LS;
            tl->t = 0.55f;
            t->tiles_left--;
            t->break_flash = 0.15f;
        } else {
            tl->dmg = 1; /* la ultima losa nunca se rompe (port) */
        }
    }
}

int tiles_at(Tiles *t, float x, float z) {
    float r = z / 1.5f, q = x / SQRT3 - r * .5f, s = -q - r;
    int a = int(floorf(q + .5f)), b = int(floorf(r + .5f)), c = int(floorf(s + .5f));
    float u = fabsf(a - q), v = fabsf(b - r), w = fabsf(c - s);
    if (u > v && u > w)
        a = -b - c;
    else if (v > w)
        b = -a - c;
    return abs(a) > 5 || abs(b) > 5 ? -1 : t->index[a + 5 + (b + 5) * 11];
}

int tiles_floor(Tiles *t, float x, float z, float r) {
    static const float dx[] = {0, 1, .5f, -.5f, -1, -.5f, .5f};
    static const float dz[] = {0, 0, .8660254f, .8660254f, 0, -.8660254f, -.8660254f};
    for (int k = 0; k < (r ? 7 : 1); ++k) {
        int i = tiles_at(t, x + r * dx[k], z + r * dz[k]);
        if (i >= 0 && t->tiles[i].state <= T_LS)
            return 1;
    }
    return 0;
}

void tiles_update(Tiles *t, float dt, bool respawn) {
    int dirty = 0;
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        switch (tl->state) {
        case T_LS:
            dirty = 1;
            t->nodes[i].pos =
                v3(tl->x + sinf(tl->t * 47.0f) * 0.03f, 0, tl->z + cosf(tl->t * 53.0f) * 0.03f);
            tl->t -= dt;
            if (tl->t <= 0) {
                tl->state = T_OA;
                tl->vy = -1;
                tl->tilt = 0;
                tl->tx = sim_random() * 2.0f - 1.0f;
                tl->tz = sim_random() * 2.0f - 1.0f;
                dirty = 1;
            }
            break;
        case T_OA:
            tl->vy -= 20.0f * dt;
            tl->y += tl->vy * dt;
            tl->tilt += dt * 1.6f;
            t->nodes[i].pos = v3(tl->x + tl->tx * 0.5f, tl->y, tl->z + tl->tz * 0.5f);
            t->nodes[i].rot = v3(tl->tilt * tl->tz, 0, tl->tilt * tl->tx);
            dirty = 1;
            if (tl->y < -26) {
                tl->state = T_ML;
                tl->t = 0;
                t->nodes[i].pos = v3(tl->x, 0, tl->z);
                t->nodes[i].rot = v3(0, 0, 0);
                dirty = 1;
            }
            break;
        case T_ML:
            if (!respawn)
                break;
            if ((tl->t += dt) > 3.2f) {
                tl->state = T_DU;
                tl->y = -7;
                tl->dmg = tl->tilt = tl->vy = tl->t = 0;
                t->tiles_left++;
                dirty = 1;
            }
            break;
        case T_DU:
            tl->y += 17.0f * dt;
            if (tl->y >= 0) {
                tl->y = 0;
                tl->state = T_XI;
                tl->dmg = 0;
                t->nodes[i].pos = v3(tl->x, 0, tl->z);
                t->nodes[i].rot = v3(0, 0, 0);
                dirty = 1;
            } else {
                t->nodes[i].pos = v3(tl->x, tl->y, tl->z);
                dirty = 1;
            }
            break;
        default:
            break;
        }
    }
    if (dirty)
        rig_update(t->nodes, t->count);
}

void tiles_draw(Tiles *t) {
    static Part parts[TILE_COUNT * 5 + 16];
    int n = 0;
    /* disco rojo central (colgado de la losa central, estatico) */
    if (t->stage == 0 && t->tiles_left == t->count && t->center_node >= 0 &&
        t->tiles[t->center_node].state != T_ML) {
        parts[n].mesh = t->mesh_disc;
        parts[n].node = t->center_node;
        parts[n].tint = 0xffffff;
        mat4_ident(&parts[n].local);
        n++;
    }
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        int ring = (abs(tl->q) + abs(tl->r) + abs(tl->q + tl->r)) / 2;
        int borde = ring == TILE_KI;
        if (tl->state == T_ML || tl->state == T_MASK)
            continue;

        parts[n].mesh = t->mesh_top[3];
        parts[n].node = i;
        parts[n].tint = 0xffffff;
        mat4_compose(&parts[n].local, v3(0, -0.035f, 0), v3(0, 0, 0), v3(1.0152f, 1, 1.0152f));
        n++;

        parts[n].mesh = t->mesh_top[ring >= 4 ? (ring == 4 ? 1 : 2) : 0];
        parts[n].node = i;
        parts[n].tint = tl->state==T_LS?0xff3848:0xffffff;
        mat4_ident(&parts[n].local);
        n++;

        /* puntos amarillos en los anillos 2-3 (fuera del disco rojo) */
        if (ring == 2 || ring == 3) {
            parts[n].mesh = t->mesh_dots;
            parts[n].node = i;
            parts[n].tint = 0xffffff;
            mat4_compose(&parts[n].local, v3(0, 0, 0), v3(0, (float)(i % 6) * 1.0471975f, 0),
                         v3(1, 1, 1));
            n++;
        }

        /* faldon SOLO en los bordes con cuerda: r=-5 (normal (0,-1)),
           q=-5 (normal (-.866,.5)), s=-5 (normal (.866,.5)) — los otros
           3 lados son orillas abiertas (port de ca[] del original) */
        if (borde) {
            int s = -tl->q - tl->r;
            int con_cuerda = (tl->r == -TILE_KI) || (tl->q == -TILE_KI) || (s == -TILE_KI);
            if (con_cuerda) {
                parts[n].mesh = t->mesh_skirt[ring & 1];
                parts[n].node = i;
                parts[n].tint = 0xffffff;
                mat4_ident(&parts[n].local);
                n++;
            }
        }

        if (tl->dmg >= 1) {
            parts[n].mesh = t->mesh_crk;
            parts[n].node = i;
            parts[n].tint = 0xffffff;
            mat4_compose(&parts[n].local, v3(0, 0, 0), v3(0, (float)i * 2.39996f, 0), v3(1, 1, 1));
            n++;
        }
    }
    r_draw_parts(t->nodes, parts, n);
}
