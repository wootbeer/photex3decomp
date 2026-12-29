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
    float ax, ay, az, bx, by, bz, x, y, z, length, distance;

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
    distance = vertices[face->v[0]].x * x + vertices[face->v[0]].y * y + vertices[face->v[0]].z * z;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
    face->distance = distance;
}

/* The same for one with a texture */
void setFaceNormalUV(VEC *vertices, POLYGON *face)
{
    float ax, ay, az, bx, by, bz, x, y, z, length, distance;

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
    distance = vertices[face->v[0]].x * x + vertices[face->v[0]].y * y + vertices[face->v[0]].z * z;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
    face->distance = distance;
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
    VEC *corners1, *corners2, *to, *corners3, *corners0, *corners;
    int *command, *frameCommand;
    int total, fraction, n, f, next, after, before, weight0, weight1, weight2, weight3;
    float part, square, cube;

    if (!animation->model)
        loadKeyframes(animation);
    total = animation->count * animation->length;
    fraction = fixDiv(animation->time, animation->length);
    animation->time = gameTime % total;
    n = fraction >> 16;
    f = fraction & 65535;
    next = n + 1;
    if (next >= animation->count)
        next = 0;
    after = next + 1;
    if (after >= animation->count)
        after = 0;
    before = n - 1;
    if (before < 0)
        before = animation->count - 1;
    command = animation->model + 2;
    if (command[0] != 2)
        error("Bad keyframe 1");
    corners1 = (VEC *)(animation->frames[n] + 5);
    corners2 = (VEC *)(animation->frames[next] + 5);
    to = (VEC *)(animation->model + 5);
    corners3 = (VEC *)(animation->frames[after] + 5);
    corners0 = (VEC *)(animation->frames[before] + 5);
    part = f * (1 / 65536.0);
    square = part * part;
    cube = square * part;
    weight0 = (-0.5f * part - 0.5f * cube + square) * 65536.0;
    weight1 = (1.5f * cube - 2.5f * square + 1.0f) * 65536.0;
    weight2 = (-1.5f * cube + 2.0f * square + 0.5f * part) * 65536.0;
    weight3 = (0.5f * cube + -0.5f * square) * 65536.0;
    for (after = 0; after < command[2]; after++) {
        to->x = fixMul(corners0->x, weight0) + fixMul(corners1->x, weight1) + fixMul(corners2->x, weight2) + fixMul(corners3->x, weight3);
        to->y = fixMul(corners0->y, weight0) + fixMul(corners1->y, weight1) + fixMul(corners2->y, weight2) + fixMul(corners3->y, weight3);
        to->z = fixMul(corners0->z, weight0) + fixMul(corners1->z, weight1) + fixMul(corners2->z, weight2) + fixMul(corners3->z, weight3);
        corners0++;
        corners1++;
        corners2++;
        corners3++;
        to++;
    }
    frameCommand = (int *)to;
    if (frameCommand[0] != 23)
        error("ZBP not found!");
    frameCommand += 3;
    corners = (VEC *)(animation->model + 5);
    do {
        switch (frameCommand[0]) {
        case 24:
            setFaceNormalUV(corners, frameCommand);
            break;
        case 25:
            setFaceNormal(corners, frameCommand);
            break;
        }
        frameCommand += modelStructSize(frameCommand) / 4;
    } while (frameCommand[0]);
    drawModel(animation->model);
    return (int *)(animation + 1);
}
