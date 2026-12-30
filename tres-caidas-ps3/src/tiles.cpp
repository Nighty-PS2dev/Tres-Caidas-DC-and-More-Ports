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
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define SQRT3 1.732050808f



void tiles_build(Tiles *t) {
    memset(t, 0, sizeof(Tiles));
    int n = 0;

    /* geometria compartida: top por color de anillo + extras */
    t->mesh_top[0] = mesh_new();
    mesh_hex_top(t->mesh_top[0], 0xf6ead0);      /* crema (rings 0-3) */
    t->mesh_top[1] = mesh_new();
    mesh_hex_top(t->mesh_top[1], 0xfffaf0);      /* blanco (ring 4) */
    t->mesh_top[2] = mesh_new();
    mesh_hex_top(t->mesh_top[2], 0x0c6f7c);      /* teal (ring 5) */
    t->mesh_top[3] = mesh_new();
    mesh_hex_top(t->mesh_top[3], 0x0d0608);      /* base/juntura (tamanO completo) */      /* base/juntura (tamanO completo) */      /* base/juntura (tamanO completo) */
    t->mesh_dots = mesh_new();
    mesh_dots(t->mesh_dots, .13f, 0xffd253);     /* puntos amarillos */
    t->mesh_disc = mesh_new();
    mesh_disc(t->mesh_disc, 3.05f, 0xd8202f);    /* circulo rojo central */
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
            if (s < -TILE_KI || s > TILE_KI) continue;
            Tile *tl = &t->tiles[n];
            tl->q = q; tl->r = r;
            tl->live = 1;
            tl->x = SQRT3 * ((float)q + (float)r * 0.5f);
            tl->z = 1.5f * (float)r;
            tl->state = T_XI;
            tl->y = 0;
            tl->node = n;
            if (q == 0 && r == 0) t->center_node = n;
            rig_init(&t->nodes[n], -1, v3(tl->x, 0, tl->z));
            n++;
        }
    }
    t->count = n;
    t->tiles_left = n;
    tiles_reset(t);
}

void tiles_reset(Tiles *t) {
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        tl->state = T_XI;
        tl->dmg = 0;
        tl->y = 0;
        tl->tilt = 0;
        tl->t = 0;
        t->nodes[i].pos = v3(tl->x, 0, tl->z);
        t->nodes[i].rot = v3(0, 0, 0);
    }
    t->tiles_left = t->count;
    rig_update(t->nodes, t->count);
}

void tiles_crack(Tiles *t, float x, float z, float e) {
    int i = tiles_at(t, x, z);
    if (i < 0) return;
    Tile *tl = &t->tiles[i];
    if (tl->state != T_XI) return;
    tl->dmg += e;
    if (tl->dmg >= 2) {
        if (t->tiles_left > 1) {
            tl->state = T_LS;
            tl->t = 0.55f;
            t->tiles_left--;
            t->break_flash = 0.15f;
        } else {
            tl->dmg = 1;  /* la ultima losa nunca se rompe (port) */
        }
    }
}

int tiles_at(Tiles *t, float x, float z) {
    /* world -> axial con redondeo cubico (invertir x = SQRT3*(q + r/2), z = 1.5r) */
    float rf = z / 1.5f;
    float qf = x / SQRT3 - rf * 0.5f;
    int rq = (int)lroundf(qf), rr = (int)lroundf(rf);
    float dcx = SQRT3 * (rq + rr * 0.5f) - x;
    float dcz = 1.5f * rr - z;
    float best = dcx * dcx + dcz * dcz;
    /* probar vecinos en caso de borde */
    int bq = rq, br = rr;
    for (int dq = -1; dq <= 1; dq++)
        for (int dr = -1; dr <= 1; dr++) {
            int cq = rq + dq, cr = rr + dr;
            float cx = SQRT3 * (cq + cr * 0.5f) - x;
            float cz = 1.5f * cr - z;
            float d = cx * cx + cz * cz;
            if (d < best) { best = d; bq = cq; br = cr; }
        }
    rq = bq; rr = br;
    /* rechazo: la losa mas cercana debe estar razonablemente cerca
       (circumradio 1 + margen) */
    if (best > 1.15f * 1.15f) return -1;
    int rs = -rq - rr;
    if (rq < -TILE_KI || rq > TILE_KI || rr < -TILE_KI || rr > TILE_KI) return -1;
    if (rs < -TILE_KI || rs > TILE_KI) return -1;
    for (int i = 0; i < t->count; i++)
        if (t->tiles[i].q == rq && t->tiles[i].r == rr) return i;
    return -1;
}

int tiles_floor(Tiles *t, float x, float z, float r) {
    float ox[4] = { 0, r, -r, 0 };
    float oz[4] = { 0, 0, 0, r };
    for (int k = 0; k < 4; k++) {
        int i = tiles_at(t, x + ox[k], z + oz[k]);
        if (i >= 0 && t->tiles[i].state <= T_LS) return 1;
    }
    return 0;
}

void tiles_update(Tiles *t, float dt, bool respawn) {
    int dirty = 0;
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        switch (tl->state) {
        case T_LS:
            t->nodes[i].pos = v3(tl->x + sinf(tl->t * 47.0f) * 0.03f, 0,
                                 tl->z + cosf(tl->t * 53.0f) * 0.03f);
            tl->t -= dt;
            if (tl->t <= 0) {
                tl->state = T_OA;
                tl->vy = -1;
                tl->tilt = 0;
                tl->tx = (rand() / (float)RAND_MAX) * 2.0f - 1.0f;
                tl->tz = (rand() / (float)RAND_MAX) * 2.0f - 1.0f;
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
            if (!respawn) break;
            if (tl->t < 3.2f) {
                tl->t += dt;
            } else {
                tl->state = T_DU;
                tl->y = -26;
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
                t->tiles_left++;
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
    if (t->center_node >= 0) {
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

        parts[n].mesh = t->mesh_top[3];
        parts[n].node = i;
        parts[n].tint = 0xffffff;
        mat4_compose(&parts[n].local, v3(0, -0.035f, 0), v3(0, 0, 0),
                     v3(1.0152f, 1, 1.0152f));
        n++;

        if (tl->state == T_ML) continue;

        parts[n].mesh = t->mesh_top[ring >= 4 ? (ring == 4 ? 1 : 2) : 0];
        parts[n].node = i;
        parts[n].tint = 0xffffff;
        mat4_ident(&parts[n].local);
        n++;

        /* puntos amarillos en los anillos 2-3 (fuera del disco rojo) */
        if (ring == 2 || ring == 3) {
            parts[n].mesh = t->mesh_dots;
            parts[n].node = i;
            parts[n].tint = 0xffffff;
            mat4_compose(&parts[n].local, v3(0, 0, 0),
                         v3(0, (float)(i % 6) * 1.0471975f, 0), v3(1, 1, 1));
            n++;
        }

        /* faldon SOLO en los bordes con cuerda: r=-5 (normal (0,-1)),
           q=-5 (normal (-.866,.5)), s=-5 (normal (.866,.5)) — los otros
           3 lados son orillas abiertas (port de ca[] del original) */
        if (borde) {
            int s = -tl->q - tl->r;
            int con_cuerda =
                (tl->r == -TILE_KI) || (tl->q == -TILE_KI) || (s == -TILE_KI);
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
            mat4_compose(&parts[n].local, v3(0, 0, 0),
                         v3(0, (float)i * 2.39996f, 0), v3(1, 1, 1));
            n++;
        }
    }
    r_draw_parts(t->nodes, parts, n);
}
