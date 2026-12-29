/*
 * dump_render: rasterizador de software en host.
 * Reproduce EXACTAMENTE lo que la Dreamcast dibuja (misma matematica de
 * render.c) y guarda PNG para poder VER el modelo sin pasar por el
 * emulador. Uso: dump_render <prefijo>
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "render.h"
#include "fighter.h"
#include "arena.h"
#include "tiles.h"
#include "sim.h"

#define W 640
#define H 480

static unsigned char fb[W * H * 3];
static float zbuf[W * H];

/* ---- rasterizacion real (verts completos) ---- */
typedef struct { float x, y, z, u, v; unsigned char r, g, b; } FV;
static FV fv[40000 * 3];
static int nfv;
static FV trfv[20000 * 3];   /* lista TR (glow de menus): raster aditivo */
static int ntrfv;
static int addmode;          /* 1 tras header de lista TR (listtype 6) */
static int strip_add;        /* modo de la strip abierta */
static int prim_counter;
typedef struct { float x, y, z, u, v; unsigned argb; } SimV;
extern const unsigned short water_frames[20 * 128 * 128];
static SimV strip[4096];
static int strip_n;
static int sim_noEOL;
static int orphan_strips;
static int nohdr_strips;
static int header_pending;
static int phist[8]; static int phist_n;
static float lastv[3];

#define HN 4096
static unsigned hk[HN]; static int hc[HN]; static int hn; static int prims_total, verts_total;
static void hist_add(unsigned argb, int nv) {
    prims_total++; verts_total += nv;
    unsigned key = ((argb >> 12) & 0xfffu) | ((argb & 0xf0f0f000) ? 0 : 0);
    key = (((argb >> 20) & 0xf) << 8) | (((argb >> 12) & 0xf) << 4) | ((argb >> 4) & 0xf);
    for (int i = 0; i < hn; i++)
        if (hk[i] == key) { hc[i] += nv; return; }
    if (hn < HN) { hk[hn] = key; hc[hn] = nv; hn++; }
}
static void hist_reset(void) { hn = 0; prims_total = 0; verts_total = 0; nfv = 0; prim_counter = 0; strip_n = 0; orphan_strips = 0; nohdr_strips = 0; header_pending = 0; }
static void hist_print(void) {
    fprintf(stderr, "== prims=%d verts=%d colores=%d\n", prims_total, verts_total, hn);
    for (int i = 0; i < hn; i++) {
        unsigned k = hk[i];
        fprintf(stderr, "  rgb~#%x0%x0%x  verts=%d\n",
                (k >> 8) & 0xf, (k >> 4) & 0xf, k & 0xf, hc[i]);
    }
}

/* ---- ORACULO TA: parsea el stream como el VDEC de Flycast ----
   PCW (ta_structs.h): ParaType = bits 29-31, EndOfStrip = bit 28.
   ParaType 4 = header de poligono, 7 = vertice, 0 = fin de lista.
   Semantica vdec (ta_poly_data): los verts se acumulan hasta un vertice
   con EndOfStrip; si llega un header con la strip abierta, el header se
   interpreta COMO VERTICE (garbanzo en (0,0)) y la strip sigue abierta.
   SIMNOEOL=1 ignora los EOL para reproducir el bug y validar el oraculo. */

static void sim_flush(void) {
    FV *base = strip_add ? trfv : fv;
    int *n = strip_add ? &ntrfv : &nfv;
    for (int k = 0; k + 2 < strip_n; k++) {
        for (int j = 0; j < 3; j++) {
            FV *d2 = &base[(*n)++];
            SimV *s = &strip[k + j];
            d2->x = s->x; d2->y = s->y; d2->z = s->z;
            d2->u = s->u; d2->v = s->v;
            d2->r = (s->argb >> 16) & 0xff;
            d2->g = (s->argb >> 8) & 0xff;
            d2->b = s->argb & 0xff;
        }
    }
    strip_n = 0;
}

static void sim_vert(float x, float y, float z, float u, float vv, unsigned argb) {
    if ((argb >> 24) < 250) return;   /* sombras/translucidos: fuera */
    hist_add(argb, 1);
    if (getenv("PRIMCOLOR")) {
        int id = prim_counter;
        unsigned char r = (unsigned char)((id * 37) & 0xff);
        unsigned char g = (unsigned char)((id * 53 + 80) & 0xff);
        unsigned char b = (unsigned char)((id * 97 + 160) & 0xff);
        argb = 0xff000000u | ((unsigned)r << 16) | ((unsigned)g << 8) | b;
    }
    if (strip_n == 0) strip_add = addmode;
    if (strip_n < 4096) {
        SimV *v = &strip[strip_n++];
        v->x = x; v->y = y; v->z = z; v->u = u; v->v = vv; v->argb = argb;
    }
}

static void cap_prim2(const void *p, int n) {
    const unsigned *w = (const unsigned *)p;
    int nblk = n / 32;
    for (int b = 0; b < nblk; b++, w += 8) {
        unsigned w0 = w[0];
        unsigned ptype = (w0 >> 29) & 7;
        { static int dbg_blocks; 
          if (dbg_blocks < 10 && nblk == 1) { fprintf(stderr, "BLK n=%d w0=%08x ptype=%u\n", n, w0, ptype); dbg_blocks++; } }
        unsigned eos = (w0 >> 28) & 1;
        phist[phist_n++ & 7] = (int)ptype;
        if (ptype == 7) {                     /* vertice */
            if (strip_n == 0 && !header_pending) {   /* ABRE strip sin header */
                nohdr_strips++;
                lastv[0] = *(const float *)&w[1];
                lastv[1] = *(const float *)&w[2];
                lastv[2] = *(const float *)&w[3];
                if (nohdr_strips < 4) {
                    fprintf(stderr, "NOHDR #%d v=(%.1f,%.1f,%.1f) hist:",
                            nohdr_strips, lastv[0], lastv[1], lastv[2]);
                    for (int q = phist_n - 8; q < phist_n; q++)
                        if (q >= 0) fprintf(stderr, " %d", phist[q & 7]);
                    fprintf(stderr, "\n");
                }
            }
            sim_vert(*(const float *)&w[1], *(const float *)&w[2],
                     *(const float *)&w[3], *(const float *)&w[4],
                     *(const float *)&w[5], w[6]);
            if (eos && !sim_noEOL) { sim_flush(); header_pending = 0; }
        } else if (ptype == 4 || ptype == 5) { /* header poligono/sprite */
            if (strip_n) {                     /* strip abierta: header = vertice basura */
                sim_vert(*(const float *)&w[1], *(const float *)&w[2],
                         *(const float *)&w[3], 0.0f, 0.0f, 0xff000000u);
                orphan_strips++;
                prim_counter++;
            }
            addmode = (((w0 >> 24) & 7) == 2); /* ListType TA: 0=OP 2=TR */
            header_pending = 1;
        } else if (ptype == 0) {               /* fin de lista */
            if (strip_n) { orphan_strips++; sim_flush(); }
            addmode = 0;
            header_pending = 0;
        }
        /* ParaType 1/2 (user clip / object set): 32B, sin efecto aqui */
    }
}

static void raster2(void) {
    for (int i = 0; i + 2 < nfv; i += 3) {
        FV *a = &fv[i], *b = &fv[i + 1], *c = &fv[i + 2];
        float minx = fminf(a->x, fminf(b->x, c->x)), maxx = fmaxf(a->x, fmaxf(b->x, c->x));
        float miny = fminf(a->y, fminf(b->y, c->y)), maxy = fmaxf(a->y, fmaxf(b->y, c->y));
        int x0 = (int)floorf(minx), x1 = (int)ceilf(maxx);
        int y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
        if (x1 > W - 1) x1 = W - 1; if (y1 > H - 1) y1 = H - 1;
        if (x1 < x0 || y1 < y0) continue;
        float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
        if (fabsf(area) < 1e-8f) continue;
        for (int py = y0; py <= y1; py++)
            for (int px = x0; px <= x1; px++) {
                float fx = px + 0.5f, fy = py + 0.5f;
                float w0 = ((b->x - a->x) * (fy - a->y) - (b->y - a->y) * (fx - a->x)) / area;
                float w1 = ((fx - a->x) * (c->y - a->y) - (fy - a->y) * (c->x - a->x)) / area;
                if (w0 < 0 || w1 < 0 || w0 + w1 > 1) continue;
                float z = a->z + (b->z - a->z) * w1 + (c->z - a->z) * w0;
                int idx = py * W + px;
                if (z > zbuf[idx]) {
                    zbuf[idx] = z;
                    if (a->u > 0.001f) {   /* agua texturizada (host) */
                        float wa = 1.0f - w0 - w1;
                        float uu = wa * a->u + w1 * b->u + w0 * c->u;
                        float vv = wa * a->v + w1 * b->v + w0 * c->v;
                        float mu = fmodf(uu, 2.0f); if (mu < 0) mu += 2.0f;
                        float mv = fmodf(vv, 2.0f); if (mv < 0) mv += 2.0f;
                        if (mu > 1.0f) mu = 2.0f - mu;
                        if (mv > 1.0f) mv = 2.0f - mv;
                        int tx = (int)(mu * 128.0f); if (tx > 127) tx = 127;
                        int ty = (int)(mv * 128.0f); if (ty > 127) ty = 127;
                        unsigned short pxv = water_frames[4 * 128 * 128 + ty * 128 + tx];
                        int rr8 = ((pxv >> 11) & 31), gg8 = ((pxv >> 5) & 63), bb8 = (pxv & 31);
                        int r8v = (rr8 << 3) | (rr8 >> 2), g8v = (gg8 << 2) | (gg8 >> 4), b8v = (bb8 << 3) | (bb8 >> 2);
                        if (a->r == 255 && a->g == 255 && a->b == 255) {   /* agua: color directo */
                            fb[idx * 3 + 0] = (unsigned char)(((pxv >> 11) & 31) << 3);
                            fb[idx * 3 + 1] = (unsigned char)(((pxv >> 5) & 63) << 2);
                            fb[idx * 3 + 2] = (unsigned char)((pxv & 31) << 3);
                        } else {   /* lava: gris estirado teñido por el vertice (como la DC) */
                            int lum = (r8v * 299 + g8v * 587 + b8v * 114) / 1000;
                            int vv = (lum - 45) * 255 / 130; if (vv < 0) vv = 0; if (vv > 255) vv = 255;
                            fb[idx * 3 + 0] = (unsigned char)(vv * a->r / 255);
                            fb[idx * 3 + 1] = (unsigned char)(vv * a->g / 255);
                            fb[idx * 3 + 2] = (unsigned char)(vv * a->b / 255);
                        }
                    } else {
                        fb[idx * 3 + 0] = a->r;
                        fb[idx * 3 + 1] = a->g;
                        fb[idx * 3 + 2] = a->b;
                    }
                }
            }
    }
}

static void raster_tr(void) {
    for (int i = 0; i + 2 < ntrfv; i += 3) {
        FV *a = &trfv[i], *b = &trfv[i + 1], *c = &trfv[i + 2];
        float minx = fminf(a->x, fminf(b->x, c->x)), maxx = fmaxf(a->x, fmaxf(b->x, c->x));
        float miny = fminf(a->y, fminf(b->y, c->y)), maxy = fmaxf(a->y, fmaxf(b->y, c->y));
        int x0 = (int)floorf(minx), x1 = (int)ceilf(maxx);
        int y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
        if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
        if (x1 > W - 1) x1 = W - 1; if (y1 > H - 1) y1 = H - 1;
        if (x1 < x0 || y1 < y0) continue;
        float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
        if (fabsf(area) < 1e-8f) continue;
        for (int py = y0; py <= y1; py++)
            for (int px = x0; px <= x1; px++) {
                float fx = px + 0.5f, fy = py + 0.5f;
                float w0 = ((b->x - a->x) * (fy - a->y) - (b->y - a->y) * (fx - a->x)) / area;
                float w1 = ((fx - a->x) * (c->y - a->y) - (fy - a->y) * (c->x - a->x)) / area;
                if (w0 < 0 || w1 < 0 || w0 + w1 > 1) continue;
                int idx = py * W + px;
                int r = fb[idx * 3 + 0] + a->r;
                int g = fb[idx * 3 + 1] + a->g;
                int b = fb[idx * 3 + 2] + a->b;
                fb[idx * 3 + 0] = r > 255 ? 255 : r;
                fb[idx * 3 + 1] = g > 255 ? 255 : g;
                fb[idx * 3 + 2] = b > 255 ? 255 : b;
            }
    }
}

static void frame_begin(void) {
    hist_reset();
    nfv = 0;
    ntrfv = 0;
    addmode = 0;
    strip_add = 0;
    for (int i = 0; i < W * H; i++) {
        fb[i * 3 + 0] = 0x1d; fb[i * 3 + 1] = 0x0b; fb[i * 3 + 2] = 0x1f;
        zbuf[i] = -1e9f;
    }
}

static void save(const char *prefijo, const char *nombre) {
    fprintf(stderr, "== %s ==\n", nombre); hist_print();
    if (orphan_strips) fprintf(stderr, "-- STRIPS HUERFANAS (headers-como-vert): %d\n", orphan_strips);
    fprintf(stderr, "-- STRIPS SIN HEADER: %d\n", nohdr_strips);
    char ruta[256];
    snprintf(ruta, sizeof(ruta), "%s_%s.raw", prefijo, nombre);
    FILE *f = fopen(ruta, "wb");
    fwrite(fb, 1, sizeof(fb), f);
    fclose(f);
    printf("guardado %s\n", ruta);
}

static void cam(V3 eye, V3 center) {
    Camera c;
    c.eye = eye; c.center = center;
    c.fovy = 45.0f * (float)M_PI / 180.0f;
    r_set_camera(&c);
}

static void camf(V3 eye, V3 center, float fovy) {
    Camera c;
    c.eye = eye; c.center = center;
    c.fovy = fovy;
    r_set_camera(&c);
}

static int solo_part = -1;
static int probe_done;

static void frame(Arena *ar, Tiles *ti, Fighter *fg) {
    frame_begin();
    pvr_prim_hook = cap_prim2;
    if (getenv("ROPEPROBE") && !probe_done) {
        /* golpe lateral fuerte contra la cuerda del lado 0, cerca del centro */
        probe_done = 1;
        arena_rope_impact(ar, 0, 1.2f, -8.35f, 0.0f, -1.0f, 9.0f);
        for (int i = 0; i < 8; i++) arena_update(ar, 1.0f / 60.0f);
    }
    r_budget_begin(1000000);
    r_draw_sky();
    if (getenv("TRAJI")) r_draw_water(0.4f);
    if (getenv("LAVA")) r_draw_lava(0.4f);
    r_draw_beams(1.5f);   /* reflectores (solo modo lobby) */
    if (!getenv("NOARENA")) r_draw_parts(ar->nodes, ar->parts, ar->nparts);
    if (!getenv("NOTILES")) tiles_draw(ti);
    if (getenv("SOMBRA") && solo_part < 0) {
        static Node shn[F_NODE_COUNT];
        static Part shp[F_PART_COUNT];
        memcpy(shn, fg->nodes, sizeof(Node) * F_NODE_COUNT);
        memcpy(shp, fg->parts, sizeof(Part) * fg->nparts);
        for (int i = 0; i < fg->nparts; i++) shp[i].tint = 0x000000;
        Node *R = &shn[N_ROOT];
        float sxz = R->scl.x * 1.05f;
        R->scl.x = sxz; R->scl.z *= 1.05f; R->scl.y = sxz * 0.03f;
        R->pos.y = 0.05f;
        rig_update(shn, F_NODE_COUNT);
        r_draw_parts(shn, shp, fg->nparts);
    }
    if (solo_part >= 0) {
        Part uno = fg->parts[solo_part];
        r_draw_parts(fg->nodes, &uno, 1);
    } else {
        r_draw_parts(fg->nodes, fg->parts, fg->nparts);
    }
    raster2();
    raster_tr();
    printf("stats caras=%d tris=%d\n", r_faces_total(), r_tris_total());
    pvr_prim_hook = 0;
}

int main(int argc, char **argv) {
    const char *pref = argc > 1 ? argv[1] : "/tmp/dump";
    sim_noEOL = getenv("SIMNOEOL") ? 1 : 0;
    if (argc > 2) solo_part = atoi(argv[2]);
    /* yaw=0: el sim_reset pone atan2(-0,-0)=pi (de espaldas); para las
       vistas de cara forzamos yaw 0 */
    int yaw0 = 1;
    static Arena ar;
    static Tiles ti;
    static Fighter fg;
    static Sim sim;

    r_init();   /* compilar los headers de poligono (el juego real lo hace en main) */
    arena_build(&ar);
    tiles_build(&ti);
    if (getenv("MOON")) { arena_set_map(&ar, 1); tiles_set_map(&ti, 1); r_set_sky_mode(3); }
    if (getenv("TRAJI")) { arena_set_map(&ar, 2); tiles_set_map(&ti, 2); r_set_sky_mode(4); }
    if (getenv("AZOTEA")) { arena_set_map(&ar, 3); tiles_set_map(&ti, 3); r_set_sky_mode(5); }
    if (getenv("MUERTOS")) { arena_set_map(&ar, 4); tiles_set_map(&ti, 4); r_set_sky_mode(6); }
    if (getenv("LAVA")) { arena_set_map(&ar, 5); tiles_set_map(&ti, 5); r_set_sky_mode(7); r_set_sky_mode(7); }
    if (getenv("NIEVE")) { arena_set_map(&ar, 6); tiles_set_map(&ti, 6); r_set_sky_mode(8); }
    if (argc > 4) fighter_build_ext(&fg, argc > 3 ? atoi(argv[3]) : 0, atoi(argv[4])); else fighter_build(&fg, argc > 3 ? atoi(argv[3]) : 0);
    sim_reset(&sim, 0, 0);
    sim.grounded = 1;
    if (yaw0) { sim.yaw = 0; }

    /* idle 1s */
    for (int i = 0; i < 60; i++)
        fighter_animate(&fg, &sim, 1.0f / 60.0f);

    /* frente cercana (cara) */
    cam(v3(0, 1.5f, 2.4f), v3(0, 1.45f, 0));
    frame(&ar, &ti, &fg); save(pref, "cara");

    /* frente entero */
    cam(v3(0, 2.0f, 5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "frente");

    /* lado */
    cam(v3(5.5f, 2.0f, 0), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "lado");

    /* atras */
    cam(v3(0, 2.0f, -5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "atras");

    /* 3/4 como la camara del juego */
    cam(v3(4.5f, 3.4f, 4.5f), v3(0, 0.9f, 0));
    frame(&ar, &ti, &fg); save(pref, "tresquartos");
    /* menu de seleccion (F3.2): retrato orbitando + celebracion */
    {
        float mt = 0.9f;
        camf(v3(sinf(mt * 0.22f) * 5.2f, 1.55f, cosf(mt * 0.22f) * 5.2f),
             v3(0, 1.05f, 0), 34.0f * (float)M_PI / 180.0f);
        fighter_menu(&fg, mt, 0, mt * 0.22f);
        r_set_sky_mode(1);   /* sol-cartel del lobby */
        frame(&ar, &ti, &fg); save(pref, "menu");
        fighter_menu(&fg, 0.8f, 1, mt * 0.22f);
        r_set_sky_mode(2);   /* anillos en expansion */
        frame(&ar, &ti, &fg); save(pref, "menuconf");
        r_set_sky_mode(0);
    }
    /* F4: preview de charsel (JAGUAR + skin ALEBRIJE + festejo TROMPO) */
    {
        Fighter fg2;
        memset(&fg2, 0, sizeof(fg2));
        fighter_build_ext(&fg2, 4, 7);   /* JAGUAR, alebrije */
        camf(v3(sinf(0.9f) * 5.2f, 1.55f, cosf(0.9f) * 5.2f),
             v3(0, 1.05f, 0), 34.0f * (float)M_PI / 180.0f);
        fighter_party(&fg2, 0.5f, 3, 0.9f);   /* trompo */
        frame(&ar, &ti, &fg2); save(pref, "charsel");
        fighter_party(&fg2, 0.25f, 5, 0.9f);  /* maroma a mitad de vuelta */
        frame(&ar, &ti, &fg2); save(pref, "charsel2");
        fighter_free(&fg2);
    }
    /* F4: lobby — 3 luchadores en fila con skins distintas */
    {
        Fighter g1, g2, g3;
        memset(&g1, 0, sizeof(g1)); memset(&g2, 0, sizeof(g2)); memset(&g3, 0, sizeof(g3));
        fighter_build_ext(&g1, 0, 7);   /* AJOLOTE alebrije */
        fighter_build_ext(&g2, 1, 3);   /* NOPALON sarape */
        fighter_build_ext(&g3, 4, 8);   /* JAGUAR oro */
        Fighter *gs[3] = { &g1, &g2, &g3 };
        camf(v3(sinf(0.9f) * 8.2f, 2.3f, cosf(0.9f) * 8.2f),
             v3(0, 1.15f, 0), 40.0f * (float)M_PI / 180.0f);
        for (int s = 0; s < 3; s++) {
            fighter_menu(gs[s], 0.8f, 0, 0.9f);
            gs[s]->nodes[N_ROOT].pos.x = (s - 1) * 3.4f;
            rig_update(gs[s]->nodes, F_NODE_COUNT);
        }
        frame(&ar, &ti, gs[0]);   /* frame dibuja solo fg — hack: dibujar manual */
        /* dibujar los 3 a mano */
        nfv = 0;
        pvr_prim_hook = cap_prim2;
        r_draw_sky();
        r_draw_parts(ar.nodes, ar.parts, ar.nparts);
        tiles_draw(&ti);
        for (int s = 0; s < 3; s++)
            r_draw_parts(gs[s]->nodes, gs[s]->parts, gs[s]->nparts);
        raster2();
        raster_tr();
        pvr_prim_hook = 0;
        save(pref, "lobby");
        fighter_free(&g1); fighter_free(&g2); fighter_free(&g3);
    }

    /* cenital */
    cam(v3(0.01f, 14.0f, 0.01f), v3(0, 0, 0));
    frame(&ar, &ti, &fg); save(pref, "cenital");

    /* cielo solo */
    if (getenv("SKYONLY")) {
        frame_begin();
        pvr_prim_hook = cap_prim2;
        r_draw_sky();
        raster2();
        raster_tr();
        pvr_prim_hook = 0;
        save(pref, "skyonly");
    }

    /* bajo: faldones desde fuera/abajo */
    cam(v3(0, -1.0f, 13.5f), v3(0, -0.4f, 0));
    frame(&ar, &ti, &fg); save(pref, "bajo");
    if (getenv("SOLO")) { return 0; }

    /* pose correr */
    sim.vx = sim.vz = 0; sim.vx = 6.7f; sim.grounded = 1;
    for (int i = 0; i < 30; i++) fighter_animate(&fg, &sim, 1.0f / 60.0f);
    cam(v3(0, 2.0f, 5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "correr");

    /* pose dash */
    memset(&sim, 0, sizeof(sim));
    sim_reset(&sim, 0, 0);
    sim.dashT = 0.15f; sim.grounded = 1;
    for (int i = 0; i < 12; i++) fighter_animate(&fg, &sim, 1.0f / 60.0f);
    cam(v3(0, 2.0f, 5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "dash");

    /* pose slam */
    memset(&sim, 0, sizeof(sim));
    sim_reset(&sim, 0, 0);
    sim.slam = 1; sim.grounded = 0;
    for (int i = 0; i < 12; i++) fighter_animate(&fg, &sim, 1.0f / 60.0f);
    cam(v3(0, 2.4f, 5.0f), v3(0, 0.9f, 0));
    frame(&ar, &ti, &fg); save(pref, "slam");

    /* pose golpe X (BUILD 62): puño / cola / guitarra a mitad del golpe */
    memset(&sim, 0, sizeof(sim));
    sim_reset(&sim, 0, 0);
    sim.grounded = 1;
    sim.punchDur = 0.38f; sim.punchT = 0.38f;
    for (int i = 0; i < 12; i++) {
        fighter_animate(&fg, &sim, 1.0f / 60.0f);
        sim.punchT -= 1.0f / 60.0f;
    }
    cam(v3(0, 2.0f, -5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "golpe");
    cam(v3(5.5f, 2.0f, 0), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "golpe_lat");

    /* pose silla (BUILD 64): en mano quieto y a mitad del sillazo */
    memset(&sim, 0, sizeof(sim));
    sim_reset(&sim, 0, 0);
    sim.grounded = 1; sim.chair = 1;
    for (int i = 0; i < 20; i++) fighter_animate(&fg, &sim, 1.0f / 60.0f);
    cam(v3(0, 2.0f, -5.5f), v3(0, 1.0f, 0));
    frame(&ar, &ti, &fg); save(pref, "silla");
    sim.punchDur = 0.40f; sim.punchT = 0.40f;
    for (int i = 0; i < 12; i++) {
        fighter_animate(&fg, &sim, 1.0f / 60.0f);
        sim.punchT -= 1.0f / 60.0f;
    }
    frame(&ar, &ti, &fg); save(pref, "silla_golpe");

    return 0;
}
