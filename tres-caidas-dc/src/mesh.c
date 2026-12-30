#include "mesh.h"
#include "math3d.h"
#include <stdlib.h>
#include <string.h>

Mesh *mesh_new(void) {
    Mesh *m = (Mesh *)malloc(sizeof(Mesh));
    if (!m) return NULL;
    m->v = NULL; m->nv = m->vcap = 0;
    m->f = NULL; m->nf = m->fcap = 0;
    m->s = NULL; m->ns = m->scap = 0;
    m->sidx = NULL; m->sidx_n = m->sidx_cap = 0;
    m->bcx = m->bcy = m->bcz = m->br = 0.0f;
    m->bok = 0;   /* BUILD 83: malloc sin inicializar dejaba bok en
                     basura -> mesh_bound nunca corria y el culling
                     descartaba la malla entera (paredes invisibles) */
    return m;
}

void mesh_free(Mesh *m) {
    if (!m) return;
    free(m->v);
    free(m->f);
    free(m->s);
    free(m->sidx);
    free(m);
}

void mesh_strip(Mesh *m, const int *idx, int n, uint32_t rgb) {
    if (n < 3 || !idx || !m) return;
    if (m->ns >= m->scap) {
        int nc = m->scap ? m->scap * 2 : 8;
        MStrip *np = (MStrip *)realloc(m->s, sizeof(MStrip) * nc);
        if (!np) return;   /* sin memoria: se saltea la tira, la malla queda como estaba */
        m->s = np; m->scap = nc;
    }
    if (m->sidx_n + n > m->sidx_cap) {
        int nc = m->sidx_cap ? m->sidx_cap * 2 : 64;
        while (m->sidx_n + n > nc) nc *= 2;
        int *np = (int *)realloc(m->sidx, sizeof(int) * nc);
        if (!np) return;
        m->sidx = np; m->sidx_cap = nc;
    }
    MStrip *st = &m->s[m->ns++];
    st->off = m->sidx_n;
    st->len = n;
    st->rgb = rgb;
    for (int i = 0; i < n; i++)
        m->sidx[m->sidx_n++] = idx[i];
}

static MVert *mesh_vert(Mesh *m, float x, float y, float z) {
    if (!m) return NULL;
    if (m->nv >= m->vcap) {
        int nc = m->vcap ? m->vcap * 2 : 16;
        MVert *np = (MVert *)realloc(m->v, sizeof(MVert) * nc);
        if (!np) return NULL;
        m->v = np; m->vcap = nc;
    }
    MVert *v = &m->v[m->nv++];
    v->x = x; v->y = y; v->z = z;
    return v;
}

static void mesh_face(Mesh *m, MFace face) {
    if (!m) return;
    if (m->nf >= m->fcap) {
        int nc = m->fcap ? m->fcap * 2 : 16;
        MFace *np = (MFace *)realloc(m->f, sizeof(MFace) * nc);
        if (!np) return;
        m->f = np; m->fcap = nc;
    }
    m->f[m->nf++] = face;
}

int mesh_add_vert(Mesh *m, float x, float y, float z) {
    MVert *v = mesh_vert(m, x, y, z);
    return v ? (int)(v - m->v) : -1;
}

int mesh_quad(Mesh *m, int a, int b, int c, int d, uint32_t rgb) {
    if (!m) return -1;
    MFace f;
    f.i0 = a; f.i1 = b; f.i2 = c; f.i3 = d;
    f.n = 4; f.rgb = rgb;
    mesh_face(m, f);
    return m->nf - 1;
}

int mesh_tri(Mesh *m, int a, int b, int c, uint32_t rgb) {
    if (!m) return -1;
    MFace f;
    f.i0 = a; f.i1 = b; f.i2 = c; f.i3 = c;
    f.n = 3; f.rgb = rgb;
    mesh_face(m, f);
    return m->nf - 1;
}

void mesh_hex_tile(Mesh *m, uint32_t top, uint32_t skirt) {
    if (!m) return;
    const float th = 0.12f;
    const float gap = 0.93f;   /* separacion visible entre losas (como el original) */
    int top0 = m->nv;
    /* hex pointy-top: vertices a 30 + 60k grados */
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * (float)M_PI / 3.0f;
        mesh_vert(m, cosf(a) * gap, 0.0f, sinf(a) * gap);
    }
    int bot0 = m->nv;
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * (float)M_PI / 3.0f;
        mesh_vert(m, cosf(a) * gap, -th, sinf(a) * gap);
    }
    int c = m->nv;
    mesh_vert(m, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 6; i++) {
        int j = (i + 1) % 6;
        mesh_tri(m, c, top0 + i, top0 + j, top);
        mesh_quad(m, top0 + j, top0 + i, bot0 + i, bot0 + j, skirt);
    }
}

void mesh_box(Mesh *m, float w, float h, float d, uint32_t rgb) {
    mesh_box6(m, w, h, d, rgb, rgb, rgb, rgb, rgb, rgb);
}

void mesh_box6(Mesh *m, float w, float h, float d,
               uint32_t front, uint32_t back, uint32_t left,
               uint32_t right, uint32_t top, uint32_t bottom) {
    if (!m) return;
    int b0 = m->nv;
    float hw = w * 0.5f, hh = h * 0.5f, hd = d * 0.5f;
    /* 0 frente-abajo-izq, 1 frente-abajo-der, 2 frente-arriba-der, 3 frente-arriba-izq
       4 atras-abajo-izq,  5 atras-abajo-der,  6 atras-arriba-der,  7 atras-arriba-izq */
    mesh_vert(m, -hw, -hh,  hd);
    mesh_vert(m,  hw, -hh,  hd);
    mesh_vert(m,  hw,  hh,  hd);
    mesh_vert(m, -hw,  hh,  hd);
    mesh_vert(m, -hw, -hh, -hd);
    mesh_vert(m,  hw, -hh, -hd);
    mesh_vert(m,  hw,  hh, -hd);
    mesh_vert(m, -hw,  hh, -hd);
    mesh_quad(m, b0 + 0, b0 + 1, b0 + 2, b0 + 3, front);  /* +z */
    mesh_quad(m, b0 + 5, b0 + 4, b0 + 7, b0 + 6, back);   /* -z */
    mesh_quad(m, b0 + 1, b0 + 5, b0 + 6, b0 + 2, right);  /* +x */
    mesh_quad(m, b0 + 4, b0 + 0, b0 + 3, b0 + 7, left);   /* -x */
    mesh_quad(m, b0 + 3, b0 + 2, b0 + 6, b0 + 7, top);    /* +y */
    mesh_quad(m, b0 + 4, b0 + 5, b0 + 1, b0 + 0, bottom); /* -y */
}

void mesh_taper(Mesh *m, float rb, float rt, float h, int seg,
                uint32_t rgb_side, uint32_t rgb_top, int top_cap) {
    if (!m) return;
    int top0 = m->nv;
    for (int i = 0; i < seg; i++) {
        float a = (float)i * 2.0f * (float)M_PI / seg;
        mesh_vert(m, rt * cosf(a), 0.0f,  rt * sinf(a));
    }
    int bot0 = m->nv;
    for (int i = 0; i < seg; i++) {
        float a = (float)i * 2.0f * (float)M_PI / seg;
        mesh_vert(m, rb * cosf(a), -h, rb * sinf(a));
    }
    for (int i = 0; i < seg; i++) {
        int j = (i + 1) % seg;
        mesh_quad(m, top0 + i, top0 + j, bot0 + j, bot0 + i, rgb_side);
    }
    if (top_cap && rt > 0.0f) {
        int c = m->nv;
        mesh_vert(m, 0.0f, 0.0f, 0.0f);
        for (int i = 0; i < seg; i++) {
            int j = (i + 1) % seg;
            mesh_tri(m, c, top0 + i, top0 + j, rgb_top);
        }
    }
}

/* ================================================================
   F3: primitivas procedurales del original (we/Hi/so del bundle)
   Emiten STRIPS de TA (1 primitiva por banda) en vez de caras
   individuales: el TA de la Dreamcast procesa strips con ~10x menos
   overhead que triangulos sueltos. Winding: outward, convencion GL
   (los strips alternan orientacion triangulo por triangulo, igual
   que en OpenGL; GLdc mapea GL_TRIANGLE_STRIP 1:1 a strips PVR).
   ================================================================ */


/* esfera UV, polos en +/-Y, pivot en el centro (we del original).
   Una strip por banda de filas; las bandas que tocan los polos
   degeneran en abanico automaticamente. */
void mesh_uv_sphere(Mesh *m, float rad, int c, int r, uint32_t rgb) {
    if (c < 3 || r < 3) return;
    int row0 = m->nv;
    for (int i = 0; i <= r; i++) {
        float phi = -1.5707963f + 3.1415926f * (float)i / (float)r;
        float cr = cosf(phi), sy = sinf(phi);
        for (int j = 0; j <= c; j++) {
            float a = 6.2831853f * (float)j / (float)c;
            mesh_vert(m, sinf(a) * cr * rad, sy * rad, cosf(a) * cr * rad);
        }
    }
    /* bandas por caras, winding original verificado (b0 = fila inferior) */
    for (int i = 0; i < r; i++) {
        int b0 = row0 + i * (c + 1), b1 = b0 + (c + 1);
        for (int j = 0; j < c; j++) {
            int j1 = (j + 1) % c;
            mesh_quad(m, b0 + j, b0 + j1, b1 + j1, b1 + j, rgb);
        }
    }
}

/* tubo/cono entre dos puntos, de p0 (radio rb) a p1 (radio rt), con tapas
   (Hi del original). 3 strips: lado + 2 tapas. */
void mesh_seg_tube(Mesh *m, const float p0[3], const float p1[3],
                   float rb, float rt, int seg, uint32_t rgb) {
    if (seg < 3) return;
    float ax = p1[0] - p0[0], ay = p1[1] - p0[1], az = p1[2] - p0[2];
    float al = sqrtf(ax * ax + ay * ay + az * az);
    if (al < 1e-6f) return;
    ax /= al; ay /= al; az /= al;
    float hx, hy, hz;
    if (fabsf(ay) > 0.9f) { hx = 1.0f; hy = 0.0f; hz = 0.0f; }
    else                  { hx = 0.0f; hy = 1.0f; hz = 0.0f; }
    float ux = ay * hz - az * hy, uy = az * hx - ax * hz, uz = ax * hy - ay * hx;
    float ul = sqrtf(ux * ux + uy * uy + uz * uz);
    if (ul < 1e-6f) return;
    ux /= ul; uy /= ul; uz /= ul;
    float vx = ay * uz - az * uy, vy = az * ux - ax * uz, vz = ax * uy - ay * ux;

    int b0 = m->nv, b1;
    for (int j = 0; j <= seg; j++) {
        float a = 6.2831853f * (float)j / (float)seg, ca = cosf(a), sa = sinf(a);
        mesh_vert(m, p0[0] + (ca * ux + sa * vx) * rb,
                     p0[1] + (ca * uy + sa * vy) * rb,
                     p0[2] + (ca * uz + sa * vz) * rb);
    }
    b1 = m->nv;
    for (int j = 0; j <= seg; j++) {
        float a = 6.2831853f * (float)j / (float)seg, ca = cosf(a), sa = sinf(a);
        mesh_vert(m, p1[0] + (ca * ux + sa * vx) * rt,
                     p1[1] + (ca * uy + sa * vy) * rt,
                     p1[2] + (ca * uz + sa * vz) * rt);
    }
    int c0 = m->nv, c1;
    mesh_vert(m, p0[0], p0[1], p0[2]);   /* polo tapa p0 */
    c0 = m->nv - 1;
    mesh_vert(m, p1[0], p1[1], p1[2]);   /* polo tapa p1 */
    c1 = m->nv - 1;

    for (int j = 0; j < seg; j++) {
        mesh_quad(m, b0 + j, b0 + j + 1, b1 + j + 1, b1 + j, rgb);
        mesh_tri(m, c0, b0 + j + 1, b0 + j, rgb);
        mesh_tri(m, c1, b1 + j, b1 + j + 1, rgb);
    }
}

/* lathe: revolucion de un perfil (x = radio, y = altura) alrededor de Y.
   Cierra con tapas via polos si el perfil no termina sobre el eje
   (so del original). Una strip por banda + tapas. */
void mesh_lathe(Mesh *m, const float pts[][2], int np, int seg, uint32_t rgb) {
    if (np < 2 || seg < 3) return;
    int row0 = m->nv;
    for (int i = 0; i < np; i++)
        for (int j = 0; j <= seg; j++) {
            float a = 6.2831853f * (float)j / (float)seg;
            mesh_vert(m, pts[i][0] * sinf(a), pts[i][1], pts[i][0] * cosf(a));
        }
    for (int i = 0; i < np - 1; i++) {
        int b0 = row0 + i * (seg + 1), b1 = b0 + (seg + 1);
        for (int j = 0; j < seg; j++)
            mesh_quad(m, b0 + j, b0 + j + 1, b1 + j + 1, b1 + j, rgb);
    }
    if (pts[0][0] > 0.001f) {
        int P = m->nv;
        mesh_vert(m, 0.0f, pts[0][1], 0.0f);
        for (int j = 0; j < seg; j++)
            mesh_tri(m, P, row0 + j + 1, row0 + j, rgb);
    }
    if (pts[np - 1][0] > 0.001f) {
        int P = m->nv;
        mesh_vert(m, 0.0f, pts[np - 1][1], 0.0f);
        int b0 = row0 + (np - 1) * (seg + 1);
        for (int j = 0; j < seg; j++)
            mesh_tri(m, P, b0 + j, b0 + j + 1, rgb);
    }
}

/* ==== F3: losa del ring (port del perfil Nv del original) ==== */

/* top hex pointy-top circumradio 1 (las UVs las calcula el renderer
   por posicion mundial; el borde oscuro lo lleva la textura).
   Winding: (c, vj, vi) para que la normal apunte +Y (el culling por
   cara mira desde arriba; el orden (c,vi,vj) quedaba mirando abajo y
   los tops NUNCA se dibujaban — bug desde F2). */
void mesh_hex_top(Mesh *m, uint32_t rgb) {
    const float G = 0.985f;   /* juntura fina: linea oscura de ~2.6cm como el canvas */
    int c = m->nv;
    mesh_vert(m, 0, 0, 0);
    int r0 = m->nv;
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * 1.0471975f;   /* 30 + 60k pointy-top: encaja con el grid (como mesh_hex_tile de F2) */
        mesh_vert(m, cosf(a) * G, 0, sinf(a) * G);
    }
    for (int i = 0; i < 6; i++)
        mesh_tri(m, c, r0 + (i + 1) % 6, r0 + i, rgb);
}

/* faldon alto: banda color side (y 0..-.62) + banda inferior oscura
   (-.62..-1.0), como el shader del piso (smoothstep -.62/-.58) */
void mesh_hex_skirt(Mesh *m, uint32_t side, uint32_t dark) {
    const float G = 0.985f;  /* juntura fina: linea oscura de ~2.6cm como el canvas */
    int t0 = m->nv, b1, b2;
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * 1.0471975f;
        mesh_vert(m, cosf(a) * G, 0, sinf(a) * G);
    }
    b1 = m->nv;
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * 1.0471975f;
        mesh_vert(m, cosf(a) * G * .96f, -.62f, sinf(a) * G * .96f);
    }
    b2 = m->nv;
    for (int i = 0; i < 6; i++) {
        float a = (float)M_PI / 6.0f + (float)i * 1.0471975f;
        mesh_vert(m, cosf(a) * G * .90f, -1.0f, sinf(a) * G * .90f);
    }
    for (int i = 0; i < 6; i++) {
        int j = (i + 1) % 6;
        /* winding outward (verificado: normal +z en la seccion +z) */
        mesh_quad(m, t0 + i, t0 + j, b1 + j, b1 + i, side);
        mesh_quad(m, b1 + i, b1 + j, b2 + j, b2 + i, dark);
    }
}

/* grietas de tinta (dmg): 3 zigzags radiales + centro oscuro, y+.006 */
void mesh_cracks(Mesh *m) {
    uint32_t ink = 0x030308;
    int c = m->nv;
    mesh_vert(m, 0, 0.006f, 0);
    int r0 = m->nv;
    for (int i = 0; i < 6; i++) {
        float a = (float)i * 1.0471975f;
        mesh_vert(m, cosf(a) * .1f, 0.006f, sinf(a) * .1f);
    }
    for (int i = 0; i < 6; i++)
        mesh_quad(m, c, r0 + (i + 1) % 6, r0 + i, r0 + i, ink);
    for (int j = 0; j < 3; j++) {
        float a = 1.5707963f + j * 2.0943951f + 0.5f;
        float dx = cosf(a), dz = sinf(a);
        float px = -dz, pz = dx;
        int q0[5];
        for (int k = 0; k <= 4; k++) {
            float t = (float)k * 0.18f + 0.06f;
            float w = 0.045f * (1.0f - t * 0.9f) * ((k & 1) ? -1.0f : 1.0f) * 1.6f;
            q0[k] = m->nv;
            mesh_vert(m, dx * t + px * w, 0.006f, dz * t + pz * w);
        }
        int q1[5];
        for (int k = 0; k <= 4; k++) {
            float t = (float)k * 0.18f + 0.10f;
            float w = 0.045f * (1.0f - t * 0.9f) * ((k & 1) ? 1.0f : -1.0f) * 1.6f;
            q1[k] = m->nv;
            mesh_vert(m, dx * t + px * w, 0.006f, dz * t + pz * w);
        }
        for (int k = 0; k < 4; k++)
            mesh_quad(m, q0[k], q1[k], q1[k + 1], q0[k + 1], ink);
    }
}

/* disco plano (abanico 16 tris) a y+off — circulo rojo central del ring */
void mesh_disc(Mesh *m, float r, uint32_t rgb) {
    int c = m->nv;
    mesh_vert(m, 0, 0.007f, 0);
    int r0 = m->nv;
    for (int i = 0; i < 16; i++) {
        float a = (float)i / 16.0f * 6.2831853f;
        mesh_vert(m, cosf(a) * r, 0.007f, sinf(a) * r);
    }
    for (int i = 0; i < 16; i++)
        mesh_quad(m, c, r0 + (i + 1) % 16, r0 + i, r0 + i, rgb);
}

/* cluster de 3 puntos amarillos (quads achatados) — patron de la lona */
void mesh_dots(Mesh *m, float r, uint32_t rgb) {
    static const float P[3][2] = { { 0, 0 }, { .52f, .30f }, { -.52f, .30f } };
    for (int k = 0; k < 3; k++) {
        int c = m->nv;
        mesh_vert(m, P[k][0], 0.005f, P[k][1]);
        mesh_vert(m, P[k][0] - r, 0.005f, P[k][1] + r);
        mesh_vert(m, P[k][0] + r, 0.005f, P[k][1] + r);
        mesh_vert(m, P[k][0], 0.005f, P[k][1]);
        mesh_quad(m, c, c + 1, c + 2, c + 3, rgb);
    }
}

void mesh_bound(Mesh *m) {
    if (m->bok || m->nv <= 0) return;
    float minx = 1e9f, miny = 1e9f, minz = 1e9f;
    float maxx = -1e9f, maxy = -1e9f, maxz = -1e9f;
    for (int i = 0; i < m->nv; i++) {
        MVert *v = &m->v[i];
        if (v->x < minx) minx = v->x; if (v->x > maxx) maxx = v->x;
        if (v->y < miny) miny = v->y; if (v->y > maxy) maxy = v->y;
        if (v->z < minz) minz = v->z; if (v->z > maxz) maxz = v->z;
    }
    /* normales locales por cara: el renderer las rota al mundo para
       la luz en vez de transformar todos los verts (BUILD 58) */
    for (int fi = 0; fi < m->nf; fi++) {
        MFace *f = &m->f[fi];
        f->nx = f->ny = f->nz = 0.0f;
        if (f->i0 >= m->nv || f->i1 >= m->nv || f->i2 >= m->nv) continue;
        float ax = m->v[f->i1].x - m->v[f->i0].x;
        float ay = m->v[f->i1].y - m->v[f->i0].y;
        float az = m->v[f->i1].z - m->v[f->i0].z;
        float bx = m->v[f->i2].x - m->v[f->i0].x;
        float by = m->v[f->i2].y - m->v[f->i0].y;
        float bz = m->v[f->i2].z - m->v[f->i0].z;
        float cx = ay * bz - az * by;
        float cy = az * bx - ax * bz;
        float cz = ax * by - ay * bx;
        float l = sqrtf(cx * cx + cy * cy + cz * cz);
        if (l > 1e-8f) { f->nx = cx / l; f->ny = cy / l; f->nz = cz / l; }
    }
    m->bcx = (minx + maxx) * 0.5f;
    m->bcy = (miny + maxy) * 0.5f;
    m->bcz = (minz + maxz) * 0.5f;
    float dx = maxx - minx, dy = maxy - miny, dz = maxz - minz;
    m->br = sqrtf(dx * dx + dy * dy + dz * dz) * 0.5f;
    m->bok = 1;
}
