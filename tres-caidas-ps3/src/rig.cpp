#include "rig.h"

void rig_init(Node *n, int parent, V3 pos) {
    n->parent = parent;
    n->pos = pos;
    n->rot = v3(0, 0, 0);
    n->scl = v3(1, 1, 1);
    mat4_ident(&n->local);
    mat4_ident(&n->world);
}

void rig_update(Node *nodes, int count) {
    for (int i = 0; i < count; i++) {
        Node *n = &nodes[i];
        mat4_compose(&n->local, n->pos, n->rot, n->scl);
        if (n->parent >= 0)
            mat4_mul(&n->world, &nodes[n->parent].world, &n->local);
        else
            n->world = n->local;
    }
}
