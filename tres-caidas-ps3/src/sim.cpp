/*
 * Fisica del jugador — port de BT() del bundle (linea 20090).
 * Cada bloque cita su contraparte original. dt = e.
 */
#include "sim.h"
#include "tiles.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* hook del detalle gelatinoso de cuerdas (main lo conecta al arena) */
void (*sim_rope_hook)(int u, float x, float z, float nx, float nz, float power) = 0;
void (*sim_hit_hook)(int atk_i, int vic_i, float power) = 0;

/* ca[]: 3 normales de cuerdas a -90, 30, 150 grados (port exacto) */
static const float CA[3][2] = {
    { 0.0f, -1.0f },
    {  0.8660254038f, 0.5f },
    { -0.8660254038f, 0.5f }
};
#define US 8.35f    /* distancia de cuerdas */
#define GL (US / 1.732050808f)

void sim_reset(Sim *n, float x, float z) {
    *n = Sim{};
    n->x = n->px = x;
    n->z = n->pz = z;
    n->y = 0;
    n->yaw = atan2f(-x, -z);
    n->scale = 1;
    n->active = 1;
    n->ioIv = 0;
    n->landT = 9;
    n->grounded = 1;
    n->coyote = 0.1f;
}

void Sim::equip(Power item) {
    power = item;
    remaining = item == Power::Chile ? 6.5f : item == Power::Tamal ? 7.5f :
                item == Power::Silla ? 14.f : 0.f;
    dashCd = 0;
}

void sim_input(Sim *n, float ix, float iz, int jump, int dash) {
    n->ix = ix;
    n->iz = iz;
    if (jump) n->jump = 1;
    if (dash) n->dash = 1;
}

void sim_update(Sim *n, float dt, Tiles *tiles) {
    float e = dt;
    n->slamLanded = false;
    n->px = n->x; n->py = n->y; n->pz = n->z;

    if (n->out) {
        /* GT(): estado de caida */
        n->outT += e;
        n->tomCd -= e;
        n->vy -= ST_G * e;
        n->y += n->vy * e;
        n->x += n->vx * e;
        n->z += n->vz * e;
        if (n->outT > RESPAWN_T) {
            /* em(): respawn en losa viva aleatoria */
            int tries = 0;
            int pick = -1;
            do {
                pick = rand() % tiles->count;
                tries++;
            } while ((tiles->tiles[pick].state != T_XI) && tries < 40);
            if (tiles->tiles[pick].state != T_XI) pick = tiles_at(tiles, 0, 0);
            Tile *tl = &tiles->tiles[pick];
            n->x = tl->x; n->z = tl->z; n->y = 2.2f;
            n->vx = n->vz = 0; n->vy = 0;
            n->yaw = atan2f(-n->x, -n->z);
            n->out = 0; n->outT = 0;
            n->inv = n->safe = INV_TIME;
            n->grounded = 0;
        }
        return;
    }

    if (n->power != Power::None && (n->remaining -= e) <= 0)
        n->power = Power::None;
    const bool tamal = n->power == Power::Tamal;
    const bool chile = n->power == Power::Chile;
    n->scale += ((tamal ? 1.6f : 1.f) - n->scale) * fminf(e*9,1.f);
    n->dashCd -= e;
    n->coyote -= e;
    n->jumpBuf -= e;
    n->dashBuf -= e;
    n->knock -= e;
    n->stun -= e;
    n->flat -= e;
    n->landT += e;
    n->inv -= e;
    n->safe -= e;
    if (n->jump) { n->jumpBuf = 0.12f; n->jump = 0; }
    if (n->dash) { n->dashBuf = 0.12f; n->dash = 0; }

    int s = (n->stun <= 0 && n->flat <= 0 && n->active);
    float r = s ? n->ix : 0;
    float a = s ? n->iz : 0;
    float l = sqrtf(r * r + a * a);
    if (l > 1) { r /= l; a /= l; }

    /* dash (port del bloque 20109) */
    if (s && n->dashBuf > 0 && n->dashCd <= 0 && n->dashT <= 0 && !n->slam &&
        (n->grounded || !n->airDash)) {
        n->dashBuf = 0;
        if (l > 0.2f) {
            n->dashX = r / sqrtf(r * r + a * a);
            n->dashZ = a / sqrtf(r * r + a * a);
        } else {
            n->dashX = sinf(n->yaw);
            n->dashZ = cosf(n->yaw);
        }
        n->dashT = DASH_T;
        n->dashCd = chile ? .34f : DASH_CD;
        n->airDash = !n->grounded;
        n->knock = 0;
        if (!n->grounded && n->vy < 2.6f) n->vy = 2.6f;
    }
    if (n->dashT > 0) {
        n->dashT -= e;
        n->vx = n->dashX * DASH_V * (chile ? 1.12f : 1.f);
        n->vz = n->dashZ * DASH_V * (chile ? 1.12f : 1.f);
        n->yaw = atan2f(n->dashX, n->dashZ);
        if (n->dashT <= 0) {
            n->vx *= DASH_CUT;
            n->vz *= DASH_CUT;
        }
    } else if (n->slam) {
        n->vx *= 1.0f - 5.0f * e;
        n->vz *= 1.0f - 5.0f * e;
    } else if (n->knock > 0 || !s) {
        float u = n->grounded ? 4.2f : 0.7f;
        n->vx -= n->vx * u * e;
        n->vz -= n->vz * u * e;
        n->vx += r * 16.0f * e;
        n->vz += a * 16.0f * e;
    } else {
        /* control normal: accel 62 suelo / 27 aire hacia vel objetivo CT=6.7 */
        float u = (RUN_VX + 0.2f) * (chile ? 1.36f : tamal ? .92f : 1.f); /* CT (6.7) */
        float h = (n->grounded ? 62.0f : 27.0f) * e;
        float f = r * u - n->vx;
        float p = a * u - n->vz;
        float g = sqrtf(f * f + p * p);
        if (g > h) { n->vx += f / g * h; n->vz += p / g * h; }
        else       { n->vx += f;         n->vz += p; }
        if (l > 0.15f) {
            float d = atan2f(r, a) - n->yaw;
            d = atan2f(sinf(d), cosf(d));
            n->yaw += d * (16.0f * e > 1 ? 1 : 16.0f * e);
        }
    }

    /* salto / slam (20131) */
    if (s && n->jumpBuf > 0 && n->dashT <= 0) {
        if (n->coyote > 0) {
            n->vy = ST_JUMP;
            n->grounded = 0;
            n->coyote = 0;
            n->jumpBuf = 0;
        } else if (!n->slam && !n->grounded && n->y > 0.45f) {
            n->jumpBuf = 0;
            n->slam = 1;
            n->slamHang = 0.13f;
            n->vy = 0;
        }
    }
    if (n->slamHang > 0) {
        n->slamHang -= e;
        n->vy = 1.6f;
        if (n->slamHang <= 0) n->vy = -25.0f;
    } else {
        n->vy -= ST_G * e;
    }
    n->x += n->vx * e;
    n->z += n->vz * e;

    float o = n->y;
    n->y += n->vy * e;

    /* cuerdas: 3 lados (20231) */
    if (n->y < 1.35f && n->y > -0.3f) {
        for (int u = 0; u < 3; u++) {
            float hx = CA[u][0], hz = CA[u][1];
            float f = n->x * hx + n->z * hz;
            float p = US - 0.25f - HIT_TO * n->scale;
            float g = -n->x * hz + n->z * hx;
            if (g < 0) g = -g;
            float d = n->vx * hx + n->vz * hz;
            if (f > p && f < US + 0.7f && g < GL + 0.1f && d > 0) {
                float v = d * 1.12f > 7.5f ? d * 1.12f : 7.5f;
                n->vx -= (d + v) * hx;
                n->vz -= (d + v) * hz;
                n->x -= (f - p) * hx;
                n->z -= (f - p) * hz;
                if (sim_rope_hook) sim_rope_hook(u, n->x, n->z, hx, hz, v * 0.16f);
                if (n->dashT > 0) {
                    float spd = sqrtf(n->vx * n->vx + n->vz * n->vz);
                    if (spd < 0.01f) spd = 1;
                    n->dashX = n->vx / spd;
                    n->dashZ = n->vz / spd;
                    n->dashT = DASH_T;
                } else {
                    if (n->knock < 0.28f) n->knock = 0.28f;
                }
            }
        }
    }

    /* aterrizaje (20146) */
    if (n->y <= 0.001f && o > -0.5f && n->vy <= 0 &&
        tiles_floor(tiles, n->x, n->z, 0.36f * n->scale)) {
        if (!n->grounded) {
            n->landT = 0;
            if (n->slam) {
                /* kT(): el slam rompe la losa bajo el jugador */
                tiles_crack(tiles, n->x, n->z, 1);
                if (tamal) for (int k=0; k<6; ++k) {
                    float angle=(2*k+1)*float(M_PI)/6;
                    tiles_crack(tiles,n->x+1.7f*cosf(angle),n->z+1.7f*sinf(angle),1);
                }
                n->slamLanded = true;
                n->slam = 0;
                n->slamHang = 0;
            }
        }
        n->y = 0;
        n->vy = 0;
        n->grounded = 1;
        n->coyote = 0.1f;
        n->airDash = 0;
        n->runT += sqrtf(n->vx * n->vx + n->vz * n->vz) * e;
    } else {
        n->grounded = 0;
        /* borde de hueco: empuje hacia la caida (20151) */
        if (n->y < -0.3f && n->y > -2.4f) {
            for (int u = 0; u < 6; u++) {
                float h = (float)u * (float)M_PI / 3.0f;
                int f = tiles_at(tiles, n->x + cosf(h) * 0.4f, n->z + sinf(h) * 0.4f);
                if (f >= 0 && tiles->tiles[f].state <= T_LS) {
                    n->vx -= cosf(h) * 30.0f * e;
                    n->vz -= sinf(h) * 30.0f * e;
                }
            }
        }
    }

    if (n->y < LT_OUT) {
        /* HT(): out */
        n->out = 1;
        n->outT = 0;
        n->tomCd = 1.4f;
        n->slam = 0;
        n->slamHang = 0;
        n->equip(Power::None);
        n->caidas++;
    }
}

// kT del HTML. La plancha se aplica una vez, despues de mover a todos.
void Sim::resolveSlam(Sim &target) const {
    const float radius = power == Power::Tamal ? 3.7f : 2.7f;
    if (&target == this || !target.active || target.out || target.safe > 0 ||
        target.y < -0.4f || target.y > 0.9f) return;

    const float dx = target.x - x, dz = target.z - z;
    const float distance = sqrtf(dx * dx + dz * dz);
    if (distance >= radius) return;

    const float power = (12.5f - distance * 1.6f) / target.resistance();
    target.dashT = target.slamHang = 0;
    target.slam = 0;
    if (distance < 0.95f * scale) {
        target.flat = target.stun = 1.0f;
        target.vx = target.vz = 0;
    } else {
        target.vx = dx / distance * power;
        target.vz = dz / distance * power;
        target.vy = fmaxf(target.vy, 5.5f / target.resistance());
        target.y = fmaxf(target.y, 0.02f);
        target.grounded = 0;
        target.knock = 0.5f;
    }
    if (sim_hit_hook) sim_hit_hook(i, target.i, power);
}

void sim_pair_pass(Sim *all, int np, float dt) {
    for (int i = 0; i < np; ++i) {
        Sim &attacker = all[i];
        attacker.ioIv -= dt;
        if (!attacker.slamLanded) continue;
        attacker.slamLanded = false;
        if (!attacker.active || attacker.out) continue;
        for (int j = 0; j < np; ++j) attacker.resolveSlam(all[j]);
    }
    for (int i = 0; i < np; i++) {
        Sim *A = &all[i];
        if (!A->active || A->out || A->slam || A->flat > 0) continue;
        for (int j = i + 1; j < np; j++) {
            Sim *B = &all[j];
            if (!B->active || B->out || B->slam || B->flat > 0) continue;
            float dx = B->x - A->x, dz = B->z - A->z;
            float d = sqrtf(dx * dx + dz * dz);
            float rr = 0.62f * A->scale + 0.62f * B->scale;
            if (d >= rr || d < 1e-4f) continue;
            if (fabsf(A->y - B->y) > 0.9f) continue;

            Sim *atk = nullptr, *vic = nullptr;
            if (A->dashT > 0 && B->dashT <= 0) atk = A, vic = B;
            if (B->dashT > 0 && A->dashT <= 0) atk = B, vic = A;

            if (atk && vic->ioIv <= 0 && vic->safe <= 0) {
                /* io: knock en la direccion del golpe */
                float nx = dx / d, nz = dz / d;
                if (atk == B) { nx = -nx; nz = -nz; }
                bool chair = atk->power == Power::Silla;
                float multiplier = chair ? 1.7f : atk->power == Power::Tamal ? 1.4f :
                                   atk->power == Power::Chile ? 1.1f : 1.f;
                float pw = 9.f * multiplier / vic->resistance();
                nx = nx*.45f + atk->dashX*.55f;
                nz = nz*.45f + atk->dashZ*.55f;
                float len = fmaxf(.001f, sqrtf(nx*nx+nz*nz));
                vic->vx = nx * pw / len;
                vic->vz = nz * pw / len;
                vic->vy = fmaxf(vic->vy,(chair ? 7.f : 4.9f)/vic->resistance());
                vic->knock = .5f;
                vic->ioIv = .75f;
                if (chair) atk->power = Power::None;
                vic->grounded = 0;
                if (sim_hit_hook) sim_hit_hook(atk->i, vic->i, pw);
                /* el atacante frena un poco al conectar */
                atk->vx *= 0.45f;
                atk->vz *= 0.45f;
                if (atk->dashT > 0) atk->dashT = 0;
            } else if (!atk) {
                /* separacion suave entre limpios */
                float push = (rr - d) * 0.5f;
                float nx = dx / d, nz = dz / d;
                if (A->grounded || !A->out) {
                    A->x -= nx * push; A->z -= nz * push;
                    B->x += nx * push; B->z += nz * push;
                }
            }
        }
    }
}
