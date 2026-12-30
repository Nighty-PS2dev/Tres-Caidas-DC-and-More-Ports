#include "profile.h"
#include "world.h"
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    Tiles ring{};
    tiles_build(&ring);
    Sim a[3];
    sim_seed(135);
    for (int k = 0; k < 256; k++) {
        for (int j = 0; j < 2; j++) {
            Sim &s = a[j];
            sim_reset(&s, j ? .94f : 0, j ? .21f : 0);
            s.i = j;
            s.yaw = 0;
            s.equip(Power((k >> (j * 2)) & 3));
            s.dashT = k & (16 << j) ? .18f : 0;
            s.dashCd = .7f;
            s.dashX = j ? -1 : k & 64 ? -1 : 1;
            s.vx = j ? -2 : 4;
            s.inv = j && k & 128 ? .1f : 0;
        }
        sim_pair_pass(a, 2, 0);
        for (int j = 0; j < 2; j++) {
            Sim &s = a[j];
            printf("%.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g %.7g %d %d %d ", s.x, s.y, s.z, s.vx,
                   s.vy, s.vz, s.dashT, s.dashCd, s.stun, s.inv, s.lastHit, s.dashHit, int(s.power) - 1);
        }
        puts("");
    }
    for (int k = 0; k < 3; k++)
        spawnFighter(a[k], k, 3);
    sim_seed(997);
    for (int k = 0; k < 16; k++) {
        respawnFighter(ring, a[k % 3], a, 3);
        Sim &s = a[k % 3];
        printf("%g %g %g %g\n", s.x, s.y, s.z, s.safe);
    }
    World w;
    w.reset();
    sim_seed(32);
    for (int k = 0; k < 5; k++) {
        w.wave(ring, false);
        printf("%d %.7g ", ring.tiles_left, w.collapse);
        for (int i = 0; i < ring.count; i++)
            printf("%.7g ", ring.tiles[i].t);
        puts("");
    }
    tiles_reset(&ring);
    w.reset();
    sim_seed(987);
    for (int j = 0; j < 3; j++) {
        sim_reset(a + j, j, 0);
        a[j].i = j;
    }
    Bomb b = {true, 0, .72f, 0, 0, 0, 0, 0, 1};
    w.explode(ring, b, a, 3);
    printf("%d ", ring.tiles_left);
    for (auto &s : a)
        printf("%g %g %g %d ", s.vx, s.vy, s.stun, s.lastHit);
    for (int i = 0; i < 2; i++)
        printf("%g %g %d ", w.items[i].x, w.items[i].z, int(w.items[i].kind) - 1);
    puts("");
    a[0].out = 1;
    a[0].outT = 1;
    a[0].jump = 1;
    a[0].tomCd = 0;
    w.eliminated(a[0], 1.f / 120);
    for (int k = 1; k <= 87; k++) {
        w.tick(ring, a, 3, 1.f / 120, false);
        if (k % 10 == 0 || k == 87)
            printf("%.7g %.7g %.7g %g %g %d\n", w.shots[0].x, w.shots[0].y, w.shots[0].z, a[1].vx,
                   a[1].vy, a[1].lastHit);
    }
    for (int map = 0; map < 7; map++) {
        tiles_reset(&ring, map);
        printf("%d %d ", ring.initial, int(ring.ropes));
        for (int j = 0; j < ring.count; j++)
            printf("%d ", ring.tiles[j].state);
        puts("");
        sim_reset(a, 4, 0);
        for (int j = 0; j < 40; j++) {
            sim_input(a, 0, 1, j == 10, false);
            sim_update(a, 1.f / 120, &ring);
            if (j % 10 == 9)
                printf("%.8g %.8g %.8g %.8g %.8g %.8g\n", a->x, a->y, a->z, a->vx, a->vy, a->vz);
        }
    }
    for (int j = 0; j < 3; j++)
        spawnFighter(a[j], j, 3);
    w.reset();
    sim_seed(585);
    for (int j = 1; j <= 1200; j++) {
        w.cemetery(ring, a, 3, 1.f / 120);
        if (j % 60 == 0)
            printf("%d %.8g %.8g %.8g %d %.8g %.8g %d\n", w.bread, w.bread ? w.bx : 0,
                   w.bread ? w.by : 0, w.bread ? w.bz : 0, w.number, w.skeletons[0].x, w.skeletons[0].z,
                   w.skeletons[0].phase);
    }
    Profile p;
    p.reset();
    for (int k = 0; k < 46; k++) {
        p.finish(k % 4 - 1, k % 17, k);
        printf("%d %d %d %d %d %d\n", p.coins, p.level, p.xp, p.crowns[0], p.tier, p.passXP);
    }
    for (int i = 0; i < 24; ++i) {
        p.reset();
        p.tier = 12;
        p.gold = 1;
        p.claimed[0] = 0;
        assert(p.claim(i));
        printf("%d %u %u %d %d\n", p.coins, p.suits, p.parties, p.title, p.frame);
    }
    for (int i = 0; i < 8; ++i) {
        p.reset();
        for (int j = 0; j < 6; ++j) p.bump(i);
        printf("%d %d\n", p.progress[i], prizes[i]);
        assert(p.mission(i) && !p.mission(i));
    }
    for (int gold = 0; gold < 2; ++gold) {
        for (int level = 1; level <= 12; ++level) {
            p.reset();
            p.tier = level;
            if (gold) assert(p.tryGold() && !p.tryGold() && p.coins == 200);
            int count = p.collect(false);
            assert(count == (1 + gold) * level - 1 && p.collect(true) == count);
            assert(!p.collect(true) && !p.collect(false));
            printf("%d %u %u %d %d %u %u %d\n", p.coins, p.suits, p.parties, p.title,
                   p.frame, p.claimed[0], p.claimed[1], p.progress[4]);
        }
    }
    p.reset();
    p.coins = 500;
    assert(!p.tryGold() && p.upgrade(true) && !p.tryGold() && !p.coins);
    // Two full restore cycles per map with simulated players absent.
    for (int map = 0; map < 7; ++map) {
        tiles_reset(&ring, map);
        w.reset();
        sim_seed(81);
        for (auto &s : a) s.out = 1;
        int restores = 0;
        for (int j = 0; j < 10500; ++j) {
            bool falling = w.falling;
            w.tick(ring, a, 3, 1.f / 120, true);
            int counted = 0;
            for (int k = 0; k < ring.count; ++k) {
                const Tile &tile = ring.tiles[k];
                if (tile.state == T_XI || tile.state == T_DU) ++counted;
                assert(std::isfinite(tile.y));
            }
            assert(counted == ring.tiles_left && counted <= ring.initial);
            if (falling && !w.falling) {
                ++restores;
                assert(counted == ring.initial);
                assert(ring.ropes == (map != 4 && map != 5));
            }
        }
        assert(restores == 2);
    }
    p.reset();
    assert(p.buy(2) && !p.buy(2) && !p.buy(3) && p.coins == 50);
    assert(p.claim(2) && !p.claim(2) && p.coins == 125);
    assert(p.upgrade(false) && p.tier == 4 && p.coins == 5);
    assert(p.claim(3) && p.owned(14) && p.mission(4) && !p.mission(4));
    p.coins = 2000;
    assert(p.buy(17) && p.coins == 1450 && p.owned(17));
    assert(p.upgrade(true) && !p.upgrade(true));
    p.addXP(5000);
    assert(p.claim(23) && p.owned(10));
    assert(p.save());
    p.coins = 333;
    assert(p.save());
    Profile q;
    assert(q.load() && q.coins == 333);
    FILE *f = fopen("build/perfil-a.dat", "wb");
    assert(f);
    fclose(f);
    assert(q.load() && q.coins == 950);
    return 0;
}
