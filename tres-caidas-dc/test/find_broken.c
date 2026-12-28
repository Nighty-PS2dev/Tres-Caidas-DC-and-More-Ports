/* busqueda del primitivo roto: edges gigantes dentro de cada malla */
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "render.h"
#include "fighter.h"
#include "mesh.h"

int main(void) {
    static Fighter f;
    fighter_build(&f, 0);
    for (int p = 0; p < f.nparts; p++) {
        Mesh *m = f.parts[p].mesh;
        /* bbox */
        float minx = 1e9, miny = 1e9, minz = 1e9, maxx = -1e9, maxy = -1e9, maxz = -1e9;
        for (int i = 0; i < m->nv; i++) {
            if (m->v[i].x < minx) minx = m->v[i].x;
            if (m->v[i].x > maxx) maxx = m->v[i].x;
            if (m->v[i].y < miny) miny = m->v[i].y;
            if (m->v[i].y > maxy) maxy = m->v[i].y;
            if (m->v[i].z < minz) minz = m->v[i].z;
            if (m->v[i].z > maxz) maxz = m->v[i].z;
        }
        float diag = sqrtf((maxx-minx)*(maxx-minx) + (maxy-miny)*(maxy-miny) + (maxz-minz)*(maxz-minz));
        /* peor edge de strip */
        float worst = 0;
        int woff = -1;
        for (int s = 0; s < m->ns; s++) {
            int *ix = &m->sidx[m->s[s].off];
            for (int k = 0; k + 2 < m->s[s].len; k++) {
                for (int e = 0; e < 2; e++) {
                    float *A = &m->v[ix[k + e]].x, *Bv = &m->v[ix[k + 1 + e]].x;
                    float d = sqrtf((A[0]-Bv[0])*(A[0]-Bv[0]) + (A[1]-Bv[1])*(A[1]-Bv[1]) + (A[2]-Bv[2])*(A[2]-Bv[2]));
                    if (d > worst) { worst = d; woff = m->s[s].off + k; }
                }
            }
        }
        if (diag > 0.9f || worst > 0.55f)
            printf("part %3d node %2d nv %3d ns %2d diag %.2f worstedge %.2f (sidx %d)\n",
                   p, f.parts[p].node, m->nv, m->ns, diag, worst, woff);
    }
    return 0;
}
