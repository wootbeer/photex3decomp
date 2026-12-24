#include "game.h"

/* declared by address */
extern int D_64cd0, D_64dbc;
int popMatrix();
int pushMatrix();
int sub_17270();
int sub_1cd00();
int sub_1d220();
int sub_1e400();

/* Something to draw, sorted with the others from far to near. */
typedef struct {
    VEC at, turn;
    int model;
    int unknown1c;
    unsigned kind;                  /* 0 a model, 1 a function */
    void (*draw)();
    int argument;
    int distance;
    int box[6];
} OBJECT;

extern int D_64d8c, D_64d48, D_7cfe8, D_67888, D_7cf30, D_7cfe4, D_7cfec;
extern int D_b46d4, D_b46dc, D_b46e0;
extern OBJECT objects[];
void sub_157c0(void *);
void sub_15c20(void *);
int sub_3e650(int);
int sub_1e500(int x, int y, int z, int size);

typedef struct { int unknown[3], height, unknown10[3]; VEC turn; int model; } SHADOW;
typedef struct { int unknown; VEC at; } CAMERA;
extern char D_ae3d4[4096];

void sub_1e3f0(void)
{
}

void sub_1e400(void)
{
    objectCount = 0;
    D_b46d4 = 0;
}

void sub_1e410(OBJECT *o)
{
    int at[4], part[8];

    if (D_64d8c || D_64d48 == 1 || D_7cfe8 >= D_67888 || D_67888 >= o->at.y || !D_7cf30) {
        switch (o->kind) {
        case 0:
            at[1] = o->at.x;
            at[2] = o->at.y;
            at[3] = o->at.z;
            sub_157c0(at);
            part[2] = o->turn.x;
            part[3] = o->turn.y;
            part[4] = o->turn.z;
            part[5] = 0;
            part[6] = 0;
            part[7] = 0;
            part[1] = o->model - (int)part;
            sub_15c20(part);
            break;
        case 1:
            o->draw(o->argument);
            break;
        }
    }
}

void clearObjects(void)
{
    D_b46d4 = 0;
    objectCount = 0;
    D_b46dc = sub_3e650(D_7cfe4);
    D_b46e0 = sub_3e650(D_7cfec);
}

int sub_1e500(int x, int y, int z, int size)
{
    int at[4];
    VEC p, v;               /* p is not used, but there is room for it */

    if (D_64d48 != 1) {
        int x1 = sub_3e650(x), z1 = sub_3e650(z);
        signed char dx = x1 - D_b46dc, dz = z1 - D_b46e0;

        if (abs(dx) > 5)
            return 2;
        if (abs(dz) > 5)
            return 2;
    }
    at[1] = x;
    at[2] = y;
    at[3] = z;
    sub_157c0(at);
    v.x = v.y = v.z = 0;
    v = viewPoint(&v);
    v.x >>= viewShift;
    v.y >>= viewShift;
    v.z >>= viewShift;
    if (v.z + size < 0)
        return 0;
    if (v.x - size > v.z)
        return 0;
    if (v.x + size < -v.z)
        return 0;
    if (v.y - size > v.z)
        return 0;
    if (v.y + size < -v.z)
        return 0;
    return 1;
}

void addObject(VEC *at, int model, int size)
{
    OBJECT *o;

    if (sub_1e500(at[0].x, at[0].y, at[0].z, size) == 1) {
        o = &objects[objectCount];
        o->at.x = at[0].x;
        o->at.y = at[0].y;
        o->at.z = at[0].z;
        o->turn.x = at[1].x;
        o->turn.y = at[1].y;
        o->turn.z = at[1].z;
        o->kind = 0;
        o->box[0] = size;
        o->box[1] = -size;
        o->box[2] = -size;
        o->box[3] = size;
        o->box[4] = size;
        o->box[5] = size;
        o->box[0] = -size;
        o->model = model;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
}

/* Something with a function to draw it */
void sub_1e720(void (*draw)(), int argument, VEC *at, int size)
{
    OBJECT *o;

    if (sub_1e500(at->x, at->y, at->z, size) == 1) {
        o = &objects[objectCount];
        o->at.x = at->x;
        o->at.y = at->y;
        o->at.z = at->z;
        o->kind = 1;
        o->box[0] = size;
        o->box[1] = -size;
        o->box[2] = -size;
        o->box[3] = size;
        o->box[4] = size;
        o->box[5] = size;
        o->box[0] = -size;
        o->draw = draw;
        o->argument = argument;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
}

/* The far ones first */
void sub_1e7d0(void)
{
    OBJECT t;
    int i, j;
    float x, y, z;
    OBJECT *p;

    p = objects;
    for (i = 0; i < objectCount; i++, p++) {
        x = (D_7cfe4 << 4) - (p->at.x << 4) >> 4;
        y = (D_7cfe8 << 4) - (p->at.y << 4) >> 4;
        z = (D_7cfec << 4) - (p->at.z << 4) >> 4;
        p->distance = sqrt(x * x + y * y + z * z);
    }
    for (i = 0; i < objectCount - 1; i++)
        for (j = i + 1; j < objectCount; j++)
            if (objects[i].distance < objects[j].distance) {
                t = objects[i];
                objects[i] = objects[j];
                objects[j] = t;
            }
}

/* Draws the shadow of a model, seen from above */
void sub_1e920(SHADOW *p)
{
    CAMERA camera;
    int x, y, z, sx, sy, cx, cy, d;

    x = D_7cfe4;
    y = D_7cfe8;
    z = D_7cfec;
    sx = scaleX;
    sy = scaleY;
    cx = centerX;
    cy = centerY;
    d = D_64cd0;
    pushMatrix();
    scaleX = 0x1f0000;
    scaleY = -0x1f0000;
    centerX = 0x200000;
    centerY = 0x200000;
    D_64cd0 = 65536;
    sub_1cd00(0x3fff, 0, 0);
    D_7cfe4 = 0;
    D_7cfe8 = p->height;
    D_7cfec = 0;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    sub_157c0(&camera);
    sub_1d220(p->turn.x, p->turn.y, p->turn.z, 0, 0, 0);
    D_64dbc = 1;
    memset(D_ae3d4, 0, 4096);
    sub_17270(p->model);
    D_64dbc = 0;
    popMatrix();
    scaleX = sx;
    scaleY = sy;
    centerX = cx;
    centerY = cy;
    D_64cd0 = d;
    D_7cfe4 = x;
    D_7cfe8 = y;
    D_7cfec = z;
    popMatrix();
}
