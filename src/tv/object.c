#include "game.h"

/* the original calls it here */
#pragma function(memcpy);
/* declared by address */
extern int zoom, drawingShadow, textureV, textureU;
void popMatrix();
void pushMatrix();
int setTexture();
int drawMaskedFace();
int drawMixedFace();
void drawModel();
void setCameraMatrix();
void pushTurnedMatrix();
void resetObjects();
int groundHeight();
void worldToView();

/* Something to draw, sorted with the others from far to near. */
typedef struct {
    VEC at, turn;
    int model;
    int size;
    unsigned kind;                  /* 0 a model, 1 a function */
    void (*draw)();
    int argument;
    int distance;
    int box[6];
} OBJECT;
OBJECT objects[256];
int objectCount, cameraColumn, cameraRow;
OBJECT objects[256];
int objectCount, cameraColumn, cameraRow;
extern int ceilingFlag, inTunnel, eyeY, skyHeight, hasSky, eyeX, eyeZ;
void setModelPlace(void *);
void drawSubModel(void *);
int squareNumber(int);
int inSight(int x, int y, int z, int size);

typedef struct { int start[3], height, unknown10[3]; VEC turn; int model; } SHADOW;
typedef struct { int command; VEC at; } CAMERA;

typedef struct { VEC at; int size; VEC from, turn; int model; } SHADOWED;
char shadowPicture[4096];
SHADOWED shadows[64];
int shadowCount;
char shadowPicture[4096];
SHADOWED shadows[64];
int shadowCount;
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[3]; } FACE;
extern VERTEX vertices[];
extern char *texturePage;

void initObjects(void)
{
}

void resetObjects(void)
{
    objectCount = 0;
    shadowCount = 0;
}

void drawObject(OBJECT *o)
{
    int at[4], part[8];

    if (ceilingFlag || inTunnel == 1 || eyeY >= skyHeight || skyHeight >= o->at.y || !hasSky) {
        switch (o->kind) {
        case 0:
            at[1] = o->at.x;
            at[2] = o->at.y;
            at[3] = o->at.z;
            setModelPlace(at);
            part[2] = o->turn.x;
            part[3] = o->turn.y;
            part[4] = o->turn.z;
            part[5] = 0;
            part[6] = 0;
            part[7] = 0;
            part[1] = o->model - (int)part;
            drawSubModel(part);
            break;
        case 1:
            o->draw(o->argument);
            break;
        }
    }
}

void clearObjects(void)
{
    shadowCount = 0;
    objectCount = 0;
    cameraColumn = squareNumber(eyeX);
    cameraRow = squareNumber(eyeZ);
}

int inSight(int x, int y, int z, int size)
{
    int at[4];
    VEC p, v;               /* p is not used, but there is room for it */

    if (inTunnel != 1) {
        int x1 = squareNumber(x), z1 = squareNumber(z);
        signed char dx = x1 - cameraColumn, dz = z1 - cameraRow;

        if (abs(dx) > 5)
            return 2;
        if (abs(dz) > 5)
            return 2;
    }
    at[1] = x;
    at[2] = y;
    at[3] = z;
    setModelPlace(at);
    v.x = 0;
    v.y = 0;
    v.z = 0;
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

    if (inSight(at[0].x, at[0].y, at[0].z, size) == 1) {
        o = &objects[objectCount];
        o->at.x = at[0].x;
        o->at.y = at[0].y;
        o->at.z = at[0].z;
        o->turn.x = at[1].x;
        o->turn.y = at[1].y;
        o->turn.z = at[1].z;
        o->kind = 0;
        o->box[0] = -size;
        o->box[1] = -size;
        o->box[2] = -size;
        o->box[3] = size;
        o->box[4] = size;
        o->box[5] = size;
        o->model = model;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
}

/* Something with a function to draw it */
void addDrawing(void (*draw)(), int argument, VEC *at, int size)
{
    OBJECT *o;

    if (inSight(at->x, at->y, at->z, size) == 1) {
        o = &objects[objectCount];
        o->at.x = at->x;
        o->at.y = at->y;
        o->at.z = at->z;
        o->kind = 1;
        o->box[0] = -size;
        o->box[1] = -size;
        o->box[2] = -size;
        o->box[3] = size;
        o->box[4] = size;
        o->box[5] = size;
        o->draw = draw;
        o->argument = argument;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
}

/* The far ones first */
void sortObjects(void)
{
    OBJECT t;
    int i, j;
    float x, y, z;
    OBJECT *p;

    p = objects;
    for (i = 0; i < objectCount; i++, p++) {
        x = (eyeX << 4) - (p->at.x << 4) >> 4;
        y = (eyeY << 4) - (p->at.y << 4) >> 4;
        z = (eyeZ << 4) - (p->at.z << 4) >> 4;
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
void renderShadow(SHADOW *p)
{
    int sx, sy;
    CAMERA camera;
    int y, x, cy, cx, z, d;

    x = eyeX;
    y = eyeY;
    z = eyeZ;
    sx = scaleX;
    sy = scaleY;
    cx = centerX;
    cy = centerY;
    d = zoom;
    pushMatrix();
    scaleX = 0x1f0000;
    scaleY = -0x1f0000;
    centerX = 0x200000;
    centerY = 0x200000;
    zoom = 65536;
    setCameraMatrix(0x3fff, 0, 0);
    eyeX = 0;
    eyeY = p->height;
    eyeZ = 0;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setModelPlace(&camera);
    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, 0, 0, 0);
    drawingShadow = 1;
    memset(shadowPicture, 0, 4096);
    drawModel(p->model);
    drawingShadow = 0;
    popMatrix();
    scaleX = sx;
    scaleY = sy;
    centerX = cx;
    centerY = cy;
    zoom = d;
    eyeX = x;
    eyeY = y;
    eyeZ = z;
    popMatrix();
}

/* Draws a shadow on the ground, made earlier out of the object's model or always the same */
void drawShadow(SHADOWED *o)
{
    struct { int kind, loaded; char name[16]; } t;
    CAMERA c;
    VEC v;
    FACE f;
    int i, p;

    if (airShadowFlag == 2)
        renderShadow(o);
    c.at.x = o->at.x;
    c.at.y = o->at.y;
    c.at.z = o->at.z;
    setModelPlace(&c);
    v.x = o->at.x + o->size / 2;
    v.z = o->at.z + o->size / 2;
    v.y = groundHeight(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(0, &v);
    v.x = o->at.x - o->size / 2;
    v.z = o->at.z + o->size / 2;
    v.y = groundHeight(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(1, &v);
    v.x = o->at.x - o->size / 2;
    v.z = o->at.z - o->size / 2;
    v.y = groundHeight(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(2, &v);
    v.x = o->at.x + o->size / 2;
    v.z = o->at.z - o->size / 2;
    v.y = groundHeight(v.z, v.x);
    v.x -= o->at.x;
    v.y -= o->at.y;
    v.z -= o->at.z;
    worldToView(3, &v);
    vertices[0].texture[0] = 0xfb0000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0x40000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0x40000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0xfb0000;
    vertices[3].texture[1] = 0xfb0000;
    t.loaded = 0;
    strcpy(t.name, "shadow.raw");
    setTexture(&t);
    if (airShadowFlag == 2) {
        p = textureU / 65536;
        p += textureV / 65536 << 8;
        for (i = 0; i < 64; i++) {
            memcpy(texturePage + p, shadowPicture + i * 64, 64);
            p += 256;
        }
    }
    f.count = 3;
    f.normalX = 0;
    f.normalY = 65536;
    f.normalZ = 0;
    f.distance = 0;
    f.v[0] = 0;
    f.v[1] = 1;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&f);
    else
        drawMaskedFace(&f);
    f.v[0] = 0;
    f.v[1] = 3;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&f);
    else
        drawMaskedFace(&f);
}

/* Puts an object's shadow among the things to draw: where the light through it meets the ground */
void addShadow(VEC *at, int size, int model)
{
    VEC p;
    OBJECT *o;
    int i, h, d;

    if (airShadowFlag && inTunnel != 1 && shadowCount < 64) {
        p.x = at->x;
        p.y = at->y;
        p.z = at->z;
        for (i = 0; i < 256; i++) {
            p.x += viewA;
            p.y += viewB;
            p.z += viewC;
            h = groundHeight(p.z, p.x);
            if (h > p.y)
                break;
        }
        if (i <= 255) {
            d = h - p.y;
            p.x -= fixMul(viewA, d);
            p.y -= fixMul(viewB, d);
            p.z -= fixMul(viewC, d);
            if (inSight(p.x, p.y, p.z, size) == 1) {
                o = &objects[objectCount];
                o->at.x = p.x;
                o->at.y = p.y;
                o->at.z = p.z;
                o->kind = 1;
                o->draw = drawShadow;
                o->size = size;
                o->box[0] = -size;
                o->box[1] = -size;
                o->box[2] = -size;
                o->box[3] = size;
                o->box[4] = size;
                o->box[5] = size;
                o->argument = (int)&shadows[shadowCount];
                shadows[shadowCount].at.x = p.x;
                shadows[shadowCount].at.y = p.y;
                shadows[shadowCount].at.z = p.z;
                shadows[shadowCount].size = size;
                shadows[shadowCount].from.x = at[0].x;
                shadows[shadowCount].from.y = at[0].y;
                shadows[shadowCount].from.z = at[0].z;
                shadows[shadowCount].turn.x = at[1].x;
                shadows[shadowCount].turn.y = at[1].y;
                shadows[shadowCount].turn.z = at[1].z;
                shadows[shadowCount].model = model;
                shadowCount++;
                objectCount++;
                if (objectCount > 256)
                    fatalError("FATAL! Too many objects!");
            }
        }
    }
}
