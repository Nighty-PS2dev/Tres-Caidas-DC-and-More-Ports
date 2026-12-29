#ifndef MESH_H
#define MESH_H

#include <stdint.h>

typedef struct { float x, y, z; } MVert;

/* cara de 3 o 4 vertices (n), color rgb por cara */
typedef struct {
    uint16_t i0, i1, i2, i3;
    uint8_t n;
    uint32_t rgb; /* 0x00RRGGBB */
    float nx, ny, nz;   /* normal local unitaria (cache en mesh_bound) */
} MFace;

/* strip de TA: secuencia de indices de vertices, un solo prim */
typedef struct {
    int off;        /* offset en sidx */
    int len;        /* cantidad de vertices */
    uint32_t rgb;
} MStrip;

typedef struct {
    MVert *v;
    int nv, vcap;
    MFace *f;
    int nf, fcap;
    MStrip *s;
    int ns, scap;
    int *sidx;
    int sidx_n, sidx_cap;
    /* bounds en espacio de malla (para culling por esfera, F7) */
    float bcx, bcy, bcz, br;
    int bok;
} Mesh;

/* recalcula y cachea el bounding sphere de la malla (una sola vez:
   las mallas del port son inmutables tras construirse) */
void mesh_bound(Mesh *m);

Mesh *mesh_new(void);
void mesh_free(Mesh *m);
int mesh_quad(Mesh *m, int a, int b, int c, int d, uint32_t rgb);
/* agrega un vertice y devuelve su indice (para quads ad-hoc) */
int mesh_add_vert(Mesh *m, float x, float y, float z);
int mesh_tri(Mesh *m, int a, int b, int c, uint32_t rgb);
/* registra un strip (una sola primitiva de TA) */
void mesh_strip(Mesh *m, const int *idx, int n, uint32_t rgb);

/* hexagonal: losa del ring (top + faldon), circumradio 1, grosor th */
void mesh_hex_tile(Mesh *m, uint32_t top, uint32_t skirt);

/* caja centrada en el origen */
void mesh_box(Mesh *m, float w, float h, float d, uint32_t rgb);
void mesh_box6(Mesh *m, float w, float h, float d,
               uint32_t front, uint32_t back, uint32_t left,
               uint32_t right, uint32_t top, uint32_t bottom);

/* tubo/cono con pivot ARRIBA (origen) extendiendose hacia -Y.
   rb = radio abajo (y=-h), rt = radio arriba (y=0).
   top_cap: tapa superior en Abanico (tris). */
void mesh_taper(Mesh *m, float rb, float rt, float h, int seg,
                uint32_t rgb_side, uint32_t rgb_top, int top_cap);

/* ==== F3: primitivas del original ==== */
/* esfera UV con polos en +/-Y (we del original) */
void mesh_uv_sphere(Mesh *m, float rad, int c, int r, uint32_t rgb);
/* tubo/cono entre dos puntos con tapas (Hi del original) */
void mesh_seg_tube(Mesh *m, const float p0[3], const float p1[3],
                   float rb, float rt, int seg, uint32_t rgb);
/* revolucion de un perfil (radio, altura) alrededor de Y (so del original) */
void mesh_lathe(Mesh *m, const float pts[][2], int np, int seg, uint32_t rgb);

/* ==== losa del ring (port de Nv/Cv del original) ==== */
void mesh_hex_top(Mesh *m, uint32_t rgb);          /* top circum 1, UV por mundo */
void mesh_hex_skirt(Mesh *m, uint32_t side, uint32_t dark);
void mesh_cracks(Mesh *m);                          /* grietas de tinta (dmg) */
void mesh_disc(Mesh *m, float r, uint32_t rgb);     /* disco plano central */
void mesh_dots(Mesh *m, float r, uint32_t rgb);     /* cluster de 3 puntos */

#endif
