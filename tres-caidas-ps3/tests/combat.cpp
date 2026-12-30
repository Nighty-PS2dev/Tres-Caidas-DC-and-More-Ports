#include "fighter.h"
#include "sim.h"
#include "ps3_audio_block.hpp"
#include "tiles.h"
#include "arena.h"
#include <vector>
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
    Fighter owl{};
    fighter_build(&owl,2);
    for(int i=0;i<15;i++)fighter_menu(&owl,dt,0,-.46f,-2);
    assert(owl.nodes[N_EYEL].scl.y<.1f && owl.nodes[N_EYER].scl.y>1);
    assert(owl.nodes[N_PUPL].rot.y<0);
    for(int i=0;i<60;i++)fighter_menu(&owl,dt,0,-.2f);
    assert(owl.nodes[N_JAW].scl.y>.3f && fabsf(owl.nodes[N_PUPL].rot.y)<.001f);
    assert(fabsf(owl.nodes[N_HIP].pos.y-.6f)<.016f);
    assert(blend_pixel(0,0x80808080,128)==0x80808080);
    std::puts("OK: ojos independientes, mirada, boca, altura y alfa");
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
    sim_hit_hook = nullptr;
    Sim pair[2]{};
    sim_reset(pair,0,0);
    sim_reset(pair+1,1,0);
    pair[0].equip(Power::Silla);
    pair[0].dashT = .2f;
    pair[0].dashX = 1;
    sim_pair_pass(pair,2,dt);
    assert(pair[0].power == Power::None && std::abs(pair[1].vx-15.3f)<.001f);
    assert(pair[1].vy==7);
    sim_reset(pair,0,0);
    pair[0].equip(Power::Chile);
    sim_input(pair,1,0,0,1);
    sim_update(pair,dt,&ring);
    assert(pair[0].dashCd==.34f && pair[0].vx>19);
    pair[0].remaining=dt;
    sim_update(pair,dt,&ring);
    assert(pair[0].power==Power::None);
    sim_reset(pair,0,0);
    sim_reset(pair+1,3,0);
    pair[0].equip(Power::Tamal);
    pair[1].equip(Power::Tamal);
    pair[0].resolveSlam(pair[1]);
    assert(pair[1].vy>3 && pair[1].vy<4);
    std::puts("OK: chile, tamal y silla");
    r_fb_clear();
    auto triangle=[](float z, uint32_t c) {
        r_rast_tri(1,1,z,c, 8,1,z,c, 1,8,z,c,0);
    };
    triangle(2,0xffaa1234);
    triangle(1,0xff1234aa);
    assert(r_fb()[2*640+2]==0xffaa1234);
    assert(blend_pixel(0xff000000,0xff22ff44,255)==0xff22ff44);
    assert(blend_pixel(0xff000000,0xffffffff,128)==0xff808080);
    auto fallback = r_fb();
    static uint32_t staging[640 * 480 + 2];
    staging[0] = staging[640 * 480 + 1] = 0xdeadbeef;
    r_set_framebuffer(staging + 1);
    r_fb_clear();
    triangle(1, 0xff1234aa);
    assert(staging[1 + 2*640+2] == 0xff1234aa);
    assert(staging[0] == 0xdeadbeef && staging[640*480+1] == 0xdeadbeef);
    r_set_framebuffer(nullptr);
    assert(r_fb() == fallback && fallback[2*640+2] == 0xffaa1234);
    std::puts("OK: XRGB, mezcla, profundidad y cambio de framebuffer");
    FlatVertex data[6];
    SceneBatch batch={data,0,6};
    r_set_batch(&batch);
    triangle(64.f/.12f,0xff00ff00);
    triangle(64.f/60.f,0xffff0000);
    triangle(1,0xff000000);
    assert(batch.count==6 && data[0].g==1 && data[3].r==1);
    assert(fabs(data[0].z+1)<1e-5 && fabs(data[3].z-1)<1e-5);
    r_set_batch(nullptr);
    assert(blend_pixel(0x80000000,0xffffffff,128)==0xc0aaaaaa);
    Arena arena={};
    arena_build(&arena);
    std::vector<FlatVertex> stream(5*1024*1024/sizeof(FlatVertex));
    SceneBatch scene={stream.data(),0,unsigned(stream.size())};
    Camera camera={v3(0,6,12),v3(0,0,0),.75f};
    r_set_camera(&camera);
    r_budget_begin(90000);
    r_set_batch(&scene);
    r_draw_sky();
    assert(scene.count==24*6);
    r_draw_parts(arena.nodes,arena.parts,arena.nparts);
    unsigned arenaEnd=scene.count;
    tiles_draw(&ring);
    assert(arenaEnd>144 && scene.count>arenaEnd);
    assert(scene.count==144+3u*r_tris_total() && scene.count<scene.capacity);
    unsigned opaque=scene.count;
    r_draw_shadow(owl.nodes,0,.4f,70);
    assert(scene.count==opaque+48 && stream[opaque].a<1);
    for(unsigned i=0;i<scene.count;i++){
        auto &v=stream[i];
        assert(std::isfinite(v.x+v.y+v.z+v.w) && v.a>0 && v.a<=1);
    }
    printf("RSX batch: %u vertices, %u bytes\n",scene.count,unsigned(scene.count*sizeof(FlatVertex)));
    r_set_batch(nullptr);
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
