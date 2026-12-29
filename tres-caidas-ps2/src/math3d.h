#ifndef MATH3D_H
#define MATH3D_H

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { float x, y, z; } V3;

/* Matriz 4x4 row-major, convencion v' = M * v (igual que Three.js) */
typedef struct { float m[16]; } Mat4;

static inline V3 v3(float x, float y, float z) { V3 r; r.x = x; r.y = y; r.z = z; return r; }
static inline V3 v3_add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 v3_sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 v3_scale(V3 a, float s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline float v3_dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 v3_cross(V3 a, V3 b) {
    return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline float v3_len(V3 a) { return sqrtf(v3_dot(a, a)); }
static inline V3 v3_norm(V3 a) {
    float l = v3_len(a);
    return l > 1e-8f ? v3_scale(a, 1.0f / l) : v3(0, 0, 0);
}
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

void mat4_ident(Mat4 *m);
void mat4_mul(Mat4 *out, const Mat4 *a, const Mat4 *b);
void mat4_perspective(Mat4 *m, float fovy, float aspect, float znear, float zfar);
void mat4_lookat(Mat4 *m, V3 eye, V3 center, V3 up);
/* T(pos) * Rx*Ry*Rz(euler, orden 'XYZ' de Three.js) * S(scl) */
void mat4_compose(Mat4 *m, V3 pos, V3 euler, V3 scl);
void mat4_point(const Mat4 *m, float x, float y, float z,
                float *ox, float *oy, float *oz, float *ow);
void mat4_dir(const Mat4 *m, V3 in, V3 *out);

#endif
