/* Carreras de Karts (BUILD 79).
   Circuito de pruebas: elipse de pavimento sobre fondo celeste, sin
   decoracion. 7 autos abiertos rojos construidos con primitivas
   (cajas/tubos/esferas) en espacio local: frente +Z, derecha +X.
   Fisica arcade: aceleracion A, freno/marcha atras B, R = salto y
   derrape (soltar con nivel 1/2/3 = impulso amarillo/verde/rojo;
   pasarse del 3 = trompo hasta parar). L = accion sin objeto
   (la maneja main.c: empujon lateral / salto fuerte L+ARR). */
#include "kart.h"
extern float r_sun_x, r_sun_z;   /* render.c (BUILD 98) */
extern int r_dyn_shadow;
#include "mesh.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

const char *KART_NAMES[KART_CAR_COUNT] = {
    "FORMULA", "SUPER", "SEDAN", "BUGGY", "HOVER", "MUSCLE", "MONSTER 4x4"
};
const char *KART_FLAVOR[KART_CAR_COUNT] = {
    "Ala y casco bajos", "Cu\361a filosa",
    "Cuatro faros y baul", "Puro tubo expuesto",
    "Falda y ventilador", "Motor afuera",
    "Ruedas gigantes"
};

/* ===== colores, estilos y piezas (BUILD 86) ===== */
const char *KART_COLOR_NAMES[KART_COLOR_COUNT] = {
    "ROJO", "AZUL", "AMARILLO", "VERDE", "ROSA", "NARANJA",
    "PURPURA", "NEGRO", "BLANCO", "GRIS", "MARRON", "CELESTE",
    "CIAN", "GRIS OSC", "FUCSIA"
};
static const uint32_t KART_COLOR_RGB[KART_COLOR_COUNT] = {
    0xd81f26u, 0x2456d8u, 0xffc400u, 0x1faa45u, 0xff6fa5u,
    0xff7a1au, 0x8a3ffcu, 0x23232bu, 0xf2f2eeu, 0x9aa2adu,
    0x8a5a34u, 0x6fc3ffu, 0x12c8d8u, 0x4a4f5cu, 0xe0127au
};
const char *KART_STYLE_NAMES[KART_STYLE_COUNT] = {
    "LISO", "LLAMAS", "PUNTOS", "RAYAS", "SALPICADURA"
};
const char *KART_STYLE_FLAVOR[KART_STYLE_COUNT] = {
    "Sin dibujos", "Llamas laterales", "Puntos con onda",
    "Bandas parejas", "Diagonal marcada"
};
const char *KART_PART_NAMES[KART_PART_COUNT] = {
    "ALERON GT", "ALA RALLY", "COLA DE PATO", "LABIO TRAS.",
    "TOMA DE AIRE", "VENTILACIONES", "FALDONES", "ESCAPE DOBLE",
    "ESCAPE VERT.", "TANQUES LAT."
};
const char *KART_PART_FLAVOR[KART_PART_COUNT] = {
    "Ala grande trasera", "Ala alta de rally", "Cola de pato",
    "Labio sutil trasero", "Toma sobre el capo", "Rejillas del capo",
    "Faldones laterales", "Escape doble", "Chimenea vertical",
    "Tanques cromados"
};
uint32_t kart_color_rgb(int color) {
    if (color < 0 || color >= KART_COLOR_COUNT) color = 0;
    return KART_COLOR_RGB[color];
}
static uint32_t shade_rgb(uint32_t c, float f) {
    int r = (int)(((c >> 16) & 0xff) * f), g = (int)(((c >> 8) & 0xff) * f),
        b = (int)((c & 0xff) * f);
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    if (r < 0) r = 0; if (g < 0) g = 0; if (b < 0) b = 0;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

/* paleta: carrocerias ROJAS (pedido), detalles neutros */
/* el cuerpo se construye con la paleta vigente: la fabrica de
   variantes (BUILD 86) la cambia segun el color elegido; los
   assets base usan la clasica roja */
static uint32_t P_BODY = 0xd81f26u, P_BODY_D = 0x9c1219u, P_BODY_L = 0xe8302fu;
#define KC_RED   P_BODY
#define KC_REDD  P_BODY_D
#define KC_RED2  P_BODY_L
static void set_palette(int color) {
    if (color <= 0) {
        P_BODY = 0xd81f26u; P_BODY_D = 0x9c1219u; P_BODY_L = 0xe8302fu;
    } else {
        uint32_t c = kart_color_rgb(color);
        P_BODY = c; P_BODY_D = shade_rgb(c, 0.62f); P_BODY_L = shade_rgb(c, 1.16f);
    }
}
#define KC_BLACK 0x1d1d24u
#define KC_DARK  0x2b2b33u
#define KC_GREY  0x9aa2adu
#define KC_TEAL  0x63d8e8u
#define KC_WHITE 0xf5f5f0u
#define KC_LAMP  0xffe9a8u
#define KC_TAIL  0xff4a2au
#define KC_INT   0x241a2eu

static KartAsset assets[KART_CAR_COUNT];
static int assets_built = 0;

/* ---------------- construccion de autos ---------------- */

static void kpart(KartAsset *a, Mesh *m, int node, V3 pos, V3 rot, V3 scl) {
    if (a->nparts >= KART_MAX_PARTS || a->npool >= KART_MAX_POOL) {
        mesh_free(m);
        return;
    }
    a->pool[a->npool++] = m;
    Part *p = &a->parts[a->nparts++];
    p->mesh = m;
    p->node = node;
    p->tint = 0xffffffu;
    mat4_compose(&p->local, pos, rot, scl);
}

static void kbox(KartAsset *a, int node, float x, float y, float z,
                 float w, float h, float d, uint32_t rgb,
                 float rx, float ry, float rz) {
    Mesh *m = mesh_new();
    mesh_box(m, w, h, d, rgb);
    kpart(a, m, node, v3(x, y, z), v3(rx, ry, rz), v3(1, 1, 1));
}
#define RB(a, x, y, z, w, h, d, c) kbox(a, KART_N_ROOT, x, y, z, w, h, d, c, 0, 0, 0)
#define RXB(a, x, y, z, w, h, d, c, rx) kbox(a, KART_N_ROOT, x, y, z, w, h, d, c, rx, 0, 0)

static void ktube(KartAsset *a, int node, float x0, float y0, float z0,
                  float x1, float y1, float z1, float rb, float rt,
                  uint32_t rgb) {
    Mesh *m = mesh_new();
    float p0[3] = { x0, y0, z0 }, p1[3] = { x1, y1, z1 };
    mesh_seg_tube(m, p0, p1, rb, rt, 10, rgb);
    kpart(a, m, node, v3(0, 0, 0), v3(0, 0, 0), v3(1, 1, 1));
}
#define TUBE(a, x0, y0, z0, x1, y1, z1, r0, r1, c) \
    ktube(a, KART_N_ROOT, x0, y0, z0, x1, y1, z1, r0, r1, c)

static void ksph(KartAsset *a, int node, float x, float y, float z,
                 float rad, uint32_t rgb, float sx, float sy, float sz) {
    Mesh *m = mesh_new();
    mesh_uv_sphere(m, rad, 7, 5, rgb);
    kpart(a, m, node, v3(x, y, z), v3(0, 0, 0), v3(sx, sy, sz));
}

static void add_wheel(KartAsset *a, int steer_node, int spin_node,
                      float x, float z, float r, float w) {
    ktube(a, spin_node, -w * 0.5f, 0, 0, w * 0.5f, 0, 0, r, r, KC_BLACK);
    ktube(a, spin_node, -w * 0.5f - 0.02f, 0, 0, w * 0.5f + 0.02f, 0, 0,
          r * 0.52f, r * 0.52f, KC_GREY);
    ktube(a, spin_node, -w * 0.5f - 0.04f, 0, 0, w * 0.5f + 0.04f, 0, 0,
          r * 0.20f, r * 0.20f, KC_DARK);
    /* rayos finos contenidos en el rin: el giro se nota de lado
       sin que se vean como moños desde atras/adelante */
    kbox(a, spin_node, 0, 0, 0, w * 0.70f, r * 1.02f, r * 0.16f, KC_GREY, 0, 0, 0);
    kbox(a, spin_node, 0, 0, 0, w * 0.70f, r * 0.16f, r * 1.02f, KC_GREY, 0, 0, 0);
    (void)steer_node; (void)x; (void)z;
}

static void add_wheels(KartAsset *a) {
    if (!a->has_wheels) return;
    add_wheel(a, KART_N_FLST, KART_N_FLSP, -a->wheel_x, a->wheel_fz, a->wheel_rf, 0.30f);
    add_wheel(a, KART_N_FRST, KART_N_FRSP,  a->wheel_x, a->wheel_fz, a->wheel_rf, 0.30f);
    add_wheel(a, KART_N_RLSP, KART_N_RLSP, -a->wheel_x, a->wheel_rz, a->wheel_rr, 0.38f);
    add_wheel(a, KART_N_RRSP, KART_N_RRSP,  a->wheel_x, a->wheel_rz, a->wheel_rr, 0.38f);
}

/* cockpit abierto: piso oscuro, laterales, tablero, parabrisas bajo
   (sin techo) y el volante que el piloto agarra con las manos */
static void cockpit(KartAsset *a, float iw, float dash_y, float win_h) {
    float fy = a->floor_y, sz = a->seat_z;
    RB(a, 0, fy + 0.04f, sz + 0.08f, iw, 0.12f, a->len * 0.34f, KC_INT);
    RB(a, -iw * 0.5f - 0.08f, fy + 0.16f, sz, 0.16f, 0.28f, a->len * 0.36f, KC_REDD);
    RB(a,  iw * 0.5f + 0.08f, fy + 0.16f, sz, 0.16f, 0.28f, a->len * 0.36f, KC_REDD);
    RXB(a, 0, fy + 0.24f, sz - a->len * 0.18f, iw, 0.44f, 0.16f, KC_REDD, -0.22f);
    RB(a, 0, dash_y, sz + a->len * 0.20f, iw, 0.20f, 0.24f, KC_BLACK);
    RXB(a, 0, dash_y + win_h * 0.5f + 0.06f, sz + a->len * 0.23f,
        iw * 0.92f, win_h, 0.045f, KC_TEAL, -0.38f);
    /* columna + volante (nodo KART_N_WHEEL en steer_pos) */
    TUBE(a, 0, dash_y + 0.05f, sz + a->len * 0.18f,
         a->steer_pos[0], a->steer_pos[1], a->steer_pos[2], 0.045f, 0.045f, KC_DARK);
    for (int j = 0; j < 8; j++) {
        float ang = (float)j * (float)M_PI * 0.25f;
        kbox(a, KART_N_WHEEL, cosf(ang) * 0.205f, sinf(ang) * 0.205f, 0,
             0.10f, 0.10f, 0.05f, KC_BLACK, 0, 0, ang);
    }
    kbox(a, KART_N_WHEEL, 0, 0, 0, 0.38f, 0.05f, 0.035f, KC_DARK, 0, 0, 0);
    kbox(a, KART_N_WHEEL, 0, 0, 0, 0.05f, 0.38f, 0.035f, KC_DARK, 0, 0, 0);
    ksph(a, KART_N_WHEEL, 0, 0, 0, 0.07f, KC_GREY, 1, 1, 1);
}

static void spoiler(KartAsset *a, float y, float z, float w) {
    RXB(a, 0, y, z, w, 0.07f, 0.38f, KC_RED, 0.18f);
    RB(a, -w * 0.5f, y - 0.06f, z, 0.06f, 0.30f, 0.44f, KC_BLACK);
    RB(a,  w * 0.5f, y - 0.06f, z, 0.06f, 0.30f, 0.44f, KC_BLACK);
    RB(a, -w * 0.25f, y - 0.28f, z + 0.05f, 0.08f, 0.48f, 0.08f, KC_DARK);
    RB(a,  w * 0.25f, y - 0.28f, z + 0.05f, 0.08f, 0.48f, 0.08f, KC_DARK);
}

static void lights_front(KartAsset *a, float y, float z, float x1, float x2) {
    ksph(a, KART_N_ROOT, -x1, y, z, 0.09f, KC_LAMP, 1, 1, 1);
    ksph(a, KART_N_ROOT,  x1, y, z, 0.09f, KC_LAMP, 1, 1, 1);
    if (x2 > x1) {
        ksph(a, KART_N_ROOT, -x2, y, z, 0.09f, KC_LAMP, 1, 1, 1);
        ksph(a, KART_N_ROOT,  x2, y, z, 0.09f, KC_LAMP, 1, 1, 1);
    }
}
static void lights_tail(KartAsset *a, float y, float z, float x) {
    RB(a, -x, y, z, 0.34f, 0.12f, 0.06f, KC_TAIL);
    RB(a,  x, y, z, 0.34f, 0.12f, 0.06f, KC_TAIL);
}

static int formula_no_wing = 0;   /* BUILD 89: aleron opcional lo reemplaza */

/* --- 0: FORMULA (F1 de la imagen) --- */
static void build_formula(KartAsset *a) {
    a->len = 3.9f; a->wid = 1.7f; a->has_wheels = 1; a->floor_y = 0.50f;
    a->topsp = 17.5f; a->accel_f = 0.92f;
    a->wheel_fz = 1.15f; a->wheel_rz = -1.25f; a->wheel_x = 0.80f;
    a->wheel_rf = 0.34f; a->wheel_rr = 0.42f; a->seat_z = -0.35f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 0.95f; a->steer_pos[2] = 0.22f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.50f; a->flame_pos[2] = -2.02f;
    RB(a, 0, 0.48f, -0.20f, 1.05f, 0.34f, 2.2f, KC_RED);            /* monocasco */
    RXB(a, 0, 0.40f, 1.02f, 0.34f, 0.16f, 1.55f, KC_RED, 0.10f);    /* nariz */
    RB(a, 0, 0.30f, 1.78f, 0.52f, 0.14f, 0.45f, KC_RED2);           /* punta */
    RB(a, 0, 0.16f, 1.95f, 1.55f, 0.07f, 0.38f, KC_BLACK);          /* ala delantera */
    RB(a, -0.72f, 0.20f, 1.95f, 0.10f, 0.18f, 0.38f, KC_RED);
    RB(a,  0.72f, 0.20f, 1.95f, 0.10f, 0.18f, 0.38f, KC_RED);
    RB(a, -0.62f, 0.42f, -0.35f, 0.42f, 0.30f, 1.20f, KC_RED);      /* pontones */
    RB(a,  0.62f, 0.42f, -0.35f, 0.42f, 0.30f, 1.20f, KC_RED);
    RB(a, 0, 0.66f, -0.90f, 0.45f, 0.28f, 1.10f, KC_RED2);          /* cubierta motor */
    RB(a, 0, 0.86f, -1.10f, 0.05f, 0.34f, 1.30f, KC_REDD);          /* aleta tiburon */
    RB(a, 0, 0.98f, -0.52f, 0.30f, 0.24f, 0.50f, KC_RED);           /* airbox detras */
    RB(a, -0.48f, 0.92f, 0.05f, 0.16f, 0.10f, 0.06f, KC_BLACK);     /* espejos */
    RB(a,  0.48f, 0.92f, 0.05f, 0.16f, 0.10f, 0.06f, KC_BLACK);
    /* suspension: brazos que unen las ruedas con el monocasco
       (BUILD 89: sin ellos las ruedas delanteras flotan) */
    for (int sd = -1; sd <= 1; sd += 2) {
        RB(a, sd * 0.48f, 0.42f, 1.15f, 0.60f, 0.05f, 0.07f, KC_DARK);
        RB(a, sd * 0.48f, 0.27f, 1.15f, 0.60f, 0.05f, 0.07f, KC_DARK);
        RB(a, sd * 0.68f, 0.42f, -1.25f, 0.34f, 0.06f, 0.09f, KC_DARK);
        RB(a, sd * 0.30f, 0.36f, 1.62f, 0.20f, 0.05f, 0.06f, KC_DARK);
    }
    if (!formula_no_wing)
        spoiler(a, 1.12f, -1.85f, 1.70f);                           /* ala trasera */
    RB(a, 0, 0.30f, -1.95f, 1.10f, 0.22f, 0.18f, KC_BLACK);         /* difusor */
    cockpit(a, 0.75f, 0.72f, 0.22f);
    add_wheels(a);
}

/* --- 1: SUPER (deportivo bajo de la imagen) --- */
static void build_super(KartAsset *a) {
    a->len = 3.6f; a->wid = 1.85f; a->has_wheels = 1; a->floor_y = 0.50f;
    a->topsp = 17.0f; a->accel_f = 1.00f;
    a->wheel_fz = 1.05f; a->wheel_rz = -1.15f; a->wheel_x = 0.84f;
    a->wheel_rf = 0.36f; a->wheel_rr = 0.38f; a->seat_z = -0.15f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 0.98f; a->steer_pos[2] = 0.42f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.52f; a->flame_pos[2] = -1.88f;
    RB(a, 0, 0.48f, -0.25f, 1.80f, 0.42f, 1.90f, KC_RED);
    RXB(a, 0, 0.38f, 1.15f, 1.72f, 0.24f, 1.15f, KC_RED, 0.18f);    /* cuña */
    RXB(a, 0, 0.62f, -1.28f, 1.70f, 0.20f, 1.00f, KC_RED2, -0.16f); /* tapa motor */
    RB(a, -0.80f, 0.55f, -0.20f, 0.24f, 0.30f, 0.85f, KC_BLACK);    /* tomas laterales */
    RB(a,  0.80f, 0.55f, -0.20f, 0.24f, 0.30f, 0.85f, KC_BLACK);
    RB(a, 0, 0.80f, -1.76f, 1.78f, 0.08f, 0.30f, KC_BLACK);         /* spoiler bajo */
    RB(a, 0, 0.26f, -1.82f, 1.50f, 0.26f, 0.28f, KC_BLACK);         /* difusor */
    RB(a, -0.52f, 0.50f, 1.70f, 0.46f, 0.09f, 0.06f, KC_LAMP);
    RB(a,  0.52f, 0.50f, 1.70f, 0.46f, 0.09f, 0.06f, KC_LAMP);
    lights_tail(a, 0.58f, -1.80f, 0.55f);
    cockpit(a, 1.05f, 0.74f, 0.34f);
    add_wheels(a);
}

/* --- 2: SEDAN (el de 4 faros de la imagen) --- */
static void build_sedan(KartAsset *a) {
    a->len = 3.85f; a->wid = 1.72f; a->has_wheels = 1; a->floor_y = 0.52f;
    a->topsp = 16.2f; a->accel_f = 0.97f;
    a->wheel_fz = 1.15f; a->wheel_rz = -1.20f; a->wheel_x = 0.78f;
    a->wheel_rf = 0.37f; a->wheel_rr = 0.37f; a->seat_z = -0.05f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 0.98f; a->steer_pos[2] = 0.52f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.50f; a->flame_pos[2] = -1.98f;
    RB(a, 0, 0.48f, 0, 1.65f, 0.44f, 3.70f, KC_RED);
    RB(a, 0, 0.73f, 1.18f, 1.55f, 0.18f, 1.25f, KC_RED2);           /* capot */
    RB(a, 0, 0.71f, -1.38f, 1.55f, 0.16f, 0.95f, KC_RED2);          /* baul */
    RB(a, 0, 0.34f, 1.92f, 1.72f, 0.18f, 0.16f, KC_BLACK);          /* paragolpes */
    RB(a, 0, 0.34f, -1.92f, 1.72f, 0.18f, 0.16f, KC_BLACK);
    RB(a, 0, 0.54f, 1.90f, 1.05f, 0.22f, 0.07f, KC_DARK);           /* parrilla */
    lights_front(a, 0.58f, 1.94f, 0.30f, 0.58f);
    lights_tail(a, 0.56f, -1.94f, 0.55f);
    RB(a, -0.80f, 0.60f, -1.55f, 0.10f, 0.34f, 0.10f, KC_DARK);     /* patas spoiler */
    RB(a,  0.80f, 0.60f, -1.55f, 0.10f, 0.34f, 0.10f, KC_DARK);
    RB(a, 0, 0.82f, -1.70f, 1.66f, 0.07f, 0.32f, KC_BLACK);
    cockpit(a, 1.10f, 0.78f, 0.40f);
    add_wheels(a);
}

/* --- 3: BUGGY (el de la imagen a la derecha) --- */
static void build_buggy(KartAsset *a) {
    a->len = 3.3f; a->wid = 1.8f; a->has_wheels = 1; a->floor_y = 0.48f;
    a->topsp = 15.8f; a->accel_f = 1.08f;
    a->wheel_fz = 0.95f; a->wheel_rz = -1.05f; a->wheel_x = 0.88f;
    a->wheel_rf = 0.34f; a->wheel_rr = 0.50f; a->seat_z = -0.25f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 0.95f; a->steer_pos[2] = 0.32f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.58f; a->flame_pos[2] = -1.72f;
    RB(a, 0, 0.42f, -0.10f, 1.25f, 0.30f, 2.20f, KC_RED);           /* tina */
    RXB(a, 0, 0.46f, 1.15f, 1.30f, 0.22f, 1.00f, KC_RED, 0.34f);    /* trompa en cuña */
    TUBE(a, -0.55f, 0.46f, 1.58f, 0.55f, 0.46f, 1.58f, 0.05f, 0.05f, KC_GREY);
    TUBE(a, -0.66f, 0.62f, 0.95f, -0.66f, 0.62f, -1.15f, 0.045f, 0.045f, KC_GREY);
    TUBE(a,  0.66f, 0.62f, 0.95f,  0.66f, 0.62f, -1.15f, 0.045f, 0.045f, KC_GREY);
    RB(a, 0, 0.58f, -1.28f, 0.92f, 0.46f, 0.72f, KC_DARK);          /* motor atras */
    RB(a, 0, 0.84f, -1.28f, 0.60f, 0.14f, 0.50f, KC_GREY);
    TUBE(a, 0.30f, 0.66f, -1.50f, 0.48f, 0.92f, -1.78f, 0.06f, 0.05f, KC_GREY);
    TUBE(a, -0.30f, 0.66f, -1.50f, -0.48f, 0.92f, -1.78f, 0.06f, 0.05f, KC_GREY);
    spoiler(a, 1.16f, -1.72f, 1.80f);
    lights_front(a, 0.62f, 1.52f, 0.38f, 0.0f);
    cockpit(a, 0.95f, 0.70f, 0.26f);
    /* ruedas traseras anchas de buggy */
    add_wheel(a, KART_N_RLSP, KART_N_RLSP, -a->wheel_x, a->wheel_rz, a->wheel_rr, 0.46f);
    add_wheel(a, KART_N_RRSP, KART_N_RRSP,  a->wheel_x, a->wheel_rz, a->wheel_rr, 0.46f);
    add_wheel(a, KART_N_FLST, KART_N_FLSP, -a->wheel_x, a->wheel_fz, a->wheel_rf, 0.30f);
    add_wheel(a, KART_N_FRST, KART_N_FRSP,  a->wheel_x, a->wheel_fz, a->wheel_rf, 0.30f);
}

/* --- 4: HOVER (aerodeslizador de la imagen) --- */
static void build_hover(KartAsset *a) {
    a->len = 3.5f; a->wid = 1.95f; a->has_wheels = 0; a->floor_y = 0.64f;
    a->topsp = 16.5f; a->accel_f = 1.00f;
    a->wheel_fz = 1.0f; a->wheel_rz = -1.1f; a->wheel_x = 0.9f;
    a->wheel_rf = 0.36f; a->wheel_rr = 0.36f; a->seat_z = -0.10f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 1.02f; a->steer_pos[2] = 0.48f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.90f; a->flame_pos[2] = -1.86f;
    ksph(a, KART_N_ROOT, 0, 0.34f, 0, 0.98f, KC_BLACK, 1.0f, 0.30f, 1.52f); /* falda */
    RB(a, 0, 0.58f, -0.10f, 1.62f, 0.40f, 2.70f, KC_RED);           /* casco */
    /* dos rectangulos laterales que conectan proa, tomas y abanico */
    RB(a, -0.86f, 0.52f, -0.10f, 0.10f, 0.34f, 3.00f, KC_DARK);
    RB(a,  0.86f, 0.52f, -0.10f, 0.10f, 0.34f, 3.00f, KC_DARK);
    RXB(a, 0, 0.62f, 1.35f, 1.35f, 0.22f, 0.90f, KC_RED2, 0.25f);   /* proa */
    RB(a, -0.74f, 0.74f, -0.60f, 0.30f, 0.32f, 0.90f, KC_BLACK);    /* tomas */
    RB(a,  0.74f, 0.74f, -0.60f, 0.30f, 0.32f, 0.90f, KC_BLACK);
    /* ventilador trasero: aro de cajitas unidas por un anillo continuo
       y aspas+bocina en el nodo RLSP (giran con la velocidad) */
    for (int j = 0; j < 10; j++) {
        float ang = (float)j * (float)M_PI * 0.2f;
        kbox(a, KART_N_ROOT, cosf(ang) * 0.55f, 1.04f + sinf(ang) * 0.55f, -1.68f,
             0.16f, 0.16f, 0.10f, KC_BLACK, 0, 0, ang);
        float ang2 = (float)(j + 1) * (float)M_PI * 0.2f;
        ktube(a, KART_N_ROOT,
              cosf(ang) * 0.55f, 1.04f + sinf(ang) * 0.55f, -1.70f,
              cosf(ang2) * 0.55f, 1.04f + sinf(ang2) * 0.55f, -1.70f,
              0.055f, 0.055f, KC_DARK);
    }
    kbox(a, KART_N_RLSP, 0, 0, 0, 1.00f, 0.13f, 0.05f, KC_GREY, 0, 0, 0.4f);
    kbox(a, KART_N_RLSP, 0, 0, 0, 1.00f, 0.13f, 0.05f, KC_GREY, 0, 0, 0.4f + 1.5708f);
    ksph(a, KART_N_RLSP, 0, 0, 0, 0.14f, KC_RED, 1, 1, 1);
    TUBE(a, -0.50f, 0.66f, -1.60f, -0.30f, 0.95f, -1.68f, 0.04f, 0.04f, KC_DARK);
    TUBE(a,  0.50f, 0.66f, -1.60f,  0.30f, 0.95f, -1.68f, 0.04f, 0.04f, KC_DARK);
    lights_front(a, 0.66f, 1.72f, 0.42f, 0.0f);
    cockpit(a, 1.10f, 0.80f, 0.38f);
}

/* --- 5: MUSCLE (motor afuera, abajo a la izquierda de la imagen) --- */
static void build_muscle(KartAsset *a) {
    a->len = 3.95f; a->wid = 1.85f; a->has_wheels = 1; a->floor_y = 0.52f;
    a->topsp = 17.2f; a->accel_f = 1.06f;
    a->wheel_fz = 1.20f; a->wheel_rz = -1.25f; a->wheel_x = 0.83f;
    a->wheel_rf = 0.37f; a->wheel_rr = 0.43f; a->seat_z = -0.15f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 0.98f; a->steer_pos[2] = 0.42f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 0.52f; a->flame_pos[2] = -2.02f;
    RB(a, 0, 0.50f, 0, 1.80f, 0.45f, 3.85f, KC_RED);
    RB(a, 0, 0.72f, 1.15f, 1.62f, 0.16f, 1.60f, KC_RED2);           /* capot largo */
    RB(a, 0, 0.735f, 1.20f, 0.34f, 0.03f, 1.30f, KC_WHITE);         /* franja */
    RB(a, -0.80f, 0.56f, -1.25f, 0.50f, 0.50f, 1.20f, KC_RED);      /* caderas */
    RB(a,  0.80f, 0.56f, -1.25f, 0.50f, 0.50f, 1.20f, KC_RED);
    /* blower: motor afuera del capot */
    RB(a, 0, 0.86f, 1.05f, 0.56f, 0.28f, 0.72f, KC_GREY);
    RB(a, 0, 1.04f, 1.12f, 0.64f, 0.13f, 0.52f, KC_DARK);
    RB(a, 0, 1.03f, 1.40f, 0.50f, 0.10f, 0.06f, KC_BLACK);
    TUBE(a, -0.16f, 1.08f, 0.92f, -0.16f, 1.20f, 0.92f, 0.045f, 0.045f, KC_GREY);
    TUBE(a,  0.16f, 1.08f, 0.92f,  0.16f, 1.20f, 0.92f, 0.045f, 0.045f, KC_GREY);
    RB(a, 0, 0.34f, 1.98f, 1.85f, 0.16f, 0.14f, KC_BLACK);
    RB(a, 0, 0.80f, -1.92f, 1.84f, 0.07f, 0.30f, KC_BLACK);         /* cola de pato */
    lights_front(a, 0.60f, 1.96f, 0.60f, 0.0f);
    lights_tail(a, 0.60f, -1.96f, 0.62f);
    cockpit(a, 1.05f, 0.76f, 0.34f);
    add_wheels(a);
}

/* --- 6: MONSTER (pickup con ruedas gigantes) --- */
static void build_monster(KartAsset *a) {
    a->len = 3.95f; a->wid = 1.8f; a->has_wheels = 1; a->floor_y = 0.98f;
    a->topsp = 15.0f; a->accel_f = 0.88f;
    a->wheel_fz = 1.25f; a->wheel_rz = -1.25f; a->wheel_x = 0.95f;
    a->wheel_rf = 0.62f; a->wheel_rr = 0.62f; a->seat_z = 0.70f;
    a->steer_pos[0] = 0; a->steer_pos[1] = 1.48f; a->steer_pos[2] = 1.25f;
    a->flame_pos[0] = 0; a->flame_pos[1] = 1.00f; a->flame_pos[2] = -2.04f;
    RB(a, 0, 1.02f, 0.75f, 1.65f, 0.55f, 1.50f, KC_RED);            /* cabina baja */
    RXB(a, 0, 1.20f, 1.52f, 1.60f, 0.34f, 0.95f, KC_RED2, 0.16f);   /* capot alto */
    RB(a, -0.82f, 0.62f, 1.25f, 0.16f, 1.10f, 0.16f, KC_DARK);      /* suspension */
    RB(a,  0.82f, 0.62f, 1.25f, 0.16f, 1.10f, 0.16f, KC_DARK);
    RB(a, -0.82f, 0.62f, -1.25f, 0.16f, 1.10f, 0.16f, KC_DARK);
    RB(a,  0.82f, 0.62f, -1.25f, 0.16f, 1.10f, 0.16f, KC_DARK);
    TUBE(a, -0.95f, 0.62f, 1.25f, 0.95f, 0.62f, 1.25f, 0.07f, 0.07f, KC_GREY);
    TUBE(a, -0.95f, 0.62f, -1.25f, 0.95f, 0.62f, -1.25f, 0.07f, 0.07f, KC_GREY);
    RB(a, 0, 0.98f, -1.10f, 1.65f, 0.20f, 1.60f, KC_RED);           /* piso de caja */
    RB(a, -0.80f, 1.22f, -1.10f, 0.14f, 0.52f, 1.60f, KC_RED2);     /* paredes caja */
    RB(a,  0.80f, 1.22f, -1.10f, 0.14f, 0.52f, 1.60f, KC_RED2);
    RB(a, 0, 1.22f, -1.92f, 1.65f, 0.52f, 0.14f, KC_RED);           /* porton */
    RB(a, -0.83f, 1.30f, 0.75f, 0.14f, 0.62f, 1.35f, KC_RED);       /* laterales cabina */
    RB(a,  0.83f, 1.30f, 0.75f, 0.14f, 0.62f, 1.35f, KC_RED);
    /* barra antivuelco en la caja (no sobre el piloto) */
    TUBE(a, -0.62f, 1.10f, -0.25f, -0.62f, 1.78f, -0.25f, 0.05f, 0.05f, KC_GREY);
    TUBE(a,  0.62f, 1.10f, -0.25f,  0.62f, 1.78f, -0.25f, 0.05f, 0.05f, KC_GREY);
    TUBE(a, -0.62f, 1.78f, -0.25f, 0.62f, 1.78f, -0.25f, 0.05f, 0.05f, KC_GREY);
    RB(a, 0, 0.92f, 2.02f, 1.70f, 0.20f, 0.16f, KC_BLACK);
    RB(a, 0, 1.10f, -1.10f, 1.48f, 0.06f, 1.48f, KC_DARK);          /* piso de caja */
    RB(a, -0.98f, 0.66f, 0.75f, 0.20f, 0.08f, 1.10f, KC_DARK);      /* estribos */
    RB(a,  0.98f, 0.66f, 0.75f, 0.20f, 0.08f, 1.10f, KC_DARK);
    TUBE(a, -0.72f, 1.00f, 0.12f, -0.72f, 1.82f, 0.12f, 0.05f, 0.05f, KC_GREY);
    TUBE(a,  0.72f, 1.00f, 0.12f,  0.72f, 1.82f, 0.12f, 0.05f, 0.05f, KC_GREY);
    RB(a, 0, 1.02f, 2.00f, 1.10f, 0.34f, 0.08f, KC_DARK);           /* parrilla */
    lights_front(a, 1.16f, 1.98f, 0.52f, 0.0f);
    lights_tail(a, 1.22f, -1.98f, 0.60f);
    cockpit(a, 1.15f, 1.30f, 0.55f);
    add_wheel(a, KART_N_FLST, KART_N_FLSP, -a->wheel_x, a->wheel_fz, a->wheel_rf, 0.50f);
    add_wheel(a, KART_N_FRST, KART_N_FRSP,  a->wheel_x, a->wheel_fz, a->wheel_rf, 0.50f);
    add_wheel(a, KART_N_RLSP, KART_N_RLSP, -a->wheel_x, a->wheel_rz, a->wheel_rr, 0.50f);
    add_wheel(a, KART_N_RRSP, KART_N_RRSP,  a->wheel_x, a->wheel_rz, a->wheel_rr, 0.50f);
}


/* ===== anclas de pintura/piezas por auto (BUILD 86) ===== */
typedef struct {
    float side_x, side_y, side_z0, side_z1;   /* costados (disenos) */
    float hood_y, hood_z, hood_w;             /* tapa/capot */
    float deck_y, deck_z, rear_z;             /* cola */
    float pscale;                             /* escala de piezas */
    float hood_rx;                            /* pendiente del capot */
} Anch;
static const Anch ANCH[KART_CAR_COUNT] = {
    { .83f, .42f, -0.95f,  0.25f, .52f, 1.35f, .34f, .80f, -0.90f, -1.98f, .80f, 0.0f },
    { .90f, .48f, -1.20f,  0.70f, .50f, 1.15f, 1.30f, .72f, -1.28f, -1.78f, 1.00f, 0.18f },
    { .825f, .48f, -1.85f, 1.85f, .82f, 1.18f, 1.30f, .79f, -1.38f, -1.95f, 1.00f, 0.0f },
    { .65f, .44f, -1.20f,  1.00f, .57f, 1.15f, .90f, .82f, -1.28f, -1.75f, .85f, 0.34f },
    { .88f, .58f, -1.45f,  1.35f, .73f, 1.30f, 1.10f, .78f, -1.30f, -1.52f, .95f, 0.25f },
    { .90f, .50f, -1.90f,  1.90f, .80f, 1.58f, 1.30f, .84f, -1.92f, -1.98f, 1.00f, 0.0f },
    { .90f, 1.28f, -1.90f, 1.40f, 1.37f, 1.52f, 1.30f, 1.48f, -1.85f, -1.95f, 1.00f, 0.16f },
};

#define LV_YEL  0xffc400u
#define LV_ORG  0xff6a00u
#define LV_WHT  0xf5f5f2u
#define LV_BLK  0x1d1d24u
#define LV_LIME 0x7ac70cu

/* disenos (BUILD 86): vinilos de cajitas finas sobre los costados,
   el capot y la tapa trasera; el color base es el elegido */
/* estilos del FORMULA (BUILD 90): pontones (x+-0.83, y0.27..0.57,
   z-0.95..0.25), monocasco (techo 0.65) y nariz angosta: todo pegado */
static void add_livery_formula(KartAsset *a, int style) {
    int sd;
    if (style == 3) {                       /* RAYAS */
        for (sd = -1; sd <= 1; sd += 2) {
            RB(a, sd * 0.845f, 0.50f, -0.35f, 0.05f, 0.15f, 1.15f, LV_WHT);
            RB(a, sd * 0.845f, 0.375f, -0.35f, 0.05f, 0.07f, 1.15f, LV_BLK);
            RXB(a, sd * 0.10f, 0.495f, 1.02f, 0.15f, 0.045f, 0.95f, LV_WHT, 0.10f);
            RB(a, sd * 0.24f, 0.815f, -0.90f, 0.17f, 0.045f, 0.80f, LV_WHT);
        }
    } else if (style == 2) {                /* PUNTOS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int r = 0; r < 2; r++)
                for (int ci = 0; ci < 5; ci++) {
                    float zz = -0.84f + ci * 0.15f;
                    float yy = 0.34f + r * 0.15f;
                    float sz = 0.16f - r * 0.02f;
                    uint32_t col = ((r + ci) % 3 == 0) ? LV_LIME : LV_BLK;
                    RB(a, sd * 0.845f, yy, zz, 0.05f, sz, sz, col);
                }
            RB(a, sd * 0.28f, 0.66f, 0.45f, 0.16f, 0.04f, 0.16f, LV_BLK);
            RB(a, sd * 0.28f, 0.66f, -0.25f, 0.16f, 0.04f, 0.16f, LV_LIME);
        }
    } else if (style == 1) {                /* LLAMAS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 5; k++) {
                float len = 0.88f - k * 0.12f;
                float yy = 0.32f + k * 0.05f;
                float zz = -0.30f + (k - 2) * 0.05f;
                uint32_t col = (k % 2) ? LV_ORG : LV_YEL;
                RXB(a, sd * 0.845f, yy, zz, 0.05f, 0.09f, len, col,
                    (k - 2) * 0.06f);
            }
        }
        RXB(a, 0, 0.475f, 1.25f, 0.24f, 0.04f, 0.85f, LV_ORG, 0.10f);
        RXB(a, 0, 0.485f, 1.32f, 0.17f, 0.04f, 0.62f, LV_YEL, 0.10f);
        RXB(a, 0, 0.495f, 1.38f, 0.11f, 0.04f, 0.42f, LV_ORG, 0.10f);
    } else if (style == 4) {                /* SALPICADURA */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 4; k++) {
                float zz = -0.60f + k * 0.20f;
                RXB(a, sd * 0.845f, 0.42f, zz, 0.05f, 0.13f, 0.60f,
                    (k % 2) ? LV_BLK : LV_YEL, 0.42f);
            }
        }
        kbox(a, KART_N_ROOT, -0.28f, 0.66f, 0.35f,
             0.15f, 0.04f, 0.95f, LV_YEL, 0, 0.5f, 0);
        kbox(a, KART_N_ROOT,  0.28f, 0.66f, 0.35f,
             0.15f, 0.04f, 0.95f, LV_BLK, 0, -0.5f, 0);
    }
}

/* estilos del SUPER (BUILD 91): cuerpo (x+-0.90, y0.27..0.69,
   z-1.20..0.70), cuna delantera inclinada y tapa de motor */
static void add_livery_super(KartAsset *a, int style) {
    int sd;
    if (style == 3) {                       /* RAYAS */
        for (sd = -1; sd <= 1; sd += 2) {
            RB(a, sd * 0.905f, 0.55f, -0.25f, 0.05f, 0.15f, 1.82f, LV_WHT);
            RB(a, sd * 0.905f, 0.40f, -0.25f, 0.05f, 0.07f, 1.82f, LV_BLK);
            RXB(a, sd * 0.24f, 0.525f, 1.15f, 0.17f, 0.045f, 1.00f, LV_WHT, 0.18f);
            RXB(a, sd * 0.24f, 0.755f, -1.28f, 0.17f, 0.045f, 0.85f, LV_WHT, -0.16f);
        }
    } else if (style == 2) {                /* PUNTOS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int r = 0; r < 2; r++)
                for (int ci = 0; ci < 5; ci++) {
                    float zz = -0.95f + ci * 0.24f;
                    float yy = 0.38f + r * 0.18f;
                    float sz = 0.17f - r * 0.02f;
                    uint32_t col = ((r + ci) % 3 == 0) ? LV_LIME : LV_BLK;
                    RB(a, sd * 0.905f, yy, zz, 0.05f, sz, sz, col);
                }
            kbox(a, KART_N_ROOT, sd * 0.42f, 0.555f, 0.95f,
                 0.16f, 0.04f, 0.16f, LV_BLK, 0.18f, 0, 0);
            kbox(a, KART_N_ROOT, sd * 0.42f, 0.465f, 1.45f,
                 0.16f, 0.04f, 0.16f, LV_LIME, 0.18f, 0, 0);
        }
    } else if (style == 1) {                /* LLAMAS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 5; k++) {
                float len = 1.15f - k * 0.16f;
                float yy = 0.34f + k * 0.07f;
                float zz = -0.25f + (k - 2) * 0.05f;
                uint32_t col = (k % 2) ? LV_ORG : LV_YEL;
                RXB(a, sd * 0.905f, yy, zz, 0.05f, 0.09f, len, col,
                    (k - 2) * 0.06f);
            }
        }
        RXB(a, 0, 0.53f, 1.15f, 0.30f, 0.04f, 0.95f, LV_ORG, 0.18f);
        RXB(a, 0, 0.54f, 1.22f, 0.21f, 0.04f, 0.68f, LV_YEL, 0.18f);
        RXB(a, 0, 0.55f, 1.28f, 0.13f, 0.04f, 0.45f, LV_ORG, 0.18f);
    } else if (style == 4) {                /* SALPICADURA */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 4; k++) {
                float zz = -0.80f + k * 0.32f;
                RXB(a, sd * 0.905f, 0.48f, zz, 0.05f, 0.13f, 0.85f,
                    (k % 2) ? LV_BLK : LV_YEL, 0.45f);
            }
        }
        kbox(a, KART_N_ROOT, -0.30f, 0.53f, 1.15f,
             0.16f, 0.04f, 0.95f, LV_YEL, 0.18f, 0.4f, 0);
        kbox(a, KART_N_ROOT,  0.30f, 0.53f, 1.15f,
             0.16f, 0.04f, 0.95f, LV_BLK, 0.18f, -0.4f, 0);
    }
}

static void add_livery(KartAsset *a, int car, int style) {
    if (style <= 0 || car < 0 || car >= KART_CAR_COUNT) return;
    if (car == 0) { add_livery_formula(a, style); return; }
    if (car == 1) { add_livery_super(a, style); return; }
    const Anch *A = &ANCH[car];
    float zc = (A->side_z0 + A->side_z1) * 0.5f, zl = A->side_z1 - A->side_z0;
    int sd;
    if (style == 3) {                       /* RAYAS */
        for (sd = -1; sd <= 1; sd += 2) {
            RB(a, sd * (A->side_x + 0.01f), A->side_y + 0.10f, zc,
               0.05f, 0.15f, zl * 0.96f, LV_WHT);
            RB(a, sd * (A->side_x + 0.01f), A->side_y - 0.06f, zc,
               0.05f, 0.07f, zl * 0.96f, LV_BLK);
            RXB(a, sd * 0.24f, A->hood_y + 0.01f, A->hood_z,
               0.17f, 0.045f, 1.00f, LV_WHT, A->hood_rx);
            RB(a, sd * 0.24f, A->deck_y + 0.01f, A->deck_z,
               0.17f, 0.045f, 0.80f, LV_WHT);
        }
    } else if (style == 2) {                /* PUNTOS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int r = 0; r < 3; r++)
                for (int ci = 0; ci < 5; ci++) {
                    float zz = A->side_z0 + zl * 0.05f +
                               (ci + 0.5f) * (zl * 0.62f / 5.0f);
                    float yy = A->side_y - 0.14f + r * 0.17f;
                    float sz = 0.17f - r * 0.02f;
                    uint32_t col = ((r + ci) % 3 == 0) ? LV_LIME : LV_BLK;
                    RB(a, sd * (A->side_x + 0.01f), yy, zz,
                       0.05f, sz, sz, col);
                }
            for (int k = 0; k < 2; k++) {
                float dk = -0.25f + k * 0.5f;
                RXB(a, sd * (A->hood_w * 0.32f),
                    A->hood_y + 0.02f - tanf(A->hood_rx) * dk,
                    A->hood_z + dk, 0.16f, 0.04f, 0.16f,
                    k ? LV_LIME : LV_BLK, A->hood_rx);
            }
        }
    } else if (style == 1) {                /* LLAMAS */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 5; k++) {
                float len = zl * 0.78f - k * 0.30f;
                if (len < 0.4f) len = 0.4f;
                float yy = A->side_y - 0.16f + k * 0.115f;
                float zz = A->side_z1 - 0.15f - len * 0.5f + k * 0.06f;
                uint32_t col = (k % 2) ? LV_ORG : LV_YEL;
                RXB(a, sd * (A->side_x + 0.012f), yy, zz,
                    0.05f, 0.10f - k * 0.008f, len, col, (k - 2) * 0.07f);
                RXB(a, sd * (A->side_x + 0.035f), yy + 0.015f, zz - len * 0.08f,
                    0.05f, 0.05f, len * 0.7f, LV_ORG, (k - 2) * 0.07f);
            }
        }
        for (int k = 0; k < 3; k++) {
            float dk = 0.28f - k * 0.05f;
            RXB(a, (k - 1) * 0.20f, A->hood_y + 0.02f - tanf(A->hood_rx) * dk,
                A->hood_z + dk, 0.13f, 0.04f, 0.55f - k * 0.12f,
                k == 1 ? LV_YEL : LV_ORG, A->hood_rx);
        }
    } else if (style == 4) {                /* SALPICADURA */
        for (sd = -1; sd <= 1; sd += 2) {
            for (int k = 0; k < 4; k++) {
                float zz = A->side_z0 + zl * (0.18f + k * 0.20f);
                RXB(a, sd * (A->side_x + 0.012f), A->side_y + 0.03f, zz,
                    0.05f, 0.13f, 1.05f, (k % 2) ? LV_BLK : LV_YEL, 0.62f);
            }
        }
        kbox(a, KART_N_ROOT, -0.28f, A->hood_y + 0.02f, A->hood_z,
             0.15f, 0.04f, 1.05f, LV_YEL, A->hood_rx, 0.55f, 0);
        kbox(a, KART_N_ROOT, 0.28f, A->hood_y + 0.02f, A->hood_z,
             0.15f, 0.04f, 1.05f, LV_BLK, A->hood_rx, -0.55f, 0);
    }
}

/* piezas de tuning (BUILD 86): se adaptan por auto via ANCH y los
   campos del asset; alerones y tomas toman el color del auto */
static void add_tune(KartAsset *a, int car, int parts) {
    if (parts == 0 || car < 0 || car >= KART_CAR_COUNT) return;
    const Anch *A = &ANCH[car];
    float ps = A->pscale, wid = a->wid;
    float midz = (a->wheel_fz + a->wheel_rz) * 0.5f;
    float wbase = a->wheel_fz - a->wheel_rz;
    if (car == 0 && (parts & 1)) {          /* ALERON GT estilo F1 */
        RXB(a, 0, 1.32f, -1.90f, 1.90f, 0.07f, 0.44f, KC_RED, 0.22f);
        RB(a, -0.93f, 1.30f, -1.90f, 0.05f, 0.38f, 0.50f, KC_RED);
        RB(a,  0.93f, 1.30f, -1.90f, 0.05f, 0.38f, 0.50f, KC_RED);
        RB(a, -0.14f, 0.92f, -1.78f, 0.06f, 1.05f, 0.12f, KC_DARK);
        RB(a,  0.14f, 0.92f, -1.78f, 0.06f, 1.05f, 0.12f, KC_DARK);
    } else if (parts & 1) {                 /* ALERON GT */
        RXB(a, 0, A->deck_y + 0.80f * ps, A->deck_z - 0.10f,
            wid + 0.30f, 0.07f, 0.52f, KC_RED, 0.15f);
        RB(a, -wid * 0.26f, A->deck_y + 0.40f * ps, A->deck_z,
           0.08f, 0.82f * ps, 0.09f, KC_DARK);
        RB(a,  wid * 0.26f, A->deck_y + 0.40f * ps, A->deck_z,
           0.08f, 0.82f * ps, 0.09f, KC_DARK);
        RB(a, -(wid * 0.5f + 0.15f), A->deck_y + 0.80f * ps, A->deck_z - 0.10f,
           0.05f, 0.34f, 0.58f, KC_RED);
        RB(a,  (wid * 0.5f + 0.15f), A->deck_y + 0.80f * ps, A->deck_z - 0.10f,
           0.05f, 0.34f, 0.58f, KC_RED);
    }
    if (car == 0 && (parts & 2) && !(parts & 1)) {  /* ALA RALLY F1 */
        RXB(a, 0, 1.44f, -1.93f, 2.00f, 0.07f, 0.42f, KC_RED, 0.30f);
        RB(a, -0.98f, 1.42f, -1.93f, 0.05f, 0.56f, 0.52f, KC_RED);
        RB(a,  0.98f, 1.42f, -1.93f, 0.05f, 0.56f, 0.52f, KC_RED);
        RB(a, -0.14f, 0.94f, -1.80f, 0.06f, 1.10f, 0.12f, KC_DARK);
        RB(a,  0.14f, 0.94f, -1.80f, 0.06f, 1.10f, 0.12f, KC_DARK);
    } else if ((parts & 2) && !(parts & 1)) {   /* ALA RALLY */
        RXB(a, -wid * 0.30f, A->deck_y + 0.45f * ps, A->deck_z + 0.02f,
            0.09f, 0.95f * ps, 0.15f, KC_DARK, -0.28f);
        RXB(a,  wid * 0.30f, A->deck_y + 0.45f * ps, A->deck_z + 0.02f,
            0.09f, 0.95f * ps, 0.15f, KC_DARK, -0.28f);
        RXB(a, 0, A->deck_y + 0.98f * ps, A->deck_z - 0.22f,
            wid + 0.22f, 0.07f, 0.46f, KC_RED, 0.22f);
        RB(a, -(wid * 0.5f + 0.11f), A->deck_y + 0.98f * ps, A->deck_z - 0.22f,
           0.05f, 0.52f, 0.50f, KC_RED);
        RB(a,  (wid * 0.5f + 0.11f), A->deck_y + 0.98f * ps, A->deck_z - 0.22f,
           0.05f, 0.52f, 0.50f, KC_RED);
    }
    if (parts & 4) {                      /* COLA DE PATO */
        if (car == 0)
            RXB(a, 0, A->deck_y + 0.10f, -1.42f,
                wid * 0.80f, 0.07f, 0.42f, KC_RED, -0.38f);
        else
            RXB(a, 0, A->deck_y + 0.07f, A->rear_z + 0.18f,
                wid * 0.94f, 0.09f, 0.50f, KC_RED, -0.38f);
    }
    if ((parts & 8) && !(parts & 4)) {    /* LABIO TRASERO */
        if (car == 0)
            RXB(a, 0, A->deck_y + 0.03f, -1.52f,
                wid * 0.82f, 0.05f, 0.26f, KC_RED, -0.18f);
        else
            RXB(a, 0, A->deck_y + 0.03f, A->rear_z + 0.10f,
                wid * 0.96f, 0.05f, 0.26f, KC_RED, -0.18f);
    }
    if (car == 5 && (parts & 16)) {         /* MUSCLE: sobre el blower */
        RB(a, 0, 1.16f, 1.05f, 0.50f, 0.20f, 0.66f, KC_RED);
        RB(a, 0, 1.18f, 1.40f, 0.42f, 0.14f, 0.04f, KC_BLACK);
        RB(a, 0, 1.28f, 1.12f, 0.52f, 0.05f, 0.20f, KC_RED2);
    } else if (car != 0 && (parts & 16)) {  /* TOMA apoyada en el capot */
        float sw = (A->hood_w + 0.22f) * ps;
        if (sw > 0.62f) sw = 0.62f;
        float hrx = A->hood_rx, hy = A->hood_y + 0.12f * ps;
        RXB(a, 0, hy, A->hood_z, sw, 0.24f * ps, 0.72f, KC_RED, hrx);
        RXB(a, 0, hy - tanf(hrx) * 0.37f, A->hood_z + 0.37f,
            sw * 0.78f, 0.13f, 0.04f, KC_BLACK, hrx);
        RXB(a, 0, hy + 0.13f * ps - tanf(hrx) * 0.30f, A->hood_z + 0.30f,
            sw + 0.02f, 0.05f, 0.12f, KC_RED2, hrx);
    }
    if (car == 0 && (parts & 32)) {         /* VENTILACIONES en pontones */
        for (int sd = -1; sd <= 1; sd += 2) {
            RB(a, sd * 0.62f, 0.585f, -0.35f, 0.36f, 0.05f, 0.90f, KC_RED);
            for (int k = 0; k < 3; k++)
                RB(a, sd * 0.62f, 0.615f, -0.62f + k * 0.27f,
                   0.30f, 0.02f, 0.09f, KC_BLACK);
        }
    } else if (parts & 32) {                /* VENTILACIONES CAPO */
        float vw = A->hood_w * 0.62f;
        if (vw > 0.40f) vw = 0.40f;
        float vx = A->hood_w * 0.30f;
        float hz = (car == 5) ? 1.66f : A->hood_z;
        float hrx = (car == 5) ? 0.0f : A->hood_rx;
        float hy = (car == 5) ? 0.80f : A->hood_y;
        for (int sd = -1; sd <= 1; sd += 2) {
            RXB(a, sd * vx, hy + 0.035f, hz, vw, 0.07f, 0.60f, KC_RED, hrx);
            for (int k = 0; k < 3; k++) {
                float dk = -0.18f + k * 0.18f;
                RXB(a, sd * vx, hy + 0.075f - tanf(hrx) * dk, hz + dk,
                    vw * 0.85f, 0.02f, 0.07f, KC_BLACK, hrx);
            }
        }
    }
    if (car == 0 && (parts & 64)) {         /* FALDONES bajo el F1 */
        RB(a, 0, 0.29f, midz, 1.20f, 0.06f, wbase * 0.75f, KC_BLACK);
    } else if (parts & 64) {                /* FALDONES */
        RB(a, -(A->side_x - 0.03f), a->floor_y - 0.04f, midz,
           0.10f, 0.26f, wbase * 0.78f, KC_BLACK);
        RB(a,  (A->side_x - 0.03f), a->floor_y - 0.04f, midz,
           0.10f, 0.26f, wbase * 0.78f, KC_BLACK);
    }
    if (car == 6 && (parts & 128)) {        /* ESCAPE DOBLE en la caja */
        for (int sd = -1; sd <= 1; sd += 2) {
            float x = sd * 0.30f;
            TUBE(a, x, 1.06f, -1.80f, x, 1.00f, -2.02f, 0.075f, 0.075f, 0xb9c0ccu);
            TUBE(a, x, 1.00f, -2.02f, x, 0.96f, -2.16f, 0.08f, 0.08f, 0x5f7fd0u);
            TUBE(a, x, 0.96f, -2.16f, x, 0.94f, -2.26f, 0.085f, 0.085f, 0x9b5fe0u);
        }
    } else if (car == 0 && (parts & 128)) { /* ESCAPE DOBLE pegado */
        for (int sd = -1; sd <= 1; sd += 2) {
            float x = sd * 0.17f;
            TUBE(a, x, 0.48f, -1.28f, x, 0.40f, -1.72f, 0.07f, 0.07f, 0xb9c0ccu);
            TUBE(a, x, 0.40f, -1.72f, x, 0.35f, -1.98f, 0.075f, 0.075f, 0x5f7fd0u);
            TUBE(a, x, 0.35f, -1.98f, x, 0.33f, -2.10f, 0.08f, 0.08f, 0x9b5fe0u);
        }
    } else if (parts & 128) {               /* ESCAPE DOBLE */
        for (int sd = -1; sd <= 1; sd += 2) {
            float x = sd * 0.17f;
            TUBE(a, x, 0.36f, A->rear_z + 0.30f, x, 0.33f, A->rear_z - 0.05f,
                 0.075f, 0.075f, 0xb9c0ccu);
            TUBE(a, x, 0.33f, A->rear_z - 0.05f, x, 0.325f, A->rear_z - 0.16f,
                 0.082f, 0.082f, 0x5f7fd0u);
            TUBE(a, x, 0.325f, A->rear_z - 0.16f, x, 0.32f, A->rear_z - 0.24f,
                 0.085f, 0.085f, 0x9b5fe0u);
        }
    }
    if (parts & 256) {                      /* ESCAPE VERTICAL */
        float sx = wid * 0.34f, bz = a->seat_z - 0.55f, top = a->floor_y + 1.65f;
        if (car == 0) { sx = 0.42f; bz = a->seat_z - 0.85f; top = a->floor_y + 1.12f; }
        TUBE(a, sx, a->floor_y - 0.10f, bz, sx, top, bz,
             0.075f, 0.075f, 0xc3cad6u);
        TUBE(a, sx, top, bz, sx, top + 0.14f, bz - 0.30f,
             0.080f, 0.085f, 0xc3cad6u);
        TUBE(a, sx, a->floor_y + 0.15f, bz, sx, a->floor_y + 0.75f, bz,
             0.095f, 0.095f, KC_DARK);
    }
    if (parts & 512) {                      /* TANQUES LATERALES */
        float tx = (car == 0) ? wid * 0.5f + 0.03f : wid * 0.5f + 0.12f;
        float tl = (car == 0) ? 1.05f : wbase * 0.62f;
        float tmz = (car == 0) ? -0.35f : midz;
        for (int sd = -1; sd <= 1; sd += 2) {
            TUBE(a, sd * tx, 0.34f, tmz - tl * 0.5f, sd * tx, 0.34f, tmz + tl * 0.5f,
                 0.17f, 0.17f, 0xb9c0ccu);
            ksph(a, KART_N_ROOT, sd * tx, 0.34f, tmz - tl * 0.5f,
                 0.17f, KC_GREY, 1, 1, 0.5f);
            ksph(a, KART_N_ROOT, sd * tx, 0.34f, tmz + tl * 0.5f,
                 0.17f, KC_GREY, 1, 1, 0.5f);
        }
    }
}

static void (*car_builders[KART_CAR_COUNT])(KartAsset *) = {
    build_formula, build_super, build_sedan, build_buggy,
    build_hover, build_muscle, build_monster
};

static void build_assets(void) {
    if (assets_built) return;
    set_palette(0);
    memset(assets, 0, sizeof(assets));
    for (int i = 0; i < KART_CAR_COUNT; i++) {
        car_builders[i](&assets[i]);
        /* cono de llama blanco (se tiñe por instancia con Part.tint) */
        Mesh *fm = mesh_new();
        float p0[3] = { 0, 0, 0 }, p1[3] = { 0, 0, -1.0f };
        mesh_seg_tube(fm, p0, p1, 0.17f, 0.01f, 6, 0xffffffu);
        assets[i].flame_mesh = fm;
        assets[i].pool[assets[i].npool++] = fm;
    }
    assets_built = 1;
}

const KartAsset *kart_asset(int car) {
    build_assets();
    if (car < 0 || car >= KART_CAR_COUNT) car = 0;
    return &assets[car];
}
int kart_asset_parts(int car) { return kart_asset(car)->nparts; }

int kart_top_kmh(int car) {
    return (int)(kart_asset(car)->topsp * 12.0f + 0.5f);
}

/* ===== variantes de pintura por slot (BUILD 86) ===== */
static KartAsset variants[KART_PAINT_SLOTS];
static int var_built[KART_PAINT_SLOTS];
static int var_key[KART_PAINT_SLOTS][4];
static int paint_cfg[KART_PAINT_SLOTS][4];   /* car, color, style, parts */

void kart_set_paint(int slot, int car, int color, int style, int parts) {
    if (slot < 0 || slot >= KART_PAINT_SLOTS) return;
    if (car < 0 || car >= KART_CAR_COUNT) car = 0;
    if (color < 0 || color >= KART_COLOR_COUNT) color = 0;
    if (style < 0 || style >= KART_STYLE_COUNT) style = 0;
    paint_cfg[slot][0] = car;
    paint_cfg[slot][1] = color;
    paint_cfg[slot][2] = style;
    paint_cfg[slot][3] = parts;
}

const KartAsset *kart_paint_asset(int slot) {
    if (slot < 0 || slot >= KART_PAINT_SLOTS) return kart_asset(0);
    int car = paint_cfg[slot][0], color = paint_cfg[slot][1];
    int style = paint_cfg[slot][2], parts = paint_cfg[slot][3];
    if (!var_built[slot] || var_key[slot][0] != car ||
        var_key[slot][1] != color || var_key[slot][2] != style ||
        var_key[slot][3] != parts) {
        KartAsset *a = &variants[slot];
        for (int i = 0; i < a->npool; i++) mesh_free(a->pool[i]);
        memset(a, 0, sizeof(*a));
        set_palette(color);
        /* BUILD 89: en el Formula el aleron opcional (bits 1|2)
           REEMPLAZA al de fabrica estilo F1 */
        formula_no_wing = (car == 0 && (parts & 3)) ? 1 : 0;
        car_builders[car](a);
        formula_no_wing = 0;
        add_livery(a, car, style);
        add_tune(a, car, parts);
        Mesh *fm = mesh_new();
        float p0[3] = { 0, 0, 0 }, p1[3] = { 0, 0, -1.0f };
        mesh_seg_tube(fm, p0, p1, 0.17f, 0.01f, 6, 0xffffffu);
        a->flame_mesh = fm;
        if (a->npool < KART_MAX_POOL) a->pool[a->npool++] = fm;
        set_palette(0);
        var_built[slot] = 1;
        var_key[slot][0] = car; var_key[slot][1] = color;
        var_key[slot][2] = style; var_key[slot][3] = parts;
    }
    return &variants[slot];
}

/* asset de una instancia: variante si tiene slot de pintura */
static const KartAsset *kasset(const KartState *k) {
    if (k->paint >= 0 && k->paint < KART_PAINT_SLOTS)
        return kart_paint_asset(k->paint);
    return kart_asset(k->car);
}

void kart_part_focus(int car, int part,
                     float *lx, float *ly, float *lz,
                     float *dx, float *dy, float *dz, float *dist) {
    if (car < 0 || car >= KART_CAR_COUNT) car = 0;
    const Anch *A = &ANCH[car];
    const KartAsset *a = kart_asset(car);
    float fx = 0, fy = 1.0f, fz = 0, gx = 0.3f, gy = 0.35f, gz = -1.0f, dd = 3.4f;
    float ps = A->pscale;
    switch (part) {
        case 0:
            if (car == 0) { fy = 1.32f; fz = -1.85f; }
            else { fy = A->deck_y + 0.80f * ps; fz = A->deck_z - 0.10f; }
            break;
        case 1:
            if (car == 0) { fy = 1.44f; fz = -1.88f; }
            else { fy = A->deck_y + 0.98f * ps; fz = A->deck_z - 0.22f; }
            break;
        case 2: case 3:
            fy = A->deck_y + 0.08f; fz = A->rear_z + 0.20f;
            gx = 0.25f; dd = 3.0f; break;
        case 4:
            if (car == 0) { fy = 1.08f; fz = -0.62f; }
            else if (car == 5) { fy = 1.16f; fz = 1.05f; }
            else { fy = A->hood_y + 0.15f; fz = A->hood_z; }
            gx = 0.45f; gy = 0.45f; gz = 1.0f; dd = 3.0f; break;
        case 5:
            if (car == 0) { fx = 0.55f; fy = 0.62f; fz = -0.35f; gx = 0.5f; gy = 0.4f; gz = 0.6f; }
            else if (car == 5) { fy = 0.85f; fz = 1.66f;
                   gx = 0.45f; gy = 0.45f; gz = 1.0f; }
            else { fy = A->hood_y + 0.15f; fz = A->hood_z;
                   gx = 0.45f; gy = 0.45f; gz = 1.0f; }
            dd = 3.0f; break;
        case 6:
            fx = A->side_x; fy = a->floor_y; fz = 0;
            gx = 1.0f; gy = 0.30f; gz = 0.15f; dd = 3.2f; break;
        case 7:
            fy = 0.34f; fz = A->rear_z - 0.10f;
            gx = 0.35f; gy = 0.25f; dd = 2.8f; break;
        case 8:
            fx = a->wid * 0.34f; fy = a->floor_y + 1.15f; fz = a->seat_z - 0.55f;
            gx = 0.70f; gy = 0.30f; gz = -0.60f; dd = 3.4f; break;
        default:
            fx = a->wid * 0.5f; fy = 0.34f; fz = 0;
            gx = 1.0f; gy = 0.30f; gz = 0.10f; dd = 3.2f; break;
    }
    float il = 1.0f / (sqrtf(gx * gx + gy * gy + gz * gz) + 1e-6f);
    *lx = fx; *ly = fy; *lz = fz;
    *dx = gx * il; *dy = gy * il; *dz = gz * il; *dist = dd;
}


/* ---------------- instancias ---------------- */

void kart_instance_init(KartState *k, int car) {
    const KartAsset *a = kart_asset(car);
    k->car = car;
    k->paint = -1;
    for (int i = 0; i < KART_NODE_COUNT; i++)
        rig_init(&k->nodes[i], -1, v3(0, 0, 0));
    rig_init(&k->nodes[KART_N_ROOT], -1, v3(0, 0, 0));
    rig_init(&k->nodes[KART_N_FLST], KART_N_ROOT, v3(-a->wheel_x, a->wheel_rf, a->wheel_fz));
    rig_init(&k->nodes[KART_N_FLSP], KART_N_FLST, v3(0, 0, 0));
    rig_init(&k->nodes[KART_N_FRST], KART_N_ROOT, v3(a->wheel_x, a->wheel_rf, a->wheel_fz));
    rig_init(&k->nodes[KART_N_FRSP], KART_N_FRST, v3(0, 0, 0));
    rig_init(&k->nodes[KART_N_RLSP], KART_N_ROOT, v3(-a->wheel_x, a->wheel_rr, a->wheel_rz));
    if (!a->has_wheels)   /* hover: RLSP = eje del ventilador trasero */
        rig_init(&k->nodes[KART_N_RLSP], KART_N_ROOT, v3(0, 1.04f, -1.68f));
    rig_init(&k->nodes[KART_N_RRSP], KART_N_ROOT, v3(a->wheel_x, a->wheel_rr, a->wheel_rz));
    rig_init(&k->nodes[KART_N_WHEEL], KART_N_ROOT, v3(a->steer_pos[0], a->steer_pos[1], a->steer_pos[2]));
    rig_init(&k->nodes[KART_N_FLAME], KART_N_ROOT, v3(a->flame_pos[0], a->flame_pos[1], a->flame_pos[2]));
    rig_update(k->nodes, KART_NODE_COUNT);
}

void kart_sync_nodes(KartState *k) {
    float pitch = 0.0f, roll = 0.0f;
    if (k->y > 0.02f) pitch = clampf(-k->vy * 0.012f, -0.10f, 0.10f);
    else if (k->boost_t > 0.0f) pitch = -0.035f;
    roll = -k->steer * 0.055f - (k->drifting ? k->drift_dir * 0.09f : 0.0f);
    {   /* BUILD 93: estirado tipo CTR al saltar, aplastado al caer */
        float sxz = 1.0f, sy = 1.0f;
        if (k->y > 0.02f) {
            float a = clampf(k->y * 1.4f, 0.0f, 1.0f);
            float up = (k->vy >= 0.0f) ? 1.0f : 0.55f;
            sy = 1.0f + 0.32f * a * up;
            sxz = 1.0f - 0.14f * a * up;
        } else if (k->squash_t > 0.0f) {
            float e = clampf(k->squash_t / 0.18f, 0.0f, 1.0f);
            sy = 1.0f - 0.24f * e;
            sxz = 1.0f + 0.13f * e;
        }
        k->nodes[KART_N_ROOT].scl = v3(sxz, sy, sxz);
    }
    k->nodes[KART_N_ROOT].pos = v3(k->x, k->y, k->z);
    k->nodes[KART_N_ROOT].rot = v3(pitch, k->yaw, roll);
    k->nodes[KART_N_FLST].rot = v3(0, k->steer * 0.42f, 0);
    k->nodes[KART_N_FRST].rot = v3(0, k->steer * 0.42f, 0);
    k->nodes[KART_N_FLSP].rot = v3(k->wheel_spin, 0, 0);
    k->nodes[KART_N_FRSP].rot = v3(k->wheel_spin, 0, 0);
    if (!kasset(k)->has_wheels) {
        k->nodes[KART_N_RLSP].rot = v3(0, 0, k->wheel_spin);
        k->nodes[KART_N_RRSP].rot = v3(0, 0, 0);
    } else {
        k->nodes[KART_N_RLSP].rot = v3(k->wheel_spin, 0, 0);
        k->nodes[KART_N_RRSP].rot = v3(k->wheel_spin, 0, 0);
    }
    k->nodes[KART_N_WHEEL].rot = v3(-0.55f, 0, -k->steer * 1.35f);
    k->nodes[KART_N_FLAME].scl = v3(1, 1, 1);
    rig_update(k->nodes, KART_NODE_COUNT);
}

int kart_draw(KartState *k) {
    const KartAsset *a = kasset(k);
    kart_draw_shadow(k);
    return r_draw_parts(k->nodes, (Part *)a->parts, a->nparts);
}

int kart_draw_flame(KartState *k, float t) {
    int level = k->drifting ? k->drift_level
              : (k->boost_t > 0.0f ? k->boost_level : 0);
    if (level <= 0 || !kasset(k)->flame_mesh) return 0;
    static const uint32_t FCOL[4] = { 0xffffffu, 0xffc213u, 0x17e34fu, 0xff2a1au };
    float flick = 0.82f + 0.30f * sinf(t * 41.0f + k->x * 3.1f + k->z * 1.7f);
    float len = (0.55f + 0.38f * (float)level) * flick * (k->boost_t > 0.0f ? 1.5f : 1.0f);
    float wdt = 0.75f + 0.22f * (float)level;
    const KartAsset *fa = kasset(k);
    float dyf = fa->wheel_rr - fa->flame_pos[1];
    float dzf = fa->wheel_rz - fa->flame_pos[2];
    Part fp;
    fp.mesh = fa->flame_mesh;
    fp.node = KART_N_FLAME;
    fp.tint = FCOL[level];
    /* BUILD 92: dos llamas, una en cada rueda trasera */
    mat4_compose(&fp.local, v3(-fa->wheel_x, dyf, dzf), v3(0, 0, 0),
                 v3(wdt, wdt, len));
    int fc = r_draw_parts(k->nodes, &fp, 1);
    mat4_compose(&fp.local, v3(fa->wheel_x, dyf, dzf), v3(0, 0, 0),
                 v3(wdt, wdt, len));
    fc += r_draw_parts(k->nodes, &fp, 1);
    kart_sync_nodes(k);
    /* sync resetea la rotacion del volante: lo reponemos */
    k->nodes[KART_N_WHEEL].rot = v3(-0.55f, 0, -k->steer * 1.35f);
    rig_update(k->nodes, KART_NODE_COUNT);
    return fc;
}

static float shadow_floor_y = 0.0f;   /* superficie bajo el kart */
void kart_set_shadow_floor(float y) { shadow_floor_y = y; }

void kart_draw_shadow(KartState *k) {
    /* sombra: el mismo modelo aplastado contra la superficie bajo
       el kart (piso en carrera, podio en el vestidor), negro opaco;
       en el aire se queda en el piso y se achica apenas (BUILD 89) */
    const KartAsset *a = kasset(k);
    static Part sp[KART_MAX_PARTS];
    Mat4 S, T;
    float h = k->y - shadow_floor_y;
    if (h < 0.0f) h = 0.0f;
    float xs = 1.07f - (h * 0.08f > 0.27f ? 0.27f : h * 0.08f);
    mat4_compose(&S, v3(0, 0, 0), v3(0, 0, 0), v3(xs, 0.05f, xs));
    /* BUILD 98 (PC): con sombras dinamicas el sol desplaza la mancha
       segun la altura del kart (en Acapulco, sol de mediodia: poco) */
    float sox = 0.0f, soz = 0.0f;
    if (r_dyn_shadow) { float hh = h + 0.45f; sox = r_sun_x * hh * 0.8f; soz = r_sun_z * hh * 0.8f; }
    mat4_compose(&T, v3(sox, shadow_floor_y + 0.04f - k->y, soz),
                 v3(0, 0, 0), v3(1, 1, 1));
    int n = 0;
    for (int i = 0; i < a->nparts && n < KART_MAX_PARTS; i++) {
        sp[n] = a->parts[i];
        sp[n].tint = 0x000000u;
        Mat4 tmp;
        mat4_mul(&tmp, &S, &a->parts[i].local);
        mat4_mul(&sp[n].local, &T, &tmp);
        n++;
    }
    if (n > 0) r_draw_parts(k->nodes, sp, n);
}

/* ---------------- pista: Acapulco (BUILD 80) ----------------
   Spline cerrada (Catmull-Rom) remuestreada por arco: la salida
   esta en la recta de la playa (sur). Gris = ciudad/edificios,
   amarillo = playa, azul = agua al sur. El escenario se dibuja
   por sectores con LOD cerca/lejos y culling de frustum (render). */

static Node track_nodes[1];
static int track_built = 0;

/* puntos de control del boceto nuevo (BUILD 82): mapa mas grande,
   salida en la recta de playa mirando +X, aldea a la izquierda con
   su rizo, y dos atajos marcados en verde (ver build_shortcuts) */
static const float ACAP_CTRL[18][2] = {
    { -46, 42 }, { -10, 44 }, { 30, 43 }, { 66, 40 }, { 86, 30 },
    { 94, 10 }, { 90, -14 }, { 78, -34 }, { 52, -46 }, { 10, -48 },
    { -32, -46 }, { -58, -40 }, { -74, -28 }, { -82, -10 },
    { -84, 8 }, { -78, 24 }, { -68, 36 }, { -56, 44 }
};
#define ACAP_NCTRL 18

static float ts_x[KART_TRACK_SEG], ts_z[KART_TRACK_SEG];
static float ts_tx[KART_TRACK_SEG], ts_tz[KART_TRACK_SEG];
static int ts_ready = 0;
static float tb_minx, tb_maxx, tb_minz, tb_maxz;

static void build_samples(void) {
    if (ts_ready) return;
    /* densa Catmull-Rom cerrada */
    enum { SUB = 16, DMAX = ACAP_NCTRL * SUB };
    static float dx[DMAX], dz[DMAX];
    for (int i = 0; i < ACAP_NCTRL; i++) {
        const float *p0 = ACAP_CTRL[(i + ACAP_NCTRL - 1) % ACAP_NCTRL];
        const float *p1 = ACAP_CTRL[i];
        const float *p2 = ACAP_CTRL[(i + 1) % ACAP_NCTRL];
        const float *p3 = ACAP_CTRL[(i + 2) % ACAP_NCTRL];
        for (int j = 0; j < SUB; j++) {
            float t = (float)j / (float)SUB, t2 = t * t, t3 = t2 * t;
            int k = i * SUB + j;
            dx[k] = 0.5f * ((2.0f * p1[0]) + (-p0[0] + p2[0]) * t +
                        (2.0f * p0[0] - 5.0f * p1[0] + 4.0f * p2[0] - p3[0]) * t2 +
                        (-p0[0] + 3.0f * p1[0] - 3.0f * p2[0] + p3[0]) * t3);
            dz[k] = 0.5f * ((2.0f * p1[1]) + (-p0[1] + p2[1]) * t +
                        (2.0f * p0[1] - 5.0f * p1[1] + 4.0f * p2[1] - p3[1]) * t2 +
                        (-p0[1] + 3.0f * p1[1] - 3.0f * p2[1] + p3[1]) * t3);
        }
    }
    /* remuestreo uniforme por arco, muestra 0 = primer control */
    float total = 0.0f;
    for (int k = 0; k < DMAX; k++) {
        int k2 = (k + 1) % DMAX;
        float ddx = dx[k2] - dx[k], ddz = dz[k2] - dz[k];
        total += sqrtf(ddx * ddx + ddz * ddz);
    }
    float step = total / (float)KART_TRACK_SEG;
    float seg_at = 0.0f, want = 0.0f;
    int seg_i = 0;
    for (int i = 0; i < KART_TRACK_SEG; i++) {
        while (seg_i < DMAX) {
            int k2 = (seg_i + 1) % DMAX;
            float ddx = dx[k2] - dx[seg_i], ddz = dz[k2] - dz[seg_i];
            float dl = sqrtf(ddx * ddx + ddz * ddz);
            if (seg_at + dl >= want || seg_i == DMAX - 1) {
                float f = dl > 1e-8f ? (want - seg_at) / dl : 0.0f;
                if (f < 0.0f) f = 0.0f; if (f > 1.0f) f = 1.0f;
                ts_x[i] = dx[seg_i] + ddx * f;
                ts_z[i] = dz[seg_i] + ddz * f;
                break;
            }
            seg_at += dl; seg_i++;
        }
        want += step;
    }
    for (int i = 0; i < KART_TRACK_SEG; i++) {
        int ip = (i + KART_TRACK_SEG - 1) % KART_TRACK_SEG;
        int inx = (i + 1) % KART_TRACK_SEG;
        float tx = ts_x[inx] - ts_x[ip], tz = ts_z[inx] - ts_z[ip];
        float l = sqrtf(tx * tx + tz * tz) + 1e-8f;
        ts_tx[i] = tx / l; ts_tz[i] = tz / l;
        if (i == 0) { tb_minx = tb_maxx = ts_x[i]; tb_minz = tb_maxz = ts_z[i]; }
        if (ts_x[i] < tb_minx) tb_minx = ts_x[i];
        if (ts_x[i] > tb_maxx) tb_maxx = ts_x[i];
        if (ts_z[i] < tb_minz) tb_minz = ts_z[i];
        if (ts_z[i] > tb_maxz) tb_maxz = ts_z[i];
    }
    ts_ready = 1;
}

/* --- atajos (verde en el boceto): caminos secundarios que unen
   dos puntos del circuito; el progreso se interpola entre sus
   extremos para que las puertas sigan mandando --- */
#define SC_NPTS 25
typedef struct { float x[SC_NPTS], z[SC_NPTS]; float s0, s1; } Shortcut;
static Shortcut shortcuts[2];
static int shortcuts_ready = 0;
static int last_on_shortcut = 0;
static float last_sc_t = 0.0f;   /* progreso 0..1 dentro del atajo */
static float last_main_sd = 0.0f;            /* dist. firmada al principal */
static float last_main_nx = 1.0f, last_main_nz = 0.0f;
static float last_sc_sd = 1e9f;              /* dist. firmada al atajo cercano */
static float last_sc_nx = 1.0f, last_sc_nz = 0.0f;
static int last_sc_found = 0;

static void build_shortcuts(void);

/* huecos de las paredes-bordillo en las bocas de los atajos:
   segmento entero (visual) y s flotante (colision) */
static float circ_d(float a, float b) {
    float d = fabsf(a - b);
    d = fmodf(d, (float)KART_TRACK_SEG);
    if (d > (float)KART_TRACK_SEG * 0.5f) d = (float)KART_TRACK_SEG - d;
    return d;
}
static int wall_gap_side(int i, float side) {
    build_shortcuts();
    float tx, tz;
    kart_track_point((float)i, &tx, &tz, NULL, NULL);
    float tl2 = sqrtf(tx * tx + tz * tz) + 1e-8f;
    float nx = tz / tl2, nz = -tx / tl2;   /* misma normal que track_normal_at */
    for (int sc = 0; sc < 2; sc++) {
        float sj[2] = { shortcuts[sc].s0, shortcuts[sc].s1 };
        for (int j = 0; j < 2; j++) {
            float sjj = fmodf(sj[j], (float)KART_TRACK_SEG);
            if (sjj < 0) sjj += (float)KART_TRACK_SEG;
            if (circ_d((float)i, sjj) > 1.2f) continue;
            /* solo se abre del lado hacia donde diverge el atajo */
            float ex = j == 0 ? shortcuts[sc].x[1] : shortcuts[sc].x[SC_NPTS - 2];
            float ez = j == 0 ? shortcuts[sc].z[1] : shortcuts[sc].z[SC_NPTS - 2];
            float lat = (ex - tx) * nx + (ez - tz) * nz;
            if (lat * side > 0.5f) return 1;
        }
    }
    return 0;
}

static int nearest_sample(float x, float z) {
    build_samples();
    float best = 1e18f; int bi = 0;
    for (int i = 0; i < KART_TRACK_SEG; i++) {
        float dx = x - ts_x[i], dz = z - ts_z[i], d = dx * dx + dz * dz;
        if (d < best) { best = d; bi = i; }
    }
    return bi;
}

static void build_shortcuts(void) {
    if (shortcuts_ready) return;
    build_samples();
    /* anclas en orden de marcha: izq (recta superior -> lado izq) y
       der (lado der -> curva superior derecha) */
    /* BUILD 84: atajos largos y paralelos al principal, separados
       por bloques de edificios (ya no cortan la esquina pegados) */
    static const float anchors[2][4] = {
        { -10, -48, -84, 8 },
        { 94, 10, 30, -47 }
    };
    for (int sc = 0; sc < 2; sc++) {
        int iA = nearest_sample(anchors[sc][0], anchors[sc][1]);
        int iB = nearest_sample(anchors[sc][2], anchors[sc][3]);
        float x0 = ts_x[iA], z0 = ts_z[iA];
        float x1 = ts_x[iB], z1 = ts_z[iB];
        float mx = (x0 + x1) * 0.5f, mz = (z0 + z1) * 0.5f;
        float len = sqrtf((x1 - x0) * (x1 - x0) + (z1 - z0) * (z1 - z0));
        float dx = -mx, dz = -2.0f - mz;          /* hacia el interior */
        float dl = sqrtf(dx * dx + dz * dz) + 1e-8f;
        mx += dx / dl * len * 0.15f;
        mz += dz / dl * len * 0.15f;
        for (int k = 0; k < SC_NPTS; k++) {
            float t = (float)k / (float)(SC_NPTS - 1);
            float a = (1.0f - t) * (1.0f - t), b = 2.0f * (1.0f - t) * t;
            float c = t * t;
            shortcuts[sc].x[k] = a * x0 + b * mx + c * x1;
            shortcuts[sc].z[k] = a * z0 + b * mz + c * z1;
        }
        shortcuts[sc].s0 = (float)iA;
        shortcuts[sc].s1 = (float)iB;
        if (shortcuts[sc].s1 < shortcuts[sc].s0)
            shortcuts[sc].s1 += (float)KART_TRACK_SEG;
    }
    shortcuts_ready = 1;
}

static float wrap_seg_f(float s) {
    s = fmodf(s, (float)KART_TRACK_SEG);
    if (s < 0) s += (float)KART_TRACK_SEG;
    return s;
}

void kart_track_point(float s, float *x, float *z, float *tx, float *tz) {
    build_samples();
    s = wrap_seg_f(s);
    int i = (int)floorf(s);
    if (i >= KART_TRACK_SEG) i = KART_TRACK_SEG - 1;
    int j = (i + 1) % KART_TRACK_SEG;
    float f = s - (float)i;
    if (x) *x = ts_x[i] + (ts_x[j] - ts_x[i]) * f;
    if (z) *z = ts_z[i] + (ts_z[j] - ts_z[i]) * f;
    if (tx || tz) {
        float gx = ts_tx[i] + (ts_tx[j] - ts_tx[i]) * f;
        float gz = ts_tz[i] + (ts_tz[j] - ts_tz[i]) * f;
        float l = sqrtf(gx * gx + gz * gz) + 1e-8f;
        if (tx) *tx = gx / l;
        if (tz) *tz = gz / l;
    }
}

float kart_track_yaw_at(float s) {
    float tx, tz;
    kart_track_point(s, NULL, NULL, &tx, &tz);
    return atan2f(tx, tz);
}

void kart_track_bounds(float *minx, float *maxx, float *minz, float *maxz) {
    build_samples();
    if (minx) *minx = tb_minx;
    if (maxx) *maxx = tb_maxx;
    if (minz) *minz = tb_minz;
    if (maxz) *maxz = tb_maxz;
}

/* tangente por la derecha del sentido de marcha (interior/exterior
   solo importa el signo: off_dist > 0 es el lado derecho) */
static void track_normal_at(float s, float *nx, float *nz) {
    float tx, tz;
    kart_track_point(s, NULL, NULL, &tx, &tz);
    *nx = tz; *nz = -tx;
}

/* muestra mas cercana + distancia con signo (derecha +); si el
   kart va por un atajo, el progreso se interpola entre sus extremos */
static void track_nearest(float x, float z, float *s_out, float *dist_out,
                          float *nx_out, float *nz_out) {
    build_samples();
    build_shortcuts();
    last_on_shortcut = 0;
    last_sc_t = 0.0f;
    float best = 1e18f;
    int bi = 0;
    for (int i = 0; i < KART_TRACK_SEG; i++) {
        float dx = x - ts_x[i], dz = z - ts_z[i], d = dx * dx + dz * dz;
        if (d < best) { best = d; bi = i; }
    }
    float bs = (float)bi, bpx = ts_x[bi], bpz = ts_z[bi];
    for (int e = 0; e < 2; e++) {
        int i0 = (e == 0) ? (bi + KART_TRACK_SEG - 1) % KART_TRACK_SEG : bi;
        int i1 = (i0 + 1) % KART_TRACK_SEG;
        float ax = ts_x[i0], az = ts_z[i0];
        float bx = ts_x[i1] - ax, bz = ts_z[i1] - az;
        float dd = bx * bx + bz * bz;
        float t = dd > 1e-8f ? ((x - ax) * bx + (z - az) * bz) / dd : 0.0f;
        if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
        float px = ax + bx * t, pz = az + bz * t;
        float dx = x - px, dz = z - pz, d = dx * dx + dz * dz;
        if (d < best) {
            best = d; bpx = px; bpz = pz;
            bs = (float)i0 + t;
            if (bs >= (float)KART_TRACK_SEG) bs -= (float)KART_TRACK_SEG;
        }
    }
    float nx, nz;
    track_normal_at(bs, &nx, &nz);
    float dist = sqrtf(best);
    float sd = (x - bpx) * nx + (z - bpz) * nz;
    last_main_sd = sd; last_main_nx = nx; last_main_nz = nz;
    last_sc_sd = 1e9f; last_sc_found = 0;
    /* atajos: solo si esta mas cerca que del camino principal */
    for (int sc = 0; sc < 2; sc++) {
        const Shortcut *S = &shortcuts[sc];
        float sbest = 1e18f, st = 0.0f, spx = 0.0f, spz = 0.0f;
        float stx = 1.0f, stz = 0.0f;
        for (int k = 0; k < SC_NPTS - 1; k++) {
            float ax = S->x[k], az = S->z[k];
            float bx = S->x[k + 1] - ax, bz = S->z[k + 1] - az;
            float dd = bx * bx + bz * bz;
            float t = dd > 1e-8f ? ((x - ax) * bx + (z - az) * bz) / dd : 0.0f;
            if (t < 0.0f) t = 0.0f; if (t > 1.0f) t = 1.0f;
            float px = ax + bx * t, pz = az + bz * t;
            float dx = x - px, dz = z - pz, d = dx * dx + dz * dz;
            if (d < sbest) {
                sbest = d; spx = px; spz = pz;
                st = ((float)k + t) / (float)(SC_NPTS - 1);
                float l = sqrtf(dd) + 1e-8f;
                stx = bx / l; stz = bz / l;
            }
        }
        float sdist = sqrtf(sbest);
        float snx = stz, snz = -stx;
        float sd_sc = (x - spx) * snx + (z - spz) * snz;
        if (fabsf(sd_sc) < fabsf(last_sc_sd)) {
            last_sc_sd = sd_sc; last_sc_nx = snx; last_sc_nz = snz;
            last_sc_found = 1;
        }
        if (sdist < fabsf(sd) && sdist < KART_TRACK_HW + 0.85f) {
            bs = S->s0 + (S->s1 - S->s0) * st;
            bs = fmodf(bs, (float)KART_TRACK_SEG);
            if (bs < 0) bs += (float)KART_TRACK_SEG;
            nx = snx; nz = snz;
            sd = sd_sc;
            dist = sdist;
            last_on_shortcut = 1;
            last_sc_t = st;
        }
    }
    if (s_out) *s_out = bs;
    if (dist_out) *dist_out = (sd >= 0 ? dist : -dist);
    if (nx_out) *nx_out = nx;
    if (nz_out) *nz_out = nz;
}

/* quad plano (pista/suelo): un mesh por quad, winding como el disco */
#define TRACK_MAX_PARTS 2048
static Part track_parts[TRACK_MAX_PARTS];
static Mesh *track_pool[TRACK_MAX_PARTS];
static int track_nparts = 0;

/* chunks espaciales (BUILD 91): suelo/asfalto/bordillos fusionados
   por celda de 48 uds; bounds por celda => el frustum culling y la
   distancia descartan celdas enteras en vez de enviar ~900 quads
   sueltos por frame */
#define CHUNK_COLS 8
#define CHUNK_ROWS 9
#define CHUNK_CELL 48.0f
static Mesh *chunk_mesh[CHUNK_COLS * CHUNK_ROWS];
static int chunk_idx(float x, float z) {
    int cx = (int)((x + 192.0f) / CHUNK_CELL);
    int cz = (int)((z + 96.0f) / CHUNK_CELL);
    if (cx < 0) cx = 0; if (cx >= CHUNK_COLS) cx = CHUNK_COLS - 1;
    if (cz < 0) cz = 0; if (cz >= CHUNK_ROWS) cz = CHUNK_ROWS - 1;
    return cz * CHUNK_COLS + cx;
}
static Mesh *chunk_at(float x, float z) {
    int ci = chunk_idx(x, z);
    if (!chunk_mesh[ci]) chunk_mesh[ci] = mesh_new();
    return chunk_mesh[ci];
}
static void chunks_finish(void) {
    for (int i = 0; i < CHUNK_COLS * CHUNK_ROWS; i++) {
        Mesh *m = chunk_mesh[i];
        if (!m || m->nf == 0) continue;
        mesh_bound(m);
        if (track_nparts >= TRACK_MAX_PARTS) continue;
        track_pool[track_nparts] = m;
        Part *p = &track_parts[track_nparts++];
        p->mesh = m; p->node = 0; p->tint = 0xffffffu;
        mat4_ident(&p->local);
    }
}

static void tq(float x0, float z0, float x1, float z1,
               float x2, float z2, float x3, float z3,
               float y, uint32_t rgb) {
    float mx = (x0 + x1 + x2 + x3) * 0.25f;
    float mz = (z0 + z1 + z2 + z3) * 0.25f;
    Mesh *m = chunk_at(mx, mz);
    int i0 = mesh_add_vert(m, x0, y, z0);
    int i1 = mesh_add_vert(m, x1, y, z1);
    int i2 = mesh_add_vert(m, x2, y, z2);
    int i3 = mesh_add_vert(m, x3, y, z3);
    /* BUILD 81: orden invertido (0,3,2,1): con (0,1,2,3) el area en
       clip salia negativa y el backface culling borraba la pista */
    mesh_quad(m, i0, i3, i2, i1, rgb);
}

static void gquad(float xa, float za, float xb, float zb, float y, uint32_t rgb) {
    tq(xa, za, xb, za, xb, zb, xa, zb, y, rgb);
}

/* --- edificios grises modernos: LOD por edificio (BUILD 82) ---
   Cerca (<110 uds): volumen con bandas de pisos, ventanas,
   balcones y personitas asomadas. Lejos (<=400 uds): caja simple.
   El frustum culling por esfera de render.c solo descarta lo que
   queda fuera de pantalla (detras del jugador, ni un pixel). */
#define BLD_MAX 230
typedef struct {
    Mesh *full, *mid, *far_m;
    Part part;
    float x, z, hd;            /* hd = mitad de la diagonal */
} Bld;
static Bld blds[BLD_MAX];
static int nblds = 0;
static Mesh *people_mesh[4];
static int people_built = 0;

static uint32_t brng_state = 0xB82A11u;
static float brnd(void) {
    brng_state = brng_state * 1664525u + 1013904223u;
    return (float)(brng_state >> 8) * (1.0f / 16777216.0f);
}
static float brndf(float lo, float hi) { return lo + brnd() * (hi - lo); }

static uint32_t shade_mult(uint32_t c, float f) {
    float r = ((c >> 16) & 255) * f, g = ((c >> 8) & 255) * f, b = (c & 255) * f;
    if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void add_box(Mesh *m, float cx, float cz, float w, float h, float d,
                    float y0, uint32_t front, uint32_t back, uint32_t left,
                    uint32_t right, uint32_t top, uint32_t bottom) {
    int v0 = m->nv;
    mesh_box6(m, w, h, d, front, back, left, right, top, bottom);
    for (int i = v0; i < m->nv; i++) {
        m->v[i].x += cx;
        m->v[i].y += y0 + h * 0.5f;
        m->v[i].z += cz;
    }
}

/* quad con winding hacia el exterior dado (para ventanas) */
static void quad_out(Mesh *m, V3 a, V3 b, V3 c, V3 d, V3 outn, uint32_t rgb) {
    int ia = mesh_add_vert(m, a.x, a.y, a.z);
    int ib = mesh_add_vert(m, b.x, b.y, b.z);
    int ic = mesh_add_vert(m, c.x, c.y, c.z);
    int id = mesh_add_vert(m, d.x, d.y, d.z);
    V3 u = { b.x - a.x, b.y - a.y, b.z - a.z };
    V3 v = { d.x - a.x, d.y - a.y, d.z - a.z };
    V3 n = { u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x };
    if (n.x * outn.x + n.y * outn.y + n.z * outn.z < 0)
        mesh_quad(m, ia, id, ic, ib, rgb);
    else
        mesh_quad(m, ia, ib, ic, id, rgb);
}

/* caja orientada (yaw): volumen de las paredes-bordillo */
static void obox(Mesh *m, float cx, float cz, float yaw, float w, float h,
                 float d, float y0, uint32_t rgb) {
    float ch = cosf(yaw), sh = sinf(yaw);
    float hx = w * 0.5f, hz = d * 0.5f;
    V3 c8[8];
    for (int i = 0; i < 4; i++) {
        float lx = (i == 0 || i == 3) ? -hx : hx;
        float lz = (i < 2) ? -hz : hz;
        float wx = cx + lx * ch + lz * sh;
        float wz = cz - lx * sh + lz * ch;
        c8[i] = v3(wx, y0, wz);
        c8[4 + i] = v3(wx, y0 + h, wz);
    }
    V3 ctr = v3(cx, y0 + h * 0.5f, cz);
    static const int F[5][4] = { {0,1,5,4}, {1,2,6,5}, {2,3,7,6}, {3,0,4,7}, {4,5,6,7} };
    for (int f = 0; f < 5; f++) {
        V3 a = c8[F[f][0]], b = c8[F[f][1]], cc = c8[F[f][2]], dd = c8[F[f][3]];
        V3 o = v3((a.x + b.x + cc.x + dd.x) * 0.25f - ctr.x,
                  (a.y + b.y + cc.y + dd.y) * 0.25f - ctr.y,
                  (a.z + b.z + cc.z + dd.z) * 0.25f - ctr.z);
        quad_out(m, a, b, cc, dd, o, rgb);
    }
}

static const uint32_t SHIRTS[6] = { 0xd23b3bu, 0x3b6ed2u, 0xf2c230u,
                                    0x53a653u, 0xe8e8e8u, 0xd2691eu };

/* personita de bloques: piernas (solo si full), torso y cabeza.
   alongx=1: el ancho va en X (mirando a +-Z); si no, en Z. */
static void add_person(Mesh *m, float x, float z, float y0, int alongx,
                       uint32_t shirt, int full) {
    const uint32_t skin = 0xe8b48cu, pants = 0x3a3f4au;
    float tw = alongx ? 0.55f : 0.32f, td = alongx ? 0.32f : 0.55f;
    float ty = y0;
    if (full) {
        add_box(m, x, z, tw * 0.88f, 0.55f, td * 0.88f, y0,
                pants, pants, pants, pants, pants, pants);
        ty = y0 + 0.55f;
    }
    add_box(m, x, z, tw, 0.72f, td, ty,
            shirt, shirt, shirt, shirt, shirt, shirt);
    add_box(m, x, z, alongx ? 0.40f : 0.38f, 0.42f, alongx ? 0.38f : 0.40f,
            ty + 0.72f, skin, skin, skin, skin, skin, skin);
}

static void building_full(Mesh *m, float x, float z, float w, float h, float d,
                          uint32_t shade) {
    const uint32_t roof = 0x62676eu;
    int nfl = (int)(h / 3.0f);
    if (nfl < 1) nfl = 1;
    if (nfl > 9) nfl = 9;
    float fh = h / (float)nfl;
    for (int f = 0; f < nfl; f++) {
        float y0 = (float)f * fh;
        uint32_t wall = shade_mult(shade, (f & 1) ? 0.92f : 1.0f);
        uint32_t glass = (f & 1) ? 0x51708cu : 0x7496b4u;
        add_box(m, x, z, w, fh * 0.64f, d, y0,
                wall, wall, wall, wall, wall, wall);
        add_box(m, x, z, w + 0.14f, fh * 0.36f, d + 0.14f, y0 + fh * 0.64f,
                glass, glass, glass, glass, glass, glass);
    }
    add_box(m, x, z, w + 0.5f, 0.6f, d + 0.5f, h,
            roof, roof, roof, roof, roof, roof);
    /* ventanas oscuras en las 4 caras, con personitas asomadas */
    int npeople = 0;
    for (int face = 0; face < 4; face++) {
        int alongx = (face < 2);                     /* 0:+Z 1:-Z 2:+X 3:-X */
        float out = (face == 1 || face == 3) ? -1.0f : 1.0f;
        float L = alongx ? w : d;
        int ncols = (int)(L / 2.4f);
        if (ncols < 2) ncols = 2;
        if (ncols > 5) ncols = 5;
        for (int col = 0; col < ncols; col++) {
            float cp = (alongx ? x : z) - L * 0.5f + L * (col + 0.5f) / (float)ncols;
            for (int f = 0; f < nfl; f++) {
                float wy = (float)f * fh + fh * 0.45f;
                uint32_t g = (brnd() < 0.12f) ? 0xffe9a8u : 0x2c3a48u;
                if (alongx) {
                    float fz = z + out * (d * 0.5f + 0.10f);
                    quad_out(m, v3(cp - 0.575f, wy - 0.75f, fz), v3(cp + 0.575f, wy - 0.75f, fz),
                                v3(cp + 0.575f, wy + 0.75f, fz), v3(cp - 0.575f, wy + 0.75f, fz),
                                v3(0, 0, out), g);
                } else {
                    float fx = x + out * (w * 0.5f + 0.10f);
                    quad_out(m, v3(fx, wy - 0.75f, cp - 0.575f), v3(fx, wy - 0.75f, cp + 0.575f),
                                v3(fx, wy + 0.75f, cp + 0.575f), v3(fx, wy + 0.75f, cp - 0.575f),
                                v3(0, 0, out), g);
                }
                if (npeople < 3 && brnd() < 0.16f) {
                    if (alongx)
                        add_person(m, cp, z + out * (d * 0.5f + 0.22f), wy - 0.80f,
                                   1, SHIRTS[(int)(brnd() * 6.0f) % 6], 0);
                    else
                        add_person(m, x + out * (w * 0.5f + 0.22f), cp, wy - 0.80f,
                                   0, SHIRTS[(int)(brnd() * 6.0f) % 6], 0);
                    npeople++;
                }
            }
        }
    }
    /* balcon con personita detras de la baranda */
    if (h >= 7.0f && brnd() < 0.45f) {
        int face = (int)(brnd() * 4.0f) % 4;
        int alongx = (face < 2);
        float out = (face == 1 || face == 3) ? -1.0f : 1.0f;
        float L = alongx ? w : d;
        int ncols = (int)(L / 2.4f);
        if (ncols < 2) ncols = 2;
        if (ncols > 5) ncols = 5;
        int col = (int)(brnd() * (float)ncols) % ncols;
        float cp = (alongx ? x : z) - L * 0.5f + L * (col + 0.5f) / (float)ncols;
        int f = 1 + (int)(brnd() * (float)(nfl - 1)) % (nfl - 1);
        float slabY = (float)f * fh;
        const uint32_t slab = 0x8f959du, rail = 0x4a4f55u;
        if (alongx) {
            float fz = z + out * (d * 0.5f);
            add_box(m, cp, fz + out * 0.62f, 3.0f, 0.18f, 1.3f, slabY,
                    slab, slab, slab, slab, slab, slab);
            for (int pi = -1; pi <= 1; pi++)
                add_box(m, cp + pi * 1.4f, fz + out * 1.22f, 0.09f, 0.95f, 0.09f,
                        slabY + 0.18f, rail, rail, rail, rail, rail, rail);
            add_box(m, cp, fz + out * 1.22f, 3.0f, 0.09f, 0.09f, slabY + 1.13f,
                    rail, rail, rail, rail, rail, rail);
            add_person(m, cp, fz + out * 0.85f, slabY + 0.18f, 1,
                       SHIRTS[(int)(brnd() * 6.0f) % 6], 1);
        } else {
            float fx = x + out * (w * 0.5f);
            add_box(m, fx + out * 0.62f, cp, 1.3f, 0.18f, 3.0f, slabY,
                    slab, slab, slab, slab, slab, slab);
            for (int pi = -1; pi <= 1; pi++)
                add_box(m, fx + out * 1.22f, cp + pi * 1.4f, 0.09f, 0.95f, 0.09f,
                        slabY + 0.18f, rail, rail, rail, rail, rail, rail);
            add_box(m, fx + out * 1.22f, cp, 0.09f, 0.09f, 3.0f, slabY + 1.13f,
                    rail, rail, rail, rail, rail, rail);
            add_person(m, fx + out * 0.85f, cp, slabY + 0.18f, 0,
                       SHIRTS[(int)(brnd() * 6.0f) % 6], 1);
        }
    }
}

/* LOD medio (BUILD 85): volumen con bandas de pisos, sin ventanas
   ni gente (la niebla tapa la falta de detalle) */
static void building_mid(Mesh *m, float x, float z, float w, float h, float d,
                         uint32_t shade) {
    const uint32_t roof = 0x62676eu;
    int nfl = (int)(h / 3.0f);
    if (nfl < 1) nfl = 1;
    if (nfl > 9) nfl = 9;
    float fh = h / (float)nfl;
    for (int f = 0; f < nfl; f++) {
        float y0 = (float)f * fh;
        uint32_t wall = shade_mult(shade, (f & 1) ? 0.92f : 1.0f);
        uint32_t glass = (f & 1) ? 0x51708cu : 0x7496b4u;
        add_box(m, x, z, w, fh * 0.64f, d, y0,
                wall, wall, wall, wall, wall, wall);
        add_box(m, x, z, w + 0.14f, fh * 0.36f, d + 0.14f, y0 + fh * 0.64f,
                glass, glass, glass, glass, glass, glass);
    }
    add_box(m, x, z, w + 0.5f, 0.6f, d + 0.5f, h,
            roof, roof, roof, roof, roof, roof);
}

/* LOD extremo (BUILD 85): caja simple + remate, para lo que queda
   detras de la niebla */
static void building_far(Mesh *m, float x, float z, float w, float h, float d,
                         uint32_t shade) {
    const uint32_t roof = 0x62676eu;
    add_box(m, x, z, w, h, d, 0.0f, shade, shade, shade, shade, roof, roof);
    add_box(m, x, z, w + 0.5f, 0.6f, d + 0.5f, h,
            roof, roof, roof, roof, roof, roof);
}

static float track_min_dist(float x, float z) {
    build_samples();
    float best = 1e18f;
    for (int i = 0; i < KART_TRACK_SEG; i += 2) {
        float dx = x - ts_x[i], dz = z - ts_z[i], d = dx * dx + dz * dz;
        if (d < best) best = d;
    }
    return sqrtf(best);
}

static float sc_min_dist(float x, float z) {
    build_shortcuts();
    float best = 1e18f;
    for (int sc = 0; sc < 2; sc++)
        for (int k = 0; k < SC_NPTS; k++) {
            float dx = x - shortcuts[sc].x[k], dz = z - shortcuts[sc].z[k];
            float dd = dx * dx + dz * dz;
            if (dd < best) best = dd;
        }
    return sqrtf(best);
}

static void build_buildings(void) {
    static const uint32_t SHADES[6] = { 0xb8bcc2u, 0xa8adb5u, 0xc4c8ceu,
                                        0x9fa8b2u, 0xb2b0aau, 0xa5aeb8u };
    brng_state = 0xB82A11u;
    nblds = 0;
    for (int att = 0; att < 4200 && nblds < BLD_MAX; att++) {
        float x = brndf(-112.0f, 118.0f);
        float z = brndf(-68.0f, 27.0f);
        float w = brndf(7.0f, 13.0f), d = brndf(6.0f, 11.0f);
        float h = brndf(6.5f, 21.0f);
        float hd = 0.5f * sqrtf(w * w + d * d);
        float need = KART_TRACK_HW + 1.2f + hd;
        if (track_min_dist(x, z) < need) continue;
        if (sc_min_dist(x, z) < need) continue;
        int bad = 0;
        for (int i = 0; i < nblds; i++) {
            float dx = x - blds[i].x, dz = z - blds[i].z;
            float nd = (hd + blds[i].hd) * 0.75f + 2.0f;
            if (dx * dx + dz * dz < nd * nd) { bad = 1; break; }
        }
        if (bad) continue;
        Bld *b = &blds[nblds++];
        b->x = x; b->z = z; b->hd = hd;
        b->full = mesh_new(); b->mid = mesh_new(); b->far_m = mesh_new();
        uint32_t shade = SHADES[(int)(brnd() * 6.0f) % 6];
        building_full(b->full, x, z, w, h, d, shade);
        building_mid(b->mid, x, z, w, h, d, shade);
        building_far(b->far_m, x, z, w, h, d, shade_mult(shade, 0.88f));
        mesh_bound(b->full);
        mesh_bound(b->mid);
        mesh_bound(b->far_m);
        b->part.mesh = b->full;
        b->part.node = 0;
        b->part.tint = 0xffffffu;
        mat4_ident(&b->part.local);
    }
    /* personitas en la calle (junto a la pista) y en la playa */
    if (!people_built) {
        people_built = 1;
        for (int i = 0; i < 4; i++) people_mesh[i] = mesh_new();
        int placed = 0;
        for (int att = 0; att < 600 && placed < 54; att++) {
            float x, z;
            if (att < 420) {
                int si = (int)(brnd() * KART_TRACK_SEG) % KART_TRACK_SEG;
                float nx, nz;
                track_normal_at((float)si, &nx, &nz);
                float side = (brnd() < 0.5f) ? -1.0f : 1.0f;
                float off = KART_TRACK_HW + 2.6f + brnd() * 2.6f;
                x = ts_x[si] + nx * side * off;
                z = ts_z[si] + nz * side * off;
            } else {
                x = brndf(-100.0f, 110.0f);
                z = brndf(31.5f, 39.0f);
            }
            if (track_min_dist(x, z) < KART_TRACK_HW + 1.9f) continue;
            if (sc_min_dist(x, z) < KART_TRACK_HW + 1.2f) continue;
            int qi = (x > 0 ? 1 : 0) + (z > 0 ? 2 : 0);
            /* en el agua: sumergido con flotador (BUILD 87) */
            int swim = (z >= 54.0f);
            add_person(people_mesh[qi], x, z, swim ? -0.72f : 0.0f,
                       brnd() < 0.5f ? 1 : 0,
                       SHIRTS[(int)(brnd() * 6.0f) % 6], 1);
            if (swim) {
                for (int k2 = 0; k2 < 8; k2++) {
                    float ang = k2 * 0.7853981f;
                    obox(people_mesh[qi],
                         x + cosf(ang) * 0.44f, z + sinf(ang) * 0.44f,
                         -ang, 0.36f, 0.18f, 0.22f, -0.04f,
                         (k2 & 1) ? 0xff7a1au : 0xf5f5f0u);
                }
            }
            placed++;
        }
        for (int i = 0; i < 14; i++) {
            float x = -130.0f + i * 19.0f + brndf(-5.0f, 5.0f);
            float z = brndf(54.5f, 62.0f);
            if (track_min_dist(x, z) < KART_TRACK_HW + 1.9f) continue;
            int qi = (x > 0 ? 1 : 0) + (z > 0 ? 2 : 0);
            add_person(people_mesh[qi], x, z, -0.72f,
                       brnd() < 0.5f ? 1 : 0,
                       SHIRTS[(int)(brnd() * 6.0f) % 6], 1);
            for (int k2 = 0; k2 < 8; k2++) {
                float ang = k2 * 0.7853981f;
                obox(people_mesh[qi],
                     x + cosf(ang) * 0.44f, z + sinf(ang) * 0.44f,
                     -ang, 0.36f, 0.18f, 0.22f, -0.04f,
                     (k2 & 1) ? 0xff7a1au : 0xf5f5f0u);
            }
        }
        for (int i = 0; i < 4; i++) mesh_bound(people_mesh[i]);
    }
}


/* --- cajas de madera de los atajos (BUILD 83): barreras que se
   rompen al atropellarlas (salen volando girando y se achican
   hasta desvanecerse); renacen con cada vuelta del jugador --- */
#define CRATE_MAX 168
typedef struct {
    float hx, hz, hy, yaw;     /* posicion de origen (hy: nivel apilado) */
    float x, z, y;             /* actual */
    int state;                 /* 0 entera, 1 volando, 2 rota */
    float t, vx, vy, vz, sx, sz, sy;
} Crate;
static Crate crates[CRATE_MAX];
static int crate_n = 0;
static Node crate_nodes[CRATE_MAX];
static Part crate_parts[CRATE_MAX];
static uint32_t crng_state = 0xC0FFEEu;
static float crnd(void) {
    crng_state = crng_state * 1664525u + 1013904223u;
    return (float)(crng_state >> 8) * (1.0f / 16777216.0f);
}

static void sc_point_at(int sc, float t, float *cx, float *cz,
                        float *nx, float *nz, float *yaw) {
    const Shortcut *S = &shortcuts[sc];
    float ft = t * (float)(SC_NPTS - 1);
    int k0 = (int)ft;
    if (k0 > SC_NPTS - 2) k0 = SC_NPTS - 2;
    if (k0 < 0) k0 = 0;
    float fr = ft - (float)k0;
    *cx = S->x[k0] + (S->x[k0 + 1] - S->x[k0]) * fr;
    *cz = S->z[k0] + (S->z[k0 + 1] - S->z[k0]) * fr;
    float dx = S->x[k0 + 1] - S->x[k0], dz = S->z[k0 + 1] - S->z[k0];
    float l = sqrtf(dx * dx + dz * dz) + 1e-8f;
    *nx = dz / l; *nz = -dx / l;
    *yaw = atan2f(-dz / l, dx / l);
}

static void crates_build(void) {
    static int built = 0;
    if (built) return;
    built = 1;
    build_shortcuts();
    Mesh *cm = mesh_new();
    const uint32_t wood = 0x9a6a38u, dark = 0x75502bu;
    add_box(cm, 0, 0, 1.15f, 1.15f, 1.15f, -0.575f,
            wood, wood, wood, wood, wood, wood);
    add_box(cm, 0, 0, 1.27f, 0.16f, 1.27f, 0.415f,
            dark, dark, dark, dark, dark, dark);
    add_box(cm, 0, 0, 1.30f, 0.08f, 0.32f, 0.575f,
            dark, dark, dark, dark, dark, dark);
    add_box(cm, 0, 0, 0.32f, 0.08f, 1.30f, 0.575f,
            dark, dark, dark, dark, dark, dark);
    mesh_bound(cm);
    /* barricadas apiladas en entrada y salida de cada atajo
       (BUILD 85): piramide de 3 niveles tapando todo el ancho,
       mas una fila simple en el medio */
    for (int sc = 0; sc < 2; sc++) {
        static const float END_T[2] = { 0.05f, 0.95f };
        for (int e = 0; e < 2; e++) {
            float cx, cz, nx2, nz2, yaw;
            sc_point_at(sc, END_T[e], &cx, &cz, &nx2, &nz2, &yaw);
            for (int lvl = 0; lvl < 3; lvl++) {
                int nn2 = 11 - lvl;
                float step = 1.26f;
                float off0 = -(float)(nn2 - 1) * step * 0.5f;
                for (int i2 = 0; i2 < nn2; i2++) {
                    if (crate_n >= CRATE_MAX) break;
                    float lat = off0 + (float)i2 * step;
                    Crate *c = &crates[crate_n];
                    c->hx = cx + nx2 * lat;
                    c->hz = cz + nz2 * lat;
                    c->hy = 0.575f + (float)lvl * 1.15f;
                    c->yaw = yaw;
                    c->x = c->hx; c->z = c->hz; c->y = c->hy;
                    c->state = 0; c->t = 0;
                    c->vx = c->vy = c->vz = 0;
                    c->sx = c->sz = c->sy = 0;
                    rig_init(&crate_nodes[crate_n], -1, v3(c->x, c->y, c->z));
                    crate_nodes[crate_n].rot = v3(0, yaw, 0);
                    crate_parts[crate_n].mesh = cm;
                    crate_parts[crate_n].node = crate_n;
                    crate_parts[crate_n].tint = 0xffffffu;
                    mat4_ident(&crate_parts[crate_n].local);
                    crate_n++;
                }
            }
        }
        {
            float cx, cz, nx2, nz2, yaw;
            sc_point_at(sc, 0.5f, &cx, &cz, &nx2, &nz2, &yaw);
            static const float MOFF[3] = { -4.2f, 0.0f, 4.2f };
            for (int o = 0; o < 3; o++) {
                if (crate_n >= CRATE_MAX) break;
                Crate *c = &crates[crate_n];
                c->hx = cx + nx2 * MOFF[o];
                c->hz = cz + nz2 * MOFF[o];
                c->hy = 0.575f;
                c->yaw = yaw;
                c->x = c->hx; c->z = c->hz; c->y = c->hy;
                c->state = 0; c->t = 0;
                c->vx = c->vy = c->vz = 0;
                c->sx = c->sz = c->sy = 0;
                rig_init(&crate_nodes[crate_n], -1, v3(c->x, c->y, c->z));
                crate_nodes[crate_n].rot = v3(0, yaw, 0);
                crate_parts[crate_n].mesh = cm;
                crate_parts[crate_n].node = crate_n;
                crate_parts[crate_n].tint = 0xffffffu;
                mat4_ident(&crate_parts[crate_n].local);
                crate_n++;
            }
        }
    }
}


static void crate_break(Crate *c, KartState *k, float vy) {
    c->state = 1; c->t = 0;
    c->vx = k->vx * 0.75f + (crnd() - 0.5f) * 5.0f;
    c->vz = k->vz * 0.75f + (crnd() - 0.5f) * 5.0f;
    c->vy = vy + crnd() * 2.0f;
    c->sx = (crnd() - 0.5f) * 16.0f;
    c->sz = (crnd() - 0.5f) * 16.0f;
    c->sy = (crnd() - 0.5f) * 10.0f;
}

static void crates_touch(KartState *k) {
    if (crate_n == 0) crates_build();
    if (crate_n == 0) return;
    float spd2 = k->vx * k->vx + k->vz * k->vz;
    /* en movimiento (o en el atajo) toda caja tocada se la lleva el
       auto; quieto contra una caja, empuja como pared (BUILD 88) */
    int smash = (k->on_shortcut || spd2 > 1.44f);
    for (int i = 0; i < crate_n; i++) {
        Crate *c = &crates[i];
        if (c->state != 0) continue;
        if (fabsf(k->y + 0.55f - c->hy) > 1.45f) continue;
        float dx = k->x - c->x, dz = k->z - c->z;
        float d2 = dx * dx + dz * dz;
        if (d2 >= 1.55f * 1.55f) continue;
        if (smash) {
            crate_break(c, k, 5.5f);
            /* derrumbe: las de arriba de la columna tambien caen */
            for (int j = 0; j < crate_n; j++) {
                Crate *u = &crates[j];
                if (u->state != 0 || u->hy <= c->hy + 0.1f ||
                    u->hy > c->hy + 3.6f) continue;
                float ux = u->x - c->x, uz = u->z - c->z;
                if (ux * ux + uz * uz < 1.05f * 1.05f)
                    crate_break(u, k, 2.5f);
            }
        } else {
            float dd = sqrtf(d2) + 1e-5f;
            float ux = dx / dd, uz = dz / dd;
            float push = 1.55f - dd;
            k->x += ux * push; k->z += uz * push;
            float vn = k->vx * ux + k->vz * uz;
            if (vn < 0) { k->vx -= ux * vn; k->vz -= uz * vn; }
        }
    }
}

void kart_crates_reset(void) {
    if (crate_n == 0) crates_build();
    for (int i = 0; i < crate_n; i++) {
        Crate *c = &crates[i];
        c->state = 0; c->t = 0;
        c->x = c->hx; c->z = c->hz; c->y = c->hy;
        c->vx = c->vy = c->vz = 0;
    }
}

int kart_crates_flying(void) {
    int n = 0;
    for (int i = 0; i < crate_n; i++) if (crates[i].state != 0) n++;
    return n;
}

static void crates_update(float dt) {
    if (crate_n == 0) return;
    for (int i = 0; i < crate_n; i++) {
        Crate *c = &crates[i];
        Node *nd = &crate_nodes[i];
        if (c->state == 1) {
            c->t += dt;
            c->vy -= 13.0f * dt;
            c->x += c->vx * dt;
            c->z += c->vz * dt;
            c->y += c->vy * dt;
            if (c->y < 0.575f) {
                c->y = 0.575f; c->vy *= -0.3f;
                c->vx *= 0.55f; c->vz *= 0.55f;
                c->sx *= 0.5f; c->sz *= 0.5f;
            }
            nd->rot.x += c->sx * dt;
            nd->rot.z += c->sz * dt;
            nd->rot.y += c->sy * dt;
            float s = 1.0f - c->t / 0.85f;
            if (s <= 0.0f) { s = 0.0f; c->state = 2; }
            nd->scl = v3(s, s, s);
        } else if (c->state == 2) {
            nd->scl = v3(0, 0, 0);
        } else {
            nd->rot = v3(0, c->yaw, 0);
            nd->scl = v3(1, 1, 1);
        }
        nd->pos = v3(c->x, c->y, c->z);
        /* BUILD 98 (PC): sombra dinamica de la caja que vuela */
        if (c->state == 1 && r_dyn_shadow) {
            float hh = c->y - c->hy - 0.575f;
            int al = 0x50 - (int)(hh * 22.0f);
            if (al < 0) al = 0;
            if (al > 0x50) al = 0x50;
            if (al > 0) r_draw_blob(c->x, c->hy + 0.03f, c->z, 0.52f, (uint8_t)al);
        }
    }
    rig_update(crate_nodes, crate_n);
}


/* --- jalapeños verdes (BUILD 93): pads de velocidad en los puntos
   del boceto (curva sup. izq. s145, sup. der. s88, recta de la
   playa s26); al pasarlos dan boost nivel 2 (llama verde) y el
   jalapeño renace a los 8 s */ 
#define JAL_N 3
typedef struct {
    float x, z, yaw;
    int active;
    float timer;                    /* cuenta para renacer */
    float pop;                      /* animacion de aparicion */
} Jalapeno;
static Jalapeno jals[JAL_N];
static Node jal_nodes[JAL_N];
static Part jal_parts[JAL_N * 2];
static int jal_built = 0;

static void jalapenos_build(void) {
    if (jal_built) return;
    jal_built = 1;
    static const float JS[JAL_N] = { 145.0f, 88.0f, 26.0f };
    Mesh *pep = mesh_new();
    static const float PP[5][3] = {
        { 0.00f, 0.18f, 0.62f }, { 0.06f, 0.34f, 0.30f },
        { 0.08f, 0.40f, 0.00f }, { 0.05f, 0.34f, -0.30f },
        { 0.02f, 0.22f, -0.55f }
    };
    static const float PR_[5] = { 0.15f, 0.20f, 0.21f, 0.15f, 0.05f };
    for (int j = 0; j < 4; j++)
        mesh_seg_tube(pep, PP[j], PP[j + 1], PR_[j], PR_[j + 1], 8,
                      (j == 3) ? 0x37c252u : 0x2fa843u);
    {   /* cabito */
        float s0[3] = { 0.05f, 0.38f, -0.34f }, s1[3] = { 0.11f, 0.56f, -0.46f };
        mesh_seg_tube(pep, s0, s1, 0.05f, 0.03f, 6, 0x7fae3fu);
    }
    mesh_bound(pep);
    Mesh *pad = mesh_new();
    {
        float q0[3] = { 0, 0, 0 }, q1[3] = { 0, 0.07f, 0 };
        mesh_seg_tube(pad, q0, q1, 0.66f, 0.66f, 14, 0x1e7d33u);
    }
    mesh_bound(pad);
    for (int i = 0; i < JAL_N; i++) {
        kart_track_point(JS[i], &jals[i].x, &jals[i].z, NULL, NULL);
        jals[i].yaw = kart_track_yaw_at(JS[i]);
        jals[i].active = 1; jals[i].timer = 0; jals[i].pop = 0;
        rig_init(&jal_nodes[i], -1, v3(jals[i].x, 0.04f, jals[i].z));
        jal_nodes[i].rot = v3(0, jals[i].yaw, 0);
        jal_nodes[i].scl = v3(1, 1, 1);
        jal_parts[i * 2].mesh = pad;
        jal_parts[i * 2].node = i;
        jal_parts[i * 2].tint = 0xffffffu;
        mat4_ident(&jal_parts[i * 2].local);
        jal_parts[i * 2 + 1].mesh = pep;
        jal_parts[i * 2 + 1].node = i;
        jal_parts[i * 2 + 1].tint = 0xffffffu;
        mat4_ident(&jal_parts[i * 2 + 1].local);
    }
    rig_update(jal_nodes, JAL_N);
}

void kart_jalapenos_reset(void) {
    jalapenos_build();
    for (int i = 0; i < JAL_N; i++) {
        jals[i].active = 1; jals[i].timer = 0; jals[i].pop = 0;
        jal_nodes[i].scl = v3(1, 1, 1);
    }
    rig_update(jal_nodes, JAL_N);
}

void kart_jalapenos_update(float dt) {
    if (!jal_built) jalapenos_build();
    for (int i = 0; i < JAL_N; i++) {
        Jalapeno *j = &jals[i];
        if (!j->active) {
            j->timer -= dt;
            if (j->timer <= 0.0f) { j->active = 1; j->pop = 0.25f; }
        }
        if (j->pop > 0.0f) j->pop -= dt;
        float sc = 0.0f;
        if (j->active)   /* BUILD 93: grande para leerse a velocidad */
            sc = ((j->pop > 0.0f) ? 0.35f + 0.65f * (1.0f - j->pop / 0.25f)
                                  : 1.0f) * 1.5f;
        jal_nodes[i].scl = v3(sc, sc, sc);
        jal_nodes[i].pos = v3(j->x, 0.04f, j->z);
        jal_nodes[i].rot = v3(0, j->yaw, 0);
    }
    rig_update(jal_nodes, JAL_N);
}

int kart_jalapenos_active(void) {
    if (!jal_built) jalapenos_build();
    int n = 0;
    for (int i = 0; i < JAL_N; i++) if (jals[i].active) n++;
    return n;
}

static void jalapenos_touch(KartState *k) {
    if (!jal_built) jalapenos_build();
    if (k->y > 1.2f) return;
    for (int i = 0; i < JAL_N; i++) {
        if (!jals[i].active) continue;
        float dx = k->x - jals[i].x, dz = k->z - jals[i].z;
        if (dx * dx + dz * dz >= 1.5f * 1.5f) continue;
        jals[i].active = 0;
        jals[i].timer = 8.0f;
        jals[i].pop = 0;
        jal_nodes[i].scl = v3(0, 0, 0);
        if (k->boost_t < 1.15f) k->boost_t = 1.15f;
        if (k->boost_pow < 6.0f) k->boost_pow = 6.0f;
        if (k->boost_level < 2) k->boost_level = 2;
    }
}

static void build_track(void) {
    if (track_built) return;
    build_samples();
    crates_build();
    rig_init(&track_nodes[0], -1, v3(0, 0, 0));
    rig_update(track_nodes, 1);
    /* suelo urbano (gris) bajo todo el mapa */
    for (float gx = -125.0f; gx < 125.0f; gx += 25.0f)
        for (float gz = -75.0f; gz < 50.0f; gz += 25.0f)
            gquad(gx, gz, gx + 25.0f, gz + 25.0f, -0.16f, 0x8f959du);
    /* playa (amarillo) al sur */
    for (float gx = -150.0f; gx < 150.0f; gx += 25.0f)
        for (float gz = 30.0f; gz < 58.0f; gz += 16.0f)
            gquad(gx, gz, gx + 25.0f, gz + 16.0f < 58.0f ? gz + 16.0f : 58.0f,
                  -0.10f, 0xe8d27eu);
    /* agua lejana plana (fondo del horizonte); el agua texturizada
       animada de los barcos se dibuja en kart_draw_track */
    for (float gx = -160.0f; gx < 160.0f; gx += 25.0f)
        for (float gz = 168.0f; gz < 260.0f; gz += 27.0f)
            gquad(gx, gz, gx + 25.0f, gz + 27.0f < 260.0f ? gz + 27.0f : 260.0f,
                  -0.05f, 0x2ea9e8u);
    /* espuma en la orilla (z~57, el agua visible arranca ahi) */
    for (float gx = -150.0f; gx < 150.0f; gx += 15.0f)
        gquad(gx, 55.5f, gx + 15.0f, 58.5f, -0.06f, 0xf2fbffu);
    /* cinta de asfalto + lineas blancas de borde */
    for (int i = 0; i < KART_TRACK_SEG; i++) {
        float s1 = (float)((i + 1) % KART_TRACK_SEG);
        float cx0, cz0, cx1, cz1, nx0, nz0, nx1, nz1;
        kart_track_point((float)i, &cx0, &cz0, NULL, NULL);
        kart_track_point(s1, &cx1, &cz1, NULL, NULL);
        track_normal_at((float)i, &nx0, &nz0);
        track_normal_at(s1, &nx1, &nz1);
        const float HW = KART_TRACK_HW, EW = 0.38f;
        tq(cx0 - nx0 * HW, cz0 - nz0 * HW, cx0 + nx0 * HW, cz0 + nz0 * HW,
           cx1 + nx1 * HW, cz1 + nz1 * HW, cx1 - nx1 * HW, cz1 - nz1 * HW,
           0.03f, 0x686c74u);
        tq(cx0 - nx0 * HW, cz0 - nz0 * HW, cx0 - nx0 * (HW - EW), cz0 - nz0 * (HW - EW),
           cx1 - nx1 * (HW - EW), cz1 - nz1 * (HW - EW), cx1 - nx1 * HW, cz1 - nz1 * HW,
           0.045f, 0xf4f4f4u);
        tq(cx0 + nx0 * (HW - EW), cz0 + nz0 * (HW - EW), cx0 + nx0 * HW, cz0 + nz0 * HW,
           cx1 + nx1 * HW, cz1 + nz1 * HW, cx1 + nx1 * (HW - EW), cz1 + nz1 * (HW - EW),
           0.045f, 0xf4f4f4u);
    }
    /* atajos verdes (BUILD 82) */
    build_shortcuts();
    for (int sc = 0; sc < 2; sc++) {
        for (int k = 0; k < SC_NPTS - 1; k++) {
            float ax = shortcuts[sc].x[k], az = shortcuts[sc].z[k];
            float bx = shortcuts[sc].x[k + 1], bz = shortcuts[sc].z[k + 1];
            float dx = bx - ax, dz = bz - az;
            float l = sqrtf(dx * dx + dz * dz) + 1e-8f;
            float nx = dz / l, nz = -dx / l;
            float hw2 = KART_TRACK_HW;   /* mismo ancho que la principal */
            tq(ax - nx * hw2, az - nz * hw2, ax + nx * hw2, az + nz * hw2,
               bx + nx * hw2, bz + nz * hw2, bx - nx * hw2, bz - nz * hw2,
               0.04f, 0x61656du);
            float ew = hw2 - 0.38f;
            tq(ax - nx * hw2, az - nz * hw2, ax - nx * ew, az - nz * ew,
               bx - nx * ew, bz - nz * ew, bx - nx * hw2, bz - nz * hw2,
               0.05f, 0xf4f4f4u);
            tq(ax + nx * ew, az + nz * ew, ax + nx * hw2, az + nz * hw2,
               bx + nx * hw2, bz + nz * hw2, bx + nx * ew, bz + nz * ew,
               0.05f, 0xf4f4f4u);
        }
    }
    /* paredes-bordillo (BUILD 83): barrera 3D roja/blanca a ambos
       lados del circuito y de los atajos, con los cuales no se puede
       salir del mapa; huecos solo en las bocas de los atajos */
    {
        const float WO = KART_TRACK_HW + 1.05f;
        float prev_yaw = 0.0f;
        for (int i = 0; i < KART_TRACK_SEG; i++) {
            float s1 = (float)((i + 1) % KART_TRACK_SEG);
            float x0, z0, x1, z1;
            kart_track_point((float)i, &x0, &z0, NULL, NULL);
            kart_track_point(s1, &x1, &z1, NULL, NULL);
            float nx, nz;
            track_normal_at((float)i, &nx, &nz);
            float dx = x1 - x0, dz = z1 - z0;
            float l = sqrtf(dx * dx + dz * dz) + 1e-8f;
            float yaw = atan2f(-dz / l, dx / l);
            float dyaw = yaw - prev_yaw;
            while (dyaw > 3.14159f) dyaw -= 6.28318f;
            while (dyaw < -3.14159f) dyaw += 6.28318f;
            if (i > 0 && fabsf(dyaw) > 1.0f) dyaw = 0.0f;
            prev_yaw = yaw;
            float blen = l * 1.12f + 0.3f + WO * fabsf(dyaw) * 0.6f;
            float mx = (x0 + x1) * 0.5f, mz = (z0 + z1) * 0.5f;
            uint32_t wc = ((i >> 1) & 1) ? 0xc23a32u : 0xe8e8e8u;
            float lx = mx - nx * WO, lz = mz - nz * WO;
            float rx = mx + nx * WO, rz = mz + nz * WO;
            if (!wall_gap_side(i, -1.0f) &&
                sc_min_dist(lx, lz) >= KART_TRACK_HW + 0.35f)
                obox(chunk_at(lx, lz), lx, lz, yaw, blen, 0.85f, 0.42f, 0.0f, wc);
            if (!wall_gap_side(i, 1.0f) &&
                sc_min_dist(rx, rz) >= KART_TRACK_HW + 0.35f)
                obox(chunk_at(rx, rz), rx, rz, yaw, blen, 0.85f, 0.42f, 0.0f, wc);
        }
        const float SWO = KART_TRACK_HW + 1.05f;
        for (int sc = 0; sc < 2; sc++) {
            float prev_syaw = 0.0f;
            for (int k = 1; k < SC_NPTS - 2; k++) {
                float ax = shortcuts[sc].x[k], az = shortcuts[sc].z[k];
                float bx = shortcuts[sc].x[k + 1], bz = shortcuts[sc].z[k + 1];
                float dx = bx - ax, dz = bz - az;
                float l = sqrtf(dx * dx + dz * dz) + 1e-8f;
                float ux = dx / l, uz = dz / l, nx = uz, nz = -ux;
                float yaw = atan2f(-uz, ux);
                float sdyaw = yaw - prev_syaw;
                while (sdyaw > 3.14159f) sdyaw -= 6.28318f;
                while (sdyaw < -3.14159f) sdyaw += 6.28318f;
                if (k > 1 && fabsf(sdyaw) > 1.0f) sdyaw = 0.0f;
                prev_syaw = yaw;
                float sblen = l * 1.12f + 0.3f + SWO * fabsf(sdyaw) * 0.6f;
                float mx = (ax + bx) * 0.5f, mz = (az + bz) * 0.5f;
                uint32_t wc = ((k >> 1) & 1) ? 0xc23a32u : 0xe8e8e8u;
                float lx = mx - nx * SWO, lz = mz - nz * SWO;
                float rx = mx + nx * SWO, rz = mz + nz * SWO;
                if (track_min_dist(lx, lz) >= KART_TRACK_HW + 0.35f)
                    obox(chunk_at(lx, lz), lx, lz, yaw, sblen, 0.85f, 0.42f, 0.0f, wc);
                if (track_min_dist(rx, rz) >= KART_TRACK_HW + 0.35f)
                    obox(chunk_at(rx, rz), rx, rz, yaw, sblen, 0.85f, 0.42f, 0.0f, wc);
            }
        }
    }
    /* linea de salida cuadriculada en s=0 (recta de playa) */
    {
        float sx, sz, tx, tz, nx, nz;
        kart_track_point(0.0f, &sx, &sz, &tx, &tz);
        track_normal_at(0.0f, &nx, &nz);
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 8; c++) {
                float t0 = -1.2f + (float)r * 0.8f, t1 = t0 + 0.8f;
                float a0 = -KART_TRACK_HW + (float)c * (2.0f * KART_TRACK_HW / 8.0f);
                float a1 = a0 + (2.0f * KART_TRACK_HW / 8.0f);
                tq(sx + tx * t0 + nx * a0, sz + tz * t0 + nz * a0,
                   sx + tx * t0 + nx * a1, sz + tz * t0 + nz * a1,
                   sx + tx * t1 + nx * a1, sz + tz * t1 + nz * a1,
                   sx + tx * t1 + nx * a0, sz + tz * t1 + nz * a0,
                   0.06f, ((r + c) & 1) ? 0x1d1d24u : 0xf5f5f0u);
            }
    }
    chunks_finish();
    build_buildings();
    track_built = 1;
}

/* nubes (BUILD 87): puffs de cajas achatadas que derivan lento */
static Mesh *cloud_mesh[3];
static Part cloud_parts[9];
static float cloud_bx[9], cloud_by[9], cloud_bz[9];
static int clouds_built = 0;
static void build_clouds(void) {
    if (clouds_built) return;
    clouds_built = 1;
    for (int i = 0; i < 3; i++) cloud_mesh[i] = mesh_new();
    obox(cloud_mesh[0], 0, 0, 0, 15.0f, 1.8f, 6.0f, 0.0f, 0xffffffu);
    obox(cloud_mesh[0], -2.5f, 0.8f, 0, 9.0f, 1.6f, 5.0f, 1.4f, 0xffffffu);
    obox(cloud_mesh[0], 3.0f, -0.6f, 0, 8.0f, 1.5f, 4.6f, 1.3f, 0xffffffu);
    obox(cloud_mesh[1], 0, 0, 0, 19.0f, 2.0f, 7.0f, 0.0f, 0xffffffu);
    obox(cloud_mesh[1], -4.0f, 1.0f, 0, 10.0f, 1.7f, 5.6f, 1.6f, 0xffffffu);
    obox(cloud_mesh[1], 4.5f, -1.0f, 0, 9.0f, 1.6f, 5.2f, 1.5f, 0xffffffu);
    obox(cloud_mesh[2], 0, 0, 0, 12.0f, 1.6f, 5.2f, 0.0f, 0xffffffu);
    obox(cloud_mesh[2], 1.5f, 0.6f, 0, 7.5f, 1.4f, 4.2f, 1.2f, 0xffffffu);
    for (int i = 0; i < 3; i++) mesh_bound(cloud_mesh[i]);
    static const float CX[9] = { -110, -55, 5, 70, 125, -80, 30, 95, -20 };
    static const float CY[9] = { 36, 44, 34, 48, 38, 46, 40, 35, 43 };
    static const float CZ[9] = { -30, 35, -55, 10, 55, 60, -20, -45, 25 };
    for (int i = 0; i < 9; i++) {
        cloud_bx[i] = CX[i]; cloud_by[i] = CY[i]; cloud_bz[i] = CZ[i];
        cloud_parts[i].mesh = cloud_mesh[i % 3];
        cloud_parts[i].node = 0;
        cloud_parts[i].tint = 0xffffffu;
    }
}

void kart_draw_track(float camx, float camy, float camz, float dt) {
    (void)camy;
    if (dt <= 0.0f) dt = 1.0f / 60.0f;   /* el avance va con dt real, no por frame dibujado */
    build_track();
    /* agua texturizada y animada (la misma del mar de los barcos
       del modo normal) sobre la franja sur, mas alla de la orilla */
    static float water_t = 0.0f;
    water_t += dt;
    r_draw_water_rect(-150.0f, 150.0f, 54.0f, 170.0f, water_t, camx, camz);
    r_draw_parts(track_nodes, track_parts, track_nparts);
    /* edificios: LOD por rangos + niebla (BUILD 91 afinado):
       completo <110, medio <230, caja simple hasta 340 (la niebla
       ya tapa todo a 330); mas alla ni se envia */
    static Part bdraw[BLD_MAX];
    int n = 0;
    for (int i = 0; i < nblds; i++) {
        Bld *b = &blds[i];
        float dx = b->x - camx, dz = b->z - camz;
        float d2 = dx * dx + dz * dz;
        if (d2 > 340.0f * 340.0f) continue;
        bdraw[n] = b->part;
        bdraw[n].mesh = (d2 < 110.0f * 110.0f) ? b->full
                      : (d2 < 230.0f * 230.0f) ? b->mid : b->far_m;
        n++;
    }
    if (n > 0) r_draw_parts(track_nodes, bdraw, n);
    /* nubes a la deriva (BUILD 87) */
    build_clouds();
    {
        static float cloud_drift = 0.0f;
        cloud_drift += 0.84f * dt;
        for (int i = 0; i < 9; i++) {
            float cx = cloud_bx[i] + cloud_drift;
            if (cx > 165.0f) cx -= 330.0f;
            mat4_compose(&cloud_parts[i].local,
                         v3(cx, cloud_by[i], cloud_bz[i]), v3(0, 0, 0), v3(1, 1, 1));
        }
        r_draw_parts(track_nodes, cloud_parts, 9);
    }
    /* cajas de madera de los atajos (animacion de rotura) */
    crates_update(dt);
    if (crate_n > 0) r_draw_parts(crate_nodes, crate_parts, crate_n);
    /* jalapeños verdes (BUILD 93) */
    kart_jalapenos_update(dt);
    r_draw_parts(jal_nodes, jal_parts, JAL_N * 2);
    /* personitas de la calle y la playa (4 mallas por cuadrante) */
    for (int i = 0; i < 4; i++) {
        if (!people_mesh[i] || people_mesh[i]->nf == 0) continue;
        Part pp;
        pp.mesh = people_mesh[i];
        pp.node = 0;
        pp.tint = 0xffffffu;
        mat4_ident(&pp.local);
        r_draw_parts(track_nodes, &pp, 1);
    }
}

/* ---------------- grilla / reset ---------------- */

static float wrap_seg_delta(float ds) {
    ds = fmodf(ds + (float)KART_TRACK_SEG * 1.5f, (float)KART_TRACK_SEG);
    if (ds < 0) ds += (float)KART_TRACK_SEG;
    return ds - (float)KART_TRACK_SEG * 0.5f;
}

static void kart_track_info(KartState *k, int init) {
    float sn, dist, anx, anz;
    track_nearest(k->x, k->z, &sn, &dist, &anx, &anz);
    if (init) {
        k->s_norm = sn;
        k->total_s = k->total0_s;
    } else {
        float prev_sn = k->s_norm;
        float ds = wrap_seg_delta(sn - k->s_norm);
        if (fabsf(ds) < (float)KART_TRACK_SEG * 0.3f) k->total_s += ds;
        else k->total_s = k->total0_s + ds;
        k->s_norm = sn;
        /* vuelta correcta (BUILD 80): hay que pasar por las 4
           puertas en orden (25%, 50%, 75% y la meta); atajar por
           el campo ya no escala vueltas */
        static const float GATE_POS[4] = { 0.25f, 0.5f, 0.75f, 0.0f };
        float frac = sn / (float)KART_TRACK_SEG;
        int g = k->gate_next;
        if (g >= 0 && g < 4) {
            float gd = fabsf(frac - GATE_POS[g]);
            if (gd > 0.5f) gd = 1.0f - gd;
            if (g == 3) {
                /* BUILD 84: la meta cuenta solo al CRUZAR s=0 hacia
                   adelante (antes disparaba ~10 muestras antes) */
                if (prev_sn > (float)KART_TRACK_SEG * 0.85f &&
                    sn < (float)KART_TRACK_SEG * 0.15f) {
                    k->lap++;
                    k->last_lap_t = k->race_t;
                    k->gate_next = 0;
                    /* las cajas rotas NO vuelven (BUILD 88) */
                }
            } else if (gd < 0.055f) {
                k->gate_next = g + 1;
            }
        }
    }
    if (!init) {
        /* paredes-bordillo (BUILD 84): el kart solo puede estar
           dentro de la UNION de corredores (principal o atajos);
           fuera de ambos se lo devuelve al borde mas cercano.
           Asi no hay fugas por las bocas hacia el campo ni entre
           edificios, y las paredes visuales pueden tener huecos. */
        const float lim = KART_TRACK_HW + 0.85f;
        float exM = fabsf(last_main_sd) - lim;
        float exS = last_sc_found ? fabsf(last_sc_sd) - lim : 1e9f;
        if (exM > 0.0f && exS > 0.0f) {
            float sgn, vn;
            if (exM < exS && exM < 6.0f) {
                sgn = last_main_sd >= 0 ? 1.0f : -1.0f;
                k->x -= last_main_nx * sgn * exM;
                k->z -= last_main_nz * sgn * exM;
                vn = (k->vx * last_main_nx + k->vz * last_main_nz) * sgn;
                if (vn > 0) { k->vx -= last_main_nx * sgn * vn; k->vz -= last_main_nz * sgn * vn; }
                dist = lim * sgn;
            } else if (exS < 6.0f) {
                sgn = last_sc_sd >= 0 ? 1.0f : -1.0f;
                k->x -= last_sc_nx * sgn * exS;
                k->z -= last_sc_nz * sgn * exS;
                vn = (k->vx * last_sc_nx + k->vz * last_sc_nz) * sgn;
                if (vn > 0) { k->vx -= last_sc_nx * sgn * vn; k->vz -= last_sc_nz * sgn * vn; }
                dist = lim * sgn;
            }
        }
    }
    k->off_dist = dist;
    k->on_shortcut = last_on_shortcut;
    float tx, tz;
    kart_track_point(sn, NULL, NULL, &tx, &tz);
    k->wrongway = (k->vx * tx + k->vz * tz < -3.0f);
}

void kart_grid_place(KartState *k, int idx) {
    /* BUILD 93: grilla sobre la recta del s=0 (antes salia tras la
       kink del 187, torcido); fila 1 centro, fila 2 a los lados */
    static const float GS[3] = { 3.0f, 1.2f, 1.2f };
    static const float GL[3] = { 0.0f, -2.0f, 2.0f };
    if (idx < 0 || idx > 2) idx = 0;
    float sn = GS[idx];
    float s_wrapped = sn < 0 ? sn + (float)KART_TRACK_SEG : sn;
    float cx, cz, nx, nz;
    kart_track_point(s_wrapped, &cx, &cz, NULL, NULL);
    track_normal_at(s_wrapped, &nx, &nz);
    k->x = cx + nx * GL[idx];
    k->z = cz + nz * GL[idx];
    k->y = 0; k->vx = k->vz = k->vy = 0;
    k->yaw = kart_track_yaw_at(s_wrapped);
    k->total_s = k->total0_s = sn;
    k->s_norm = s_wrapped;
    k->lap = 0; k->last_lap_t = 0; k->race_t = 0;
    k->gate_next = 0; k->on_shortcut = 0;
    k->drift_level = 0; k->drift_time = 0; k->drifting = 0;
    k->boost_t = 0; k->boost_pow = 0; k->boost_level = 0;
    k->spin_t = 0; k->spin_phase = 0; k->slam_air = 0;
    k->spin_total = 0; k->spin_turns = 0; k->squash_t = 0;
    k->speed_mod = 1.0f;
    k->ai_drift = 1;      /* default IA; la CPU de carrera lo sortea */
    k->ai_shortcut = 0;
    k->shove_cd = 0; k->invuln_t = 0; k->finished = 0; k->finish_t = 0;
    kart_track_info(k, 1);
    kart_sync_nodes(k);
}

void kart_reset(KartState *k, int car, int grid_idx) {
    memset(k, 0, sizeof(*k));
    kart_instance_init(k, car);
    kart_grid_place(k, grid_idx);
}

/* ---------------- fisica ----------------
   Derrape (pedido): R apreta = salto chico; mantenido + girando a
   un lado = derrape que carga fuego: 0.5 s nivel 1 (amarillo),
   1.1 s nivel 2 (verde), 1.8 s nivel 3 (rojo). Soltar R dispara
   el impulso segun el nivel. Si pasa de 2.6 s en derrape, trompo:
   gira 360 y la velocidad va a 0. */

void kart_start_spin(KartState *k, float dur, float turns) {
    k->spin_t = dur;
    k->spin_total = dur;
    k->spin_turns = turns;
    k->spin_phase = 0;
    k->drifting = 0; k->drift_level = 0; k->drift_time = 0;
}

static void kart_update_step(KartState *k, const KartInput *in, float dt);

void kart_update(KartState *k, const KartInput *in, float dt) {
    /* subpasos de <=50 ms: a bajo framerate la carrera ya no va a camara lenta */
    int steps;
    if (dt <= 0.0f) return;
    steps = (int)(dt / 0.05f);
    if (steps < 1) steps = 1;
    if (steps > 4) steps = 4;
    float sdt = dt / (float)steps;
    for (int s = 0; s < steps; s++) kart_update_step(k, in, sdt);
}

static void kart_update_step(KartState *k, const KartInput *in, float dt) {
    if (dt <= 0.0f) return;
    k->race_t += dt;
    if (k->squash_t > 0) k->squash_t -= dt;
    if (k->shove_cd > 0) k->shove_cd -= dt;
    if (k->invuln_t > 0) k->invuln_t -= dt;
    if (k->boost_t > 0) { k->boost_t -= dt; if (k->boost_t <= 0) k->boost_level = 0; }

    if (k->spin_t > 0.0f) {
        /* trompo: gira sobre su eje y se detiene */
        float dir = (k->drift_dir >= 0) ? 1.0f : -1.0f;
        float w = (k->spin_total > 0.01f && k->spin_turns > 0.0f)
                ? 6.2831853f * k->spin_turns / k->spin_total
                : 6.2831853f / 1.15f;
        k->yaw += w * dt * dir;
        k->spin_phase += w * dt;
        float dec = expf(-2.9f * dt);
        k->vx *= dec; k->vz *= dec;
        k->spin_t -= dt;
        if (k->spin_t <= 0) {
            k->spin_t = 0;
            k->drifting = 0; k->drift_level = 0; k->drift_time = 0;
            k->vx = 0; k->vz = 0;
        }
    } else {
        /* direccion suavizada (visual del volante/ruedas) */
        float st = clampf(in->steer, -1.0f, 1.0f);
        float dsteer = clampf(st - k->steer, -9.0f * dt, 9.0f * dt);
        k->steer += dsteer;

        float fx0 = sinf(k->yaw), fz0 = cosf(k->yaw);
        float rx0 = cosf(k->yaw), rz0 = -sinf(k->yaw);
        float vf = k->vx * fx0 + k->vz * fz0;
        float vr = k->vx * rx0 + k->vz * rz0;
        int grounded = (k->y <= 0.01f && k->vy <= 0.0f);
        int onroad = fabsf(k->off_dist) <= KART_TRACK_HW + 0.25f;

        /* R: salto chico (+ inicio de derrape si gira) */
        if (in->hop_pressed && grounded && fabsf(vf) > 5.0f &&
            fabsf(in->steer) > 0.25f) {
            k->vy = 4.3f;
            k->drifting = 1;
            k->drift_dir = in->steer > 0 ? 1.0f : -1.0f;
            k->drift_time = 0;
            k->drift_level = 0;
        } else if (in->hop_pressed && grounded && k->y <= 0.01f) {
            k->vy = 3.6f;    /* saltito sin derrape */
        }

        if (k->drifting) {
            if (!in->hop_held) {
                /* soltar: impulso segun nivel de fuego */
                if (k->drift_level > 0) {
                    k->boost_level = k->drift_level;
                    k->boost_pow = (k->drift_level == 1) ? 4.5f
                                 : (k->drift_level == 2) ? 7.5f : 11.0f;
                    k->boost_t = (k->drift_level == 1) ? 0.75f
                               : (k->drift_level == 2) ? 1.15f : 1.65f;
                }
                k->drifting = 0; k->drift_level = 0; k->drift_time = 0;
            } else if (in->steer * k->drift_dir < -0.55f || fabsf(vf) < 3.0f) {
                k->drifting = 0; k->drift_level = 0; k->drift_time = 0;
            } else {
                k->drift_time += dt * (onroad ? 1.0f : 0.45f);
                k->drift_level = k->drift_time < 0.5f ? 0
                               : k->drift_time < 1.1f ? 1
                               : k->drift_time < 1.8f ? 2 : 3;
                if (k->drift_time > 2.6f) {
                    /* ¡se paso del nivel 3: trompo! */
                    kart_start_spin(k, 1.15f, 1.0f);
                    k->drifting = 0;
                    k->boost_t = 0; k->boost_level = 0;
                }
            }
        }

        /* giro: tasas segun velocidad; el derrape gira mas cerrado */
        float spd = fabsf(vf);
        float sf = clampf(spd / 5.0f, 0.0f, 1.0f);
        if (k->y > 0.03f) sf *= 0.4f;
        float turn = in->steer * 2.0f * sf / (1.0f + spd * 0.045f);
        if (k->drifting)
            turn += k->drift_dir * 1.15f * sf / (1.0f + spd * 0.02f);
        k->yaw += turn * dt;
        if (k->drifting && (k->vx * k->vx + k->vz * k->vz) > 1.0f) {
            /* BUILD 92: el derrape no rota mas de 45° sobre la marcha */
            float head = atan2f(k->vx, k->vz);
            float diff = head - k->yaw;
            while (diff > 3.14159f) diff -= 6.28318f;
            while (diff < -3.14159f) diff += 6.28318f;
            if (diff > 0.7853981f) k->yaw = head - 0.7853981f;
            else if (diff < -0.7853981f) k->yaw = head + 0.7853981f;
        }

        /* recomponer velocidad con el nuevo rumbo */
        float fx = sinf(k->yaw), fz = cosf(k->yaw);
        float rx = cosf(k->yaw), rz = -sinf(k->yaw);
        vf = k->vx * fx + k->vz * fz;
        vr = k->vx * rx + k->vz * rz;

        /* motor / freno */
        const KartAsset *ka = kasset(k);
        float maxsp = onroad ? ka->topsp : ka->topsp * 0.44f;
        {   /* BUILD 93: factor IA (rubber-band), 1 si no aplica */
            float sm = k->speed_mod;
            if (sm > 0.4f && sm < 1.6f) maxsp *= sm;
        }
        float accel = 13.5f * ka->accel_f * (onroad ? 1.0f : 0.55f);
        if (k->drifting) accel *= 0.55f;
        if (k->boost_t > 0) { maxsp += k->boost_pow; accel += k->boost_pow * 2.2f; }
        if (in->throttle > 0.0f) {
            /* sin esto el tope quedaba en ~25: el empuje solo actua
               por debajo de la velocidad maxima del tramo */
            if (vf < maxsp) vf += accel * clampf(in->throttle, 0, 1) * dt;
        }
        else vf *= expf(-0.55f * dt);
        if (vf > maxsp) vf -= (vf - maxsp) * (1.0f - expf(-1.6f * dt));
        if (in->brake > 0.0f) {
            if (vf > 0.4f) vf -= 20.0f * dt * clampf(in->brake, 0, 1);
            else vf -= 8.0f * dt;
            if (vf < -5.0f) vf = -5.0f;
        }
        if (!onroad) vf *= expf(-0.8f * dt);

        /* agarre lateral: firme manejando, flojo derrapando */
        float grip = (k->y > 0.03f) ? 0.4f : (k->drifting ? 2.6f : 7.5f);
        vr *= expf(-grip * dt);

        k->vx = fx * vf + rx * vr;
        k->vz = fz * vf + rz * vr;
        float asp = kasset(k)->wheel_rr > 0.01f
                  ? kasset(k)->wheel_rr : 0.38f;
        k->wheel_spin += vf / asp * dt;
    }

    /* integracion + gravedad del saltito */
    {
        if (k->y > k->air_h) k->air_h = k->y;
        k->x += k->vx * dt;
        k->z += k->vz * dt;
        if (k->y > 0.0f || k->vy != 0.0f) {
            k->y += k->vy * dt;
            k->vy -= 19.0f * dt;
            if (k->y <= 0.0f) {
                k->y = 0; k->vy = 0;
                if (k->air_h > 0.35f) k->squash_t = 0.18f;   /* CTR: aplastado */
                k->air_h = 0.0f;
            }
        }
    }

    kart_track_info(k, 0);
    crates_touch(k);
    jalapenos_touch(k);

    /* borde suave del circuito de pruebas (pasto celeste ancho) */
    if (fabsf(k->off_dist) > KART_TRACK_HW + 4.5f) {
        float cx, cz, nx, nz, sgn;
        kart_track_point(k->s_norm, &cx, &cz, NULL, NULL);
        track_normal_at(k->s_norm, &nx, &nz);
        sgn = k->off_dist >= 0 ? 1.0f : -1.0f;
        float lim = KART_TRACK_HW + 4.5f;
        k->x = cx + nx * lim * sgn;
        k->z = cz + nz * lim * sgn;
        float vn = k->vx * nx + k->vz * nz;
        if (vn * sgn > 0) { k->vx -= nx * vn; k->vz -= nz * vn; }
        k->off_dist = lim * sgn;
    }

    kart_sync_nodes(k);
}

void kart_ai_input(const KartState *k, float t, float seed, KartInput *out) {
    memset(out, 0, sizeof(*out));
    float s = k->s_norm + 4.5f;
    float px, pz, tx, tz, nx, nz;
    kart_track_point(s, &px, &pz, &tx, &tz);
    track_normal_at(s, &nx, &nz);
    float lat = sinf(t * 0.30f + seed * 9.0f) * 2.2f;
    px += tx * 1.5f + nx * lat;
    pz += tz * 1.5f + nz * lat;
    /* BUILD 93: la CPU eligio antes de la carrera si toma atajos;
       adentro de uno apunta al tramo siguiente de su camino */
    build_shortcuts();
    if (k->ai_shortcut && k->on_shortcut) {
        float best = 1e18f; int bsc = 0, bi = 0;
        for (int sc = 0; sc < 2; sc++)
            for (int j = 0; j < SC_NPTS; j++) {
                float dx = k->x - shortcuts[sc].x[j];
                float dz = k->z - shortcuts[sc].z[j];
                float d = dx * dx + dz * dz;
                if (d < best) { best = d; bsc = sc; bi = j; }
            }
        int tj = bi + 3;
        if (tj > SC_NPTS - 1) tj = SC_NPTS - 1;
        px = shortcuts[bsc].x[tj];
        pz = shortcuts[bsc].z[tj];
    } else if (k->ai_shortcut) {
        for (int sc = 0; sc < 2; sc++) {
            float ds = shortcuts[sc].s0 - k->s_norm;
            while (ds < 0.0f) ds += (float)KART_TRACK_SEG;
            while (ds >= (float)KART_TRACK_SEG) ds -= (float)KART_TRACK_SEG;
            if (ds >= 14.0f) continue;
            float dx = k->x - shortcuts[sc].x[1];
            float dz = k->z - shortcuts[sc].z[1];
            if (dx * dx + dz * dz > 20.0f * 20.0f) continue;
            px = shortcuts[sc].x[3];
            pz = shortcuts[sc].z[3];
            break;
        }
    }
    float des = atan2f(px - k->x, pz - k->z);
    float diff = atan2f(sinf(des - k->yaw), cosf(des - k->yaw));
    out->steer = clampf(diff * 1.9f, -1.0f, 1.0f);
    out->throttle = fabsf(diff) > 1.2f ? 0.35f : 1.0f;
    out->brake = fabsf(diff) > 1.5f ? 1.0f : 0.0f;
    float dy1 = kart_track_yaw_at(s + 3.0f) - kart_track_yaw_at(k->s_norm);
    dy1 = atan2f(sinf(dy1), cosf(dy1));
    float vf = kart_forward_speed(k);
    /* derrape solo si esta CPU lo eligio (BUILD 93) */
    out->hop_held = (k->ai_drift && fabsf(dy1) > 0.50f && vf > 10.5f &&
                     fabsf(out->steer) > 0.5f) ? 1 : 0;
}
float kart_collide(KartState *a, KartState *b) {
    float dx = b->x - a->x, dz = b->z - a->z;
    float d2 = dx * dx + dz * dz;
    const float R = 1.84f;
    if (d2 >= R * R || d2 < 1e-8f) return 0.0f;
    float d = sqrtf(d2);
    float nx = dx / d, nz = dz / d;
    float push = (R - d) * 0.5f;
    a->x -= nx * push; a->z -= nz * push;
    b->x += nx * push; b->z += nz * push;
    float van = a->vx * nx + a->vz * nz;
    float vbn = b->vx * nx + b->vz * nz;
    float impact = van - vbn;
    if (impact <= 0) return 0.0f;
    float avg = 0.5f * (van + vbn);
    float na = avg - (van - avg) * 0.35f;
    float nb = avg + (vbn - avg) * 0.35f;
    a->vx += nx * (na - van); a->vz += nz * (na - van);
    b->vx += nx * (nb - vbn); b->vz += nz * (nb - vbn);
    /* actualizar progreso tras la separacion */
    kart_track_info(a, 0);
    kart_track_info(b, 0);
    return impact;
}

void kart_apply_impulse(KartState *k, float dx, float dz, float pow,
                        float hop_vy) {
    float l = sqrtf(dx * dx + dz * dz) + 1e-8f;
    k->vx += dx / l * pow;
    k->vz += dz / l * pow;
    if (hop_vy > k->vy) k->vy = hop_vy;
    k->invuln_t = 0.6f;
}
