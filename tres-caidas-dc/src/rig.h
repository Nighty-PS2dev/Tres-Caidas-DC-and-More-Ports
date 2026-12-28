#ifndef RIG_H
#define RIG_H

#include "math3d.h"

/* Nodo de la jerarquia (estilo hueso). Los padres deben tener indice
   menor que los hijos para el update en una pasada. */
typedef struct {
    int parent;      /* -1 = raiz */
    V3 pos, rot, scl;
    Mat4 local, world;
} Node;

void rig_init(Node *n, int parent, V3 pos);
void rig_update(Node *nodes, int count);

#endif
