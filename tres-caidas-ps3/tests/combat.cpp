#include "sim.h"
#include "ps3_audio_block.hpp"
#include "tiles.h"
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
int hits[3]{};
void record(int attacker, int victim, float power) {
    assert(attacker == 1 && victim != attacker && power > 0);
    ++hits[victim];
}
constexpr float dt = 1.0f / 60;
}

int main() {
    Tiles ring{};
    tiles_build(&ring);
    Sim players[3]{};
    for (int i = 0; i < 3; ++i) {
        sim_reset(&players[i], 0, 0);
        players[i].i = i;
    }
    Sim &a = players[1], &near = players[0], &far = players[2];
    sim_hit_hook = record;
    far.z = 2;
    a.y = 1.6f;
    a.grounded = false;
    a.coyote = 0;
    sim_input(&a, 0, 0, true, false);
    for (int tick = 0; tick < 30 && !a.grounded; ++tick) {
        sim_update(&a, dt, &ring);
        sim_pair_pass(players, 3, dt);
        if (!a.grounded) assert(!hits[0] && !hits[2]);
    }
    assert(a.grounded && !a.slam && ring.tiles[ring.center_node].dmg == 1);
    assert(near.flat == 1 && near.stun == 1 && near.vx == 0);
    assert(!far.grounded && far.vy == 5.5f && std::abs(far.vz - 9.3f) < 0.001f);
    sim_pair_pass(players, 3, dt);
    assert(hits[0] == 1 && hits[2] == 1);

    for (int test = 0; test < 6; ++test) {
        Sim victim{};
        sim_reset(&victim, 1, 0);
        if (test == 0) victim.safe = 1;
        if (test == 1) victim.out = 1;
        if (test == 2) victim.y = 0.91f;
        if (test == 3) victim.y = -0.41f;
        if (test == 4) victim.x = 2.7f;
        if (test == 5) victim.active = false;
        a.resolveSlam(victim);
        assert(victim.flat == 0 && victim.vy == 0 && hits[0] == 1);
    }
    tiles_crack(&ring, 0, 0, 1);
    assert(ring.tiles[ring.center_node].state == T_LS);
    Ps3AudioBlock converter;
    int16_t pcm[600]{};
    float stereo[512]{};
    int read = 599, available = 600;
    pcm[599] = 16384;
    for (int i = 0; i < 5; ++i) {
        assert(converter.write(stereo, pcm, 600, read, available));
        if (!i) {
            assert(stereo[0] == 0.5f && stereo[1] == stereo[0]);
            assert(stereo[2] > 0 && stereo[2] < stereo[0] && stereo[2] == stereo[3]);
        }
    }
    assert(available == 12 && read == 587);
    assert(!converter.write(stereo, pcm, 600, read, available));
    assert(available == 12 && read == 587);
    std::puts("OK: PCM mono a estereo, fase y buffer circular");
    std::puts("OK: plancha, impactos, protecciones y losas");
}
