/* bbox en MUNDO de cada parte tras el idle: localiza las partes explotadas */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "render.h"
#include "fighter.h"
#include "sim.h"

int main(void) {
    static Fighter f;
    static Sim sim;
    fighter_build(&f, 0);
    sim_reset(&sim, 0, 0);
    sim.grounded = 1;
    for (int i = 0; i < 60; i++)
        fighter_animate(&f, &sim, 1.0f / 60.0f);

    printf("== nodos (world pos) ==\n");
    const char *nn[19] = { "root","hip","torso","head","eyeL","eyeR","pupL","pupR",
        "brow","jaw","earL","earR","armL","armR","foreL","foreR","legL","legR","tail" };
    for (int i = 0; i < 19; i++) {
        Mat4 *m = &f.nodes[i].world;
        printf("%5s (%.3f, %.3f, %.3f)  scl=(%.2f,%.2f,%.2f)\n", nn[i],
               m->m[3], m->m[7], m->m[11],
               sqrtf(m->m[0]*m->m[0]+m->m[4]*m->m[4]+m->m[8]*m->m[8]),
               sqrtf(m->m[1]*m->m[1]+m->m[5]*m->m[5]+m->m[9]*m->m[9]),
               sqrtf(m->m[2]*m->m[2]+m->m[6]*m->m[6]+m->m[10]*m->m[10]));
    }
    printf("== partes con bbox mundo fuera de (|x|,y,z en [-1, 2.2]) ==\n");
    for (int p = 0; p < f.nparts; p++) {
        Mesh *m = f.parts[p].mesh;
        Mat4 W = f.parts[p].local;
        /* componer con el nodo */
        Mat4 NW = f.nodes[f.parts[p].node].world;
        Mat4 T;
        mat4_mul(&T, &NW, &W);
        float mnx=1e9,mny=1e9,mnz=1e9,mxx=-1e9,mxy=-1e9,mxz=-1e9;
        for (int i = 0; i < m->nv; i++) {
            float x,y,z,w;
            mat4_point(&T, m->v[i].x, m->v[i].y, m->v[i].z, &x,&y,&z,&w);
            if(x<mnx)mnx=x; if(x>mxx)mxx=x; if(y<mny)mny=y; if(y>mxy)mxy=y;
            if(z<mnz)mnz=z; if(z>mxz)mxz=z;
        }
        if (mxx > 1.0f || mxy > 2.3f || mxz > 1.0f || mnx < -1.0f || mny < -0.4f || mnz < -1.0f)
            printf("part %3d node %s  x[%.2f,%.2f] y[%.2f,%.2f] z[%.2f,%.2f]\n",
                   p, nn[f.parts[p].node], mnx, mxx, mny, mxy, mnz, mxz);
    }
    return 0;
}
