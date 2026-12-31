/*
 * Pipeline de render sobre PVR crudo:
 *   - transformacion CPU (mundo -> clip -> pantalla)
 *   - sombreado plano por cara (dot de normal con luz direccional)
 *   - emision de strips de 4 vertices por cara al TA
 *
 * Convencion de profundidad PVR: comparacion GREATER (z mayor = mas cerca),
 * z se envia como K/w (monotonico en distancia).
 */
#include "render.h"
#include <dc/pvr.h>
#include <string.h>
#include <stdlib.h>

#define PVR_ZK 64.0f
#define R_NEAR 0.12f   /* near plane del clip CPU */
#define MAX_SCRATCH 420

static Mat4 s_vp;
static float s_planes[4][4];   /* planos laterales del frustum (mundo) */
static V3 s_eye;
static V3 s_light = { 0.45f, 0.82f, 0.36f };
/* BUILD 98: vista variable (PC panoramico) + flags de efectos PC.
   En DC/Android r_vw/r_vh quedan 640x480 y los flags en 0 (identico
   al comportamiento historico). */
float r_vw = 640.0f, r_vh = 480.0f;
float r_ui_scale = 1.0f, r_ui_ox = 0.0f, r_ui_oy = 0.0f;
int r_water_fancy = 0, r_dyn_shadow = 0, r_skybox_on = 0;
float r_sun_x = 0.45f, r_sun_z = 0.30f;

void r_set_view(float w, float h) {
    r_vw = w; r_vh = h;
    r_ui_scale = h / 480.0f;
    r_ui_ox = (w - 640.0f * r_ui_scale) * 0.5f;
    r_ui_oy = 0.0f;
    if (r_ui_ox < 0.0f) r_ui_ox = 0.0f;
#if defined(TC_PC) && !defined(TC_ANDROID)
    /* BUILD 99: en panoramico el espacio logico 640x480 arranca en el
       borde izquierdo (el ancho visible es r_vw/r_ui_scale); asi las
       interfaces se anclan a los bordes reales en vez de centrarse
       con bandas laterales. El mouse y r_project usan este mismo ox. */
    r_ui_ox = 0.0f;
#endif
}
void r_set_sun(float x, float z) { r_sun_x = x; r_sun_z = z; }
static pvr_poly_hdr_t hdr_op, hdr_tr;
static pvr_poly_hdr_t hdr_glow;   /* aditivo: sol de cartel / anillos */
static pvr_poly_hdr_t hdr_line;   /* contorno (opaco, color plano) */
static pvr_poly_hdr_t hdr_fx;    /* particulas TR con alpha-blend */
static pvr_poly_hdr_t hdr_sky;    /* fondo atardecer (siempre visible) */
/* agua animada (mapa trajinera): 20 fotogramas del GIF reducidos a
   128x128 RGB565 lineal, UV espejado para tilear sin costuras */
#define WATER_FRAMES 20
#define WATER_W 128
#define WATER_H 128
extern const unsigned short water_frames[WATER_FRAMES * WATER_W * WATER_H];
static pvr_poly_hdr_t hdr_water[WATER_FRAMES];
static int water_ready;
/* lava (mapa volcan): los mismos fotogramas del agua pasados a gris
   con contraste estirado; el tint naranja va por vertice al dibujar */
static pvr_poly_hdr_t hdr_lava[WATER_FRAMES];
static int lava_ready;

/* presupuesto de vertices por frame (F7): si se agota, se deja de
   emitir partes (prioriza lo que ya entro: jugadores delante) */
static int s_budget = 30000;
static int s_faces_total;      /* caras emitidas en el frame (stats) */
static int s_tris_total;
void r_budget_begin(int n) { s_budget = n; s_faces_total = 0; s_tris_total = 0; }
int r_budget_left(void) { return s_budget; }
int r_faces_total(void) { return s_faces_total; }
int r_tris_total(void) { return s_tris_total; }

/* scratch de vertices CRECIBLE (BUILD 83): antes fijo en MAX_SCRATCH
   (420) y toda malla mayor se saltaba entera en silencio -- las
   paredes-bordillo del circuito (7920 verts en una parte) no se
   dibujaban nunca. Ahora crece bajo demanda, una sola vez. */
static float (*s_wpos)[3];
static int s_wpos_cap = 0;
static int s_faces;
static float (*s_clip)[4];
static int s_clip_cap = 0;
static int scratch_ensure(int n) {
    if (n > s_wpos_cap) {
        int nc = s_wpos_cap ? s_wpos_cap : 512;
        while (nc < n) nc *= 2;
        float (*np)[3] = (float (*)[3])realloc(s_wpos, (size_t)nc * sizeof(*s_wpos));
        if (!np) return 0;   /* sin memoria: el llamador se saltea la primitiva */
        s_wpos = np; s_wpos_cap = nc;
    }
    if (n > s_clip_cap) {
        int nc = s_clip_cap ? s_clip_cap : 512;
        while (nc < n) nc *= 2;
        float (*np)[4] = (float (*)[4])realloc(s_clip, (size_t)nc * sizeof(*s_clip));
        if (!np) return 0;
        s_clip = np; s_clip_cap = nc;
    }
    return 1;
}

void r_init(void) {
    pvr_poly_cxt_t cxt;

    pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    pvr_poly_compile(&hdr_op, &cxt);

    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    pvr_poly_compile(&hdr_tr, &cxt);

    /* glow aditivo (ONE/ONE): el alpha del vertigo no modula con src=ONE,
       asi que la intensidad se pre-multiplica en el RGB del color */
    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    cxt.blend.src = PVR_BLEND_ONE;
    cxt.blend.dst = PVR_BLEND_ONE;
    pvr_poly_compile(&hdr_glow, &cxt);

    /* particulas: TR con blending SRCALPHA/INVSRCALPHA y sin z-write */
    pvr_poly_cxt_col(&cxt, PVR_LIST_TR_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    cxt.blend.src = PVR_BLEND_SRCALPHA;
    cxt.blend.dst = PVR_BLEND_INVSRCALPHA;
    pvr_poly_compile(&hdr_fx, &cxt);

    /* contorno: opaco oscuro */
    pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    pvr_poly_compile(&hdr_line, &cxt);

    /* fondo: opaco que SIEMPRE dibuja (ignora el z del frame anterior) */
    pvr_poly_cxt_col(&cxt, PVR_LIST_OP_POLY);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.gen.shading = PVR_SHADE_FLAT;
    cxt.depth.comparison = PVR_DEPTHCMP_ALWAYS;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    pvr_poly_compile(&hdr_sky, &cxt);

    /* textura del agua: copiar los fotogramas a VRAM y compilar un
       header por fotograma (la animacion solo cambia de header) */
    {
        void *vm = pvr_mem_malloc(WATER_FRAMES * WATER_W * WATER_H * 2);
        if (vm) {
            pvr_txr_load(water_frames, vm, WATER_FRAMES * WATER_W * WATER_H * 2);
            for (int f = 0; f < WATER_FRAMES; f++) {
                pvr_poly_cxt_txr(&cxt, PVR_LIST_OP_POLY,
                                 PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED,
                                 WATER_W, WATER_H,
                                 (char *)vm + f * WATER_W * WATER_H * 2,
                                 PVR_FILTER_BILINEAR);
                cxt.txr.uv_flip = PVR_UVFLIP_UV;   /* espejo al pasar 1.0 */
                cxt.gen.culling = PVR_CULLING_NONE;
                pvr_poly_compile(&hdr_water[f], &cxt);
            }
            water_ready = 1;
        }
    }
    /* fotogramas de lava: gris estirado desde los del agua */
    {
        void *vm = pvr_mem_malloc(WATER_FRAMES * WATER_W * WATER_H * 2);
        if (vm) {
            unsigned short *lv = (unsigned short *)vm;
            int tot = WATER_FRAMES * WATER_W * WATER_H;
            for (int i = 0; i < tot; i++) {
                unsigned px = water_frames[i];
                int r8 = (int)((px >> 11) & 31), g8 = (int)((px >> 5) & 63),
                    b8 = (int)(px & 31);
                int r = (r8 << 3) | (r8 >> 2), g = (g8 << 2) | (g8 >> 4),
                    b = (b8 << 3) | (b8 >> 2);
                int lum = (r * 299 + g * 587 + b * 114) / 1000;
                int v = (lum - 45) * 255 / (175 - 45);   /* estirar contraste */
                if (v < 0) v = 0; if (v > 255) v = 255;
                lv[i] = (unsigned short)(((v * 31 / 255) << 11) |
                                         ((v * 63 / 255) << 5) | (v * 31 / 255));
            }
            for (int f = 0; f < WATER_FRAMES; f++) {
                pvr_poly_cxt_txr(&cxt, PVR_LIST_OP_POLY,
                                 PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED,
                                 WATER_W, WATER_H,
                                 (char *)vm + f * WATER_W * WATER_H * 2,
                                 PVR_FILTER_BILINEAR);
                cxt.txr.uv_flip = PVR_UVFLIP_UV;
                cxt.gen.culling = PVR_CULLING_NONE;
                pvr_poly_compile(&hdr_lava[f], &cxt);
            }
            lava_ready = 1;
        }
    }

    s_light = v3_norm(s_light);
}

/* fondo atardecer del original (shader Iv del bundle):
   abajo magenta #e31266 -> naranja #ff7417 -> arriba amarillo #ffc213.
   24 bandas pantalla-fija con z al fondo (el TA las pone detras). */
/* modo de cielo: 0 partida (gradiente), 1 lobby/modos (sol-cartel),
   2 charsel (anillos en expansion) — port del shader del original
   (uForo / uRing) */
static int sky_mode;
/* Niebla por distancia (BUILD 66): color = horizonte del cielo
   segun sky_mode (mezcla B/C del degradado), factor por parte. */
static float s_fog_r = 243.0f, s_fog_g = 73.0f, s_fog_b = 57.0f;
static float s_fog_near = 100000.0f, s_fog_far = 101000.0f;  /* BUILD 85: por modo (main) */
static int s_lod_off = 0;   /* BUILD 68: exencion para luchadores/sombra */
static float s_far = 140.0f;   /* BUILD 80: plano lejano por modo (carreras 280) */
void r_set_far(float f) { s_far = f; }
void r_set_fog(float near_, float far_) { s_fog_near = near_; s_fog_far = far_; }
void r_set_lod_off(int off) { s_lod_off = off; }
void r_set_sky_mode(int m) {
    static const unsigned char FC[10][3] = {
        {243, 73, 57}, {243, 73, 57}, {243, 73, 57},
        {219, 223, 248}, {43, 147, 184}, {201, 94, 97},
        {80, 32, 94}, {128, 39, 14}, {210, 234, 252}, {140, 215, 245}
    };
    sky_mode = m;
    int k = (m >= 0 && m <= 9) ? m : 0;
    s_fog_r = FC[k][0]; s_fog_g = FC[k][1]; s_fog_b = FC[k][2];
}

/* octagono horizontal plano en pantalla-z (para anillos/sol del menu) */
static void octagon_ring(float cx, float cy, float R, float thick, uint32_t argb,
                         float z, int op) {
    /* banda octogonal: octagono exterior EOL-strip + no relleno: dibujamos
       8 quads radiales (lado por lado) con depth-write off */
    pvr_vertex_t q[4];
    for (int k = 0; k < 8; k++) {
        float a0 = (float)k * (float)M_PI / 4.0f;
        float a1 = (float)(k + 1) * (float)M_PI / 4.0f;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        q[0].x = cx + c0 * (R - thick); q[0].y = cy + s0 * (R - thick);
        q[1].x = cx + c1 * (R - thick); q[1].y = cy + s1 * (R - thick);
        /* orden Z (diag. int1-ext0); era perimetral: cuña por segmento */
        q[2].x = cx + c0 * R;           q[2].y = cy + s0 * R;
        q[3].x = cx + c1 * R;           q[3].y = cy + s1 * R;
        q[0].flags = q[1].flags = q[2].flags = PVR_CMD_VERTEX;
        q[3].flags = PVR_CMD_VERTEX_EOL;
        for (int j = 0; j < 4; j++) {
            q[j].z = z; q[j].u = 0; q[j].v = 0;
            q[j].argb = argb; q[j].oargb = 0;
        }
        pvr_prim(op ? &hdr_op : &hdr_glow, sizeof(pvr_poly_hdr_t));
        pvr_prim(q, sizeof(q));
    }
}

/* decor aditivo de menus (TODO en la lista TR, nunca en la OP):
   modo 1 = reflectores + flash del sol; modo 2 = anillos del charsel.
   main lo llama al abrir la lista TR. */
void r_draw_beams(float t) {
    if (sky_mode == 2) {
        /* ANILLOS del menu (uRing): bandas octogonales que se abren */
        static const uint32_t RC[4] = {
            0xffc2185b, 0xffffc213, 0xff0c6f7c, 0xff7417a8
        };
        for (int k = 0; k < 4; k++) {
            float ph = fmodf(t * 0.09f + (float)k * 0.25f, 1.0f);
            octagon_ring(r_vw * 0.5f, 252.0f, 40.0f + ph * 420.0f,
                         26.0f * (1.0f - ph) + 5.0f, RC[k],
                         0.030f + 0.001f * (float)k, 0);
        }
        return;
    }
    if (sky_mode != 1) return;
    for (int f = 0; f < 4; f++) {
        float bx = r_vw * 0.5f + ((float)f - 1.5f) * 62.0f;
        float an = 0.42f * sinf(t * (0.23f + (float)f * 0.06f) + (float)f * 2.1f)
                 - ((float)f - 1.5f) * 0.45f * 0.35f;
        float dx = sinf(an), dy = cosf(an);
        float w0 = 11.0f, w1 = 46.0f, L = 560.0f;
        pvr_vertex_t q[4];
        q[0].x = bx - w0;            q[0].y = -12.0f;
        q[1].x = bx + w0;            q[1].y = -12.0f;
        /* orden Z; era perimetral (cuña en cada viga) */
        q[2].x = bx + dx * L - w1;   q[2].y = -12.0f + dy * L;
        q[3].x = bx + dx * L + w1;   q[3].y = -12.0f + dy * L;
        q[0].flags = q[1].flags = q[2].flags = PVR_CMD_VERTEX;
        q[3].flags = PVR_CMD_VERTEX_EOL;
        for (int j = 0; j < 4; j++) {
            q[j].z = 1.5f; q[j].u = 0; q[j].v = 0;
            q[j].argb = 0xff2a1808;   /* naranja tenue aditivo (premultiplicado) */
            q[j].oargb = 0;
        }
        pvr_prim(&hdr_glow, sizeof(hdr_glow));
        pvr_prim(q, sizeof(q));
    }

    /* flash expansivo del sol (fract(t*.22) del shader), aditivo */
    {
        float on = fmodf(t * 0.22f, 1.0f);
        if (on < 0.98f) {
            float k = (1.0f - on) * 0.30f;
            octagon_ring(r_vw * 0.5f, 128.0f, 24.0f + on * 220.0f,
                         5.0f * (1.0f - on) + 2.0f,
                         0xff000000u
                         | ((unsigned)(255.0f * k) << 16)
                         | ((unsigned)(242.0f * k) << 8)
                         | (unsigned)(208.0f * k), 0.034f, 0);
        }
    }
}

/* ================= skybox de Acapulco (BUILD 98, solo PC) =================
   Cilindro texturizado con la foto del cielo (skybox_data.c), centrado
   en la pista. Sin z-write: queda detras de todo lo demas. */
#if defined(TC_PC) && !defined(TC_ANDROID)
extern const unsigned short tc_skybox_tex[];
extern const int tc_skybox_w, tc_skybox_h;
static pvr_poly_hdr_t hdr_skybox;
static int skybox_ready;
void r_skybox_init(void) {
    if (skybox_ready) return;
    pvr_ptr_t ptr = pvr_mem_malloc((size_t)tc_skybox_w * tc_skybox_h * 2);
    if (!ptr) return;
    pvr_txr_load(tc_skybox_tex, ptr, (size_t)tc_skybox_w * tc_skybox_h * 2);
    pvr_poly_cxt_t cxt;
    pvr_poly_cxt_txr(&cxt, PVR_LIST_OP_POLY,
                     PVR_TXRFMT_RGB565 | PVR_TXRFMT_NONTWIDDLED,
                     tc_skybox_w, tc_skybox_h, ptr, PVR_FILTER_BILINEAR);
    cxt.gen.culling = PVR_CULLING_NONE;
    cxt.depth.comparison = PVR_DEPTHCMP_GREATER;
    cxt.depth.write = PVR_DEPTHWRITE_DISABLE;
    pvr_poly_compile(&hdr_skybox, &cxt);
    skybox_ready = 1;
}
int r_skybox_ready(void) { return skybox_ready; }

static int skybox_pt(pvr_vertex_t *v, float x, float y, float z, float u, float vv, int eol) {
    float cx, cy, cz, cw;
    mat4_point(&s_vp, x, y, z, &cx, &cy, &cz, &cw);
    if (cw <= 0.05f) return 0;
    float invw = 1.0f / cw;
    v->x = r_vw * 0.5f + cx * invw * r_vw * 0.5f;
    v->y = r_vh * 0.5f - cy * invw * r_vh * 0.5f;
    float zz = PVR_ZK * invw;
    v->z = zz < 0.01f ? 0.01f : (zz > 500.0f ? 500.0f : zz);
    v->u = u; v->v = vv;
    v->argb = 0xffffffffu; v->oargb = 0;
    v->flags = eol ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
    return 1;
}

void r_draw_skybox(float cx, float cz) {
    if (!skybox_ready) return;
    const float R = 205.0f, Y0 = -10.0f, Y1 = 95.0f, YTOP = 155.0f;
    const int SEG = 28;
    for (int i = 0; i < SEG; i++) {
        float a0 = (float)i / (float)SEG * 6.2831853f;
        float a1 = (float)(i + 1) / (float)SEG * 6.2831853f;
        float x0 = cx + cosf(a0) * R, z0 = cz + sinf(a0) * R;
        float x1 = cx + cosf(a1) * R, z1 = cz + sinf(a1) * R;
        float u0 = a0 * 0.477465f, u1 = a1 * 0.477465f;   /* 3 vueltas de foto */
        pvr_vertex_t q[4];
        if (skybox_pt(&q[0], x0, Y0, z0, u0, 1.0f, 0) &&
            skybox_pt(&q[1], x0, Y1, z0, u0, 0.0f, 0) &&
            skybox_pt(&q[2], x1, Y0, z1, u1, 1.0f, 0) &&
            skybox_pt(&q[3], x1, Y1, z1, u1, 0.0f, 1)) {
            pvr_prim(&hdr_skybox, sizeof(hdr_skybox));
            pvr_prim(q, sizeof(q));
        }
        /* tapa superior: abanico al cenit */
        pvr_vertex_t t[3];
        if (skybox_pt(&t[0], cx, YTOP, cz, (u0 + u1) * 0.5f, 0.0f, 0) &&
            skybox_pt(&t[1], x0, Y1, z0, u0, 0.0f, 0) &&
            skybox_pt(&t[2], x1, Y1, z1, u1, 0.0f, 1)) {
            pvr_prim(&hdr_skybox, sizeof(hdr_skybox));
            pvr_prim(t, sizeof(t));
        }
    }
}
#else
void r_skybox_init(void) {}
int r_skybox_ready(void) { return 0; }
void r_draw_skybox(float cx, float cz) { (void)cx; (void)cz; }
#endif

void r_draw_sky(void) {
#if defined(TC_PC) && !defined(TC_ANDROID)
    if (sky_mode == 9 && r_skybox_on) {   /* carreras: cielo foto en vez del degradado */
        r_skybox_init();
        if (skybox_ready) { r_draw_skybox(5.0f, -2.0f); return; }
    }
#endif
    float SKY_A[3] = { 1.00f, 0.76f, 0.12f };  /* #ffc213 */
    float SKY_B[3] = { 1.00f, 0.45f, 0.09f };  /* #ff7417 */
    float SKY_C[3] = { 0.89f, 0.07f, 0.40f };  /* #e31266 */
    if (sky_mode == 8) {   /* NEVADO: dia invernal palido */
        SKY_A[0] = 0.55f; SKY_A[1] = 0.75f; SKY_A[2] = 0.95f;
        SKY_B[0] = 0.75f; SKY_B[1] = 0.88f; SKY_B[2] = 0.98f;
        SKY_C[0] = 0.92f; SKY_C[1] = 0.97f; SKY_C[2] = 1.00f;
    } else if (sky_mode == 7) {   /* VOLCAN: humo oscuro arriba, resplandor abajo */
        SKY_A[0] = 0.16f; SKY_A[1] = 0.05f; SKY_A[2] = 0.06f;
        SKY_B[0] = 0.35f; SKY_B[1] = 0.08f; SKY_B[2] = 0.05f;
        SKY_C[0] = 0.70f; SKY_C[1] = 0.25f; SKY_C[2] = 0.06f;
    } else if (sky_mode == 5) {   /* AZOTEA: atardecer violeta */
        SKY_A[0] = 0.42f; SKY_A[1] = 0.29f; SKY_A[2] = 0.62f;
        SKY_B[0] = 0.72f; SKY_B[1] = 0.29f; SKY_B[2] = 0.48f;
        SKY_C[0] = 0.88f; SKY_C[1] = 0.47f; SKY_C[2] = 0.25f;
    } else if (sky_mode == 6) {   /* DIA DE MUERTOS: noche violeta */
        SKY_A[0] = 0.16f; SKY_A[1] = 0.08f; SKY_A[2] = 0.35f;
        SKY_B[0] = 0.25f; SKY_B[1] = 0.10f; SKY_B[2] = 0.42f;
        SKY_C[0] = 0.40f; SKY_C[1] = 0.16f; SKY_C[2] = 0.30f;
    } else if (sky_mode == 4) {   /* TRAJINERIA: cielo teal sobre el canal */
        SKY_A[0] = 0.50f; SKY_A[1] = 0.84f; SKY_A[2] = 0.90f;
        SKY_B[0] = 0.22f; SKY_B[1] = 0.68f; SKY_B[2] = 0.80f;
        SKY_C[0] = 0.10f; SKY_C[1] = 0.44f; SKY_C[2] = 0.62f;
    } else if (sky_mode == 9) {   /* CARRERAS: celeste de prueba (BUILD 79) */
        SKY_A[0] = 0.16f; SKY_A[1] = 0.70f; SKY_A[2] = 0.93f;
        SKY_B[0] = 0.47f; SKY_B[1] = 0.84f; SKY_B[2] = 0.97f;
        SKY_C[0] = 0.82f; SKY_C[1] = 0.95f; SKY_C[2] = 1.00f;
    } else if (sky_mode == 3) {   /* LUNA: fondo blanco lavanda */
        SKY_A[0] = SKY_A[1] = SKY_A[2] = 1.0f;
        SKY_B[0] = 0.93f; SKY_B[1] = 0.94f; SKY_B[2] = 1.0f;
        SKY_C[0] = 0.76f; SKY_C[1] = 0.79f; SKY_C[2] = 0.94f;
    }
    const int NB = 24;
    for (int i = 0; i < NB; i++) {
        pvr_prim(&hdr_sky, sizeof(hdr_sky));   /* header POR poligono (spec TA) */
        /* v.y del shader: 1 arriba de pantalla, 0 abajo */
        float v0 = 1.0f - (float)(i + 1) / NB;
        float v1 = 1.0f - (float)i / NB;
        float vm = 0.5f * (v0 + v1);
        /* col = mix(c, mix(b,a,ss(.42,.92,v)), ss(-.05,.5,v)) */
        float t1 = (vm - 0.42f) / (0.92f - 0.42f);
        if (t1 < 0) t1 = 0; if (t1 > 1) t1 = 1;
        t1 = t1 * t1 * (3.0f - 2.0f * t1);
        float t2 = (vm + 0.05f) / (0.5f + 0.05f);
        if (t2 < 0) t2 = 0; if (t2 > 1) t2 = 1;
        t2 = t2 * t2 * (3.0f - 2.0f * t2);
        float r = (SKY_C[0] + ((SKY_B[0] + (SKY_A[0] - SKY_B[0]) * t1) - SKY_C[0]) * t2) * 255.0f;
        float g = (SKY_C[1] + ((SKY_B[1] + (SKY_A[1] - SKY_B[1]) * t1) - SKY_C[1]) * t2) * 255.0f;
        float b = (SKY_C[2] + ((SKY_B[2] + (SKY_A[2] - SKY_B[2]) * t1) - SKY_C[2]) * t2) * 255.0f;
        uint32_t argb = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
        float y0 = 1.0f - 2.0f * (float)(i + 1) / NB - 0.0084f;   /* ndc abajo (extiende hacia abajo: cubre la costura con la banda siguiente) */
        float y1 = 1.0f - 2.0f * (float)i / NB;                   /* ndc arriba */
        /* orden Z para strip de 4 verts (la diagonal debe unir v1-v2;
           en orden cyclic las 2 triangulaciones dejan una cuña sin
           dibujar - bandas del cielo con hueco) */
        pvr_vertex_t q[4];
        q[0].x = 0.0f;      q[0].y = r_vh * 0.5f - y1 * r_vh * 0.5f;   /* LT */
        q[1].x = r_vw;    q[1].y = 240.0f - y1 * 240.0f;   /* RT */
        q[2].x = 0.0f;      q[2].y = r_vh * 0.5f - y0 * r_vh * 0.5f;   /* LB */
        q[3].x = r_vw;    q[3].y = 240.0f - y0 * 240.0f;   /* RB */
        for (int k = 0; k < 4; k++) {
            q[k].flags = (k == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
            q[k].z = 0.02f;
            q[k].u = 0.0f; q[k].v = 0.0f;
            q[k].argb = argb; q[k].oargb = 0;
        }
        pvr_prim(q, sizeof(q));
    }

    if (sky_mode == 1) {
        /* SOL-CARTEL del lobby: nucleo + 3 anillos, todo OPACO (el mix
           del shader oscurece; z delante del cielo, detras de lo 3D).
           El flash expansivo y los anillos del charsel son GLOW y van
           en la lista TR (r_draw_beams): un header TR dentro de la
           lista OP corrompe el stream del TA en hardware. */
        octagon_ring(r_vw * 0.5f, 128.0f, 34.0f, 34.0f, 0xffe8c85a, 0.030f, 1);
        octagon_ring(r_vw * 0.5f, 128.0f, 62.0f, 14.0f, 0xffc07818, 0.031f, 1);
        octagon_ring(r_vw * 0.5f, 128.0f, 92.0f, 14.0f, 0xffa03028, 0.032f, 1);
        octagon_ring(r_vw * 0.5f, 128.0f, 128.0f, 16.0f, 0xff5c1a30, 0.033f, 1);
    }
}

const pvr_poly_hdr_t *r_hdr_op(void) { return &hdr_op; }

/* proyeccion mundo->pantalla para HUD (tags de nombre sobre la cabeza,
   como s.tags del original): devuelve 0 si el punto esta detras */
int r_project_ex(float wx, float wy, float wz, float *sx, float *sy, float *iz) {
    float cx, cy, cz, cw;
    mat4_point(&s_vp, wx, wy, wz, &cx, &cy, &cz, &cw);
    if (cw < 0.05f) return 0;
    float invw = 1.0f / cw;
    *sx = r_vw * 0.5f + cx * invw * r_vw * 0.5f;
    *sy = r_vh * 0.5f - cy * invw * r_vh * 0.5f;
    if (iz) *iz = invw;
    return 1;
}
/* BUILD 98: r_project devuelve espacio LOGICO 640x480 (el que usa la
   UI); r_project_ex queda en pixeles de la vista (usos internos 3D) */
int r_project(float wx, float wy, float wz, float *sx, float *sy) {
    float fx, fy;
    if (!r_project_ex(wx, wy, wz, &fx, &fy, NULL)) return 0;
    *sx = (fx - r_ui_ox) / r_ui_scale;
    *sy = (fy - r_ui_oy) / r_ui_scale;
    return 1;
}

/* cinturon de campeon (modo cinturon, F9): anillo dorado horizontal
   de 8 segmentos en la OP, con la invW real por vertice (oculta bien
   contra luchadores y suelo). Orden Z por segmento. */
void r_draw_belt(float x, float y, float z, float yaw, float sc) {
    for (int k = 0; k < 8; k++) {
        float a0 = yaw + (float)k * (float)M_PI / 4.0f;
        float a1 = yaw + (float)(k + 1) * (float)M_PI / 4.0f;
        float wpx[4], wpz[4], sx[4], sy[4], iz[4];
        wpx[0] = x + cosf(a0) * 0.30f * sc; wpz[0] = z + sinf(a0) * 0.30f * sc;
        wpx[1] = x + cosf(a1) * 0.30f * sc; wpz[1] = z + sinf(a1) * 0.30f * sc;
        wpx[2] = x + cosf(a0) * 0.47f * sc; wpz[2] = z + sinf(a0) * 0.47f * sc;
        wpx[3] = x + cosf(a1) * 0.47f * sc; wpz[3] = z + sinf(a1) * 0.47f * sc;
        int ok = 1;
        for (int j = 0; j < 4; j++)
            if (!r_project_ex(wpx[j], y, wpz[j], &sx[j], &sy[j], &iz[j])) ok = 0;
        if (!ok) continue;
        pvr_vertex_t q[4];
        for (int j = 0; j < 4; j++) {
            q[j].x = sx[j]; q[j].y = sy[j]; q[j].z = iz[j];
            q[j].u = 0; q[j].v = 0;
            q[j].argb = 0xffffc213; q[j].oargb = 0;
            q[j].flags = (j == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
        }
        pvr_prim(&hdr_op, sizeof(hdr_op));
        pvr_prim(q, sizeof(q));
    }
}

/* Plano de textura sobre la lava/el agua: rejilla 8x8 a y=-1.4, UV
   espejado cada 6 unidades de mundo. Se dibuja en la lista OP tras
   el cielo. El agua va con tint blanco; la lava con tint naranja
   sobre los fotogramas en gris. */
static void draw_tex_plane(const pvr_poly_hdr_t *hdrs, int fr, uint32_t argb) {
    const float Y = -1.4f, EXT = 19.0f;
    const int N = 8;
    float cell = 2.0f * EXT / N;
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            float x0 = -EXT + i * cell, x1 = x0 + cell;
            float z0 = -EXT + j * cell, z1 = z0 + cell;
            float wx[4] = { x0, x1, x0, x1 };
            float wz[4] = { z0, z0, z1, z1 };
            float sx[4], sy[4], iz[4];
            int ok = 1;
            for (int k = 0; k < 4; k++)
                if (!r_project_ex(wx[k], Y, wz[k], &sx[k], &sy[k], &iz[k])) ok = 0;
            if (!ok) continue;
            pvr_vertex_t q[4];
            for (int k = 0; k < 4; k++) {
                float z = PVR_ZK * iz[k];
                q[k].x = sx[k]; q[k].y = sy[k];
                q[k].z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
                q[k].u = (wx[k] + EXT) / 6.0f + 8.0f;
                q[k].v = (wz[k] + EXT) / 6.0f + 8.0f;
                q[k].argb = argb;
                q[k].oargb = 0;
                q[k].flags = (k == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
            }
            pvr_prim(&hdrs[fr], sizeof(pvr_poly_hdr_t));
            pvr_prim(q, sizeof(q));
        }
    }
}

void r_draw_water(float t) {
    if (!water_ready) return;
    int fr = (int)(t * 11.0f) % WATER_FRAMES;
    if (fr < 0) fr += WATER_FRAMES;
    draw_tex_plane(hdr_water, fr, 0xffffffffu);
}

/* agua texturizada en un rectangulo (BUILD 82, franja sur de
   Acapulco): mismas texturas y animacion que el mar de los barcos */
void r_draw_water_rect(float x0, float x1, float z0, float z1, float t,
                       float camx, float camz) {
    int fr = (int)(t * 11.0f) % WATER_FRAMES;
    if (fr < 0) fr += WATER_FRAMES;
    const float Y = -0.28f, CELL = 7.5f;
#if defined(TC_PC) && !defined(TC_ANDROID)
    if (r_water_fancy) {
        /* BUILD 98 (PC): "shader" ligero por vertice sobre el mismo
           plano texturizado: olas senoidales (desplaza Y), destellos
           de sol que suben con la pendiente de la ola y bruma de
           distancia hacia el horizonte. Culling igual que el clasico. */
        const float SUB = CELL * 0.5f;
        for (float cx = x0; cx < x1; cx += CELL) {
            for (float cz = z0; cz < z1; cz += CELL) {
                float mx = cx + CELL * 0.5f, mz = cz + CELL * 0.5f;
                float ddx = mx - camx, ddz = mz - camz;
                float dist2 = ddx * ddx + ddz * ddz;
                if (dist2 > 320.0f * 320.0f) continue;
                float dist = sqrtf(dist2);
                float mist = (dist - 70.0f) / 220.0f;
                if (mist < 0.0f) mist = 0.0f;
                if (mist > 0.5f) mist = 0.5f;
                for (int sz2 = 0; sz2 < 2; sz2++)
                for (int sx2 = 0; sx2 < 2; sx2++) {
                    float ex0 = cx + sx2 * SUB, ez0 = cz + sz2 * SUB;
                    float wx[4] = { ex0, ex0 + SUB, ex0, ex0 + SUB };
                    float wz[4] = { ez0, ez0, ez0 + SUB, ez0 + SUB };
                    float sx[4], sy[4], iz[4];
                    uint32_t col[4];
                    int ok = 1;
                    for (int k = 0; k < 4; k++) {
                        float wv = sinf(wx[k] * 0.33f + t * 2.2f) +
                                   sinf(wz[k] * 0.29f - t * 1.7f);
                        float wy = Y + wv * 0.055f;
                        float sp = sinf(wx[k] * 1.31f - t * 3.9f) *
                                   sinf(wz[k] * 1.17f + t * 3.1f);
                        float glint = sp > 0.0f ? sp * sp * sp * sp * sp : 0.0f;
                        float br = 0.80f + wv * 0.07f + glint * 0.45f;
                        float rr = br * (0.82f + mist * 0.35f);
                        float gg = br * (0.90f + mist * 0.22f);
                        float bb = br * (0.98f + mist * 0.05f);
                        int R = rr > 1.0f ? 255 : (int)(rr * 255.0f);
                        int G = gg > 1.0f ? 255 : (int)(gg * 255.0f);
                        int B = bb > 1.0f ? 255 : (int)(bb * 255.0f);
                        col[k] = 0xff000000u | ((uint32_t)R << 16) |
                                 ((uint32_t)G << 8) | (uint32_t)B;
                        if (!r_project_ex(wx[k], wy, wz[k], &sx[k], &sy[k], &iz[k])) ok = 0;
                    }
                    if (!ok) continue;
                    pvr_vertex_t q[4];
                    for (int k = 0; k < 4; k++) {
                        float z = PVR_ZK * iz[k];
                        q[k].x = sx[k]; q[k].y = sy[k];
                        q[k].z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
                        q[k].u = (wx[k] - x0) / 6.0f;
                        q[k].v = (wz[k] - z0) / 6.0f;
                        q[k].argb = col[k];
                        q[k].oargb = 0;
                        q[k].flags = (k == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                    }
                    pvr_prim(&hdr_water[fr], sizeof(pvr_poly_hdr_t));
                    pvr_prim(q, sizeof(q));
                }
            }
        }
        return;
    }
#endif
    for (float cx = x0; cx < x1; cx += CELL) {
        for (float cz = z0; cz < z1; cz += CELL) {
            float mx = cx + CELL * 0.5f, mz = cz + CELL * 0.5f;
            float ddx = mx - camx, ddz = mz - camz;
            if (ddx * ddx + ddz * ddz > 320.0f * 320.0f) continue;
            float ex0 = cx, ex1 = cx + CELL, ez0 = cz, ez1 = cz + CELL;
            float wx[4] = { ex0, ex1, ex0, ex1 };
            float wz[4] = { ez0, ez0, ez1, ez1 };
            float sx[4], sy[4], iz[4];
            int ok = 1;
            for (int k = 0; k < 4; k++)
                if (!r_project_ex(wx[k], Y, wz[k], &sx[k], &sy[k], &iz[k])) ok = 0;
            if (!ok) continue;
            pvr_vertex_t q[4];
            for (int k = 0; k < 4; k++) {
                float z = PVR_ZK * iz[k];
                q[k].x = sx[k]; q[k].y = sy[k];
                q[k].z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
                q[k].u = (wx[k] - x0) / 6.0f;
                q[k].v = (wz[k] - z0) / 6.0f;
                q[k].argb = 0xffffffffu;
                q[k].oargb = 0;
                q[k].flags = (k == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
            }
            pvr_prim(&hdr_water[fr], sizeof(pvr_poly_hdr_t));
            pvr_prim(q, sizeof(q));
        }
    }
}

void r_draw_lava(float t) {
    if (!lava_ready) return;
    int fr = (int)(t * 4.0f) % WATER_FRAMES;   /* animacion mas lenta que el agua */
    if (fr < 0) fr += WATER_FRAMES;
#if defined(TC_PC) && !defined(TC_ANDROID)
    if (r_water_fancy) {
        /* BUILD 100 (PC): shader de lava como el del agua -- olas
           grandes de burbujeo por vertice y destellos amarillo-blanco
           sobre la misma textura animada (misma opcion GRAFICOS) */
        const float Y = -1.4f, EXT = 19.0f;
        const int N = 8;
        float cell = 2.0f * EXT / N;
        float sub = cell * 0.5f;
        for (int i = 0; i < N; i++) {
            for (int j = 0; j < N; j++) {
                for (int sz2 = 0; sz2 < 2; sz2++) {
                    for (int sx2 = 0; sx2 < 2; sx2++) {
                        float ex0 = -EXT + i * cell + sx2 * sub;
                        float ez0 = -EXT + j * cell + sz2 * sub;
                        float wx[4] = { ex0, ex0 + sub, ex0, ex0 + sub };
                        float wz[4] = { ez0, ez0, ez0 + sub, ez0 + sub };
                        float sxp[4], syp[4], iz[4];
                        uint32_t col[4];
                        int ok = 1;
                        for (int k = 0; k < 4; k++) {
                            float wv = sinf(wx[k] * 0.42f + t * 2.8f) +
                                       sinf(wz[k] * 0.37f - t * 2.3f);
                            float wy = Y + wv * 0.09f;
                            float sp = sinf(wx[k] * 1.9f - t * 5.1f) *
                                       sinf(wz[k] * 1.6f + t * 4.3f);
                            float glint = sp > 0.0f ? sp * sp * sp * sp : 0.0f;
                            float br = 0.78f + wv * 0.08f + glint * 0.55f;
                            float rr = br;
                            float gg = br * (0.63f + glint * 0.34f);
                            float bb = br * (0.19f + glint * 0.42f);
                            int R = rr > 1.0f ? 255 : (int)(rr * 255.0f);
                            int G = gg > 1.0f ? 255 : (int)(gg * 255.0f);
                            int B = bb > 1.0f ? 255 : (int)(bb * 255.0f);
                            col[k] = 0xff000000u | ((uint32_t)R << 16) |
                                     ((uint32_t)G << 8) | (uint32_t)B;
                            if (!r_project_ex(wx[k], wy, wz[k], &sxp[k], &syp[k], &iz[k])) ok = 0;
                        }
                        if (!ok) continue;
                        pvr_vertex_t q[4];
                        for (int k = 0; k < 4; k++) {
                            float z = PVR_ZK * iz[k];
                            q[k].x = sxp[k]; q[k].y = syp[k];
                            q[k].z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
                            q[k].u = (wx[k] + EXT) / 6.0f + 8.0f;
                            q[k].v = (wz[k] + EXT) / 6.0f + 8.0f;
                            q[k].argb = col[k];
                            q[k].oargb = 0;
                            q[k].flags = (k == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                        }
                        pvr_prim(&hdr_lava[fr], sizeof(pvr_poly_hdr_t));
                        pvr_prim(q, sizeof(q));
                    }
                }
            }
        }
        return;
    }
#endif
    draw_tex_plane(hdr_lava, fr, 0xffffa030u);   /* tint naranja */
}

const pvr_poly_hdr_t *r_hdr_tr(void) { return &hdr_tr; }
const pvr_poly_hdr_t *r_hdr_fx(void) { return &hdr_fx; }

void r_set_camera(Camera *cam) {
    Mat4 p, v;
    mat4_perspective(&p, cam->fovy, r_vw / r_vh, R_NEAR, s_far); /* 140 lucha / 280 carreras (BUILD 80) */
    mat4_lookat(&v, cam->eye, cam->center, v3(0, 1, 0));
    mat4_mul(&s_vp, &p, &v);
    s_eye = cam->eye;
    /* planos laterales del frustum en mundo (Gribb-Hartmann):
       dentro si row3.p +/- rowi.p >= 0 para i=0,1 (x,y del NDC) */
    {
        const float *m = s_vp.m;
        for (int pk = 0; pk < 4; pk++) {
            const float *ri = m + ((pk >= 2) ? 4 : 0);
            float sg = (pk & 1) ? -1.0f : 1.0f;
            float a = m[12] + sg * ri[0], b = m[13] + sg * ri[1];
            float c = m[14] + sg * ri[2], d = m[15] + sg * ri[3];
            float l = sqrtf(a * a + b * b + c * c);
            if (l > 1e-8f) { a /= l; b /= l; c /= l; d /= l; }
            s_planes[pk][0] = a; s_planes[pk][1] = b;
            s_planes[pk][2] = c; s_planes[pk][3] = d;
        }
    }
}

static inline void emit_vert(pvr_vertex_t *v, float cx, float cy, float cz, float w, uint32_t argb) {
    float invw = 1.0f / w;
    v->x = r_vw * 0.5f + cx * invw * r_vw * 0.5f;
    v->y = r_vh * 0.5f - cy * invw * r_vh * 0.5f;
    float z = PVR_ZK * invw;
    v->z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
    v->u = 0.0f; v->v = 0.0f;
    v->argb = argb;
    v->oargb = 0;
}

int r_draw_parts(Node *nodes, Part *parts, int nparts) {
    pvr_vertex_t vt;
    s_faces = 0;

    for (int pi = 0; pi < nparts; pi++) {
        Part *pt = &parts[pi];
        Mesh *m = pt->mesh;
        if (!m) continue;
        if (!scratch_ensure(m->nv)) continue;
        int node_faces = 0;

        /* OPTIMIZACION (BUILD 58): nodos ocultos por escala 0 (la
           decoracion de los otros mapas) se saltan sin tocar matrices
           ni transformar un solo vertice. */
        V3 nscl = nodes[pt->node].scl;
        if (nscl.x == 0.0f || nscl.y == 0.0f || nscl.z == 0.0f) continue;

        /* tint por parte: multiplicador RGB (0xff = sin cambio) */
        float x1 = ((pt->tint >> 16) & 0xff) / 255.0f;
        float g1 = ((pt->tint >> 8) & 0xff) / 255.0f;
        float b1 = (pt->tint & 0xff) / 255.0f;

        Mat4 world, mvp;
        mat4_mul(&world, &nodes[pt->node].world, &pt->local);
        mat4_mul(&mvp, &s_vp, &world);

        /* Culling por esfera (radio ESCALADO al mundo) contra los
           planos laterales del frustum: conservador, sin falsos
           cortes en los bordes (BUILD 59: el radio sin escalar de
           la version clip cortaba partes grandes/cercanas y las
           caras parpadeaban en el vestidor). */
        if (!m->bok) mesh_bound(m);
        float fogf = 0.0f;
        {
            float ccx, ccy, ccz, ccw2;
            mat4_point(&world, m->bcx, m->bcy, m->bcz, &ccx, &ccy, &ccz, &ccw2);
            const float *W = world.m;
            float fro = sqrtf(W[0]*W[0] + W[4]*W[4] + W[8]*W[8] +
                              W[1]*W[1] + W[5]*W[5] + W[9]*W[9] +
                              W[2]*W[2] + W[6]*W[6] + W[10]*W[10]);
            float rad = m->br * fro;
            int culled = 0;
            for (int pk = 0; pk < 4; pk++) {
                float d = s_planes[pk][0] * ccx + s_planes[pk][1] * ccy +
                          s_planes[pk][2] * ccz + s_planes[pk][3];
                if (d < -rad) { culled = 1; break; }
            }
            if (culled) continue;
            /* Niebla por distancia a la parte (BUILD 85): mezcla
               hacia el color del horizonte segun sky_mode. En las
               carreras el LOD por rangos grandes pone el detalle
               mas extremo detras de la niebla (170..400 uds). */
            {
                float fdx = ccx - s_eye.x, fdy = ccy - s_eye.y, fdz = ccz - s_eye.z;
                float fr_ = s_fog_far - s_fog_near;
                if (fr_ > 0.01f) {
                    fogf = (sqrtf(fdx * fdx + fdy * fdy + fdz * fdz) - s_fog_near) / fr_;
                    if (fogf < 0.0f) fogf = 0.0f;
                    if (fogf > 1.0f) fogf = 1.0f;
                }
            }
        }

        /* matriz de normales: cofactores de la 3x3 del mundo
           (correcta aun con escala no uniforme/squash) */
        float nm[9];
        {
            const float *W = world.m;
            float A = W[0], B = W[1], C = W[2];
            float D = W[4], E = W[5], F = W[6];
            float G = W[8], H = W[9], I = W[10];
            nm[0] = (E * I - F * H); nm[1] = -(D * I - F * G); nm[2] = (D * H - E * G);
            nm[3] = -(B * I - C * H); nm[4] = (A * I - C * G); nm[5] = -(A * H - B * G);
            nm[6] = (B * F - C * E); nm[7] = -(A * F - C * D); nm[8] = (A * E - B * D);
        }

        /* OPTIMIZACION: un solo transform por vertice (al clip).
           La normal sale de la normal local precalculada y el
           backface del signo del area en clip: ya no hace falta
           llevar los verts al espacio mundo. */
        {
            const float *mm = mvp.m;
            for (int i = 0; i < m->nv; i++) {
                MVert *mv = &m->v[i];
                float vx = mv->x, vy = mv->y, vz = mv->z;
                s_clip[i][0] = mm[0] * vx + mm[1] * vy + mm[2] * vz + mm[3];
                s_clip[i][1] = mm[4] * vx + mm[5] * vy + mm[6] * vz + mm[7];
                s_clip[i][2] = mm[8] * vx + mm[9] * vy + mm[10] * vz + mm[11];
                s_clip[i][3] = mm[12] * vx + mm[13] * vy + mm[14] * vz + mm[15];
            }
        }

        for (int fi = 0; fi < m->nf; fi++) {
            MFace *f = &m->f[fi];
            int i0 = f->i0, i1 = f->i1, i2 = f->i2, i3 = f->i3;
            int nn = (f->n == 4) ? 4 : 3;

            /* verts delante del near (backface + clipping) */
            int ahead = (s_clip[i0][3] >= R_NEAR) + (s_clip[i1][3] >= R_NEAR) +
                        (s_clip[i2][3] >= R_NEAR) +
                        ((nn == 4 && s_clip[i3][3] >= R_NEAR) ? 1 : 0);
            if (!ahead) continue;

            /* backface culling en espacio clip: el signo del area
               proyectada (determinante homogeneo, sin divisiones).
               Frente = area > 0 con w>0 en los tres verts. */
            if (ahead == nn) {
                float cx0 = s_clip[i0][0], cy0 = s_clip[i0][1], cw0 = s_clip[i0][3];
                float cx1 = s_clip[i1][0], cy1 = s_clip[i1][1], cw1 = s_clip[i1][3];
                float cx2 = s_clip[i2][0], cy2 = s_clip[i2][1], cw2 = s_clip[i2][3];
                float area = cx0 * (cy1 * cw2 - cy2 * cw1) -
                             cy0 * (cx1 * cw2 - cx2 * cw1) +
                             cw0 * (cx1 * cy2 - cx2 * cy1);
                if (area <= 0.0f) continue;
            }

            /* luz: normal local precalculada rotada al mundo por la
               matriz cofactora de la parte */
            V3 nw = v3(nm[0] * f->nx + nm[1] * f->ny + nm[2] * f->nz,
                       nm[3] * f->nx + nm[4] * f->ny + nm[5] * f->nz,
                       nm[6] * f->nx + nm[7] * f->ny + nm[8] * f->nz);
            nw = v3_norm(nw);
            float lam = v3_dot(nw, s_light);
            if (lam < 0) lam = 0;
            float shade = 0.60f + 0.40f * lam;

            if (s_budget <= 0) break;
            s_budget -= 4;
            s_faces_total++;
            s_tris_total += (f->n == 4) ? 2 : 1;
            node_faces++;
            uint32_t rgb = f->rgb;
            float rf = ((rgb >> 16) & 0xff) * shade * x1;
            float gf = ((rgb >> 8) & 0xff) * shade * g1;
            float bf = (rgb & 0xff) * shade * b1;
            if (fogf > 0.0f && !s_lod_off) {   /* mezcla hacia el color de la niebla */
                float nf = 1.0f - fogf;
                rf = rf * nf + s_fog_r * fogf;
                gf = gf * nf + s_fog_g * fogf;
                bf = bf * nf + s_fog_b * fogf;
            }
            uint32_t argb = 0xff000000u |
                ((uint32_t)rf << 16) | ((uint32_t)gf << 8) | (uint32_t)bf;

            /* near-clipping: caras que cruzan el plano near se recortan
               (un vertice detras del near proyecta fuera = streaks).
               path rapido si toda la cara esta delante (ahead==nn). */
            {
                const float *cw[4] = { s_clip[i0], s_clip[i1], s_clip[i2], s_clip[i3] };
                if (ahead < nn) {
                    float cv[8][4]; int nout = 0;
                    for (int k = 0; k < nn; k++) {
                        const float *A = cw[k];
                        const float *B = cw[(k + 1) % nn];
                        int ain = A[3] >= R_NEAR, bin = B[3] >= R_NEAR;
                        if (ain) {
                            cv[nout][0] = A[0]; cv[nout][1] = A[1];
                            cv[nout][2] = A[2]; cv[nout][3] = A[3];
                            nout++;
                        }
                        if (ain != bin) {
                            float t = (R_NEAR - A[3]) / (B[3] - A[3]);
                            cv[nout][0] = A[0] + (B[0] - A[0]) * t;
                            cv[nout][1] = A[1] + (B[1] - A[1]) * t;
                            cv[nout][2] = A[2] + (B[2] - A[2]) * t;
                            cv[nout][3] = R_NEAR;
                            nout++;
                        }
                    }
                    if (nout >= 3) {
                        pvr_vertex_t cb[3];
                        for (int k = 1; k + 1 < nout; k++) {
                            pvr_prim(&hdr_op, sizeof(pvr_poly_hdr_t));
                            for (int j = 0; j < 3; j++) {
                                const float *C = cv[j == 0 ? 0 : (j == 1 ? k : k + 1)];
                                emit_vert(&cb[j], C[0], C[1], C[2], C[3], argb);
                                cb[j].flags = (j == 2) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
                            }
                            pvr_prim(cb, sizeof(cb));
                        }
                        node_faces += nout - 2;
                        continue;
                    }
                    continue;
                }
            }

            /* header POR strip (spec TA) + strip de la cara */
            pvr_prim(&hdr_op, sizeof(pvr_poly_hdr_t));
            pvr_vertex_t batch[4];
            vt.flags = PVR_CMD_VERTEX;
            emit_vert(&vt, s_clip[i0][0], s_clip[i0][1], s_clip[i0][2], s_clip[i0][3], argb);
            batch[0] = vt;
            emit_vert(&vt, s_clip[i1][0], s_clip[i1][1], s_clip[i1][2], s_clip[i1][3], argb);
            batch[1] = vt;
            emit_vert(&vt, s_clip[i2][0], s_clip[i2][1], s_clip[i2][2], s_clip[i2][3], argb);
            batch[2] = vt;
            batch[2].flags = PVR_CMD_VERTEX_EOL;   /* EOL despues de copiar (el flags de vt es VERTEX) */
            if (f->n == 4) {
                /* OJO: emitir el 4o vertice AQUI (batch[3]); el Z-reorder
                   de abajo lo mueve a la 3a posicion de la strip */
                vt.flags = PVR_CMD_VERTEX_EOL;
                emit_vert(&vt, s_clip[i3][0], s_clip[i3][1], s_clip[i3][2], s_clip[i3][3], argb);
                batch[3] = vt;
                /* reordenar a Z para que la strip de 4 cubra el quad
                   (diagonal v1-v2); cyclic deja una cuña sin dibujar */
                pvr_vertex_t z[4];
                z[0] = batch[0]; z[1] = batch[1]; z[2] = batch[3]; z[3] = batch[2];
                z[3].flags = PVR_CMD_VERTEX_EOL;
                z[2].flags = PVR_CMD_VERTEX;
                pvr_prim(z, sizeof(z));
            } else {
                pvr_prim(batch, sizeof(pvr_vertex_t) * 3);
            }
        }
        s_faces += node_faces;
    }
    return s_faces;
}

/* Contorno tipo toon: para cada cara TRASERA se dibuja un tri quad
   expandido hacia la camara. Solo las siluetas sobreviven al z-test. */
int r_draw_outline(Node *nodes, Part *parts, int nparts, float scale, uint32_t rgb) {
    if (scale <= 0.0f) return 0;
    pvr_prim(&hdr_line, sizeof(hdr_line));
    uint32_t argb = 0xff000000u | (rgb & 0xffffffu);
    int drawn = 0;

    for (int pi = 0; pi < nparts; pi++) {
        Part *pt = &parts[pi];
        Mesh *m = pt->mesh;
        if (!m || m->nf < 1) continue;
        if (!scratch_ensure(m->nv)) continue;

        Mat4 world, mvp;
        mat4_mul(&world, &nodes[pt->node].world, &pt->local);
        mat4_mul(&mvp, &s_vp, &world);
        V3 cen = v3(world.m[3], world.m[7], world.m[11]);

        for (int i = 0; i < m->nv; i++) {
            MVert *mv = &m->v[i];
            float ww;
            mat4_point(&world, mv->x, mv->y, mv->z,
                       &s_wpos[i][0], &s_wpos[i][1], &s_wpos[i][2], &ww);
            mat4_point(&mvp, mv->x, mv->y, mv->z,
                       &s_clip[i][0], &s_clip[i][1], &s_clip[i][2], &s_clip[i][3]);
        }

        for (int fi = 0; fi < m->nf; fi++) {
            MFace *f = &m->f[fi];
            if (s_clip[f->i0][3] < 0.05f || s_clip[f->i1][3] < 0.05f ||
                s_clip[f->i2][3] < 0.05f) continue;

            V3 a = v3_sub(v3(s_wpos[f->i1][0], s_wpos[f->i1][1], s_wpos[f->i1][2]),
                          v3(s_wpos[f->i0][0], s_wpos[f->i0][1], s_wpos[f->i0][2]));
            V3 b = v3_sub(v3(s_wpos[f->i2][0], s_wpos[f->i2][1], s_wpos[f->i2][2]),
                          v3(s_wpos[f->i0][0], s_wpos[f->i0][1], s_wpos[f->i0][2]));
            V3 n = v3_cross(a, b);
            /* solo caras traseras = silueta */
            if (v3_dot(n, v3_sub(s_eye, v3(s_wpos[f->i0][0], s_wpos[f->i0][1],
                                           s_wpos[f->i0][2]))) > 0.0f) continue;

            pvr_vertex_t batch[4];
            for (int k = 0; k < 3; k++) {
                int ix = k == 0 ? f->i0 : (k == 1 ? f->i1 : f->i2);
                V3 w = v3(s_wpos[ix][0], s_wpos[ix][1], s_wpos[ix][2]);
                V3 d = v3_sub(w, cen);
                float len = v3_len(d);
                if (len < 1e-5f) d = v3_norm(n); else d = v3_scale(d, scale / len);
                V3 e = v3_add(w, d);
                float cx, cy, cz, cw;
                mat4_point(&mvp, e.x, e.y, e.z, &cx, &cy, &cz, &cw);
                if (cw < 0.05f) { cx = -1000; cw = 1; cy = cz = 0; }
                float invw = 1.0f / cw;
                float sx = r_vw * 0.5f + cx * invw * r_vw * 0.5f;
                float sy = r_vh * 0.5f - cy * invw * r_vh * 0.5f;
                if (sx < -60.0f || sx > r_vw + 60.0f || sy < -60.0f || sy > r_vh + 60.0f) {
                    cx = -1000; invw = 1; sx = -1000; sy = -1000;
                }
                float z = PVR_ZK * invw;
                batch[k].flags = PVR_CMD_VERTEX;
                batch[k].x = sx; batch[k].y = sy;
                batch[k].z = z < 0.01f ? 0.01f : (z > 500.0f ? 500.0f : z);
                batch[k].u = 0.0f; batch[k].v = 0.0f;
                batch[k].argb = argb; batch[k].oargb = 0;
            }
            batch[2].flags = PVR_CMD_VERTEX_EOL;
            pvr_prim(batch, sizeof(pvr_vertex_t) * 3);
            drawn++;
        }
    }
    return drawn;
}

void r_draw_shadow(Node *nodes, int node, float half, uint8_t alpha) {
    pvr_vertex_t vt;
    Node *nd = &nodes[node];
    float cx = nd->world.m[3], cy = nd->world.m[7], cz = nd->world.m[11];
    if (r_dyn_shadow) {   /* BUILD 98 (PC): desplazamiento de sol + culling */
        float ddx = cx - s_eye.x, ddz = cz - s_eye.z;
        if (ddx * ddx + ddz * ddz > 180.0f * 180.0f) return;
        float hgt = 0.55f + (cy > 0.05f ? cy * 0.5f : 0.0f);
        cx += r_sun_x * hgt; cz += r_sun_z * hgt;
    }
    float y = cy + 0.012f;
    uint32_t argb = ((uint32_t)alpha << 24);
    float px[4] = { cx - half, cx + half, cx + half, cx - half };
    float pz[4] = { cz - half, cz - half, cz + half, cz + half };

    pvr_vertex_t batch[4];
        for (int i = 0; i < 4; i++) {
            int zo = i == 2 ? 3 : (i == 3 ? 2 : i);   /* orden Z (diagonal v1-v2) */
            float ox, oy, oz, ow;
            mat4_point(&s_vp, px[zo], y, pz[zo], &ox, &oy, &oz, &ow);
            if (ow < 0.05f) return;
            float invw = 1.0f / ow;
            vt.flags = (i == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
            vt.x = r_vw * 0.5f + ox * invw * r_vw * 0.5f;
            vt.y = r_vh * 0.5f - oy * invw * r_vh * 0.5f;
            float z = PVR_ZK * invw * 1.02f + 0.02f;
            vt.z = z < 0.01f ? 0.01f : z;
            vt.u = 0.0f; vt.v = 0.0f;
            vt.argb = argb;
            vt.oargb = 0;
            batch[i] = vt;
        }
    pvr_prim(&hdr_tr, sizeof(hdr_tr));   /* header por tira (regla de las BUILD 17/19): no depender del header anterior */
    pvr_prim(batch, sizeof(batch));
}

/* BUILD 98 (PC): mancha de sombra dinamica en un punto del suelo.
   Sin r_dyn_shadow no hace nada (DC/Android ni la llaman rendir). */
void r_draw_blob(float x, float y, float z, float half, uint8_t alpha) {
    if (!r_dyn_shadow || !alpha) return;
    float ox = x + r_sun_x * 0.45f, oz = z + r_sun_z * 0.45f;
    float ddx = ox - s_eye.x, ddz = oz - s_eye.z;
    if (ddx * ddx + ddz * ddz > 180.0f * 180.0f) return;   /* culling propio */
    float px[4] = { ox - half, ox + half, ox + half, ox - half };
    float pz[4] = { oz - half, oz - half, oz + half, oz + half };
    pvr_vertex_t batch[4], vt;
    for (int i = 0; i < 4; i++) {
        int zo = i == 2 ? 3 : (i == 3 ? 2 : i);   /* orden Z */
        float cx2, cy2, cz2, cw;
        mat4_point(&s_vp, px[zo], y, pz[zo], &cx2, &cy2, &cz2, &cw);
        if (cw < 0.05f) return;
        float invw = 1.0f / cw;
        vt.flags = (i == 3) ? PVR_CMD_VERTEX_EOL : PVR_CMD_VERTEX;
        vt.x = r_vw * 0.5f + cx2 * invw * r_vw * 0.5f;
        vt.y = r_vh * 0.5f - cy2 * invw * r_vh * 0.5f;
        float zz = PVR_ZK * invw * 1.02f + 0.02f;
        vt.z = zz < 0.01f ? 0.01f : zz;
        vt.u = 0.0f; vt.v = 0.0f;
        vt.argb = (uint32_t)alpha << 24;
        vt.oargb = 0;
        batch[i] = vt;
    }
    pvr_prim(&hdr_tr, sizeof(hdr_tr));
    pvr_prim(batch, sizeof(batch));
}
