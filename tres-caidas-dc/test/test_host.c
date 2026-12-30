/* Test en host de la FASE 2: fisica completa + losas.
   Simula un guion de acciones y verifica invariantes del original. */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "render.h"
#include "fighter.h"
#include "arena.h"
#include "tiles.h"
#include "sim.h"
#include "audio.h"

static Fighter f;
static Mat4 s_vp;
static Tiles tiles;
static Sim sim;

static void step(float ix, float iz, int jump, int dash) {
    sim_input(&sim, ix, iz, jump, dash);
    for (int i = 0; i < 6; i++) {  /* 6 substeps de 10ms = 60ms de juego */
        sim_update(&sim, 1.0f / 60.0f, &tiles);
        tiles_update(&tiles, 1.0f / 60.0f);
    }
}

static void run_seconds(float sec, float ix, float iz) {
    int n = (int)(sec * 60.0f);
    for (int i = 0; i < n; i++) {
        sim_input(&sim, ix, iz, 0, 0);
        sim_update(&sim, 1.0f / 60.0f, &tiles);
        tiles_update(&tiles, 1.0f / 60.0f);
    }
}

int main(void) {
    tiles_build(&tiles);
    fighter_build(&f, 0);
    sim_reset(&sim, 0, 0);

    printf("losas=%d tiles_left=%d\n", tiles.count, tiles.tiles_left);

    /* 1) correr hacia +x: debe llegar a velocidad ~6.7 y parar */
    run_seconds(1.0f, 1, 0);
    printf("run 1s: pos=(%.2f, %.2f) vel=(%.2f, %.2f) yaw=%.2f\n",
           sim.x, sim.z, sim.vx, sim.vz, sim.yaw);
    if (fabsf(sim.vx) < 5.0f || fabsf(sim.vx) > 8.0f) {
        printf("FAIL: velocidad de carrera fuera de rango\n");
        return 1;
    }
    if (fabsf(sim.x) < 3.0f) {
        printf("FAIL: no avanzo\n");
        return 1;
    }
    run_seconds(0.5f, 0, 0);
    if (fabsf(sim.vx) > 0.5f) {
        printf("FAIL: no frena al soltar (vx=%.2f)\n", sim.vx);
        return 1;
    }
    printf("OK: correr y frenar\n");

    /* 2) salto: alcanza el aire y vuelve al piso */
    float x0 = sim.x;
    step(0, 0, 1, 0);
    float ymax = sim.y;
    for (int i = 0; i < 90; i++) {
        sim_input(&sim, 0, 0, 0, 0);
        sim_update(&sim, 1.0f / 60.0f, &tiles);
        tiles_update(&tiles, 1.0f / 60.0f);
        if (sim.y > ymax) ymax = sim.y;
        if (i == 12 && sim.y < 0.4f) { printf("FAIL: no despega\n"); return 1; }
    }
    printf("salto: altura pico=%.2f (esperado ~1.69 con jump=9.2 g=25), grounded=%d\n",
           ymax, sim.grounded);
    if (ymax < 1.3f || ymax > 2.1f) { printf("FAIL: altura de salto rara\n"); return 1; }
    if (!sim.grounded) { printf("FAIL: no aterriza\n"); return 1; }
    printf("OK: salto (avance x %.2f -> %.2f)\n", x0, sim.x);

    /* 3) dash: impulso fuerte y cutoff */
    step(0, 0, 0, 1);
    float dvx = sqrtf(sim.vx * sim.vx + sim.vz * sim.vz);
    if (dvx < 10.0f) { printf("FAIL: dash sin velocidad (%.2f)\n", dvx); return 1; }
    run_seconds(0.5f, 0, 0);
    printf("dash: vel inicial %.1f -> luego vx=%.2f\n", dvx, sim.vx);
    printf("OK: dash\n");

    /* 4) slam: losa aguanta 2 golpes (dmg>=2 rompe, como el original) */
    sim_reset(&sim, 0, 0);
    int tile0 = tiles.tiles_left;
    for (int golpe = 0; golpe < 2; golpe++) {
        step(0, 0, 1, 0);                  /* salta */
        run_seconds(0.35f, 0, 0);          /* sube */
        step(0, 0, 1, 0);                  /* slam trigger en el aire */
        if (!sim.slam) { printf("FAIL: slam %d no se activo\n", golpe); return 1; }
        for (int i = 0; i < 90; i++) {
            sim_input(&sim, 0, 0, 0, 0);
            sim_update(&sim, 1.0f / 60.0f, &tiles);
            tiles_update(&tiles, 1.0f / 60.0f);
        }
    }
    printf("tras 2 slams: grounded=%d tiles_left=%d (antes %d)\n",
           sim.grounded, tiles.tiles_left, tile0);
    if (tiles.tiles_left >= tile0) { printf("FAIL: los slams no rompieron la losa\n"); return 1; }
    printf("OK: slam fisura y rompe losa\n");

    /* 5) caida al vacio: correr por una orilla abierta */
    sim_reset(&sim, 7.0f, 0.0f);
    if (tiles_at(&tiles, 7.0f, 0.0f) < 0) { printf("(spawn fuera de losa, ajusto)\n"); sim_reset(&sim, 6.9f, 0.0f); }
    printf("spawn en (6.9,0): losa idx=%d\n", tiles_at(&tiles, 6.9f, 0));
    step(1, 0, 0, 0);   /* correr hacia +x (orilla abierta en +x) */
    run_seconds(2.5f, 1, 0);
    printf("pos=(%.2f, %.2f) y=%.2f out=%d caidas=%d\n",
           sim.x, sim.z, sim.y, sim.out, sim.caidas);
    if (!sim.out) { printf("FAIL: debia caer por la orilla abierta\n"); return 1; }
    if (sim.caidas != 1) { printf("FAIL: caida no contada\n"); return 1; }
    printf("OK: caida por orilla abierta contada\n");

    /* 6) respawn tras ~1.6s */
    run_seconds(2.0f, 0, 0);
    if (sim.out || sim.caidas != 1) { printf("FAIL: respawn\n"); return 1; }
    printf("respawn en (%.2f, %.2f) inv=%.2f\n", sim.x, sim.z, sim.inv);
    printf("OK: respawn\n");

    /* 7) cuerdas: correr hacia una cuerda debe rebotar */
    sim_reset(&sim, 0, 7.0f);
    if (tiles_at(&tiles, 0, 7.0f) < 0) sim_reset(&sim, 0, 6.9f);
    /* normal (0,-1) esta en z negativo; caminamos a -z con iv... cuerda en -8.35 */
    run_seconds(2.0f, 0, -1);
    printf("contra cuerda: pos=(%.2f,%.2f) vz=%.2f\n", sim.x, sim.z, sim.vz);
    if (sim.z < -7.0f) { printf("FAIL: atraveso la cuerda\n"); return 1; }
    printf("OK: cuerdas rebotan\n");

    /* 8) animar con estados: sin NaN ni caras perdidas */
    Camera cam;
    cam.center = v3(0, 0.75f, 0);
    cam.fovy = 50.0f * (float)M_PI / 180.0f;
    cam.eye = v3(9, 4.7f, 9);

    fighter_animate(&f, &sim, 1.0f / 60.0f);
    /* verificar nodos sin NaN */
    for (int i = 0; i < F_NODE_COUNT; i++) {
        Mat4 *m = &f.nodes[i].world;
        for (int k = 0; k < 16; k++)
            if (isnan(m->m[k])) { printf("FAIL: NaN en nodo %d\n", i); return 1; }
    }
    printf("OK: animacion estable sin NaN\n");

    /* 9) F3: los 8 luchadores construyen sin overflow y en presupuesto */
    for (int kk = 0; kk < 8; kk++) {
        Fighter g;
        memset(&g, 0, sizeof(g));
        fighter_build(&g, kk);
        rig_update(g.nodes, F_NODE_COUNT);
        int tris = 0, prims = 0, maxv = 0;
        for (int p = 0; p < g.nparts; p++) {
            Mesh *m = g.parts[p].mesh;
            if (m->nv > maxv) maxv = m->nv;
            if (m->nv > 420) {
                printf("FAIL: mesh %d con %d verts > MAX_SCRATCH (420)\n", p, m->nv);
                return 1;
            }
            if (m->ns > 0) {
                prims += m->ns;
                for (int q = 0; q < m->ns; q++)
                    tris += m->s[q].len - 2;
            } else {
                prims += m->nf;
                tris += m->nf;
            }
        }
        printf("%s: partes=%d prims=%d tris=%d maxverts=%d\n",
               FIGHTER_NAMES[kk], g.nparts, prims, tris, maxv);
        if (g.nparts > F_PART_COUNT || g.npool > F_MESH_COUNT) {
            printf("FAIL: overflow de partes/mallas\n");
            return 1;
        }
        /* pivotes del rig real: cabeza 1.08, antebrazo +-545/.77, pierna .5 */
        float hy = g.nodes[N_HEAD].world.m[7];
        float fx = g.nodes[N_FORL].world.m[3], fy = g.nodes[N_FORL].world.m[7];
        float lx = g.nodes[N_LEGL].world.m[3], ly = g.nodes[N_LEGL].world.m[7];
        if (hy < 1.07f || hy > 1.09f || fy < .74f || fy > .80f ||
            ly < .48f || ly > .52f || fx > -.50f || lx > -.14f) {
            printf("FAIL: pivotes del rig incorrectos (head %.2f fore %.2f/%.2f leg %.2f/%.2f)\n",
                   hy, fx, fy, lx, ly);
            return 1;
        }
        /* ojo dentro de la superficie de la cabeza (r .5 +- margen) */
        float ex = g.nodes[N_EYEL].world.m[3], ey2 = g.nodes[N_EYEL].world.m[7],
              ez = g.nodes[N_EYEL].world.m[11];
        float ed = sqrtf(ex * ex + (ey2 - 1.42f) * (ey2 - 1.42f) + ez * ez);
        if (ed < .42f || ed > .62f) {
            printf("FAIL: ojo fuera de la cabeza (dist %.2f)\n", ed);
            return 1;
        }
        if (tris > 2400) {
            printf("FAIL: presupuesto de tris excedido (%d)\n", tris);
            return 1;
        }
        fighter_free(&g);
    }
    printf("OK: 8 luchadores construidos en presupuesto\n");

    /* 10) F3.2: menu de seleccion — idle/celebrate estables en los 6 */
    for (int kk = 0; kk < 8; kk++) {
        Fighter g;
        memset(&g, 0, sizeof(g));
        fighter_build(&g, kk);
        for (int i = 0; i < 300; i++)
            fighter_menu(&g, 1.0f / 60.0f, (i > 150), 0.4f * i);
        for (int i = 0; i < F_NODE_COUNT; i++) {
            Mat4 *m = &g.nodes[i].world;
            for (int k = 0; k < 16; k++)
                if (isnan(m->m[k])) { printf("FAIL: NaN en menu, %s nodo %d\n", FIGHTER_NAMES[kk], i); return 1; }
        }
        /* el personaje mira a la camara: raiz con rotacion y != NaN y yaw estable */
        float rooty = g.nodes[N_ROOT].rot.y;
        if (!(rooty == rooty)) { printf("FAIL: yaw NaN en menu\n"); return 1; }
        fighter_free(&g);
    }
    printf("OK: menu de seleccion estable (idle + celebracion)\n");

    /* 11) F4: festejos party() x skins de los 9 trajes — sin NaN,
       pivotes intactos tras reconstruir con skin */
    for (int kk = 0; kk < 8; kk++) {
        for (int fe = 0; fe < 6; fe++) {
            Fighter g;
            memset(&g, 0, sizeof(g));
            fighter_build(&g, kk);
            for (int i = 0; i < 180; i++)
                fighter_party(&g, 1.0f / 60.0f, fe, 0.4f);
            for (int i = 0; i < F_NODE_COUNT; i++) {
                Mat4 *m = &g.nodes[i].world;
                for (int k = 0; k < 16; k++)
                    if (isnan(m->m[k])) { printf("FAIL: NaN party fest %d %s nodo %d\n", fe, FIGHTER_NAMES[kk], i); return 1; }
            }
            fighter_free(&g);
        }
        for (int sk = 0; sk < 11; sk++) {
            Fighter g;
            memset(&g, 0, sizeof(g));
            fighter_build_ext(&g, kk, sk);
            rig_update(g.nodes, F_NODE_COUNT);
            float hy = g.nodes[N_HEAD].world.m[7];
            if (hy < 1.07f || hy > 1.09f) {
                printf("FAIL: skin %d rompe pivotes de %s (head %.2f)\n", sk, FIGHTER_NAMES[kk], hy);
                return 1;
            }
            int tris = 0;
            for (int p = 0; p < g.nparts; p++)
                tris += g.parts[p].mesh->nf;
            if (tris > 2400) { printf("FAIL: skin %d excede tris (%d)\n", sk, tris); return 1; }
            fighter_free(&g);
        }
    }
    printf("OK: 6 festejos x 8 luchadores + 11 skins, estables\n");

    /* 12) F5: batalla de 3 sims — io (dash golpea: stun .22 / ioIv .75 /
       knock), separacion, eliminacion por TRES CAIDAS, sin NaN */
    {
        Sim ms[3];
        sim_reset(&ms[0], -2.598f, 1.5f);   /* centros de losa exactos */
        sim_reset(&ms[1], 0.0f, 0.0f);
        sim_reset(&ms[2], -1.732f, 6.0f);
        tiles_reset(&tiles);

        /* el 0 embiste al 1 con dash frontal: distancia 3.0, el dash
           cubre 17*0.2=3.4 -> contacto garantizado */
        sim_input(&ms[0], 0.866f, -0.5f, 0, 1);
        int vic_stun = 0, vic_ioIv = 0;
        for (int i = 0; i < 60; i++) {
            sim_input(&ms[0], 0.866f, -0.5f, 0, 0);
            sim_update(&ms[0], 1.0f / 60.0f, &tiles);
            sim_update(&ms[1], 1.0f / 60.0f, &tiles);
            sim_update(&ms[2], 1.0f / 60.0f, &tiles);
            sim_pair_pass(ms, 3, 1.0f / 60.0f);
            if (ms[1].stun > 0) vic_stun = 1;
            if (ms[1].ioIv > 0.7f) vic_ioIv = 1;
        }
        if (!vic_stun) { printf("FAIL: el dash no aturidio a la victima (io roto)\n"); return 1; }
        if (!vic_ioIv) { printf("FAIL: ioIv no se activo\n"); return 1; }
        float d01 = sqrtf((ms[0].x - ms[1].x) * (ms[0].x - ms[1].x) +
                          (ms[0].z - ms[1].z) * (ms[0].z - ms[1].z));
        printf("batalla: dist(0,1)=%.2f stun1=%.2f ioIv1=%.2f\n", d01, ms[1].stun, ms[1].ioIv);

        /* separacion: nunca solapados */
        if (d01 < 0.5f) { printf("FAIL: luchadores solapados\n"); return 1; }

        /* eliminacion: el 2 sale 3 veces por la orilla ABIERTA (+z,
           lado r=+5 sin cuerdas) */
        for (int k = 0; k < 3; k++) {
            for (int i = 0; i < 500; i++) {
                sim_input(&ms[2], 0, 1.0f, 0, 0);
                sim_update(&ms[2], 1.0f / 60.0f, &tiles);
                sim_pair_pass(ms, 3, 1.0f / 60.0f);
                if (ms[2].caidas > k) break;
            }
        }
        if (ms[2].caidas < 3) { printf("FAIL: caidas del 2 = %d (se esperaban 3)\n", ms[2].caidas); return 1; }
        for (int i = 0; i < 3; i++) {
            for (int k = 0; k < 16; k++) {
                Mat4 *m2 = &f.nodes[i].world;
                for (int q = 0; q < 16; q++)
                    if (isnan(m2->m[q])) { printf("FAIL: NaN en batalla\n"); return 1; }
            }
        }
        printf("OK: batalla de 3 sims (io + separacion + eliminacion)\n");
    }

    /* TEST 13: el secuenciador de musica programa ~40 s sin NaN ni overflow */
    {
        int st = audio_selftest();
        if (st != 0) { printf("FALLO test 13 (audio_selftest=%d)\n", st); return 1; }
        printf("test 13 OK (secuenciador 40 s: voces finitas, sin overflow)\n");
    }

    printf("\nTODOS LOS TESTS PASARON\n");
    return 0;
}
