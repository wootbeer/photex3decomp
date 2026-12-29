#include "game.h"

/* the original calls it here */
#pragma function(memcpy);
/* declared by address */
extern int zoom, drawingShadow, textureV, textureU;
void popMatrix();
void pushMatrix();
int setTex();
int maskFace();
int drawMixedFace();
void drawModel();
void setCameraMatrix();
void pushTurnedMatrix();
void resetObject();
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
extern int ceilingFlag, levelKind, eyeY, skyHeight, hasSky, eyeX, eyeZ;
void setPlace(void *);
void subModel(void *);
int squareNumber(int);
int isObjectVisible(int x, int y, int z, int size);

typedef struct { int at[3], size, from[3]; VEC turn; int model; } SHADOW;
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

void resetObject(void)
{
    objectCount = 0;
    shadowCount = 0;
}

void drawObject(OBJECT *object)
{
    int at[4], node[8];

    if (ceilingFlag || levelKind == 1 || eyeY >= skyHeight || skyHeight >= object->at.y || !hasSky) {
        switch (object->kind) {
        case 0:
            at[1] = object->at.x;
            at[2] = object->at.y;
            at[3] = object->at.z;
            setPlace(at);
            node[2] = object->turn.x;
            node[3] = object->turn.y;
            node[4] = object->turn.z;
            node[5] = 0;
            node[6] = 0;
            node[7] = 0;
            node[1] = object->model - (int)node;
            subModel(node);
            break;
        case 1:
            object->draw(object->argument);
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

int isObjectVisible(int x, int y, int z, int size)
{
    int at[4];
    VEC unusedPlace, seen;               /* p is not used, but there is room for it */

    if (levelKind != 1) {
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
    setPlace(at);
    seen.x = 0;
    seen.y = 0;
    seen.z = 0;
    seen = viewPoint(&seen);
    seen.x >>= viewShift;
    seen.y >>= viewShift;
    seen.z >>= viewShift;
    if (seen.z + size < 0)
        return 0;
    if (seen.x - size > seen.z)
        return 0;
    if (seen.x + size < -seen.z)
        return 0;
    if (seen.y - size > seen.z)
        return 0;
    if (seen.y + size < -seen.z)
        return 0;
    return 1;
}

void addObjectToWorld(VEC *at, int model, int size)
{
    OBJECT *object;

    if (isObjectVisible(at[0].x, at[0].y, at[0].z, size) == 1) {
        object = &objects[objectCount];
        object->at.x = at[0].x;
        object->at.y = at[0].y;
        object->at.z = at[0].z;
        object->turn.x = at[1].x;
        object->turn.y = at[1].y;
        object->turn.z = at[1].z;
        object->kind = 0;
        object->box[0] = -size;
        object->box[1] = -size;
        object->box[2] = -size;
        object->box[3] = size;
        object->box[4] = size;
        object->box[5] = size;
        object->model = model;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
}

/* Something with a function to draw it */
void addDrawing(void (*draw)(), int argument, VEC *at, int size)
{
    OBJECT *object;

    if (isObjectVisible(at->x, at->y, at->z, size) == 1) {
        object = &objects[objectCount];
        object->at.x = at->x;
        object->at.y = at->y;
        object->at.z = at->z;
        object->kind = 1;
        object->box[0] = -size;
        object->box[1] = -size;
        object->box[2] = -size;
        object->box[3] = size;
        object->box[4] = size;
        object->box[5] = size;
        object->draw = draw;
        object->argument = argument;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
}

/* The far ones first */
void sortObjects(void)
{
    OBJECT swap;
    int i, j;
    float x, y, z;
    OBJECT *object;

    object = objects;
    for (i = 0; i < objectCount; i++, object++) {
        x = (eyeX << 4) - (object->at.x << 4) >> 4;
        y = (eyeY << 4) - (object->at.y << 4) >> 4;
        z = (eyeZ << 4) - (object->at.z << 4) >> 4;
        object->distance = sqrt(x * x + y * y + z * z);
    }
    for (i = 0; i < objectCount - 1; i++)
        for (j = i + 1; j < objectCount; j++)
            if (objects[i].distance < objects[j].distance) {
                swap = objects[i];
                objects[i] = objects[j];
                objects[j] = swap;
            }
}

/* Draws the shadow of a model, seen from above */
void renderShadow(SHADOW *shadow)
{
    int oldScaleX, oldScaleY;
    CAMERA camera;
    int y, x, oldCenterY, oldCenterX, z, oldZoom;

    x = eyeX;
    y = eyeY;
    z = eyeZ;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = zoom;
    pushMatrix();
    scaleX = 0x1f0000;
    scaleY = -0x1f0000;
    centerX = 0x200000;
    centerY = 0x200000;
    zoom = 65536;
    setCameraMatrix(0x3fff, 0, 0);
    eyeX = 0;
    eyeY = shadow->size;
    eyeZ = 0;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
    pushTurnedMatrix(shadow->turn.x, shadow->turn.y, shadow->turn.z, 0, 0, 0);
    drawingShadow = 1;
    memset(shadowPicture, 0, 4096);
    drawModel(shadow->model);
    drawingShadow = 0;
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = x;
    eyeY = y;
    eyeZ = z;
    popMatrix();
}

/* Draws a shadow on the ground, made earlier out of the object's model or always the same */
void drawObjectShadow(SHADOWED *shadowed)
{
    struct { int kind, loaded; char name[16]; } texture;
    CAMERA camera;
    VEC corner;
    FACE f;
    int i, pageAt;

    if (airShadowFlag == 2)
        renderShadow(shadowed);
    camera.at.x = shadowed->at.x;
    camera.at.y = shadowed->at.y;
    camera.at.z = shadowed->at.z;
    setPlace(&camera);
    corner.x = shadowed->at.x + shadowed->size / 2;
    corner.z = shadowed->at.z + shadowed->size / 2;
    corner.y = groundHeight(corner.z, corner.x);
    corner.x -= shadowed->at.x;
    corner.y -= shadowed->at.y;
    corner.z -= shadowed->at.z;
    worldToView(0, &corner);
    corner.x = shadowed->at.x - shadowed->size / 2;
    corner.z = shadowed->at.z + shadowed->size / 2;
    corner.y = groundHeight(corner.z, corner.x);
    corner.x -= shadowed->at.x;
    corner.y -= shadowed->at.y;
    corner.z -= shadowed->at.z;
    worldToView(1, &corner);
    corner.x = shadowed->at.x - shadowed->size / 2;
    corner.z = shadowed->at.z - shadowed->size / 2;
    corner.y = groundHeight(corner.z, corner.x);
    corner.x -= shadowed->at.x;
    corner.y -= shadowed->at.y;
    corner.z -= shadowed->at.z;
    worldToView(2, &corner);
    corner.x = shadowed->at.x + shadowed->size / 2;
    corner.z = shadowed->at.z - shadowed->size / 2;
    corner.y = groundHeight(corner.z, corner.x);
    corner.x -= shadowed->at.x;
    corner.y -= shadowed->at.y;
    corner.z -= shadowed->at.z;
    worldToView(3, &corner);
    vertices[0].texture[0] = 0xfb0000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0x40000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0x40000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0xfb0000;
    vertices[3].texture[1] = 0xfb0000;
    texture.loaded = 0;
    strcpy(texture.name, "shadow.raw");
    setTex(&texture);
    if (airShadowFlag == 2) {
        pageAt = textureU / 65536;
        pageAt += textureV / 65536 << 8;
        for (i = 0; i < 64; i++) {
            memcpy(texturePage + pageAt, shadowPicture + i * 64, 64);
            pageAt += 256;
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
        maskFace(&f);
    f.v[0] = 0;
    f.v[1] = 3;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&f);
    else
        maskFace(&f);
}

/* Puts an object's shadow among the things to draw: where the light through it meets the ground */
void addShadow(VEC *at, int size, int model)
{
    VEC place;
    OBJECT *object;
    int i, ground, height;

    if (airShadowFlag && levelKind != 1 && shadowCount < 64) {
        place.x = at->x;
        place.y = at->y;
        place.z = at->z;
        for (i = 0; i < 256; i++) {
            place.x += viewA;
            place.y += viewB;
            place.z += viewC;
            ground = groundHeight(place.z, place.x);
            if (ground > place.y)
                break;
        }
        if (i <= 255) {
            height = ground - place.y;
            place.x -= fixMul(viewA, height);
            place.y -= fixMul(viewB, height);
            place.z -= fixMul(viewC, height);
            if (isObjectVisible(place.x, place.y, place.z, size) == 1) {
                object = &objects[objectCount];
                object->at.x = place.x;
                object->at.y = place.y;
                object->at.z = place.z;
                object->kind = 1;
                object->draw = drawObjectShadow;
                object->size = size;
                object->box[0] = -size;
                object->box[1] = -size;
                object->box[2] = -size;
                object->box[3] = size;
                object->box[4] = size;
                object->box[5] = size;
                object->argument = (int)&shadows[shadowCount];
                shadows[shadowCount].at.x = place.x;
                shadows[shadowCount].at.y = place.y;
                shadows[shadowCount].at.z = place.z;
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
                    error("FATAL! Too many objects!");
            }
        }
    }
}
