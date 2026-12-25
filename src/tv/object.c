#include "game.h"

/* declared by address */
extern int D_64cd0, D_64dbc, D_7ceec, D_7cf0c;
int popMatrix();
int pushMatrix();
int sub_107a0();
int sub_16350();
int sub_16f30();
int sub_17270();
int sub_1cd00();
int sub_1d220();
int sub_1e400();
int sub_3c940();
int worldToView();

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

typedef struct { VEC at; int size; VEC from, turn; int model; } SHADOWED;
extern SHADOWED D_af3d4[64];
typedef struct { int unknown00, count, vertex, flag, unknown10, unknown14, v[4]; } FACE;
extern struct { int u, v, unknown[6]; } D_69290[4];
extern int airShadowFlag;
extern char *D_7cfa4;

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

/* Draws a shadow on the ground, made earlier out of the object's model or always the same */
void loadShadow(SHADOWED *o)
{
    struct { int unknown, loaded; char name[16]; } t;
    CAMERA c;
    VEC v;
    FACE f;
    int i, p;

    if (airShadowFlag == 2)
        sub_1e920(o);
    c.at.x = o->at.x;
    c.at.y = o->at.y;
    c.at.z = o->at.z;
    sub_157c0(&c);
    v.x = o->at.x + o->size / 2;
    v.z = o->at.z + o->size / 2;
    v.y = sub_3c940(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(0, &v);
    v.x = o->at.x - o->size / 2;
    v.z = o->at.z + o->size / 2;
    v.y = sub_3c940(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(1, &v);
    v.x = o->at.x - o->size / 2;
    v.z = o->at.z - o->size / 2;
    v.y = sub_3c940(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(2, &v);
    v.x = o->at.x + o->size / 2;
    v.z = o->at.z - o->size / 2;
    v.y = sub_3c940(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(3, &v);
    D_69290[0].u = 0xfb0000;
    D_69290[0].v = 0x40000;
    D_69290[1].u = 0x40000;
    D_69290[1].v = 0x40000;
    D_69290[2].u = 0x40000;
    D_69290[2].v = 0xfb0000;
    D_69290[3].u = 0xfb0000;
    D_69290[3].v = 0xfb0000;
    t.loaded = 0;
    strcpy(t.name, "shadow.raw");
    sub_107a0(&t);
    if (airShadowFlag == 2) {
        p = D_7cf0c / 65536 + (D_7ceec / 65536 << 8);
        for (i = 0; i < 64; i++) {
            memcpy(D_7cfa4 + p, D_ae3d4 + i * 64, 64);
            p += 256;
        }
    }
    f.count = 3;
    f.vertex = 0;
    f.flag = 65536;
    f.unknown10 = 0;
    f.unknown14 = 0;
    f.v[0] = 0;
    f.v[1] = 1;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        sub_16f30(&f);
    else
        sub_16350(&f);
    f.v[0] = 0;
    f.v[1] = 3;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        sub_16f30(&f);
    else
        sub_16350(&f);
}

/* Puts an object's shadow among the things to draw: where the light through it meets the ground */
void sub_1edd0(VEC *at, int size)
{
    VEC p;
    OBJECT *o;
    int i, h, d;

    if (airShadowFlag && D_64d48 != 1 && D_b46d4 < 64) {
        p.x = at->x;
        p.y = at->y;
        p.z = at->z;
        for (i = 0; i < 256; i++) {
            p.x += viewA;
            p.y += viewB;
            p.z += viewC;
            h = sub_3c940(p.z, p.x);
            if (h > p.y)
                break;
        }
        if (i <= 255) {
            d = h - p.y;
            p.x -= fixMul(viewA, d);
            p.y -= fixMul(viewB, d);
            p.z -= fixMul(viewC, d);
            if (sub_1e500(p.x, p.y, p.z, size) == 1) {
                o = &objects[objectCount];
                o->at.x = p.x;
                o->at.y = p.y;
                o->at.z = p.z;
                o->kind = 1;
                o->draw = loadShadow;
                o->unknown1c = size;
                o->box[0] = size;
                o->box[1] = -size;
                o->box[2] = -size;
                o->box[3] = size;
                o->box[4] = size;
                o->box[5] = size;
                o->box[0] = -size;
                o->argument = (int)&D_af3d4[D_b46d4];
                D_af3d4[D_b46d4].at.x = p.x;
                D_af3d4[D_b46d4].at.y = p.y;
                D_af3d4[D_b46d4].at.z = p.z;
                D_af3d4[D_b46d4].size = size;
                D_af3d4[D_b46d4].from.x = at[0].x;
                D_af3d4[D_b46d4].from.y = at[0].y;
                D_af3d4[D_b46d4].from.z = at[0].z;
                D_af3d4[D_b46d4].turn.x = at[1].x;
                D_af3d4[D_b46d4].turn.y = at[1].y;
                D_af3d4[D_b46d4].turn.z = at[1].z;
                D_af3d4[D_b46d4].model = size;
                D_b46d4++;
                objectCount++;
                if (objectCount > 256)
                    fatalError("FATAL! Too many objects!");
            }
        }
    }
}
