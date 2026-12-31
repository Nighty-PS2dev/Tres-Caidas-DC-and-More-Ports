/*
 * Losas hexagonales del ring (port de Nt + _d + Cv del original).
 *
 * El piso replica el disenO de la lona del original con GEOMETRIA PURA
 * (la version texturizada quedo apartada: el hardware la mostraba
 * trizada y a distancia no se puede depurar). Losas hexagonales con
 * juntura por gap (0.93), color por anillo: crema (rings 0-3), blanco
 * (ring 4), teal (ring 5); baldosas centrales rojas (BUILD 77, sin disco) + cluster de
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
    t->mesh_top[4] = mesh_new();
    mesh_hex_top(t->mesh_top[4], 0xe07820);      /* borde naranja (dia de muertos) */
    t->mesh_top[5] = mesh_new();
    mesh_hex_top(t->mesh_top[5], 0x241236);      /* top oscuro (dia de muertos) */
    t->mesh_top[6] = mesh_new();
    mesh_hex_top(t->mesh_top[6], 0x57182b);      /* anillo exterior basalto (volcan) */
    t->mesh_top[7] = mesh_new();
    mesh_hex_top(t->mesh_top[7], 0xe6f3fb);      /* nieve (rings 0-3 del mapa nevado) */
    t->mesh_top[8] = mesh_new();
    mesh_hex_top(t->mesh_top[8], 0x8fd4ee);      /* hielo del nevado (se rompe al pisarlo) */
    t->mesh_top[9] = mesh_new();
    mesh_hex_top(t->mesh_top[9], 0xd8202f);      /* rojo central (BUILD 77) */
    t->mesh_top[3] = mesh_new();
    mesh_hex_top(t->mesh_top[3], 0x0d0608);      /* base/juntura (tamanO completo) */      /* base/juntura (tamanO completo) */      /* base/juntura (tamanO completo) */
    t->mesh_dots = mesh_new();
    mesh_dots(t->mesh_dots, .13f, 0xffd253);     /* puntos amarillos */
    t->mesh_skirt[0] = mesh_new();
    mesh_hex_skirt(t->mesh_skirt[0], 0xf6ead0, 0x0d020d);
    t->mesh_skirt[1] = mesh_new();
    mesh_hex_skirt(t->mesh_skirt[1], 0xd8202f, 0x0d020d);
    t->mesh_crk = mesh_new();
    mesh_cracks(t->mesh_crk);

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
            rig_init(&t->nodes[n], -1, v3(tl->x, 0, tl->z));
            n++;
        }
    }
    t->count = n;
    t->tiles_left = n;
    tiles_reset(t);
}

void tiles_set_map(Tiles *t, int map) {
    t->map = map;
    for (int i = 0; i < t->count; i++) { t->tiles[i].hole = 0; t->tiles[i].ice = 0; t->tiles[i].norestore = 0; }
    static const int H1[3][2] = { { -1, -3 }, { 2, 1 }, { 0, 4 } };
    static const int H2[15][2] = {
        { -2, 0 }, { -3, 0 }, { -4, 0 }, { -3, 1 }, { -2, 1 },
        { 1, -1 }, { 2, -1 }, { 3, -1 }, { 2, -2 }, { 3, -2 },
        { -1, 3 }, { 0, 3 }, { 1, 3 }, { 0, 4 }, { 1, 4 }
    };
    static const int H4[6][2] = {
        { 5, -2 }, { 4, -4 }, { -5, 2 }, { -4, 3 }, { 0, 5 }, { 1, 4 }
    };
    static const int H5[7][2] = {   /* volcan: el crater del centro */
        { 0, 0 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, 0 }, { -1, 1 }, { 0, 1 }
    };
    const int (*hs)[2] = (map == 1) ? H1 : (map == 2) ? H2 : (map == 4) ? H4
                       : (map == 5) ? H5 : NULL;
    int nh = (map == 1) ? 3 : (map == 2) ? 15 : (map == 4) ? 6 : (map == 5) ? 7 : 0;
    for (int k2 = 0; k2 < nh; k2++)
        for (int i = 0; i < t->count; i++)
            if (t->tiles[i].q == hs[k2][0] && t->tiles[i].r == hs[k2][1])
                t->tiles[i].hole = 1;
    if (map == 6) {   /* nevado: pocas baldosas de hielo (sin regenerar) */
        static const int ICE[6][2] = {
            { 0, 2 }, { -2, 0 }, { 2, -2 }, { 4, 1 }, { -1, -3 }, { 1, 4 }
        };
        for (int k2 = 0; k2 < 6; k2++)
            for (int i = 0; i < t->count; i++)
                if (t->tiles[i].q == ICE[k2][0] && t->tiles[i].r == ICE[k2][1])
                    t->tiles[i].ice = 1;
    }
    tiles_reset(t);
}

void tiles_reset(Tiles *t) {
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        tl->norestore = 0;   /* la ronda nueva restaura la fase final */
        if (tl->hole) {   /* ausente permanente del mapa luna */
            tl->state = T_ML;
            tl->dmg = 0; tl->y = -26; tl->tilt = 0; tl->t = 0;
            t->nodes[i].pos = v3(tl->x, -26, tl->z);
            t->nodes[i].rot = v3(0, 0, 0);
            continue;
        }
        tl->state = T_XI;
        tl->dmg = 0;
        tl->y = 0;
        tl->tilt = 0;
        tl->t = 0;
        t->nodes[i].pos = v3(tl->x, 0, tl->z);
        t->nodes[i].rot = v3(0, 0, 0);
    }
    t->tiles_left = 0;
    for (int i = 0; i < t->count; i++)
        if (!t->tiles[i].hole) t->tiles_left++;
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

/* pisada sobre baldosa de hielo: entra en temblor y cae (como
   tiles_crack al superar el danio, pero permanente al caer) */
int tiles_phase_break(Tiles *t) {
    /* fase final (BUILD 70): baldosa viva al azar que tiembla, cae y
       NO regenera hasta el tiles_reset de la siguiente ronda */
    if (t->tiles_left <= 5) return -1;   /* deja un minimo de ring jugable */
    for (int tries = 0; tries < 48; tries++) {
        int i = rand() % t->count;
        Tile *tl = &t->tiles[i];
        if (tl->hole || tl->state != T_XI) continue;
        tl->norestore = 1;
        tl->state = T_LS;
        tl->t = 0.55f;
        t->tiles_left--;
        return i;
    }
    return -1;
}

int tiles_ice_touch(Tiles *t, int idx) {
    if (idx < 0 || idx >= t->count) return 0;
    Tile *tl = &t->tiles[idx];
    if (!tl->ice || tl->hole || tl->state != T_XI) return 0;
    if (t->tiles_left <= 1) return 0;
    tl->state = T_LS;
    tl->t = 0.55f;
    tl->dmg = 2;
    t->tiles_left--;
    t->break_flash = 0.15f;
    return 1;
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

int tiles_safe_idx(Tiles *t, int idx) {
    if (idx < 0 || idx >= t->count) return -1;
    Tile *tl = &t->tiles[idx];
    if (tl->hole || tl->ice || tl->state != T_XI) return -1;
    return idx;
}

int tiles_nearest_safe(Tiles *t, float x, float z, const int *taken, int ntaken) {
    int best = -1;
    float bd = 1e18f;
    for (int i = 0; i < t->count; i++) {
        if (tiles_safe_idx(t, i) != i) continue;
        int dup = 0;
        for (int q = 0; q < ntaken; q++)
            if (taken && taken[q] == i) dup = 1;
        if (dup) continue;
        float dx = t->tiles[i].x - x, dz = t->tiles[i].z - z;
        float d = dx * dx + dz * dz;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}

void tiles_update(Tiles *t, float dt) {
    int dirty = 0;
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        if (tl->hole) continue;   /* nunca vuelve (mapa luna) */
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
                if (tl->ice) tl->hole = 1;   /* el hielo NO se regenera */
                tl->t = 0;
                t->nodes[i].pos = v3(tl->x, 0, tl->z);
                t->nodes[i].rot = v3(0, 0, 0);
                dirty = 1;
            }
            break;
        case T_ML:
            if (tl->norestore) break;   /* BUILD 70: vuelve al resetear la ronda */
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
    for (int i = 0; i < t->count; i++) {
        Tile *tl = &t->tiles[i];
        int ring = (abs(tl->q) + abs(tl->r) + abs(tl->q + tl->r)) / 2;
        int borde = ring == TILE_KI;

        if (tl->hole) continue;   /* sin baldosa ni base: hueco real */
        parts[n].mesh = (t->map == 4) ? t->mesh_top[4] : t->mesh_top[3];
        parts[n].node = i;
        parts[n].tint = 0xffffff;
        mat4_compose(&parts[n].local, v3(0, -0.035f, 0), v3(0, 0, 0),
                     v3(1.0152f, 1, 1.0152f));
        n++;

        if (tl->state == T_ML) continue;

        parts[n].mesh = (tl->ice) ? t->mesh_top[8]
                        : (ring <= 1) ? t->mesh_top[9]  /* centro rojo (B77) */
                        : (t->map == 4) ? t->mesh_top[5]
                        : (t->map == 5 && ring >= 5) ? t->mesh_top[6]
                        : (t->map == 6) ? t->mesh_top[ring >= 4 ? 1 : 7]
                        : t->mesh_top[ring >= 4 ? (ring == 4 ? 1 : 2) : 0];
        parts[n].node = i;
        parts[n].tint = 0xffffff;
        mat4_ident(&parts[n].local);
        n++;

        /* puntos amarillos en los anillos 2-3 (fuera del disco rojo) */
        if (t->map != 4 && t->map != 6 && (ring == 2 || ring == 3)) {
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

        if (tl->dmg >= 1) {   /* grieta visible desde el primer golpe */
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
