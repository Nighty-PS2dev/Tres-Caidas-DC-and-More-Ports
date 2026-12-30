#include "world.h"
#include <cstring>

extern const unsigned char season[];
__asm__(".section .rodata\n.balign 4\n.globl season\nseason:\n"
        ".incbin \"assets/season.bin\"\n.section .text\n");

namespace {
struct Prop {
    Mesh mesh[24];
    Part parts[24];
    int count;
    void load(const unsigned char *&p) {
        unsigned faces;
        memcpy(&faces, p, 4);
        p += 4;
        while (faces) {
            unsigned n = faces > 140 ? 140 : faces;
            Mesh &m = mesh[count];
            m.nv = n * 3;
            m.v = new MVert[m.nv];
            for (unsigned j = 0; j < n; j++) {
                unsigned rgb;
                memcpy(m.v + j * 3, p, 36);
                memcpy(&rgb, p + 36, 4);
                p += 40;
                mesh_tri(&m, j * 3, j * 3 + 1, j * 3 + 2, rgb);
            }
            Part &part = parts[count++];
            part.mesh = &m;
            part.tint = 0xffffff;
            mat4_ident(&part.local);
            faces -= n;
        }
    }
    void draw(V3 pos, V3 rot, float size) {
        Node node;
        rig_init(&node, -1, pos);
        node.rot = rot;
        node.scl = v3(size, size, size);
        rig_update(&node, 1);
        r_draw_parts(&node, parts, count);
    }
};
Prop props[14];
} // namespace
void loadProps() {
    const unsigned char *p = season + 2 * 256 * 256 * 4;
    for (auto &prop : props)
        prop.load(p);
}
void drawChair(const Node &torso){
    Node chair;
    Mat4 local;
    mat4_compose(&local,v3(0,1.35f,.25f),v3(-1.2f,0,0),v3(1,1,1));
    mat4_mul(&chair.world,&torso.world,&local);
    chair.pos=torso.pos;
    r_draw_parts(&chair,props[2].parts,props[2].count);
}
void drawBelt(float x, float y, float z, float u) {
    props[5].draw(v3(x, y + .3f + sinf(u * 4) * .1f, z),
                  v3(-.62f, sinf(u * 2.2f) * .45f, sinf(u * 3.1f) * .08f), 1.3f);
}

static float sat(float t) { return fminf(1, fmaxf(0, t)); }
static float mix(float a, float b, float t) { return a + (b - a) * sat(t); }
static void drawSkeleton(const Skeleton &k, float time) {
    float t = k.t, u = sat(t / 1.2f), rise = k.phase == Tomb ? 1 - powf(1 - u, 3) : 1;
    float q = k.phase == Broken ? sat(t / 1.5f) : 0;
    props[13].draw(v3(k.tx + (k.phase == Tomb ? sinf(time * 55) * .04f * (1 - u) : 0),
                      -1.8f * (1 - rise) + k.y, k.tz),
                   v3(0, 0, 0), fmaxf(.01f, 1 - q));
    if (k.phase == Tomb || q >= .84f)
        return;
    float w = k.walk * 5, y = k.y, tilt = .14f, arm = -1.25f + sinf(time * 9 + k.id) * .2f, spread = 0,
          leg = sinf(w) * .8f, nod = 0, fwd = 0, sq = 1, shake = 0;
    if (k.phase == Rise) {
        leg = tilt = 0;
        if (t < .5f) {
            y = mix(-2.6f, -1.75f, t / .3f);
            arm = -3 + sinf(t * 28) * .35f;
            spread = .3f;
        } else if (t < .95f) {
            float a = (t - .5f) / .45f;
            y = mix(-1.75f, -.9f, a);
            arm = mix(-3, -1.4f, a);
            spread = .6f;
            shake = sinf(t * 40) * .05f;
            nod = -.35f;
        } else if (t < 1.3f) {
            float a = (t - .95f) / .35f;
            y = mix(-.9f, 0, a) + sinf(a * 3.14f) * .9f;
            arm = -2.6f;
            spread = .8f;
            leg = 1 - a;
        } else {
            float a = (t - 1.3f) / .4f;
            sq = 1 - sinf(sat(a * 2) * 3.14f) * .18f;
            arm = -2.4f;
            spread = 1;
            nod = -.4f;
            shake = sinf(t * 55) * .09f * (1 - sat(a));
        }
    } else if (k.phase == Attack) {
        leg = 0;
        if (t < .18f) {
            float a = sat(t / .15f);
            tilt = -.35f * a;
            arm = mix(-1.25f, -3.1f, a);
            sq = 1 + .1f * a;
            shake = sinf(t * 60) * .03f;
        } else if (t < .3f) {
            float a = sat((t - .18f) / .05f);
            tilt = mix(-.35f, .6f, a);
            arm = mix(-3.1f, -.9f, a);
            fwd = .45f * a;
            sq = 1.1f - .2f * a;
            nod = .3f;
        } else {
            float a = sat((t - .3f) / .23f);
            tilt = mix(.6f, .14f, a);
            arm = mix(-.9f, -1.25f, a);
            fwd = .45f * (1 - a);
            sq = mix(.9f, 1, a);
        }
    } else if (k.phase == Hunt)
        y = fabsf(sinf(w)) * .09f;
    else
        leg = 0;
    float size = k.phase == Broken ? 1.25f * (1 - q * .3f) : k.boost > 0 ? 1.55f : 1.25f;
    Node bones[8];
    rig_init(bones, -1, v3(k.x + sinf(k.yaw) * fwd + shake, y, k.z + cosf(k.yaw) * fwd));
    bones[0].rot.y = k.yaw + q * q * 2.5f;
    rig_init(bones + 1, 0, v3(0, 0, 0));
    bones[1].rot = v3(tilt, 0, shake);
    bones[1].scl = v3(size * (2 - sq), size * sq, size * (2 - sq));
    rig_init(bones + 2, 1, v3(0, 0, 0));
    rig_init(bones + 3, 1, v3(0, -fabsf(nod) * .08f, nod * .2f));
    bones[3].rot.z = sinf(time * 7 + k.id) * .07f + shake * 2;
    for (int i = 0; i < 2; i++) {
        int side = 2 * i - 1;
        rig_init(bones + 4 + i, 1, v3(side * .3f, 1.18f, 0));
        bones[4 + i].rot = v3(arm, 0, side * spread);
        rig_init(bones + 6 + i, 1, v3(side * .11f, .6f, 0));
        bones[6 + i].rot.x = -side * leg;
    }
    rig_update(bones, 8);
    for (int i = 0; i < 6; i++) {
        const float end[] = {.66f, .3f, .48f, .48f, .84f, .84f};
        if (q >= end[i])
            continue;
        Prop &p = props[i < 2 ? 7 + i : i < 4 ? 9 : 10];
        r_draw_parts(bones + 2 + i, p.parts, p.count);
    }
}
void drawProps(const World &w) {
    for (int i = 0; i < w.number; i++)
        drawSkeleton(w.skeletons[i], w.elapsed);
    if (w.bread)
        for (int i = 11; i <= 12; i++)
            props[i].draw(v3(w.bx, w.by + .15f + sinf(w.elapsed * 4) * .12f, w.bz),
                          v3(0, w.elapsed * 1.8f, 0), 1.7f + sinf(w.elapsed * 6) * .08f);

    float u = w.elapsed;
    for (int k = 0; k < 4; k++) {
        const auto &i = w.items[k];
        if (i.kind == Power::None || (i.age > 10.5f && sinf(i.age * 22) > .2f))
            continue;
        props[int(i.kind) - 1].draw(v3(i.x, i.y + .1f + sinf(u * 4 + k) * .08f, i.z),
                                    v3(.15f, u * 2.2f + k, .2f), i.kind == Power::Silla ? .95f : 1.12f);
    }
    for (auto &b : w.bombs)
        if (b.on) {
            float m = fmaxf(0, 1 - b.fuse / 4);
            props[3].draw(v3(b.x, b.y + .12f, b.z),
                          v3(-.35f + b.vz * .04f, sinf(u * 1.5f) * .4f, -b.x * .9f),
                          1.12f * (1 + sinf(u * (8 + m * m * 34)) * .11f * m));
        }
    for (int k = 0; k < 4; k++) {
        const Rock &b = w.rocks[k];
        if (b.on)
            props[6].draw(v3(b.x, b.y + .4f, b.z), v3(u * 5 + k, u * 3, 0), 1);
    }
    for (auto &t : w.shots)
        if (t.on)
            props[4].draw(v3(t.x, t.y, t.z), v3(u * 9, u * 5, 0), 1);
}
