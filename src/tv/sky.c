#include "game.h"

/* declared by address */
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int objectCount, levelKind, ceilingFlag, hasSky, viewBottom, viewTop, viewRight, viewLeft, faceColor, penColor, cameraHeading;
void popMatrix();
int setTex();
void drawLine();
int setPlace();
int flatFace();
int shadeFace();
int drawSkyFace();
int displayCloudPolygon();
void drawObject();
void sortObjects();
void freeStars();
void drawSkyTexture();
void drawSkyObjects();

int skyHeight = 0x800000, cloudThickness = 0x20000;
struct { int kind, id; char name[16]; } skyTexture;
typedef struct { VEC at; int restOfObject[15]; } OBJECT;
extern OBJECT objects[];
int starTones[2000];
VEC stars[2000];

extern unsigned char currentPalette[256][3];

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
typedef struct { int command; VEC at; } CAMERA;
extern VERTEX vertices[];
int worldToView(int, VEC *);
int pushTurnedMatrix(int, int, int, int, int, int);
extern unsigned char currentPalette[256][3];

void initStars(void)
{
    int i;

    for (i = 0; i < 2000; i++) {
        stars[i].x = (rand() << 8) - 0x400000;
        stars[i].y = rand() << 8;
        stars[i].z = (rand() << 8) - 0x400000;
        starTones[i] = rand() / 1024;
        if (i > 1000)
            stars[i].y = -stars[i].y;
    }
    freeStars();
}

void freeStars(void)
{
}

/* The sky and its colours; "stars.vox" is a black one */
void loadSky(char *name, char *palette)
{
    int i;
    FILE *f;

    hasSky = 0;
    if (strcmp(name, "stars.vox")) {
        strcpy(skyTexture.name, name);
        skyTexture.id = -1;
        setTex(&skyTexture);
        hasSky = 1;
        f = openFile("art", palette, "rb");
        if (!f)
            error("Unable to open sky.act");
        fseek(f, 576, 1);
        fread(&currentPalette[240], 48, 1, f);
        fclose(f);
        return;
    }
    for (i = 240; i < 256; i++) {
        currentPalette[i][0] = 0;
        currentPalette[i][1] = 0;
        currentPalette[i][2] = 0;
    }
}

void fillSky(void)
{
    clearWindow(-1);
}

/* A sky of one colour, and the ground under it */
void drawColorSky(void)
{
    FACE face;
    CAMERA camera;
    VEC corner;

    camera.at.x = eyeX;
    camera.at.y = 0;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(0, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(1, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(2, &corner);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(3, &corner);
    faceColor = 13;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    flatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(0, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(1, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(2, &corner);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(3, &corner);
    faceColor = 12;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    flatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = 0;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    pushTurnedMatrix(0, 0, cameraHeading, 0, 0, 0);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0xfffff;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = 0x20000;
    worldToView(3, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.z = -corner.z;
    worldToView(5, &corner);
    corner.x = corner.z;
    corner.x = -corner.x;
    worldToView(4, &corner);
    vertices[0].texture[0] = 0xff0000;
    vertices[1].texture[0] = 0xff0000;
    vertices[2].texture[0] = 0xf00000;
    vertices[3].texture[0] = 0xf00000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 3;
    face.v[3] = 2;
    shadeFace(&face);
    popMatrix();
}

/* The stars */
void drawSkyStars(void)
{
    int i;
    unsigned char *to;
    int y;
    int x;
    int z;
    int screenX;
    int screenY;
    int depth;
    VEC *star;

    clearWindow(0);
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        star = &stars[i];
        x = star->x - viewX;
        y = star->y - viewY;
        z = star->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    screenX = centerX + mulDiv(screenX, scaleX, depth);
                    screenY = centerY + mulDiv(screenY, scaleY, depth);
                    to = rows[screenY / 65536] + screenX / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
}

/* The stars, some of them */
void drawSomeStars(void)
{
    unsigned char *to;
    int i;
    int y;
    int x;
    int z;
    int screenX;
    int screenY;
    int depth;
    VEC *star;

    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        star = &stars[i];
        x = star->x - viewX;
        y = star->y - viewY;
        z = star->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    screenX = centerX + mulDiv(screenX, scaleX, depth);
                    screenY = centerY + mulDiv(screenY, scaleY, depth);
                    to = rows[screenY / 65536] + screenX / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
}

void drawAllStars(void)
{
    int i;
    unsigned char *to;
    int oldY;
    int oldX;
    int oldZ;
    int y;
    int z;
    int x;
    int screenX;
    int screenY;
    int depth;
    VEC *star;

    oldX = viewX;
    oldY = viewY;
    oldZ = viewZ;
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 2000; i++) {
        star = &stars[i];
        x = star->x - viewX;
        y = star->y - viewY;
        z = star->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    screenX = centerX + mulDiv(screenX, scaleX, depth);
                    screenY = centerY + mulDiv(screenY, scaleY, depth);
                    to = rows[screenY / 65536] + screenX / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
    viewX = oldX;
    viewY = oldY;
    viewZ = oldZ;
}

/* The sky seen from above the clouds */
void drawCloudsBelow(void)
{
    FACE face;
    CAMERA camera;
    VEC corner;

    camera.at.x = 0;
    camera.at.y = skyHeight;
    camera.at.z = 0;
    setPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(0, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(1, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(2, &corner);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(3, &corner);
    vertices[0].texture[0] = 0x3fffffff;
    vertices[0].texture[1] = 0x3fffffff;
    vertices[1].texture[0] = 0;
    vertices[1].texture[1] = 0x3fffffff;
    vertices[2].texture[0] = 0;
    vertices[2].texture[1] = 0;
    vertices[3].texture[0] = 0x3fffffff;
    vertices[3].texture[1] = 0;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 1;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    setTex(&skyTexture);
    displayCloudPolygon(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight * 4;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(0, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(1, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(2, &corner);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(3, &corner);
    faceColor = 12;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    flatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    pushTurnedMatrix(0, 0, cameraHeading, 0, 0, 0);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0xfffff;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = 0x20000;
    worldToView(3, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.z = -corner.z;
    worldToView(5, &corner);
    corner.x = corner.z;
    corner.x = -corner.x;
    worldToView(4, &corner);
    vertices[0].texture[0] = 0xff0000;
    vertices[1].texture[0] = 0xff0000;
    vertices[2].texture[0] = 0xf00000;
    vertices[3].texture[0] = 0xf00000;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 3;
    face.v[3] = 2;
    shadeFace(&face);
    popMatrix();
    if (!currentPalette[240][0] && !currentPalette[240][1] && !currentPalette[240][2])
        drawSomeStars();
}

void loadCeilingTexture(char *name)
{
    ceilingFlag = 1;
    strcpy(skyTexture.name, name);
    skyTexture.id = -1;
    setTex(&skyTexture);
}

void drawSkyTexture(void)
{
    FACE face;
    CAMERA camera;
    VEC corner;

    clearWindow(-1);
    camera.at.x = 0;
    camera.at.y = skyHeight;
    camera.at.z = 0;
    setPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(0, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = 0x1fffff;
    worldToView(1, &corner);
    corner.x = -0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(2, &corner);
    corner.x = 0x1fffff;
    corner.y = 0;
    corner.z = -0x1fffff;
    worldToView(3, &corner);
    vertices[0].texture[0] = 0x3fffffff;
    vertices[0].texture[1] = 0x3fffffff;
    vertices[1].texture[0] = 0;
    vertices[1].texture[1] = 0x3fffffff;
    vertices[2].texture[0] = 0;
    vertices[2].texture[1] = 0;
    vertices[3].texture[0] = 0x3fffffff;
    vertices[3].texture[1] = 0;
    face.count = 4;
    face.normalX = 0;
    face.normalY = -1;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    setTex(&skyTexture);
    drawSkyFace(&face);
}

void drawSky(void)
{
    if (levelKind != 1 && !ceilingFlag) {
        if (hasSky) {
            if (skyHeight - cloudThickness > eyeY) {
                if (skyTextureFlag)
                    drawSkyTexture();
                else
                    drawColorSky();
            } else if (skyHeight + cloudThickness < eyeY) {
                drawCloudsBelow();
                drawSkyObjects();
            } else
                clearWindow(-1);
        } else
            drawSkyStars();
    }
}

void drawSkyAt(void)
{
    if (ceilingFlag)
        return;
    if (!hasSky) {
        drawSkyStars();
        return;
    }
    if (eyeY < skyHeight) {
        if (skyTextureFlag)
            drawSkyTexture();
        else
            drawColorSky();
    } else {
        drawCloudsBelow();
        drawSkyObjects();
    }
}

void drawSkyObjects(void)
{
    int i;

    sortObjects();
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > skyHeight)
            drawObject(objects + i);
}

/* The same, when the camera is not above the clouds yet */
/* The clouds, seen from below */
/* A frame round the picture */
void drawFrame(void)
{
    penColor = 4;
    drawLine(viewLeft, viewTop, viewRight, viewTop);
    drawLine(viewLeft, viewBottom, viewRight, viewBottom);
    drawLine(viewLeft, viewTop, viewLeft, viewBottom);
    drawLine(viewRight, viewTop, viewRight, viewBottom);
}
