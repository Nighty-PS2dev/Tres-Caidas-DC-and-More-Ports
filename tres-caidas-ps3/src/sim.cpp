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
static const float CA[3][2] = {{0.0f, -1.0f}, {0.8660254038f, 0.5f}, {-0.8660254038f, 0.5f}};
#define US 8.35f /* distancia de cuerdas */
#define GL (US / 1.732050808f)

void sim_reset(Sim *n, float x, float z) {
    *n = Sim{};
    n->x = n->px = x;
    n->z = n->pz = z;
    n->y = 0;
    n->yaw = atan2f(-x, -z);
    n->scale = 1;
    n->active = 1;
    n->lastHit = -1;
    n->mass = 1;
    n->landT = 9;
    n->grounded = 1;
    n->coyote = 0.1f;
}

void Sim::equip(Power item) {
    power = item;
    mass = item == Power::Tamal ? 2.4f : 1;
    remaining = item == Power::Chile   ? 6.5f
                : item == Power::Tamal ? 7.5f
                : item == Power::Silla ? 14.f
                                       : 0.f;
    dashCd = 0;
}

void sim_input(Sim *n, float ix, float iz, int jump, int dash) {
    n->ix = ix;
    n->iz = iz;
    if (jump)
        n->jump = 1;
    if (dash)
        n->dash = 1;
}

void sim_update(Sim *n, float dt, Tiles *tiles) {
    float e = dt;
    n->moon = tiles->stage == 4;
    const float ice = tiles->stage == 3 ? .8f : 0;
    n->slamLanded = false;
    n->px = n->x;
    n->py = n->y;
    n->pz = n->z;

    if (n->out)
        return; // GT handled by World
    const bool tamal = n->power == Power::Tamal;
    const bool chile = n->power == Power::Chile;
    n->mass = tamal ? 2.4f : 1;
    if (n->lastHitT > 0 && (n->lastHitT -= e) <= 0)
        n->lastHit = -1;
    if (n->power != Power::None && (n->remaining -= e) <= 0)
        n->power = Power::None;
    n->scale += ((tamal ? 1.6f : 1.f) - n->scale) * fminf(e * 9, 1.f);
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
    if (n->jump) {
        n->jumpBuf = 0.12f;
        n->jump = 0;
    }
    if (n->dash) {
        n->dashBuf = 0.12f;
        n->dash = 0;
    }

    int s = (n->stun <= 0 && n->flat <= 0 && n->active);
    float r = s ? n->ix : 0;
    float a = s ? n->iz : 0;
    float l = sqrtf(r * r + a * a);
    if (l > 1) {
        r /= l;
        a /= l;
    }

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
        n->dashHit = 0;
        ++n->topes;
        n->dashT = DASH_T;
        n->dashCd = chile ? .34f : DASH_CD;
        n->airDash = !n->grounded;
        n->knock = 0;
        if (!n->grounded && n->vy < 2.6f)
            n->vy = 2.6f;
    }
    if (n->dashT > 0) {
        n->dashT -= e;
        n->vx = n->dashX * DASH_V * (chile ? 1.12f : 1.f);
        n->vz = n->dashZ * DASH_V * (chile ? 1.12f : 1.f);
        n->yaw = atan2f(n->dashX, n->dashZ);
        if (n->dashT <= 0) {
            n->vx *= DASH_CUT + ice * .35f;
            n->vz *= DASH_CUT + ice * .35f;
        }
    } else if (n->slam) {
        n->vx *= 1.0f - 5.0f * e;
        n->vz *= 1.0f - 5.0f * e;
    } else if (n->knock > 0 || !s) {
        float u = n->grounded ? 4.2f * (1 - ice * .75f) : 0.7f;
        n->vx -= n->vx * u * e;
        n->vz -= n->vz * u * e;
        n->vx += (r * 16 + tiles->wx * 2.2f) * e;
        n->vz += (a * 16 + tiles->wz * 2.2f) * e;
    } else {
        /* control normal: accel 62 suelo / 27 aire hacia vel objetivo CT=6.7 */
        float u = (RUN_VX + 0.2f) *
                  (chile   ? 1.36f
                   : tamal ? .92f
                           : 1.f) *
                  (n->holder ? .93f : 1.f); /* CT (6.7) */
        float h = (n->grounded ? 62.0f * (1 - ice) : 27.0f) * e;
        float f = r * u + tiles->wx - n->vx;
        float p = a * u + tiles->wz - n->vz;
        float g = sqrtf(f * f + p * p);
        if (g > h) {
            n->vx += f / g * h;
            n->vz += p / g * h;
        } else {
            n->vx += f;
            n->vz += p;
        }
        if (l > 0.15f) {
            float d = atan2f(r, a) - n->yaw;
            d = atan2f(sinf(d), cosf(d));
            n->yaw += d * (16.0f * e > 1 ? 1 : 16.0f * e);
        }
    }

    /* salto / slam (20131) */
    if (s && n->jumpBuf > 0 && n->dashT <= 0) {
        if (n->coyote > 0) {
            n->vy = n->moon ? 7.9f : ST_JUMP;
            n->grounded = 0;
            n->coyote = 0;
            n->jumpBuf = 0;
        } else if (!n->slam && !n->grounded && n->y > 0.45f) {
            n->jumpBuf = 0;
            ++n->planchas;
            n->slam = 1;
            n->slamHang = 0.13f;
            n->vy = 0;
        }
    }
    if (n->slamHang > 0) {
        n->slamHang -= e;
        n->vy = 1.6f;
        if (n->slamHang <= 0)
            n->vy = -25.0f;
    } else {
        n->vy -= (n->moon ? 11.5f : ST_G) * e;
    }
    n->x += n->vx * e;
    n->z += n->vz * e;

    float o = n->y;
    n->y += n->vy * e;

    /* cuerdas: 3 lados (20231) */
    if (tiles->ropes && n->y < 1.35f && n->y > -0.3f) {
        for (int u = 0; u < 3; u++) {
            float hx = CA[u][0], hz = CA[u][1];
            float f = n->x * hx + n->z * hz;
            float p = US - 0.25f - HIT_TO * n->scale;
            float g = -n->x * hz + n->z * hx;
            if (g < 0)
                g = -g;
            float d = n->vx * hx + n->vz * hz;
            if (f > p && f < US + 0.7f && g < GL + 0.1f && d > 0) {
                float v = d * 1.12f > 7.5f ? d * 1.12f : 7.5f;
                n->vx -= (d + v) * hx;
                n->vz -= (d + v) * hz;
                n->x -= (f - p) * hx;
                n->z -= (f - p) * hz;
                if (sim_rope_hook)
                    sim_rope_hook(u, n->x, n->z, hx, hz, v * 0.16f);
                if (n->dashT > 0) {
                    float spd = sqrtf(n->vx * n->vx + n->vz * n->vz);
                    if (spd < 0.01f)
                        spd = 1;
                    n->dashX = n->vx / spd;
                    n->dashZ = n->vz / spd;
                    n->dashT = DASH_T;
                } else {
                    if (n->knock < 0.28f)
                        n->knock = 0.28f;
                }
            }
        }
    }

    /* aterrizaje (20146) */
    if (n->y <= 0.001f && o > -0.5f && n->vy <= 0 && tiles_floor(tiles, n->x, n->z, 0.36f * n->scale)) {
        if (!n->grounded) {
            n->landT = 0;
            if (n->slam) {
                /* kT(): el slam rompe la losa bajo el jugador */
                tiles_crack(tiles, n->x, n->z, 1);
                if (tamal)
                    for (int k = 0; k < 6; ++k) {
                        float angle = (2 * k + 1) * float(M_PI) / 6;
                        tiles_crack(tiles, n->x + 1.7f * cosf(angle), n->z + 1.7f * sinf(angle), 1);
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
        n->ax = n->az = 0;
        n->slam = 0;
        n->slamHang = 0;
        n->equip(Power::None);
        n->caidas++;
    }
}

// kT del HTML. La plancha se aplica una vez, despues de mover a todos.
void Sim::resolveSlam(Sim &target) const {
    const float radius = power == Power::Tamal ? 3.7f : 2.7f;
    if (&target == this || !target.active || target.out || target.safe > 0 || target.y < -0.4f ||
        target.y > 0.9f)
        return;

    const float dx = target.x - x, dz = target.z - z;
    const float distance = sqrtf(dx * dx + dz * dz);
    if (distance >= radius)
        return;

    const float strength = 12.5f - distance * 1.6f;
    if (distance < .95f * scale) {
        target.flat = target.stun = 1;
        target.vx = target.vz = 0;
        target.lastHit = i;
        target.lastHitT = 5;
    } else
        target.impulse(dx / distance, dz / distance, strength, 5.5f, i);
    if (sim_hit_hook)
        sim_hit_hook(i, target.i, strength);
}

// Si: unsigned wraparound models Math.imul and >>>.
static unsigned seedValue = 1;
void sim_seed(unsigned seed) { seedValue = seed; }
double sim_random() {
    unsigned a = (seedValue += 1831565813u);
    unsigned b = (a ^ (a >> 15)) * (1u | a);
    b = (b + (b ^ (b >> 7)) * (61u | b)) ^ b;
    return (b ^ (b >> 14)) / 4294967296.;
}

void Sim::impulse(float nx, float nz, float force, float lift, int by) {
    if (safe > 0)
        return;
    if (pan > 0) {
        force *= .4f;
        lift *= .6f;
    }
    if (moon)
        force *= .97f;
    vx = nx * force / resistance();
    vz = nz * force / resistance();
    vy = fmaxf(vy, lift / resistance());
    if (lift > 0) {
        grounded = 0;
        y = fmaxf(y, .02f);
    }
    knock = .5f;
    dashT = slamHang = 0;
    slam = 0;
    if (by >= 0 && by != i) {
        lastHit = by;
        lastHitT = 5;
    }
}

static void strike(Sim &a, Sim &b, float x, float z) {
    a.dashHit |= 1 << b.i;
    bool chair = a.power == Power::Silla;
    float force = 9 * (chair                     ? 1.7f
                       : a.power == Power::Tamal ? 1.4f
                       : a.power == Power::Chile ? 1.1f
                                                 : 1);
    float dx = .45f * x + .55f * a.dashX, dz = .45f * z + .55f * a.dashZ;
    float d = hypotf(dx, dz);
    if (!d)
        d = 1;
    b.impulse(dx / d, dz / d, force, chair ? 7 : 4.9f, a.i);
    b.stun = chair ? .6f : .22f;
    b.inv = .75f;
    b.yaw = atan2f(-dx, -dz);
    a.dashT = 0;
    a.vx = -x * 1.5f;
    a.vz = -z * 1.5f;
    a.dashCd = fminf(.4f, a.dashCd);
    if (chair) {
        a.power = Power::None;
        a.remaining = 0;
    }
    if (sim_hit_hook)
        sim_hit_hook(a.i, b.i, force);
}

static void pairContact(Sim &a, Sim &b) {
    if (!a.active || !b.active || a.out || b.out || a.y < -1 || b.y < -1)
        return;
    float x = b.x - a.x, z = b.z - a.z, d = hypotf(x, z);
    if (!d)
        d = .001f;
    float overlap = HIT_TO * (a.scale + b.scale) - d;
    if (overlap < -(a.dashT > 0 || b.dashT > 0 ? .22f : 0) ||
        fabsf(a.y - b.y) > 1.25f * fmaxf(a.scale, b.scale))
        return;
    x /= d;
    z /= d;
    bool ab = a.dashT > 0 && b.inv <= 0 && !(a.dashHit & (1 << b.i)) && a.dashX * x + a.dashZ * z > .1f;
    bool ba = b.dashT > 0 && a.inv <= 0 && !(b.dashHit & (1 << a.i)) && -b.dashX * x - b.dashZ * z > .1f;
    if (ab && ba && a.power != Power::Silla && b.power != Power::Silla && a.mass == b.mass) {
        a.impulse(-x, -z, 10.5f, 4.5f, b.i);
        b.impulse(x, z, 10.5f, 4.5f, a.i);
        return;
    }
    float h = a.mass + (a.power == Power::Silla ? 9 : 0), f = b.mass + (b.power == Power::Silla ? 9 : 0);
    if (ab && (!ba || h > f || (h == f && sim_random() < .5)))
        strike(a, b, x, z);
    else if (ba)
        strike(b, a, -x, -z);
    else if (overlap > 0) {
        float u = b.mass / (a.mass + b.mass), v = a.mass / (a.mass + b.mass);
        a.x -= x * overlap * u;
        a.z -= z * overlap * u;
        b.x += x * overlap * v;
        b.z += z * overlap * v;
        float closing = ((a.vx - b.vx) * x + (a.vz - b.vz) * z) * 1.1f;
        if (closing > 0) {
            a.vx -= x * closing * u;
            a.vz -= z * closing * u;
            b.vx += x * closing * v;
            b.vz += z * closing * v;
        }
    }
}
void sim_pair_pass(Sim *all, int np, float) {
    for (int i = 0; i < np; i++)
        if (all[i].slamLanded) {
            all[i].slamLanded = false;
            for (int j = 0; j < np; j++)
                all[i].resolveSlam(all[j]);
        }
    if (np >= 2)
        pairContact(all[0], all[1]);
    if (np == 3) {
        pairContact(all[1], all[2]);
        pairContact(all[0], all[2]);
    }
}
