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
    VEC *first, *cornerC;
    int y, by, bz, x, distance, az;
    VEC *cornerA;
    int length;
    VEC *cornerB;

    cornerB = &vertices[face->v[1]];
    cornerC = &vertices[face->v[0]];
    ax = cornerB->x - cornerC->x;
    ay = cornerB->y - cornerC->y;
    az = cornerB->z - cornerC->z;
    cornerA = &vertices[face->v[2]];
    bx = cornerA->x - cornerB->x;
    by = cornerA->y - cornerB->y;
    bz = cornerA->z - cornerB->z;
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
    first = &vertices[face->v[0]];
    distance = first->x * x + first->y * y + first->z * z;
    face->distance = distance;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
}

/* The same for one with a texture */
void setFaceNormalUV(VEC *vertices, POLYGON *face)
{
    VEC *cornerA;
    int az, length, ax;
    VEC *first;
    int y, bz, z, distance;
    VEC *cornerC;
    int by, ay;
    VEC *cornerB;
    int x, bx;

    cornerB = &vertices[face->v[3]];
    cornerC = &vertices[face->v[0]];
    ax = cornerB->x - cornerC->x;
    ay = cornerB->y - cornerC->y;
    az = cornerB->z - cornerC->z;
    cornerA = &vertices[face->v[6]];
    bx = cornerA->x - cornerB->x;
    by = cornerA->y - cornerB->y;
    bz = cornerA->z - cornerB->z;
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
    first = &vertices[face->v[0]];
    distance = first->x * x + first->y * y + first->z * z;
    face->distance = distance;
    face->normal.x = x;
    face->normal.y = y;
    face->normal.z = z;
}

/* Draws a model that moves: its corners are on a curve through their places at four moments (Catmull-Rom) */
int *keyFrame(KEYFRAMES *keys)
{
    int weight2, size, weight1;
    VEC *corners;
    int after;
    VEC *corners0, *corners1;
    int scale;
    float cube;
    int i, *command, *model, next, f, before;
    float square;
    int weight0, j, weight3;
    VEC *to;
    int fraction, n, *frameCommand;
    VEC *corners2, *corners3;
    float part;

    if (!keys->model) {
        keys->model = loadModel(keys->names[0]);
        size = modelStructSize(keys->model);
        size += modelStructSize((int *)((char *)keys->model + size));
        for (i = 0; i < keys->count; i++)
            if (!keys->frames[i])
                keys->frames[i] = loadPartialModel(keys->names[i], size);
        command = keys->model + 2;
        for (i = 0; i < keys->count; i++) {
            frameCommand = keys->frames[i] + 2;
            if (frameCommand[0] != 2)
                error("Bad key frame");
            if (command[2] != frameCommand[2])
                error("Key frame vertex mismatch");
        }
        model = keys->model;
        for (i = 0; i < keys->count; i++)
            if (model[1] != keys->frames[i][1]) {
                scale = fixDiv(model[1], keys->frames[i][1]);
                frameCommand = keys->frames[i];
                frameCommand += 2;
                corners = (VEC *)(keys->frames[i] + 5);
                for (j = 0; j < frameCommand[2]; j++) {
                    corners->x = fixMul(corners->x, scale);
                    corners->y = fixMul(corners->y, scale);
                    corners->z = fixMul(corners->z, scale);
                    corners++;
                }
            }
    }
    keys->time = gameTime % (keys->count * keys->length);
    fraction = fixDiv(keys->time, keys->length);
    n = fraction >> 16;
    f = fraction & 65535;
    next = n + 1;
    if (next >= keys->count)
        next = 0;
    after = next + 1;
    if (after >= keys->count)
        after = 0;
    before = n - 1;
    if (before < 0)
        before = keys->count - 1;
    command = keys->model + 2;
    if (command[0] != 2)
        error("Bad keyframe 1");
    part = f * (1 / 65536.0);
    square = part * part;
    cube = square * part;
    weight0 = (-0.5f * cube + square - 0.5f * part) * 65536.0;
    weight1 = (1.5f * cube + -2.5f * square + 1) * 65536.0;
    weight2 = (2.0f * square + -1.5f * cube + 0.5f * part) * 65536.0;
    weight3 = (0.5f * cube - 0.5f * square) * 65536.0;
    corners1 = (VEC *)(keys->frames[n] + 5);
    corners2 = (VEC *)(keys->frames[next] + 5);
    to = (VEC *)(keys->model + 5);
    corners3 = (VEC *)(keys->frames[after] + 5);
    corners0 = (VEC *)(keys->frames[before] + 5);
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
    corners = (VEC *)(keys->model + 5);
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
    drawModel(keys->model);
    return (int *)(keys + 1);
}
