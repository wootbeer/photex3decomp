#include "game.h"

/* declared by address */
extern int zoom, gameTime;
void lowMemoryNoMusic();
int setModelPlace();
void drawModel();
void setCameraMatrix();
int fileSize();

/* What a model fills, from its middle; size: the distance of its farthest corner */
typedef struct { VEC low, high, middle; int size; VEC half; } BOX;
BOX measureModel(int *);
unsigned modelStructSize(int *);
int *loadPartialModel(char *name, int size);
void freeModel(int *);
void setFaceNormal(), setFaceNormalUV();

/* A model that moves: the places of its corners at up to 16 moments */
typedef struct {
    int kind, size, count, length, time, *model;
    char names[16][16];
    int *frames[16];
} KEYFRAMES;

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;

void initModels(void)
{
}

int *loadModel(char *name)
{
    char s[80];
    int size, c;
    char *p;
    FILE *f;

    size = fileSize("models", name);
    if (!size) {
        sprintf(s, "Unable to get lnth of: %s", name);
        fatalError(s);
    }
    f = openFile("models", name, "rb");
    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        fatalError(s);
    }
    p = malloc(size);
    if (!p) {
        lowMemoryNoMusic();
        p = malloc(size);
        if (!p) {
            sprintf(s, "Out of model mem : %s", name);
            fatalError(s);
        }
    }
    if (fread(p, 1, size, f) != size)
        fatalError("Model read hose");
    fclose(f);
    c = *(unsigned char *)p;
    if (c != 20 && c != 32)
        fatalError("Bad model!");
    return (int *)p;
}

void freeModel(int *p)
{
    int i, *q;

    if (p) {
        q = p;
        if (p[0] == 32) {
            freeModel((int *)p[5]);
            for (i = 0; i < q[2]; i++)
                freeModel((int *)q[70 + i]);
        }
        free(p);
    }
}

/* How long a command of a model is */
unsigned modelStructSize(int *p)
{
    switch (p[0]) {
    case 0:
        return 4;
    case 1:
        return 16;
    case 2:
        return p[2] * 12 + 12;
    case 3:
    case 31:
        return p[2] * 4 + 12;
    case 4:
        return p[2] * 8 + 12;
    case 5:
    case 6:
    case 7:
    case 8:
    case 15:
    case 21:
    case 25:
    case 26:
    case 27:
    case 33:
        return p[1] * 4 + 24;
    case 9:
        return 32;
    case 10:
    case 11:
    case 18:
    case 20:
        return 8;
    case 12:
        return 28;
    case 13:
        return 24;
    case 14:
    case 17:
    case 24:
    case 30:
        return p[1] * 12 + 24;
    case 16:
        return 20;
    case 22:
        return p[1] * 4 + 8;
    case 23:
        return 12;
    case 29:
        return p[2] * 32 + 28;
    case 32:
        return 344;
    default:
        fatalError("Bad MRGL type");
        return 4;
    }
}

BOX measureModel(int *model)
{
    char s[80];
    int scale;
    float halfZ;
    int minZ, maxY;
    float x;
    int maxX, *c, i;
    BOX box;
    float halfY;
    int *m;
    float y;
    VEC *v;
    float halfX;
    int *p, maxZ;
    float z;
    int minX, minY;

    c = model;
    if (model[0] == 32) {
        m = loadModel((char *)(model + 6));
        box = measureModel(m);
        freeModel(m);
        return box;
    }
    p = model + 2;
    v = (VEC *)(p + 3);
    if (c[0] != 20)
        fatalError("Unable to read magnify!");
    scale = 0x7fffffff / c[1] * 2;
    if (p[0] != 2) {
        sprintf(s, "Unable to read verticies in model!");
        fatalError(s);
    }
    maxZ = 0x80000000;
    maxY = 0x80000000;
    maxX = 0x80000000;
    minZ = 0x7fffffff;
    minY = 0x7fffffff;
    minX = 0x7fffffff;
    z = 0;
    y = 0;
    x = 0;
    for (i = 0; i < p[2]; i++) {
        if (v[i].x > maxX)
            maxX = v[i].x;
        if (v[i].y > maxY)
            maxY = v[i].y;
        if (v[i].z > maxZ)
            maxZ = v[i].z;
        if (v[i].x < minX)
            minX = v[i].x;
        if (v[i].y < minY)
            minY = v[i].y;
        if (v[i].z < minZ)
            minZ = v[i].z;
        x += v[i].x;
        y += v[i].y;
        z += v[i].z;
    }
    box.high.x = fixMul(maxX, scale);
    box.high.y = fixMul(maxY, scale);
    box.high.z = fixMul(maxZ, scale);
    box.low.x = fixMul(minX, scale);
    box.low.y = fixMul(minY, scale);
    box.low.z = fixMul(minZ, scale);
    x /= p[2];
    y /= p[2];
    z /= p[2];
    box.middle.x = fixMul(x, scale);
    box.middle.y = fixMul(y, scale);
    box.middle.z = fixMul(z, scale);
    box.half.x = abs(box.high.x);
    if (box.half.x < abs(box.low.x))
        box.half.x = abs(box.low.x);
    box.half.y = abs(box.high.y);
    if (box.half.y < abs(box.low.y))
        box.half.y = abs(box.low.y);
    box.half.z = abs(box.high.z);
    if (box.half.z < abs(box.low.z))
        box.half.z = abs(box.low.z);
    halfX = box.half.x;
    halfY = box.half.y;
    halfZ = box.half.z;
    box.size = sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
    return box;
}

/* Draws a model alone, from a distance that suits its size */
void drawModelAlone(int *model)
{
    int at[4];
    BOX box, b;

    b = measureModel(model);
    box = b;
    setCameraMatrix(0, 0, 0);
    zoom = 65536;
    eyeX = 0;
    eyeY = 0;
    eyeZ = -box.size * 16;
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setModelPlace(at);
    drawModel(model);
}

/* The first bytes of a model: enough to show it */
int *loadPartialModel(char *name, int size)
{
    char *p;
    char s[80];
    int c;
    FILE *f = openFile("models", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        fatalError(s);
    }
    p = malloc(size + 4);
    if (!p) {
        lowMemoryNoMusic();
        p = malloc(size + 4);
        if (!p) {
            sprintf(s, "Out of partial model mem : %s", name);
            fatalError(s);
        }
    }
    if (fread(p, 1, size, f) != size)
        fatalError("Model read hose");
    fclose(f);
    c = *(unsigned char *)p;
    if (c != 20 && c != 32)
        fatalError("Bad model!");
    *(int *)(p + size) = 0;
    return (int *)p;
}

/* The direction a polygon faces */
void setFaceNormal(VEC *vertices, POLYGON *f)
{
    int z, ax, ay, bx;
    VEC *p, *c;
    int y, by, bz, x, d, az;
    VEC *a;
    int length;
    VEC *b;

    b = &vertices[f->v[1]];
    c = &vertices[f->v[0]];
    ax = b->x - c->x;
    ay = b->y - c->y;
    az = b->z - c->z;
    a = &vertices[f->v[2]];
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
    p = &vertices[f->v[0]];
    d = p->x * x + p->y * y + p->z * z;
    f->distance = d;
    f->normal.x = x;
    f->normal.y = y;
    f->normal.z = z;
}

/* The same for one with a texture */
void setFaceNormalUV(VEC *vertices, POLYGON *f)
{
    VEC *a;
    int az, length, ax;
    VEC *p;
    int y, bz, z, d;
    VEC *c;
    int by, ay;
    VEC *b;
    int x, bx;

    b = &vertices[f->v[3]];
    c = &vertices[f->v[0]];
    ax = b->x - c->x;
    ay = b->y - c->y;
    az = b->z - c->z;
    a = &vertices[f->v[6]];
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
    p = &vertices[f->v[0]];
    d = p->x * x + p->y * y + p->z * z;
    f->distance = d;
    f->normal.x = x;
    f->normal.y = y;
    f->normal.z = z;
}

/* Draws a model that moves: its corners are on a curve through their places at four moments (Catmull-Rom) */
int *drawKeyframes(KEYFRAMES *k)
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
                fatalError("Bad key frame");
            if (p[2] != q[2])
                fatalError("Key frame vertex mismatch");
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
        fatalError("Bad keyframe 1");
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
        fatalError("ZBP not found!");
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
