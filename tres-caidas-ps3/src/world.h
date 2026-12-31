#pragma once
#include "sim.h"
#include "tiles.h"

bool loadScenery();
void drawScenery(int map,float time);

struct Pickup {
    Power kind;
    float x, y, z, vy, age;
};
struct Bomb {
    bool on;
    float x, y, z, vx, vy, vz, fuse;
    int last;
};
struct Tomato {
    bool on;
    float x, y, z, sx, sz, tx, tz, t;
    int by;
};
struct Rock {
    bool on;
    float x, y, z, t;
};
Tile *nearestTile(Tiles &, float, float);
enum Phase { Tomb, Rise, Hunt, Attack, Fall, Broken };
struct Skeleton {
    Phase phase;
    int id, who, hit, seen, stuck;
    float x, y, z, tx, tz, yaw, walk, vy, cd, life, boost, dodge, ex, ez, check, ox, oz;
    double t;
    bool done, tracked;
    void enter(Phase next) {
        phase = next;
        t = 0;
    }
};
int nextTile(Tiles &, int, int);
struct World {
    Skeleton skeletons[2];
    int number, sequence;
    double skeletonIn, breadIn;
    bool bread;
    float bx, by, bz;
    double age;
    void cemetery(Tiles &, Sim *, int, float);
    Rock rocks[4];
    float rockIn, gustIn, gx, gz;
    int gust;
    void weather(Tiles &, Sim *, int, float);
    Pickup items[4];
    Bomb bombs[2];
    Tomato shots[6];
    double elapsed, cycle, collapse, itemIn, pinIn;
    int step;
    bool falling, warning;
    int collected;
    void reset();
    void tick(Tiles &, Sim *, int, float, bool);
    void eliminated(Sim &, float);
    void spawnItem(float, float, float);
    void explode(Tiles &, Bomb &, Sim *, int);
    void schedule(Tiles &, float, bool);
    void wave(Tiles &, bool);
};
Tile *randomTile(Tiles &, float radius = 0, float x = 0, float z = 0);
void spawnFighter(Sim &, int, int);
void respawnFighter(Tiles &, Sim &, Sim *, int);
