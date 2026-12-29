#include "game.h"

/* A shadow: of a model, or of something with a function to draw it */
typedef struct {
    VEC at;
    int size, heading;
    VEC from, turn;
    int model;
    void (*draw)();
    int argument;
} SHADOW;

int shadowCount, cameraColumn, cameraRow;
char shadowPicture[4096];
SHADOW shadows[64];

int objectCount;
OBJECT objects[256];

void initObjects(void)
{
}

void freeObjects(void)
{
}

void resetObject(void)
{
    objectCount = 0;
    shadowCount = 0;
}

/* Draws a model or calls the function that draws something, in the light and the fog of its place */
void drawObject(OBJECT *object)
{
    CAMERA camera;
    VEC p, light;
    int ambient, z;

    if (skyHeight > eyeY && object->at.y > skyHeight)
        return;
    if (skyHeight < eyeY && object->at.y < skyHeight)
        return;
    light.x = viewA;
    light.y = viewB;
    light.z = viewC;
    ambient = getAmbientLight();
    if (object->at.y < 0) {
        p.x = object->at.x;
        p.y = object->at.y;
        p.z = object->at.z;
        setAmbientLight(groundLightAt(&p) + ambient);
        setLightVector(0, 0, 0);
    }
    camera.at.x = object->at.x;
    camera.at.y = object->at.y;
    camera.at.z = object->at.z;
    setPlace(&camera);
    p.x = p.y = p.z = 0;
    worldToView(0, &p);
    z = vertices[0].z >> viewShift;
    z = fixMul(z, zoom);
    z = mulDiv(z, 65535, 0x280000);
    if (z > 65535)
        z = 65535;
    setTextureDetail(65535 - z);
    modelFog = fogOfVertex(0) >> 4;
    switch (object->kind) {
    case 0:
        pushTurnedMatrix(object->turn.x, object->turn.y, object->turn.z, 0, 0, 0);
        if (modelFog < 0xf00)
            drawModel(object->model);
        popMatrix();
        break;
    case 1:
        if (modelFog < 0xf00)
            object->draw(object->argument);
        break;
    }
    viewA = light.x;
    viewB = light.y;
    viewC = light.z;
    setAmbientLight(ambient);
}

void clearObjects(void)
{
    shadowCount = 0;
    objectCount = 0;
    cameraColumn = computeGridX(eyeX);
    cameraRow = computeGridZ(eyeZ);
}

/* 0: outside the picture, 1: in it, 2: too far away, or behind the ground */
int isObjectVisible(int x, int y, int z, int size)
{
    int at[4], dx, dz;
    VEC seen;

    if (eyeY < 0 && y > 0 && (!cavernHolesSeen || !groundHolesSeen))
        return 2;
    if (eyeY > 0 && y < 0 && (!cavernHolesSeen || !groundHolesSeen))
        return 2;
    if (levelKind != 1) {
        dx = DELTA(x, eyeX);
        dz = DELTA(z, eyeZ);
        if (abs(dx) > 0x500000)
            return 2;
        if (abs(dz) > 0x500000)
            return 2;
    }
    if (y < 0 && !cavernSquareSeen(computeGridX(x), computeGridZ(z)))
        return 2;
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

int addObjectToWorld(VEC *at, int model, int size)
{
    OBJECT *object;
    int seen;

    seen = isObjectVisible(at[0].x, at[0].y, at[0].z, size);
    if (seen == 1) {
        object = &objects[objectCount];
        object->at.x = at[0].x;
        object->at.y = at[0].y;
        object->at.z = at[0].z;
        object->turn.x = at[1].x;
        object->turn.y = at[1].y;
        object->turn.z = at[1].z;
        object->model = model;
        object->size = size;
        object->low.x = -size;
        object->low.y = -size;
        object->low.z = -size;
        object->high.x = size;
        object->high.y = size;
        object->high.z = size;
        object->kind = 0;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

/* The same when it is known what the model fills */
int addObjectWithBox(VEC *at, int model, int size, VEC *box)
{
    OBJECT *object;
    int seen;

    seen = isObjectVisible(at[0].x, at[0].y, at[0].z, size);
    if (seen == 1) {
        object = &objects[objectCount];
        object->at.x = at[0].x;
        object->at.y = at[0].y;
        object->at.z = at[0].z;
        object->turn.x = at[1].x;
        object->turn.y = at[1].y;
        object->turn.z = at[1].z;
        object->model = model;
        object->size = size;
        object->low.x = box[0].x;
        object->low.y = box[0].y;
        object->low.z = box[0].z;
        object->high.x = box[1].x;
        object->high.y = box[1].y;
        object->high.z = box[1].z;
        object->kind = 0;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

/* Something with a function to draw it. With a size below 0 it is there only if nearly its middle is in sight */
int addDrawing(void (*draw)(), int argument, VEC *at, int size)
{
    OBJECT *object;
    int seen;

    if (size < 0) {
        size = -size;
        seen = isObjectVisible(at->x, at->y, at->z, 256);
    } else
        seen = isObjectVisible(at->x, at->y, at->z, size);
    if (seen == 1) {
        object = &objects[objectCount];
        object->at.x = at->x;
        object->at.y = at->y;
        object->at.z = at->z;
        object->size = size;
        object->low.x = -size;
        object->low.y = -size;
        object->low.z = -size;
        object->high.x = size;
        object->high.y = size;
        object->high.z = size;
        object->kind = 1;
        object->draw = draw;
        object->argument = argument;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

int addDrawingWithBox(void (*draw)(), int argument, VEC *at, int size, VEC *box)
{
    OBJECT *object;
    int seen;

    seen = isObjectVisible(at->x, at->y, at->z, size);
    if (seen == 1) {
        object = &objects[objectCount];
        object->at.x = at->x;
        object->at.y = at->y;
        object->at.z = at->z;
        object->size = size;
        object->low.x = box[0].x;
        object->low.y = box[0].y;
        object->low.z = box[0].z;
        object->high.x = box[1].x;
        object->high.y = box[1].y;
        object->high.z = box[1].z;
        object->kind = 1;
        object->draw = draw;
        object->argument = argument;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

/* The far ones first */
void sortObjects(void)
{
    int i, j, high;
    float x, y, z;
    OBJECT swap, *object;

    object = objects;
    for (i = 0; i < objectCount; i++) {
        x = (eyeX << 6) - (object->at.x << 6) >> 6;
        high = (eyeY << 6) - (object->at.y << 6) >> 6;
        y = high;
        z = (eyeZ << 6) - (object->at.z << 6) >> 6;
        object->distance = sqrt(x * x + y * y + z * z);
        object++;
    }
    for (i = 0; i < objectCount - 1; i++)
        for (j = i + 1; j < objectCount; j++)
            if (objects[i].distance < objects[j].distance) {
                swap = objects[i];
                objects[i] = objects[j];
                objects[j] = swap;
            }
}

/* Makes the depth buffer empty where a cube of this size is */
void clearDepthCube(int size)
{
    int box[3];
    VEC v;

    size = fixMul(size, 56000);
    v.x = size;
    v.y = size;
    v.z = size;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.z = -v.z;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    v.y = -v.y;
    worldToView(4, &v);
    v.x = -v.x;
    worldToView(5, &v);
    v.z = -v.z;
    worldToView(6, &v);
    v.x = -v.x;
    worldToView(7, &v);
    box[1] = 0;
    box[2] = 8;
    wipe(box);
}

/* What is drawn from here on is before all that is in the depth buffer */
void raiseDepth(void)
{
    if (useZFlag) {
        depthBias += 0x1000000;
        if (depthBias > 0x7e000000) {
            depthBias = 0;
            clearZbuffer();
        }
    }
}

/* Draws the shadow of a model, seen from above */
void renderShadow(SHADOW *shadow)
{
    int oldEyeX, oldEyeY, oldEyeZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom;
    CAMERA camera;

    oldEyeX = eyeX;
    oldEyeY = eyeY;
    oldEyeZ = eyeZ;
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
    if (!shadow->model)
        shadow->draw(shadow->argument);
    else
        drawModel(shadow->model);
    drawingShadow = 0;
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = oldEyeX;
    eyeY = oldEyeY;
    eyeZ = oldEyeZ;
    popMatrix();
}

/* A square with these corners, put on the ground. The first argument is not used */
void drawShadowSquare(int unused, VERTEX a, VERTEX b, VERTEX c, VERTEX d)
{
    CAMERA camera;
    VEC v;
    TRIANGLE face;
    int x = a.x, y = a.y, z = a.z;

    camera.at.x = x;
    camera.at.z = z;
    camera.at.y = heightBelow(z, x, y);
    setPlace(&camera);
    v.x = 0;
    v.y = 0;
    v.z = 0;
    worldToView(0, &v);
    v.x = b.x - x;
    v.y = heightBelow(b.z, b.x, y) - camera.at.y;
    v.z = b.z - z;
    worldToView(1, &v);
    v.x = c.x - x;
    v.y = heightBelow(c.z, c.x, y) - camera.at.y;
    v.z = c.z - z;
    worldToView(2, &v);
    v.x = d.x - x;
    v.y = heightBelow(d.z, d.x, y) - camera.at.y;
    v.z = d.z - z;
    worldToView(3, &v);
    vertices[0].texture[0] = a.texture[0];
    vertices[0].texture[1] = a.texture[1];
    vertices[1].texture[0] = b.texture[0];
    vertices[1].texture[1] = b.texture[1];
    vertices[2].texture[0] = c.texture[0];
    vertices[2].texture[1] = c.texture[1];
    vertices[3].texture[0] = d.texture[0];
    vertices[3].texture[1] = d.texture[1];
    face.count = 3;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&face);
    else
        drawMixedFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&face);
    else
        drawMixedFace(&face);
}

/* Not used */
int crossProduct(int a, int b, int c, int d)
{
    return a * d - b * c;
}

/* Not used */
int dotProduct(int a, int b, int c, int d)
{
    return a * c + b * d;
}

/* Draws a shadow on the ground, made earlier out of the object's model or always the same */
void drawObjectShadow(SHADOW *shadow)
{
    VERTEX corner[4];
    TEXTURENAME texture;

    if (!viewA && !viewB && !viewC)
        return;
    if (airShadowFlag == 2 && !direct3DActive)
        renderShadow(shadow);
    if (airShadowFlag == 1) {
        int size, s, c;

        size = shadow->size;
        if (screenHeight == 200)
            size = fixMul(size, 46333);
        c = fixMul(cosine(shadow->heading + 0x4000), size);
        s = fixMul(sine(shadow->heading + 0x4000), size);
        corner[0].x = shadow->at.x - c + s;
        corner[0].y = shadow->at.y + size;
        corner[0].z = shadow->at.z + c + s;
        corner[1].x = shadow->at.x - c - s;
        corner[1].z = shadow->at.z - c + s;
        corner[2].x = shadow->at.x + c - s;
        corner[2].z = shadow->at.z - c - s;
        corner[3].x = shadow->at.x + c + s;
        corner[3].z = shadow->at.z + c - s;
    } else {
        int size;

        size = shadow->size;
        if (screenHeight == 200)
            size = fixMul(size, 46333);
        corner[0].x = size + shadow->at.x;
        corner[0].y = shadow->at.y + size;
        corner[0].z = shadow->at.z + size;
        corner[1].x = shadow->at.x - size;
        corner[1].z = shadow->at.z + size;
        corner[2].x = shadow->at.x - size;
        corner[2].z = shadow->at.z - size;
        corner[3].x = shadow->at.x + size;
        corner[3].z = shadow->at.z - size;
    }
    corner[0].texture[0] = 0xfb0000;
    corner[0].texture[1] = 0x40000;
    corner[1].texture[0] = 0x40000;
    corner[1].texture[1] = 0x40000;
    corner[2].texture[0] = 0x40000;
    corner[2].texture[1] = 0xfb0000;
    corner[3].texture[0] = 0xfb0000;
    corner[3].texture[1] = 0xfb0000;
    texture.id = 0;
    strcpy(texture.name, "SHADOW.RAW");
    setTex(&texture);
    setTextureDetail(65535);
    if (airShadowFlag == 2) {
        int x, y, i;

        x = textureU / 65536;
        y = textureV / 65536;
        for (i = 0; i < textureSize; i++)
            memcpy(&texturePage[x + (y + i << 8)], &shadowPicture[i * 64], textureSize);
    }
    textureChanged(&texture);
    drawShadowSquare(0, corner[0], corner[1], corner[2], corner[3]);
}

/* Puts an object's shadow among the things to draw: where the light through it meets the ground */
void addShadow(VEC *at, int size, int model)
{
    int i, height, drop;
    VEC place;
    OBJECT *object;

    if (airShadowFlag && levelKind != 1 && shadowCount < 64) {
        place.x = at->x;
        place.y = at->y;
        place.z = at->z;
        for (i = 0; i < 256; i++) {
            place.x += viewA;
            place.y += viewB;
            place.z += viewC;
            height = heightBelow(place.z, place.x, place.y);
            if (height > place.y)
                break;
        }
        if (i <= 255) {
            drop = height - place.y;
            place.x -= fixMul(viewA, drop);
            place.y -= fixMul(viewB, drop);
            place.z -= fixMul(viewC, drop);
            if (isObjectVisible(place.x, place.y, place.z, size) == 1) {
                object = &objects[objectCount];
                object->at.x = place.x;
                object->at.y = place.y;
                object->at.z = place.z;
                object->size = size;
                object->low.x = -size;
                object->low.y = -size;
                object->low.z = -size;
                object->high.x = size;
                object->high.y = size;
                object->high.z = size;
                object->kind = 1;
                object->draw = drawObjectShadow;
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
