#include "game.h"

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;
/* A model that moves: the places of its corners at up to 16 moments */
typedef struct {
    int kind, size, count, length, time, *model;
    char names[16][16];
    int *frames[16];
} KEYFRAMES;

/* The direction a polygon faces */
void setFaceNormal(VEC *vertices, POLYGON *face)
{
    float ax, ay, az, bx, by, bz, x, y, z, length, d;

    ax = vertices[face->v[1]].x - vertices[face->v[0]].x;
    ay = vertices[face->v[1]].y - vertices[face->v[0]].y;
    az = vertices[face->v[1]].z - vertices[face->v[0]].z;
    bx = vertices[face->v[2]].x - vertices[face->v[1]].x;
    by = vertices[face->v[2]].y - vertices[face->v[1]].y;
    bz = vertices[face->v[2]].z - vertices[face->v[1]].z;
    x = ay * bz - by * az;
    y = bx * az - ax * bz;
    z = ax * by - bx * ay;
    length = sqrt(x * x + y * y + z * z);
    if (length == 0)
        length = 65535;
    x = x / length * 65535.0;
    y = y / length * 65535.0;
    z = z / length * 65535.0;
    d = vertices[face->v[0]].x * x + vertices[face->v[0]].y * y + vertices[face->v[0]].z * z;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
    face->distance = d;
}

/* The same for one with a texture */
void setFaceNormalUV(VEC *vertices, POLYGON *face)
{
    float ax, ay, az, bx, by, bz, x, y, z, length, d;

    ax = vertices[face->v[3]].x - vertices[face->v[0]].x;
    ay = vertices[face->v[3]].y - vertices[face->v[0]].y;
    az = vertices[face->v[3]].z - vertices[face->v[0]].z;
    bx = vertices[face->v[6]].x - vertices[face->v[3]].x;
    by = vertices[face->v[6]].y - vertices[face->v[3]].y;
    bz = vertices[face->v[6]].z - vertices[face->v[3]].z;
    x = ay * bz - by * az;
    y = bx * az - ax * bz;
    z = ax * by - bx * ay;
    length = sqrt(x * x + y * y + z * z);
    if (length == 0)
        length = 65535;
    x = x / length * 65535.0;
    y = y / length * 65535.0;
    z = z / length * 65535.0;
    d = vertices[face->v[0]].x * x + vertices[face->v[0]].y * y + vertices[face->v[0]].z * z;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
    face->distance = d;
}

/* Loads the model and its corners at all the moments, all in the same size */
void loadKeyframes(KEYFRAMES *animation)
{
    int i, *p, *m, size;

    animation->model = loadModel(animation->names[0]);
    size = modelStructSize(animation->model);
    p = (int *)((char *)animation->model + size);
    size += modelStructSize(p);
    for (i = 0; i < animation->count; i++)
        if (!animation->frames[i])
            animation->frames[i] = loadPartialModel(animation->names[i], size);
    p = animation->model + 2;
    for (i = 0; i < animation->count; i++) {
        int *q;
        q = animation->frames[i] + 2;
        if (q[0] != 2)
            error("Bad key frame");
        if (p[2] != q[2])
            error("Key frame vertex mismatch");
    }
    m = animation->model;
    for (i = 0; i < animation->count; i++)
        if (m[1] != animation->frames[i][1]) {
            int *q, j, scale;
            VEC *v;

            scale = fixDiv(m[1], animation->frames[i][1]);
            q = animation->frames[i];
            q += 2;
            v = (VEC *)(animation->frames[i] + 5);
            for (j = 0; j < q[2]; j++) {
                v->x = fixMul(v->x, scale);
                v->y = fixMul(v->y, scale);
                v->z = fixMul(v->z, scale);
                v++;
            }
        }
}

/* Draws a model that moves: its corners are on a curve through their places at four moments (Catmull-Rom) */
int *keyFrame(KEYFRAMES *animation)
{
    VEC *v2, *v, *v3, *v1, *v0, *to;
    float u, u2, u3;
    int *p, c, total, t, n, f, next, after, before, a, b, *q;
    int d;

    if (!animation->model)
        loadKeyframes(animation);
    total = animation->count * animation->length;
    t = fixDiv(animation->time, animation->length);
    animation->time = gameTime % total;
    n = t >> 16;
    f = t & 65535;
    next = n + 1;
    if (next >= animation->count)
        next = 0;
    after = next + 1;
    if (after >= animation->count)
        after = 0;
    before = n - 1;
    if (before < 0)
        before = animation->count - 1;
    p = animation->model + 2;
    if (p[0] != 2)
        error("Bad keyframe 1");
    v1 = (VEC *)(5 + animation->frames[n]);
    v2 = (VEC *)(animation->frames[next] + 5);
    v0 = (VEC *)(animation->frames[before] + 5);
    v3 = (VEC *)(animation->frames[after] + 5);
    to = (VEC *)(animation->model + 5);
    u = f * (1 / 65536.0);
    u2 = u * u;
    u3 = u2 * u;
    a = (-0.5f * u - 0.5f * u3 + u2) * 65536.0;
    b = (1.5f * u3 - 2.5f * u2 + 1.0f) * 65536.0;
    c = (-1.5f * u3 + 2.0f * u2 + 0.5f * u) * 65536.0;
    d = (0.5f * u3 + -0.5f * u2) * 65536.0;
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
    v = (VEC *)(animation->model + 5);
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
    drawModel(animation->model);
    return (int *)(animation + 1);
}
