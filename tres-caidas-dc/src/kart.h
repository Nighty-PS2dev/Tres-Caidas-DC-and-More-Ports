#ifndef KART_H
#define KART_H

#include "render.h"
#include "rig.h"

/* ===== Carreras de Karts (BUILD 79/80): 7 autos abiertos rojos,
   fisica arcade con derrape de 3 niveles (amarillo/verde/rojo) +
   trompo, camara trasera. BUILD 80: primera pista real "Acapulco"
   (playa, arena movediza, edificios grises; LOD+culling por sectores)
   y vuelta validada por 4 puertas. Los OBJETOS con L todavia no
   existen (solo empujon lateral y salto fuerte L+ARR). */

#define KART_CAR_COUNT 7
#define KART_TRACK_SEG 192         /* muestras del circuito Acapulco */
#define KART_TRACK_HW 7.0f         /* mitad del ancho (calles grandes, BUILD 82) */

extern const char *KART_NAMES[KART_CAR_COUNT];
extern const char *KART_FLAVOR[KART_CAR_COUNT];

/* nodos del rig de cada auto (mismo layout en los 7 modelos) */
#define KART_N_ROOT  0
#define KART_N_FLST  1   /* direccion rueda delantera izquierda */
#define KART_N_FLSP  2   /* giro de esa rueda */
#define KART_N_FRST  3
#define KART_N_FRSP  4
#define KART_N_RLSP  5
#define KART_N_RRSP  6
#define KART_N_WHEEL 7   /* volante del cockpit */
#define KART_N_FLAME 8   /* llama de derrape/boost (escala por instancia) */
#define KART_NODE_COUNT 9

#define KART_MAX_PARTS 208
#define KART_MAX_POOL 208

/* ===== pintura/tuning por jugador (BUILD 86) ===== */
#define KART_COLOR_COUNT 15
#define KART_STYLE_COUNT 5
#define KART_PART_COUNT  10
#define KART_PAINT_SLOTS 3
extern const char *KART_COLOR_NAMES[KART_COLOR_COUNT];
extern const char *KART_STYLE_NAMES[KART_STYLE_COUNT];
extern const char *KART_STYLE_FLAVOR[KART_STYLE_COUNT];
extern const char *KART_PART_NAMES[KART_PART_COUNT];
extern const char *KART_PART_FLAVOR[KART_PART_COUNT];
/* estilos: 0 liso, 1 llamas, 2 puntos, 3 rayas, 4 salpicadura */
/* piezas (bits): 0 aleron GT, 1 ala rally, 2 cola de pato, 3 labio,
   4 toma de aire, 5 ventilaciones, 6 faldones, 7 escape doble,
   8 escape vertical, 9 tanques laterales */
uint32_t kart_color_rgb(int color);
int kart_top_kmh(int car);
/* registra la configuracion de pintura de un slot (0..2); el asset
   variante se (re)construye perezosamente al dibujarlo */
void kart_set_paint(int slot, int car, int color, int style, int parts);
/* foco local de una pieza para la camara del vestidor: punto del
   auto (lx,ly,lz), direccion de camara (dx,dy,dz) y distancia */
void kart_part_focus(int car, int part,
                     float *lx, float *ly, float *lz,
                     float *dx, float *dy, float *dz, float *dist);

typedef struct {
    Mesh *pool[KART_MAX_POOL];
    int npool;
    Part parts[KART_MAX_PARTS];
    int nparts;
    float len, wid;                 /* largo/ancho aprox (sombra, empuje) */
    float wheel_fz, wheel_rz;       /* z de ejes delantero/trasero */
    float wheel_x;                  /* trocha (x de las ruedas) */
    float wheel_rf, wheel_rr;
    float seat_z;                   /* z del asiento del piloto */
    float steer_pos[3];             /* centro del volante */
    float flame_pos[3];             /* salida de la llama */
    float floor_y;                  /* piso del cockpit */
    Mesh *flame_mesh;
    int has_wheels;
    float topsp;                    /* velocidad maxima en asfalto */
    float accel_f;                  /* factor de aceleracion (1 = base) */
} KartAsset;

typedef struct {
    int car;
    /* posicion / velocidad (mundo; forward = (sin yaw, cos yaw)) */
    float x, y, z, yaw;
    float vx, vz, vy;
    /* direccion */
    float steer;                    /* -1..1 suavizado (visual) */
    float wheel_spin;
    /* derrape */
    int drifting;
    float drift_dir;                /* -1 izq, +1 der */
    float drift_time;
    int drift_level;                /* 0..3 (amarillo/verde/rojo) */
    float boost_t;                  /* impulso tras soltar el derrape */
    float boost_pow;
    int boost_level;
    /* trompo al pasarse del nivel 3 */
    float spin_t;                   /* >0: girando hasta parar */
    /* progreso en la pista */
    float s_norm;                   /* muestra mas cercana 0..SEG */
    float total_s;                  /* progreso continuo (vueltas) */
    float total0_s;
    float off_dist;                 /* distancia al centro (neg: adentro) */
    int lap;                        /* vueltas completadas (por puertas) */
    int gate_next;                  /* 0: 25%  1: 50%  2: 75%  3: meta */
    int on_shortcut;                /* 1 si va por un atajo (verde) */
    int paint;                      /* slot de pintura 0..2 o -1 (base) */
    float last_lap_t;
    int finished;
    float finish_t;
    float race_t;
    /* acciones L */
    float shove_cd;
    int slam_air;                   /* salto fuerte en el aire: explota al caer */
    float spin_phase;
    float spin_total, spin_turns;   /* trompo: duracion y giros totales */
    float squash_t;                 /* estirado CTR: aplastado al caer */
    float air_h;                    /* altura maxima del salto actual */
    float speed_mod;                /* rubber-band IA (1 = normal) */
    int ai_shortcut;                /* CPU: eligio tomar atajos */
    int ai_drift;                   /* CPU: eligio usar derrape */
    float ai_jump_t;                /* CPU: cuenta para saltar rara vez */
    float invuln_t;                 /* gracia tras un empujon recibido */
    int wrongway;
    Node nodes[KART_NODE_COUNT];
} KartState;

typedef struct {
    float steer;        /* -1 izquierda .. +1 derecha */
    float throttle;     /* 0..1 (A) */
    float brake;        /* 0..1 (B) */
    int hop_held;       /* R mantenido */
    int hop_pressed;    /* flanco de R */
    int act_held;       /* L mantenido */
    int act_pressed;    /* flanco de L */
    int aim_left, aim_right, aim_up, aim_down;
} KartInput;

/* assets (se construyen una vez, perezoso) */
const KartAsset *kart_asset(int car);
const KartAsset *kart_paint_asset(int slot);
int kart_asset_parts(int car);

/* instancia: enlaza nodos segun el modelo elegido */
void kart_instance_init(KartState *k, int car);
/* grilla de salida: idx 0..2 (fila 1 centro, fila 2 izq/der) */
void kart_grid_place(KartState *k, int idx);
void kart_reset(KartState *k, int car, int grid_idx);
/* aplica x/y/z/yaw/giros a los nodos (llamar tras kart_update) */
void kart_sync_nodes(KartState *k);
/* dibuja el auto (usa los nodos de la instancia) */
int kart_draw(KartState *k);
/* llama de derrape/boost; 0 si no aplica. color por nivel 1..3 */
int kart_draw_flame(KartState *k, float t);
/* sombra orientada (lista TR) */
void kart_draw_shadow(KartState *k);

/* pista: punto/tangente analiticos (s en segmentos 0..SEG, envuelto) */
void kart_track_point(float s, float *x, float *z, float *tx, float *tz);
float kart_track_yaw_at(float s);
/* idem + limites del circuito (minimapa) */
void kart_track_bounds(float *minx, float *maxx, float *minz, float *maxz);
/* dibuja el escenario completo; cam = ojo de camara (LOD/culling) */
void kart_draw_track(float camx, float camy, float camz, float dt);
int kart_crates_flying(void);   /* cajas rotas/volando (BUILD 83) */
void kart_crates_reset(void);     /* cajas enteras otra vez (B88) */
void kart_set_shadow_floor(float y); /* piso de la sombra (B89) */

/* fisica principal (un paso; dt clamp interno) */
void kart_update(KartState *k, const KartInput *in, float dt);
/* identidad del auto para la IA */
void kart_ai_input(const KartState *k, float t, float seed, KartInput *out);
/* colision entre dos karts: devuelve velocidad de impacto (0 si no hubo) */
float kart_collide(KartState *a, KartState *b);
/* trompo sobre el eje: duracion (s) y giros totales (BUILD 93) */
void kart_start_spin(KartState *k, float dur, float turns);
/* jalapeños verdes (BUILD 93): pads de velocidad con respawn 8 s */
void kart_jalapenos_reset(void);
void kart_jalapenos_update(float dt);
int kart_jalapenos_active(void);
/* impulso externo (empujones L): dirx/dirz unitaria aprox, pow en u/s */
void kart_apply_impulse(KartState *k, float dx, float dz, float pow,
                        float hop_vy);

static inline float kart_forward_speed(const KartState *k) {
    return k->vx * sinf(k->yaw) + k->vz * cosf(k->yaw);
}
static inline float kart_speed(const KartState *k) {
    return sqrtf(k->vx * k->vx + k->vz * k->vz);
}

#endif
