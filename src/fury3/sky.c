#include "game.h"
void popMatrix(void);

/* declared by address */
extern int inTunnel, ceilingFlag, hasSky, viewBottom, viewTop, viewRight, viewLeft, faceColor, penColor, cameraHeading;
int setTexture();
int setModelPlace();
void drawLine(int x1, int y1, int x2, int y2);
int drawFlatFace(int *p);
int drawShadedFace(int *p);
void drawObject();
void sortObjects(void);
void freeStars(void);

int skyHeight = 0x800000, cloudThickness = 0x20000;
struct { int kind, id; char name[16]; } skyTexture;
typedef struct { VEC at; int restOfObject[15]; } OBJECT;
extern OBJECT objects[];

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
typedef struct { int command; VEC at; } CAMERA;
int worldToView(int n, VEC *p);

VEC stars[2000];

int starTones[2000];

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
}

void freeStars(void)
{
}

void loadSky(char *name, char *palette);

extern unsigned char currentPalette[256][3];

/* The sky and its colours; "stars.vox" is a black one */
void loadSky(char *name, char *palette)
{
    int i;
    FILE *f;

    hasSky = 0;
    if (strcmp(name, "stars.vox")) {
        strcpy(skyTexture.name, name);
        skyTexture.id = -1;
        setTexture(&skyTexture);
        hasSky = 1;
        f = openFile("art", palette, "rb");
        if (!f)
            fatalError("Unable to open sky.act");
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
    fillWindow(-1);
}

int pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ);

/* A sky of one colour, and the ground under it */
void drawPlainSky(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    camera.at.x = eyeX;
    camera.at.y = 0;
    camera.at.z = eyeZ;
    setModelPlace(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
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
    drawFlatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight;
    camera.at.z = eyeZ;
    setModelPlace(&camera);
    viewX >>= 16;
    viewY >>= 16;
    viewZ >>= 16;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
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
    drawFlatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = 0;
    camera.at.z = eyeZ;
    setModelPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    pushTurnedMatrix(0, 0, cameraHeading, 0, 0, 0);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0xfffff;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = 0x20000;
    worldToView(3, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.z = -p.z;
    worldToView(5, &p);
    p.x = p.z;
    p.x = -p.x;
    worldToView(4, &p);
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
    drawShadedFace(&face);
    popMatrix();
}

/* The stars */
void drawStars(void)
{
    int i, x, y, z, vx, vy, vz;
    unsigned char *to;
    VEC *p;

    fillWindow(0);
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        p = &stars[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
}

void drawSomeStars();

/* The stars, some of them */
void drawSomeStars(void)
{
    int i, x, y, z, vx, vy, vz;
    unsigned char *to;
    VEC *p;

    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        p = &stars[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
}

void drawAllStars(void)
{
    int i, x, y, z, vx, vy, vz, oldX, oldY, oldZ;
    unsigned char *to;
    VEC *p;

    oldX = viewX;
    oldY = viewY;
    oldZ = viewZ;
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 2000; i++) {
        p = &stars[i];
        x = p->x - viewX;
        y = p->y - viewY;
        z = p->z - viewZ;
        vz = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (vz > 0) {
            vy = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (vy > -vz && vy < vz) {
                vx = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (vx > -vz && vx < vz) {
                    vx = centerX + mulDiv(vx, scaleX, vz);
                    vy = centerY + mulDiv(vy, scaleY, vz);
                    to = rows[vy / 65536] + vx / 65536;
                    *to = lightTable[starTones[i]];
                }
            }
        }
    }
    viewX = oldX;
    viewY = oldY;
    viewZ = oldZ;
}

int drawCloudFace(int *p);

/* The sky seen from above the clouds */
void drawCloudsBelow(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    camera.at.x = 0;
    camera.at.y = skyHeight;
    camera.at.z = 0;
    setModelPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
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
    setTexture(&skyTexture);
    drawCloudFace(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight * 4;
    camera.at.z = eyeZ;
    setModelPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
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
    drawFlatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = skyHeight;
    camera.at.z = eyeZ;
    setModelPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    pushTurnedMatrix(0, 0, cameraHeading, 0, 0, 0);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x7ffff;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = 0x20000;
    worldToView(3, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.z = -p.z;
    worldToView(5, &p);
    p.x = p.z;
    p.x = -p.x;
    worldToView(4, &p);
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
    drawShadedFace(&face);
    popMatrix();
    if (!currentPalette[240][0] && !currentPalette[240][1] && !currentPalette[240][2])
        drawSomeStars();
}

void loadCeilingTexture(char *name)
{
    ceilingFlag = 1;
    strcpy(skyTexture.name, name);
    skyTexture.id = -1;
    setTexture(&skyTexture);
}

void drawCloudsAbove();

int drawSkyFace();

void drawCloudsAbove(void)
{
    FACE face;
    CAMERA camera;
    VEC p;

    fillWindow(-1);
    camera.at.x = 0;
    camera.at.y = skyHeight;
    camera.at.z = 0;
    setModelPlace(&camera);
    viewX >>= 8;
    viewY >>= 8;
    viewZ >>= 8;
    p.x = 0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(0, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = 0x1fffff;
    worldToView(1, &p);
    p.x = -0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(2, &p);
    p.x = 0x1fffff;
    p.y = 0;
    p.z = -0x1fffff;
    worldToView(3, &p);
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
    setTexture(&skyTexture);
    drawSkyFace(&face);
}

void drawObjectsAbove(void);

void drawObjectsAbove();

void drawSky(void)
{
    if (inTunnel != 1) {
        if (!ceilingFlag) {
            if (hasSky) {
                if (skyHeight - cloudThickness > eyeY) {
                    if (skyTextureFlag)
                        drawCloudsAbove();
                    else
                        drawPlainSky();
                } else if (skyHeight + cloudThickness < eyeY) {
                    drawCloudsBelow();
                    drawObjectsAbove();
                } else
                    fillSky();
            } else
                drawStars();
        }
    } else
        clearFrame();
}

void drawSkyAt(void)
{
    if (!ceilingFlag) {
        if (hasSky) {
            if (skyHeight > eyeY) {
                if (skyTextureFlag)
                    drawCloudsAbove();
                else
                    drawPlainSky();
            } else {
                drawCloudsBelow();
                drawObjectsAbove();
            }
        } else
            drawStars();
    }
}

void drawObjectsAbove(void)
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
