#include "world.h"
#include <algorithm>
#include <cmath>
using std::max;
using std::min;

static int ring(const Tile &t) { return max(abs(t.q + t.r), max(abs(t.q), abs(t.r))); }
Tile *randomTile(Tiles &r, float radius, float x, float z) {
    int ids[TILE_COUNT], n = 0;
    for (int i = 0; i < r.count; i++) {
        Tile &t = r.tiles[i];
        if (t.state == T_XI && (!radius || hypotf(t.x - x, t.z - z) >= radius))
            ids[n++] = i;
    }
    return n ? &r.tiles[ids[int(sim_random() * n)]] : nullptr;
}
void spawnFighter(Sim &s, int id, int count) {
    const double angles[] = {.83, -.5, .17};
    double a = angles[id] * 3.141592653589793;
    sim_reset(&s, count == 2 ? (id ? 5 : -5) : cos(a) * 5, count == 2 ? 0 : sin(a) * 5);
    s.i = id;
    s.y = s.py = 11 + id * 1.6f;
    s.grounded = 0;
    s.coyote = 0;
}
void respawnFighter(Tiles &r, Sim &s, Sim *all, int count) {
    Tile *best = nullptr;
    double score = -1;
    // Use JS precision at hex centres so equal scores keep the first draw.
    auto centreX = [](const Tile &tile) { return sqrt(3.) * (tile.q + tile.r * .5); };
    double x[3];
    for (int j = 0; j < count; j++) {
        int idx = tiles_at(&r, all[j].x, all[j].z);
        x[j] = idx >= 0 && all[j].x == r.tiles[idx].x && all[j].z == r.tiles[idx].z
                   ? centreX(r.tiles[idx])
                   : double(all[j].x);
    }
    for (int k = 0; k < 9; k++) {
        Tile *t = randomTile(r);
        if (!t)
            break;
        double v = 9 - ring(*t);
        for (int j = 0; j < count; j++)
            if (&all[j] != &s && !all[j].out) {
                double dx = x[j] - centreX(*t), dz = double(all[j].z) - t->z;
                double m = max(fabs(dx), fabs(dz));
                v = min(v, m == 0 ? 0. : m * sqrt((dx / m) * (dx / m) + (dz / m) * (dz / m)));
            }
        v -= .7 * ring(*t);
        if (!best || v > score) {
            score = v;
            best = t;
        }
    }
    if (!best) {
        for (int i = 0; i < r.count; i++)
            if (r.tiles[i].state != T_MASK && (!best || ring(r.tiles[i]) < ring(*best)))
                best = &r.tiles[i];
        best->state = T_XI;
        best->y = best->tilt = best->dmg = 0;
    }
    Sim old = s;
    sim_reset(&s, best->x, best->z);
    s.i = old.i;
    s.caidas = old.caidas;
    s.topes = old.topes;
    s.planchas = old.planchas;
    s.jitomates = old.jitomates;
    s.runT = old.runT;
    s.y = s.py = 12;
    s.grounded = 0;
    s.coyote = 0;
    s.inv = s.safe = INV_TIME;
}
void World::reset() {
    *this = World{};
    collapse = 2.2;
    itemIn = 4;
    skeletonIn = 4;
    breadIn = 3;
    pinIn = 11;
    rockIn = 3;
    gustIn = 5;
}
static void warn(Tiles &r, Tile &t, float time, int floor) {
    if (t.state == T_XI && r.tiles_left > floor) {
        t.state = T_LS;
        t.t = time;
        --r.tiles_left;
    }
}
// yv
void World::wave(Tiles &r, bool respawn) {
    int outer = 0, floor = respawn ? int(r.initial * .36 + .5) : 1;
    for (int i = 0; i < r.count; i++)
        if (r.tiles[i].state == T_XI)
            outer = max(outer, ring(r.tiles[i]));
    int k = step++;
    if (respawn && r.tiles_left <= floor + 2) {
        collapse = 3;
        return;
    }
    if (r.tiles_left <= 7) {
        if (Tile *t = randomTile(r))
            warn(r, *t, 1.7f, 0);
        collapse = r.tiles_left == 1 ? 7 : 2.6;
        return;
    }
    int type = k ? int(sim_random() * 3) : 0, side = int(sim_random() * 6);
    if (type == 2) {
        int n = min(10, r.tiles_left >> 2);
        for (int i = 0; i < n; i++)
            if (Tile *t = randomTile(r, 1))
                warn(r, *t, 1.6f + i * .06f, floor);
    } else
        for (int i = 0; i < r.count; i++) {
            Tile &t = r.tiles[i];
            float angle = atan2f(t.z, t.x);
            if (type == 1) {
                if (ring(t) < max(2, outer - 2))
                    continue;
                angle -= side * 1.04719755f;
                float d = fabsf(atan2f(sinf(angle), cosf(angle)));
                if (d < .95f)
                    warn(r, t, 1.6f + d * .5f, floor);
            } else if (outer && ring(t) == outer)
                warn(r, t, 1.6f + fmodf(angle - side + 12.566f, 6.2832f) * .22f, floor);
        }
    collapse = max(3.1, 5.4 - k * .35);
}
// VT and end of tm
void World::schedule(Tiles &r, float dt, bool respawn) {
    elapsed += dt;
    cycle += dt;
    double limit = respawn ? 20 : 13;
    if (!falling) {
        warning = cycle > limit - 2;
        if (cycle > limit) {
            falling = true;
            r.ropes = false;
            if (respawn) {
                collapse = 1.4;
                step = 0;
            }
        }
    } else {
        collapse -= dt;
        if (collapse <= 0 && (respawn ? cycle < 37 : r.tiles_left > 0))
            wave(r, respawn);
        if (respawn && cycle > 41) {
            for (int i = 0; i < r.count; i++) {
                Tile &t = r.tiles[i];
                t.dmg = 0;
                if (t.state == T_LS) {
                    t.state = T_XI;
                    r.tiles_left++;
                    r.nodes[i].pos = v3(t.x, 0, t.z);
                } else if (t.state == T_ML || t.state == T_OA) {
                    t.state = T_DU;
                    t.y = -7 - ring(t) * .9f;
                    t.t = t.vy = t.tilt = 0;
                    ++r.tiles_left;
                    r.nodes[i].rot = v3(0, 0, 0);
                    r.nodes[i].pos = v3(t.x, t.y, t.z);
                }
            }
            rig_update(r.nodes, r.count);
            cycle = 0;
            falling = warning = false;
            r.ropes = r.stage != 4 && r.stage != 5;
        }
    }
    if ((itemIn -= dt) <= 0) {
        if (Tile *t = randomTile(r))
            spawnItem(t->x, 12, t->z);
        itemIn = 5.5 + sim_random() * 3;
    }
    if ((pinIn -= dt) <= 0) {
        if (Tile *t = randomTile(r)) {
            int j = tiles_at(&r, t->x * .7f, t->z * .7f);
            float k = j >= 0 && r.tiles[j].state == T_XI ? .7f : 1;
            for (auto &b : bombs)
                if (!b.on) {
                    b = {true, t->x * k, 13, t->z * k, 0, 0, 0, 6.2f, -1};
                    break;
                }
        }
        pinIn = 13 + sim_random() * 5;
    }
}
void World::spawnItem(float x, float y, float z) {
    for (auto &i : items)
        if (i.kind == Power::None) {
            i = {Power(1 + int(sim_random() * 3)), x, y, z, 0, 0};
            break;
        }
}
void World::explode(Tiles &r, Bomb &b, Sim *all, int count) {
    b.on = false;
    for (int j = 0; j < count; j++) {
        Sim &s = all[j];
        if (s.out)
            continue;
        float x = s.x - b.x, z = s.z - b.z, d = hypotf(x, z);
        if (!d)
            d = .01f;
        if (d < 3.6f && fabsf(s.y - b.y) < 3) {
            s.impulse(x / d, z / d, 17 - 2 * d, 8, b.last);
            s.stun = .35f;
        }
    }
    for (int j = 0; j < r.count; j++) {
        Tile &t = r.tiles[j];
        if (t.state != T_XI)
            continue;
        float d = hypotf(t.x - b.x, t.z - b.z);
        if (d < 1.9f && r.tiles_left > 4)
            warn(r, t, .18f + d * .12f, 4);
        else if (d < 2.9f)
            tiles_crack(&r, t.x, t.z, 1);
    }
    for (int i = 0; i < 2; i++)
        if (Tile *t = randomTile(r, 3.4f, b.x, b.z))
            spawnItem(t->x, 6, t->z);
}
// GT for eliminated players
void World::eliminated(Sim &s, float dt) {
    s.outT += dt;
    s.tomCd -= dt;
    if (s.outT >= .9f) {
        float m = max(1.f, hypotf(s.ix, s.iz));
        s.ax += s.ix / m * 10.5f * dt;
        s.az += s.iz / m * 10.5f * dt;
        float d = hypotf(s.ax, s.az);
        if (d > 9) {
            s.ax *= 9 / d;
            s.az *= 9 / d;
        }
        if ((s.jump || s.dash) && s.tomCd <= 0)
            for (auto &t : shots)
                if (!t.on) {
                    float a = d < 1 ? s.i * 2.1f : atan2f(s.az, s.ax);
                    t.on = true;
                    t.t = 0;
                    t.by = s.i;
                    t.tx = s.ax;
                    t.tz = s.az;
                    t.x = t.sx = cosf(a) * 15;
                    t.z = t.sz = sinf(a) * 15;
                    t.y = -9;
                    s.tomCd = 2.1f;
                    ++s.jitomates;
                    break;
                }
    }
    s.jump = s.dash = 0;
}
void World::tick(Tiles &r, Sim *all, int count, float dt, bool respawn) {
    collected = 0;
    tiles_update(&r, dt, respawn && !falling);
    for (auto &i : items)
        if (i.kind != Power::None) {
            i.age += dt;
            i.vy = max(-7.f, i.vy - 14 * dt);
            i.y += i.vy * dt;
            if (i.y < .75f && tiles_floor(&r, i.x, i.z, 0)) {
                i.y = .75f;
                i.vy = 0;
            }
            if (i.age > 13 || i.y < -12) {
                i.kind = Power::None;
                continue;
            }
            for (int j = 0; j < count; j++) {
                Sim &s = all[j];
                if (!s.out && hypotf(s.x - i.x, s.z - i.z) < .6f + HIT_TO * s.scale &&
                    fabsf(s.y + .6f - i.y) < 1.4f) {
                    s.equip(i.kind);
                    i.kind = Power::None;
                    collected |= 1 << j;
                    break;
                }
            }
        }
    for (auto &b : bombs)
        if (b.on) {
            b.vy -= 20 * dt;
            b.x += b.vx * dt;
            b.y += b.vy * dt;
            b.z += b.vz * dt;
            if (b.y < .72f && b.y > -.2f && tiles_floor(&r, b.x, b.z, 0)) {
                b.y = .72f;
                b.vy = b.vy < -3 ? b.vy * -.5f : 0;
                b.vx -= b.vx * 1.5f * dt;
                b.vz -= b.vz * 1.5f * dt;
            }
            if (r.ropes && b.y < 1.6f)
                for (int k = 0; k < 3; k++) {
                    const float nx[] = {0, .8660254f, -.8660254f}, nz[] = {-1, .5f, .5f};
                    float d = b.x * nx[k] + b.z * nz[k], v = b.vx * nx[k] + b.vz * nz[k];
                    if (d > 7.45f && d < 8.95f && v > 0) {
                        b.vx -= 2 * v * nx[k];
                        b.vz -= 2 * v * nz[k];
                    }
                }
            b.fuse -= dt;
            for (int j = 0; j < count; j++) {
                Sim &s = all[j];
                if (s.out)
                    continue;
                float x = b.x - s.x, z = b.z - s.z, d = hypotf(x, z);
                if (!d)
                    d = .01f;
                float overlap = .75f + HIT_TO * s.scale - d;
                if (overlap <= 0 || fabsf(s.y + .7f - b.y) >= 1.5f)
                    continue;
                x /= d;
                z /= d;
                b.last = s.i;
                if (s.dashT > 0) {
                    b.vx = (x * .3f + s.dashX * .7f) * 17;
                    b.vz = (z * .3f + s.dashZ * .7f) * 17;
                    b.vy = 4.5f;
                    s.dashT = 0;
                    s.vx *= .1f;
                    s.vz *= .1f;
                } else {
                    b.x += x * overlap;
                    b.z += z * overlap;
                    float speed = max(3.f, (s.vx * x + s.vz * z) * 1.25f);
                    b.vx = x * speed;
                    b.vz = z * speed;
                }
            }
            if (b.y < -11)
                b.on = false;
            else if (b.fuse <= 0)
                explode(r, b, all, count);
        }
    for (auto &t : shots)
        if (t.on) {
            t.t += dt / .72f;
            float u = min(1.f, t.t);
            t.x = t.sx + (t.tx - t.sx) * u;
            t.z = t.sz + (t.tz - t.sz) * u;
            t.y = -9 * (1 - u) + .3f * u + sinf(u * 3.14159265f) * 9;
            if (u < 1)
                continue;
            t.on = false;
            for (int j = 0; j < count; j++) {
                Sim &s = all[j];
                float x = s.x - t.tx, z = s.z - t.tz, d = hypotf(x, z);
                if (!d)
                    d = .01f;
                if (!s.out && d < 1.75f && s.y < 2 && s.y > -.5f)
                    s.impulse(x / d, z / d, 8.2f, 4, t.by);
            }
        }
    if (r.stage == 6)
        cemetery(r, all, count, dt);
    weather(r, all, count, dt);
    schedule(r, dt, respawn);
}

Tile *nearestTile(Tiles &r, float x, float z) {
    Tile *best = nullptr;
    float d = 1e9;
    for (int i = 0; i < r.count; i++) {
        Tile &t = r.tiles[i];
        if (t.state != T_XI)
            continue;
        float m = hypotf(t.x - x, t.z - z);
        if (m < d) {
            best = &t;
            d = m;
        }
    }
    return best;
}
void World::weather(Tiles &r, Sim *all, int count, float dt) {
    if (r.stage == 5) {
        if ((gustIn -= dt) <= 0) {
            if (!gust) {
                int k = int(sim_random() * 4);
                gx = k == 0 ? 1 : k == 1 ? -1 : 0;
                gz = k == 2 ? 1 : k == 3 ? -1 : 0;
                gust = 1;
                gustIn = 1.15f;
            } else if (gust == 1) {
                gust = 2;
                gustIn = 2.4f;
            } else {
                gust = 0;
                gustIn = 5 + sim_random() * 3;
            }
        }
        float v = gust == 2 ? 3.1f : 0;
        r.wx += (gx * v - r.wx) * min(1.f, dt * 5);
        r.wz += (gz * v - r.wz) * min(1.f, dt * 5);
    }
    if (r.stage != 2)
        return;
    for (auto &b : rocks)
        if (b.on) {
            b.t += dt / 1.3f;
            b.y = 30 * (1 - b.t * b.t);
            if (b.t < 1)
                continue;
            b.on = false;
            if (!tiles_floor(&r, b.x, b.z, 0))
                continue;
            tiles_crack(&r, b.x, b.z, 1);
            for (int i = 0; i < count; i++) {
                Sim &s = all[i];
                if (s.out || s.y >= 1.8f || s.y <= -.5f)
                    continue;
                float x = s.x - b.x, z = s.z - b.z, d = hypotf(x, z);
                if (!d)
                    d = .01f;
                if (d < 1.9f)
                    s.impulse(x / d, z / d, 9.5f, 5, -1);
            }
        }
    if ((rockIn -= dt) > 0)
        return;
    rockIn = 1.7f + sim_random() * 1.5f;
    int who = int(sim_random() * 3);
    Tile *t = randomTile(r);
    float x, z;
    if (who < count && !all[who].out && sim_random() < .55) {
        x = all[who].x + all[who].vx * .5f;
        z = all[who].z + all[who].vz * .5f;
    } else if (t) {
        x = t->x;
        z = t->z;
    } else
        return;
    if (tiles_floor(&r, x, z, 0))
        for (auto &b : rocks)
            if (!b.on) {
                b = {true, x, 30, z, 0};
                break;
            }
}
