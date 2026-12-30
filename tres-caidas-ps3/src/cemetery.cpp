#include "world.h"
#include <algorithm>
#include <cmath>
using std::max;
using std::min;

// skNext: reverse breadth-first search, preserving neighbour order.
int nextTile(Tiles &r, int from, int goal) {
    if (from < 0 || goal < 0)
        return -1;
    if (from == goal)
        return goal;
    bool seen[TILE_COUNT] = {};
    int q[TILE_COUNT] = {goal}, n = 1;
    seen[goal] = true;
    for (int i = 0; i < n; i++) {
        Tile &t = r.tiles[q[i]];
        for (int k = 0; k < 6; k++) {
            int j =
                tiles_at(&r, t.x + cosf(k * 1.0472f) * 1.7320508f, t.z + sinf(k * 1.0472f) * 1.7320508f);
            if (j < 0 || seen[j] || r.tiles[j].state > T_LS)
                continue;
            if (j == from)
                return q[i];
            seen[j] = true;
            q[n++] = j;
        }
    }
    return -1;
}
static int ringOf(Tile &t) { return max(abs(t.q + t.r), max(abs(t.q), abs(t.r))); }

void World::cemetery(Tiles &r, Sim *all, int count, float dt) {
    const double stepTime = dt == 1.f / 120 ? 1. / 120 : double(dt);
    auto floor = [&](float x, float z) { return tiles_floor(&r, x, z, 0); };
    int up[3], n = 0, live = 0, candidates[TILE_COUNT], num = 0;
    for (int i = 0; i < count; i++)
        if (!all[i].out)
            up[n++] = i;
    for (int i = 0; i < r.count; i++)
        live += r.tiles[i].state == T_XI;
    if (live >= 45 && n && (skeletonIn -= stepTime) <= 0) {
        skeletonIn = 6 + sim_random() * 4;
        if (number < 2) {
            for (int i = 0; i < r.count; i++) {
                Tile &t = r.tiles[i];
                if (t.state != T_XI || ringOf(t) >= 5 || !floor(t.x, t.z + .6f))
                    continue;
                bool ok = true;
                for (int j = 0; j < n; j++) {
                    Sim &s = all[up[j]];
                    if (hypotf(s.x - t.x, s.z - t.z) <= 2.8f)
                        ok = false;
                }
                for (int j = 0; j < number; j++)
                    if (hypotf(skeletons[j].tx - t.x, skeletons[j].tz - t.z) <= 3)
                        ok = false;
                if (ok)
                    candidates[num++] = i;
            }
            if (num) {
                Tile &t = r.tiles[candidates[int(sim_random() * num)]];
                Skeleton &k = skeletons[number++];
                k = Skeleton{};
                k.id = ++sequence;
                k.x = k.tx = t.x;
                k.tz = t.z;
                k.z = t.z + .6f;
                k.seen = -1;
                k.who = sim_random() < .5 ? up[int(sim_random() * n)] : -1;
            }
        }
    }
    for (int i = 0; i < n; i++)
        if (all[up[i]].pan > 0)
            all[up[i]].pan -= dt;
    if (!bread && (breadIn -= stepTime) <= 0) {
        num = 0;
        for (int i = 0; i < r.count; i++)
            if (r.tiles[i].state == T_XI && ringOf(r.tiles[i]) < 4)
                candidates[num++] = i;
        if (num) {
            Tile &t = r.tiles[candidates[int(sim_random() * num)]];
            bread = true;
            bx = t.x;
            bz = t.z;
            by = 8;
            age = 0;
        }
        breadIn = 6 + sim_random() * 3;
    }
    if (bread) {
        age += stepTime;
        by = max(.5f, by - 6 * dt);
        for (int j = 0; j < n; j++) {
            Sim &s = all[up[j]];
            if (hypotf(s.x - bx, s.z - bz) < .6f + HIT_TO * s.scale && fabsf(s.y + .6f - by) < 1.4f) {
                s.pan = 8;
                bread = false;
                break;
            }
        }
        if (!floor(bx, bz) || age > 18)
            bread = false;
    }
    for (int i = 0; i < number; i++) {
        Skeleton &k = skeletons[i];
        k.t += stepTime;
        k.cd -= dt;
        k.boost -= dt;
        k.dodge -= dt;
        if (k.phase == Broken)
            continue;
        if (k.phase != Fall &&
            (!floor(k.x, k.z) || ((k.phase == Tomb || k.phase == Rise) && !floor(k.tx, k.tz))))
            k.enter(Fall);
        if (k.phase == Fall) {
            k.vy -= 20 * dt;
            k.y += k.vy * dt;
            if (k.t > .35f)
                k.enter(Broken);
            continue;
        }
        if (live < 38) {
            k.enter(Broken);
            continue;
        }
        if (k.phase == Tomb) {
            if (k.t > 1.3)
                k.enter(Rise);
            continue;
        }
        if (k.phase == Rise) {
            if (k.t > 1.7)
                k.enter(Hunt);
            continue;
        }
        k.life += dt;
        for (int j = 0; j < n; j++) {
            Sim &s = all[up[j]];
            if (s.dashT > 0 && fabsf(s.y) < 1.6f &&
                hypotf(s.x - k.x, s.z - k.z) < .65f + HIT_TO * s.scale && k.dodge <= 0) {
                k.enter(Broken);
                break;
            }
        }
        if (k.phase == Broken)
            continue;
        if (k.phase == Attack) {
            Sim &s = all[k.hit];
            float x = s.x - k.x, z = s.z - k.z;
            if (k.t < .18f && !s.out)
                k.yaw = atan2f(x, z);
            if (!k.done && k.t >= .22f) {
                k.done = true;
                float d = hypotf(x, z);
                if (!d)
                    d = .01f;
                if (!s.out && d < 1 + HIT_TO * s.scale && s.y < 1.2f && s.y > -.3f)
                    s.impulse(x / d, z / d, k.boost > 0 ? 12 : 8.5f, 3.2f, -1);
            }
            if (k.t > .55f) {
                k.enter(Hunt);
                k.cd = .9f;
                k.check = 0;
                k.ox = k.x;
                k.oz = k.z;
                k.tracked = true;
            }
            continue;
        }
        if (k.life > 14) {
            k.enter(Broken);
            continue;
        }
        for (int j = 0; j < n; j++) {
            Sim &s = all[up[j]];
            int key = s.topes * 3 + s.i;
            if (s.dashT > 0 && k.seen != key && hypotf(s.x - k.x, s.z - k.z) < 2.8f) {
                k.seen = key;
                if (sim_random() < .55) {
                    int m = sim_random() < .5 ? 1 : -1;
                    k.ex = -s.dashZ * m;
                    k.ez = s.dashX * m;
                    if (!floor(k.x + k.ex * 1.4f, k.z + k.ez * 1.4f)) {
                        k.ex = -k.ex;
                        k.ez = -k.ez;
                    }
                    k.dodge = .3f;
                }
            }
        }
        if (k.dodge > 0) {
            float x = k.x + k.ex * 6 * dt, z = k.z + k.ez * 6 * dt;
            if (floor(x, z)) {
                k.x = x;
                k.z = z;
            }
            continue;
        }
        int who = k.who;
        if (who < 0 || all[who].out) {
            who = -1;
            float best = 1e9;
            for (int j = 0; j < n; j++) {
                Sim &s = all[up[j]];
                float d = hypotf(s.x - k.x, s.z - k.z);
                if (d < best) {
                    best = d;
                    who = up[j];
                }
            }
        }
        if (who < 0)
            continue;
        Sim &p = all[who];
        float d = hypotf(p.x - k.x, p.z - k.z);
        if (k.cd <= 0 && d < .7f + HIT_TO * p.scale && p.y < 1.2f && p.y > -.3f && p.safe <= 0) {
            k.enter(Attack);
            k.done = false;
            k.hit = who;
            continue;
        }
        int item = -2;
        float md = 5, x = p.x, z = p.z;
        for (int j = -1; j < 4; j++) {
            if (j < 0 ? (!bread || age <= 5) : items[j].kind == Power::None)
                continue;
            float a = j < 0 ? bx : items[j].x, b = j < 0 ? bz : items[j].z;
            if ((j < 0 ? by : items[j].y) >= 1.5f || !floor(a, b))
                continue;
            float m = hypotf(a - k.x, b - k.z);
            if (m < md) {
                md = m;
                item = j;
                x = a;
                z = b;
            }
        }
        if (md < .7f) {
            k.boost = 8;
            if (item < 0)
                bread = false;
            else
                items[item].kind = Power::None;
            continue;
        }
        int from = tiles_at(&r, k.x, k.z), goal = tiles_at(&r, x, z);
        if (!floor(x, z)) {
            Tile *t = nearestTile(r, x, z);
            goal = t ? t->node : -1;
        }
        int next = nextTile(r, from, goal);
        if (next >= 0 && (item != -2 || d > .9f)) {
            if (from != goal || !floor(x, z)) {
                x = r.tiles[next].x;
                z = r.tiles[next].z;
            }
            auto go = [&](float a, float b) {
                float m = hypotf(a - k.x, b - k.z),
                      v = min(m, (k.cd > 0 ? 2.6f : 3.5f) * (k.boost > 0 ? 1.4f : 1) * dt);
                float angle = atan2f(a - k.x, b - k.z), px = k.x + sinf(angle) * v,
                      pz = k.z + cosf(angle) * v;
                if (m < .02f || !floor(px, pz))
                    return false;
                float delta = angle - k.yaw;
                k.yaw += atan2f(sinf(delta), cosf(delta)) * min(1.f, 12 * dt);
                k.x = px;
                k.z = pz;
                k.walk += v;
                return true;
            };
            if (!go(x, z))
                go(r.tiles[from].x, r.tiles[from].z);
        }
        if ((k.check += dt) > 1.8f) {
            if (k.tracked && hypotf(k.x - k.ox, k.z - k.oz) < .35f && d > 1.6f && p.y < .5f &&
                floor(p.x, p.z) && ++k.stuck > 1) {
                k.enter(Broken);
                skeletonIn = min(skeletonIn, 1.5);
            }
            k.tracked = true;
            k.check = 0;
            k.ox = k.x;
            k.oz = k.z;
        }
        for (int j = 0; j < number; j++)
            if (i != j && skeletons[j].phase == Hunt) {
                float dx = k.x - skeletons[j].x, dz = k.z - skeletons[j].z, m = hypotf(dx, dz);
                if (m < .8f && m > .01f && floor(k.x + dx * dt, k.z + dz * dt)) {
                    k.x += dx / m * dt;
                    k.z += dz / m * dt;
                }
            }
    }
    int remaining = 0;
    for (int i = 0; i < number; i++)
        if (skeletons[i].phase != Broken || skeletons[i].t <= 1.5f)
            skeletons[remaining++] = skeletons[i];
    number = remaining;
}
