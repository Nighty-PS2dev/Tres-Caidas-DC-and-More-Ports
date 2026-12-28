#include "math3d.h"
#include <string.h>

void mat4_ident(Mat4 *m) {
    memset(m, 0, sizeof(Mat4));
    m->m[0] = m->m[5] = m->m[10] = m->m[15] = 1.0f;
}

void mat4_mul(Mat4 *out, const Mat4 *a, const Mat4 *b) {
    Mat4 r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0.0f;
            for (int k = 0; k < 4; k++)
                s += a->m[i * 4 + k] * b->m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    *out = r;
}

void mat4_perspective(Mat4 *m, float fovy, float aspect, float znear, float zfar) {
    float f = 1.0f / tanf(fovy * 0.5f);
    memset(m, 0, sizeof(Mat4));
    m->m[0]  = f / aspect;
    m->m[5]  = f;
    m->m[10] = (zfar + znear) / (znear - zfar);
    m->m[11] = 2.0f * zfar * znear / (znear - zfar);
    m->m[14] = -1.0f;
}

void mat4_lookat(Mat4 *m, V3 eye, V3 center, V3 up) {
    V3 f = v3_norm(v3_sub(center, eye));
    V3 s = v3_norm(v3_cross(f, up));
    V3 u = v3_cross(s, f);
    m->m[0] = s.x;  m->m[1] = s.y;  m->m[2] = s.z;   m->m[3]  = -v3_dot(s, eye);
    m->m[4] = u.x;  m->m[5] = u.y;  m->m[6] = u.z;   m->m[7]  = -v3_dot(u, eye);
    m->m[8] = -f.x; m->m[9] = -f.y; m->m[10] = -f.z; m->m[11] =  v3_dot(f, eye);
    m->m[12] = 0.0f; m->m[13] = 0.0f; m->m[14] = 0.0f; m->m[15] = 1.0f;
}

/* R = Rx * Ry * Rz  (identico a Euler 'XYZ' de Three.js) */
static void euler_rot(float x, float y, float z, float r[9]) {
    float cx = cosf(x), sx = sinf(x);
    float cy = cosf(y), sy = sinf(y);
    float cz = cosf(z), sz = sinf(z);
    r[0] = cy * cz;             r[1] = -cy * sz;            r[2] = sy;
    r[3] = cx * sz + sx * sy * cz; r[4] = cx * cz - sx * sy * sz; r[5] = -sx * cy;
    r[6] = sx * sz - cx * sy * cz; r[7] = sx * cz + cx * sy * sz; r[8] = cx * cy;
}

void mat4_compose(Mat4 *m, V3 pos, V3 e, V3 s) {
    float r[9];
    euler_rot(e.x, e.y, e.z, r);
    m->m[0]  = r[0] * s.x; m->m[1]  = r[1] * s.y; m->m[2]  = r[2] * s.z; m->m[3]  = pos.x;
    m->m[4]  = r[3] * s.x; m->m[5]  = r[4] * s.y; m->m[6]  = r[5] * s.z; m->m[7]  = pos.y;
    m->m[8]  = r[6] * s.x; m->m[9]  = r[7] * s.y; m->m[10] = r[8] * s.z; m->m[11] = pos.z;
    m->m[12] = 0.0f; m->m[13] = 0.0f; m->m[14] = 0.0f; m->m[15] = 1.0f;
}

void mat4_point(const Mat4 *m, float x, float y, float z,
                float *ox, float *oy, float *oz, float *ow) {
    *ox = m->m[0] * x + m->m[1] * y + m->m[2] * z + m->m[3];
    *oy = m->m[4] * x + m->m[5] * y + m->m[6] * z + m->m[7];
    *oz = m->m[8] * x + m->m[9] * y + m->m[10] * z + m->m[11];
    *ow = m->m[12] * x + m->m[13] * y + m->m[14] * z + m->m[15];
}

void mat4_dir(const Mat4 *m, V3 in, V3 *out) {
    out->x = m->m[0] * in.x + m->m[1] * in.y + m->m[2] * in.z;
    out->y = m->m[4] * in.x + m->m[5] * in.y + m->m[6] * in.z;
    out->z = m->m[8] * in.x + m->m[9] * in.y + m->m[10] * in.z;
}
