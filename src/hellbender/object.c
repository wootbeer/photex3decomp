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
void drawObject(OBJECT *o)
{
    CAMERA camera;
    VEC p, light;
    int ambient, z;

    if (skyHeight > eyeY && o->at.y > skyHeight)
        return;
    if (skyHeight < eyeY && o->at.y < skyHeight)
        return;
    light.x = viewA;
    light.y = viewB;
    light.z = viewC;
    ambient = getAmbientLight();
    if (o->at.y < 0) {
        p.x = o->at.x;
        p.y = o->at.y;
        p.z = o->at.z;
        setAmbientLight(groundLightAt(&p) + ambient);
        setLightVector(0, 0, 0);
    }
    camera.at.x = o->at.x;
    camera.at.y = o->at.y;
    camera.at.z = o->at.z;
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
    switch (o->kind) {
    case 0:
        pushTurnedMatrix(o->turn.x, o->turn.y, o->turn.z, 0, 0, 0);
        if (modelFog < 0xf00)
            drawModel(o->model);
        popMatrix();
        break;
    case 1:
        if (modelFog < 0xf00)
            o->draw(o->argument);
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
    VEC v;

    if (eyeY < 0 && y > 0 && (!cavernHolesSeen || !groundHolesSeen))
        return 2;
    if (eyeY > 0 && y < 0 && (!cavernHolesSeen || !groundHolesSeen))
        return 2;
    if (inTunnel != 1) {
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

int addObjectToWorld(VEC *at, int model, int size)
{
    OBJECT *o;
    int seen;

    seen = isObjectVisible(at[0].x, at[0].y, at[0].z, size);
    if (seen == 1) {
        o = &objects[objectCount];
        o->at.x = at[0].x;
        o->at.y = at[0].y;
        o->at.z = at[0].z;
        o->turn.x = at[1].x;
        o->turn.y = at[1].y;
        o->turn.z = at[1].z;
        o->model = model;
        o->size = size;
        o->low.x = -size;
        o->low.y = -size;
        o->low.z = -size;
        o->high.x = size;
        o->high.y = size;
        o->high.z = size;
        o->kind = 0;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

/* The same when it is known what the model fills */
int addObjectWithBox(VEC *at, int model, int size, VEC *box)
{
    OBJECT *o;
    int seen;

    seen = isObjectVisible(at[0].x, at[0].y, at[0].z, size);
    if (seen == 1) {
        o = &objects[objectCount];
        o->at.x = at[0].x;
        o->at.y = at[0].y;
        o->at.z = at[0].z;
        o->turn.x = at[1].x;
        o->turn.y = at[1].y;
        o->turn.z = at[1].z;
        o->model = model;
        o->size = size;
        o->low.x = box[0].x;
        o->low.y = box[0].y;
        o->low.z = box[0].z;
        o->high.x = box[1].x;
        o->high.y = box[1].y;
        o->high.z = box[1].z;
        o->kind = 0;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

/* Something with a function to draw it. With a size below 0 it is there only if nearly its middle is in sight */
int addDrawing(void (*draw)(), int argument, VEC *at, int size)
{
    OBJECT *o;
    int seen;

    if (size < 0) {
        size = -size;
        seen = isObjectVisible(at->x, at->y, at->z, 256);
    } else
        seen = isObjectVisible(at->x, at->y, at->z, size);
    if (seen == 1) {
        o = &objects[objectCount];
        o->at.x = at->x;
        o->at.y = at->y;
        o->at.z = at->z;
        o->size = size;
        o->low.x = -size;
        o->low.y = -size;
        o->low.z = -size;
        o->high.x = size;
        o->high.y = size;
        o->high.z = size;
        o->kind = 1;
        o->draw = draw;
        o->argument = argument;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return seen;
}

int addDrawingWithBox(void (*draw)(), int argument, VEC *at, int size, VEC *box)
{
    OBJECT *o;
    int seen;

    seen = isObjectVisible(at->x, at->y, at->z, size);
    if (seen == 1) {
        o = &objects[objectCount];
        o->at.x = at->x;
        o->at.y = at->y;
        o->at.z = at->z;
        o->size = size;
        o->low.x = box[0].x;
        o->low.y = box[0].y;
        o->low.z = box[0].z;
        o->high.x = box[1].x;
        o->high.y = box[1].y;
        o->high.z = box[1].z;
        o->kind = 1;
        o->draw = draw;
        o->argument = argument;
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
    OBJECT t, *p;

    p = objects;
    for (i = 0; i < objectCount; i++) {
        x = (eyeX << 6) - (p->at.x << 6) >> 6;
        high = (eyeY << 6) - (p->at.y << 6) >> 6;
        y = high;
        z = (eyeZ << 6) - (p->at.z << 6) >> 6;
        p->distance = sqrt(x * x + y * y + z * z);
        p++;
    }
    for (i = 0; i < objectCount - 1; i++)
        for (j = i + 1; j < objectCount; j++)
            if (objects[i].distance < objects[j].distance) {
                t = objects[i];
                objects[i] = objects[j];
                objects[j] = t;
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
void renderShadow(SHADOW *p)
{
    int x, y, z, sx, sy, cx, cy, d;
    CAMERA camera;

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
    eyeY = p->size;
    eyeZ = 0;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
    pushTurnedMatrix(p->turn.x, p->turn.y, p->turn.z, 0, 0, 0);
    drawingShadow = 1;
    memset(shadowPicture, 0, 4096);
    if (!p->model)
        p->draw(p->argument);
    else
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

/* A square with these corners, put on the ground. The first argument is not used */
void drawShadowSquare(int unused, VERTEX a, VERTEX b, VERTEX c, VERTEX d)
{
    CAMERA camera;
    VEC v;
    TRIANGLE f;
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
    f.count = 3;
    f.normalX = 0;
    f.normalY = 0;
    f.normalZ = 0;
    f.distance = 0;
    f.v[0] = 0;
    f.v[1] = 1;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&f);
    else
        drawMixedFace(&f);
    f.v[0] = 0;
    f.v[1] = 3;
    f.v[2] = 2;
    if (airShadowFlag == 2)
        drawMixedFace(&f);
    else
        drawMixedFace(&f);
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
void drawObjectShadow(SHADOW *p)
{
    VERTEX v[4];
    TEXTURENAME t;
    int size, x, s, y, i, c;

    if (!viewA && !viewB && !viewC)
        return;
    if (airShadowFlag == 2 && !direct3DActive)
        renderShadow(p);
    if (airShadowFlag == 1) {
        size = p->size;
        if (screenHeight == 200)
            size = fixMul(size, 46333);
        c = fixMul(cosine(p->heading + 0x4000), size);
        s = fixMul(sine(p->heading + 0x4000), size);
        v[0].x = p->at.x - c + s;
        v[0].y = p->at.y + size;
        v[0].z = p->at.z + c + s;
        v[1].x = p->at.x - c - s;
        v[1].z = p->at.z - c + s;
        v[2].x = p->at.x + c - s;
        v[2].z = p->at.z - c - s;
        v[3].x = p->at.x + c + s;
        v[3].z = p->at.z + c - s;
    } else {
        size = p->size;
        if (screenHeight == 200)
            size = fixMul(size, 46333);
        v[0].x = size + p->at.x;
        v[0].y = p->at.y + size;
        v[0].z = p->at.z + size;
        v[1].x = p->at.x - size;
        v[1].z = p->at.z + size;
        v[2].x = p->at.x - size;
        v[2].z = p->at.z - size;
        v[3].x = p->at.x + size;
        v[3].z = p->at.z - size;
    }
    v[0].texture[0] = 0xfb0000;
    v[0].texture[1] = 0x40000;
    v[1].texture[0] = 0x40000;
    v[1].texture[1] = 0x40000;
    v[2].texture[0] = 0x40000;
    v[2].texture[1] = 0xfb0000;
    v[3].texture[0] = 0xfb0000;
    v[3].texture[1] = 0xfb0000;
    t.id = 0;
    strcpy(t.name, "SHADOW.RAW");
    setTex(&t);
    setTextureDetail(65535);
    if (airShadowFlag == 2) {
        x = textureU / 65536;
        y = textureV / 65536;
        for (i = 0; i < textureSize; i++)
            memcpy(&texturePage[x + (y + i << 8)], &shadowPicture[i * 64], textureSize);
    }
    textureChanged(&t);
    drawShadowSquare(0, v[0], v[1], v[2], v[3]);
}

/* Puts an object's shadow among the things to draw: where the light through it meets the ground */
void addShadow(VEC *at, int size, int model)
{
    int i, h, d;
    VEC p;
    OBJECT *o;

    if (airShadowFlag && inTunnel != 1 && shadowCount < 64) {
        p.x = at->x;
        p.y = at->y;
        p.z = at->z;
        for (i = 0; i < 256; i++) {
            p.x += viewA;
            p.y += viewB;
            p.z += viewC;
            h = heightBelow(p.z, p.x, p.y);
            if (h > p.y)
                break;
        }
        if (i <= 255) {
            d = h - p.y;
            p.x -= fixMul(viewA, d);
            p.y -= fixMul(viewB, d);
            p.z -= fixMul(viewC, d);
            if (isObjectVisible(p.x, p.y, p.z, size) == 1) {
                o = &objects[objectCount];
                o->at.x = p.x;
                o->at.y = p.y;
                o->at.z = p.z;
                o->size = size;
                o->low.x = -size;
                o->low.y = -size;
                o->low.z = -size;
                o->high.x = size;
                o->high.y = size;
                o->high.z = size;
                o->kind = 1;
                o->draw = drawObjectShadow;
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
                    error("FATAL! Too many objects!");
            }
        }
    }
}
