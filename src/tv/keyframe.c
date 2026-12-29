#include "game.h"

extern int gameTime;
int setPlace();
void drawModel();
unsigned modelStructSize(int *);

/* A model that moves: the places of its corners at up to 16 moments */
typedef struct {
    int kind, size, count, length, time, *model;
    char names[16][16];
    int *frames[16];
} KEYFRAMES;

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;

/* The direction a polygon faces */
void setFaceNormal(VEC *vertices, POLYGON *face)
{
    int z, ax, ay, bx;
    VEC *p, *c;
    int y, by, bz, x, d, az;
    VEC *a;
    int length;
    VEC *b;

    b = &vertices[face->v[1]];
    c = &vertices[face->v[0]];
    ax = b->x - c->x;
    ay = b->y - c->y;
    az = b->z - c->z;
    a = &vertices[face->v[2]];
    bx = a->x - b->x;
    by = a->y - b->y;
    bz = a->z - b->z;
    x = fixMul(ay, bz) - fixMul(by, az);
    y = fixMul(bx, az) - fixMul(ax, bz);
    z = fixMul(ax, by) - fixMul(bx, ay);
    length = x * x + y * y + z * z;
    if (length > 0)
        length = fixSqrt(length);
    else
        length = 1;
    x = (x << 15) / length;
    y = (y << 15) / length;
    z = (z << 15) / length;
    x *= 2;
    y *= 2;
    z *= 2;
    p = &vertices[face->v[0]];
    d = p->x * x + p->y * y + p->z * z;
    face->distance = d;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
}

/* The same for one with a texture */
void setFaceNormalUV(VEC *vertices, POLYGON *face)
{
    VEC *a;
    int az, length, ax;
    VEC *p;
    int y, bz, z, d;
    VEC *c;
    int by, ay;
    VEC *b;
    int x, bx;

    b = &vertices[face->v[3]];
    c = &vertices[face->v[0]];
    ax = b->x - c->x;
    ay = b->y - c->y;
    az = b->z - c->z;
    a = &vertices[face->v[6]];
    bx = a->x - b->x;
    by = a->y - b->y;
    bz = a->z - b->z;
    x = fixMul(ay, bz) - fixMul(by, az);
    y = fixMul(bx, az) - fixMul(ax, bz);
    z = fixMul(ax, by) - fixMul(bx, ay);
    x >>= 2;
    y >>= 2;
    z >>= 2;
    length = x * x + y * y + z * z;
    if (length > 0)
        length = fixSqrt(length);
    else
        length = 1;
    x = (x << 15) / length;
    y = (y << 15) / length;
    z = (z << 15) / length;
    x *= 2;
    y *= 2;
    z *= 2;
    p = &vertices[face->v[0]];
    d = p->x * x + p->y * y + p->z * z;
    face->distance = d;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
}

/* Draws a model that moves: its corners are on a curve through their places at four moments (Catmull-Rom) */
int *keyFrame(KEYFRAMES *k)
{
    int c, size, b;
    VEC *v;
    int after;
    VEC *v0, *v1;
    int scale;
    float u3;
    int i, *p, *m, next, f, before;
    float u2;
    int a, j, d;
    VEC *to;
    int t, n, *q;
    VEC *v2, *v3;
    float u;

    if (!k->model) {
        k->model = loadModel(k->names[0]);
        size = modelStructSize(k->model);
        size += modelStructSize((int *)((char *)k->model + size));
        for (i = 0; i < k->count; i++)
            if (!k->frames[i])
                k->frames[i] = loadPartialModel(k->names[i], size);
        p = k->model + 2;
        for (i = 0; i < k->count; i++) {
            q = k->frames[i] + 2;
            if (q[0] != 2)
                error("Bad key frame");
            if (p[2] != q[2])
                error("Key frame vertex mismatch");
        }
        m = k->model;
        for (i = 0; i < k->count; i++)
            if (m[1] != k->frames[i][1]) {
                scale = fixDiv(m[1], k->frames[i][1]);
                q = k->frames[i];
                q += 2;
                v = (VEC *)(k->frames[i] + 5);
                for (j = 0; j < q[2]; j++) {
                    v->x = fixMul(v->x, scale);
                    v->y = fixMul(v->y, scale);
                    v->z = fixMul(v->z, scale);
                    v++;
                }
            }
    }
    k->time = gameTime % (k->count * k->length);
    t = fixDiv(k->time, k->length);
    n = t >> 16;
    f = t & 65535;
    next = n + 1;
    if (next >= k->count)
        next = 0;
    after = next + 1;
    if (after >= k->count)
        after = 0;
    before = n - 1;
    if (before < 0)
        before = k->count - 1;
    p = k->model + 2;
    if (p[0] != 2)
        error("Bad keyframe 1");
    u = f * (1 / 65536.0);
    u2 = u * u;
    u3 = u2 * u;
    a = (-0.5f * u3 + u2 - 0.5f * u) * 65536.0;
    b = (1.5f * u3 + -2.5f * u2 + 1) * 65536.0;
    c = (2.0f * u2 + -1.5f * u3 + 0.5f * u) * 65536.0;
    d = (0.5f * u3 - 0.5f * u2) * 65536.0;
    v1 = (VEC *)(k->frames[n] + 5);
    v2 = (VEC *)(k->frames[next] + 5);
    to = (VEC *)(k->model + 5);
    v3 = (VEC *)(k->frames[after] + 5);
    v0 = (VEC *)(k->frames[before] + 5);
    for (after = 0; after < p[2]; after++) {
        to->x = fixMul(v0->x, a) + fixMul(v1->x, b) + fixMul(v2->x, c) + fixMul(v3->x, d);
        to->y = fixMul(v0->y, a) + fixMul(v1->y, b) + fixMul(v2->y, c) + fixMul(v3->y, d);
        to->z = fixMul(v0->z, a) + fixMul(v1->z, b) + fixMul(v2->z, c) + fixMul(v3->z, d);
        v0++;
        v1++;
        v2++;
        v3++;
        to++;
    }
    q = (int *)to;
    if (q[0] != 23)
        error("ZBP not found!");
    q += 3;
    v = (VEC *)(k->model + 5);
    do {
        switch (q[0]) {
        case 24:
            setFaceNormalUV(v, q);
            break;
        case 25:
            setFaceNormal(v, q);
            break;
        }
        q += modelStructSize(q) / 4;
    } while (q[0]);
    drawModel(k->model);
    return (int *)(k + 1);
}
