/* wcc386 /4s /oatx /oe=22 /fpi /fp3 /zq */
#include "game.h"
int *fanBodyModel;
/* declared by address */
extern int objectCount, tunnelSquareCount, currentGoal, tunnelLength, gameTime, squareDistance;
void loadTunnelTextures();
void popMatrix();
int setTexture();
int setModelPlace();
void setAmbientLight();
int getAmbientLight();
int drawFlatFace();
int drawLitFace();
int setModelColor();
int drawMaskedFace();
int scaleView();
int drawPerspectiveFace();
int drawMixedFace();
void drawModel();
int *bladeModel, tunnelTextureCount;
int startExplosion();
int tunnelShotLight();
void pushTurnedMatrix();
void drawObject();
void sortObjects();
void playSound();
int groundHeight();
void drawTunnelExit();
int clearDepthBuffer();

typedef struct { int kind, scale; } SCALE;
typedef struct { int kind, count; VEC normal; int distance, v[4]; } FACE;
extern VERTEX vertices[];
typedef struct {
    int x, y, x2y2[2], sideCount, wedge, startAngle1, endAngle1, startAngle2, endAngle2, rotationSpeed, radiusX1, radiusY1, radius2[2], obstacle, obstacleHealth, obstacleTexture;
    int lightSide, textures[8];
    VEC corners[8], outer[8];
    VEC normal[8];
    int distance[8];
    VEC normal2[8];
    int distance2[8], phase, open, flicker, clock, intensity, ambient;
} SECTION;
extern struct { VEC at; int unknown[9]; int box[6]; } objects[];

VEC hitObstacle(VEC *, int);

typedef struct {
    char name[16], sectionFile[16], textureFile[16];
    VEC from, to;
    char startLevelFile[16], startTexture[16], finishLevelFile[16], finishTexture[16];
    SECTION start[5], finish[5];
    int hasStart, hasFinish, ceiling;
} TUNNEL;

typedef struct { int kind; char briefingFile[40], files[15][40]; int light[9]; char story[5][40]; } LEVEL;
void readLevel(char *name, LEVEL *l);

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

void drawElectric(SECTION *);
void worldToView(int, VEC *);

extern int briefing;

typedef struct { int unusedWords; VEC at; } CAMERA;
typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } AIMED;
int exactTexture, *irisModel;
extern VEC tunnelSquares[10];
extern GROUNDTEXTURE tunnelTextures[10];
extern struct { VEC at; int kind, unknown[37]; } goals[];
VEC squareAt(int x, int z);
VEC groundNormal(int z, int x);
void drawElectric(SECTION *);
#define PI 3.1415926535
VEC wallNormal(), sectionMiddle(), outsideWalls(), tunnelPush();
void shapeSection(), loadTunnelModels(), freeTunnelModels(), readTunnel(), writeTunnel(), moveShipToTunnelStart(),
    drawDoorway(), drawRim(), drawClosedDoor(), drawTopBeam(), drawBottomBeam(), drawRightBeam(), drawLeftBeam(),
    drawTopHalfBeam();
int *beamModel, *jaw2Model;
void drawBottomHalfBeam(), drawRightHalfBeam(), drawLeftHalfBeam(), drawRotatingHalfBeam(), drawRotatingQuarterBeam(),
    drawSlidingDoor(), slideDoorRight(), slideDoorLeft(), slideDoorTop(), slideDoorBottom(), drawFan(), drawTopBottomJaws(),
    drawLeftRightJaws(), drawTopTwistedBeam(), drawBottomTwistedBeam(), drawLeftTwistedBeam(), drawRightTwistedBeam(),
    drawTopCrystal(), drawBottomCrystal(), drawLeftCrystal(), drawRightCrystal(), drawIris();
void drawObstacle(), drawSectionWalls();
int *jaw1Model;
void drawSectionObjects(), drawSection(), drawFarEnd(), drawTunnel(), drawMouthEnd(), drawMouthSection(),
    drawTunnelMouth(), swapNumbers(), readTunnelList(), writeTunnelList(), drawMouthBarrier(), addTunnel();
int keepShipInTunnel(), touchesTunnel(), findTunnelTexture();

/* The direction a wall faces */
VEC wallNormal(VEC *a, VEC *b, VEC *c)
{
    VEC out;
    float ax, ay, az, bx, by, bz, length, x, y, z;

    ax = b->x - a->x;
    ay = b->y - a->y;
    az = b->z - a->z;
    bx = c->x - b->x;
    by = c->y - b->y;
    bz = c->z - b->z;
    x = ay * bz - by * az;
    y = bx * az - bz * ax;
    z = ax * by - ay * bx;
    length = sqrt(x * x + y * y + z * z);
    if (length == 0)
        length = 1;
    x = -x / length * 65535.0;
    y = -y / length * 65535.0;
    z = -z / length * 65535.0;
    out.x = x;
    out.y = y;
    out.z = z;
    return out;
}

TUNNEL tunnelFiles[10];
SECTION tunnelSections[90];
GROUNDTEXTURE tunnelTextureList[256];
int tunnelCount, mouthTextureCount;

/* Works out the shape of a section */
void shapeSection(SECTION *s)
{
    int i, j, angle, step, first, c, d, x, y;

    angle = 0;
    step = (s->endAngle1 - s->startAngle1) / (s->sideCount - s->wedge);
    first = s->startAngle1;
    for (i = 0; i < s->sideCount - s->wedge; i++) {
        d = fixSin(angle + first);
        c = fixCos(angle + first);
        x = fixMul(s->radiusX1, c);
        y = fixMul(s->radiusY1, d);
        s->corners[i].x = x;
        s->corners[i].y = y;
        s->corners[i].z = 0;
        angle += step;
    }
    angle = 0;
    step = (s->endAngle2 - s->startAngle2) / (s->sideCount - s->wedge);
    first = s->startAngle2;
    for (i = 0; i < s->sideCount - s->wedge; i++) {
        d = fixSin(angle + first);
        c = fixCos(angle + first);
        x = fixMul(s->radius2[0], c);
        y = fixMul(s->radius2[1], d);
        s->outer[i].x = s->x2y2[0] + x - s->x;
        s->outer[i].y = s->x2y2[1] + y - s->y;
        s->outer[i].z = 0x1000;
        angle += step;
    }
    if (s->wedge) {
        i = s->sideCount - s->wedge;
        s->corners[i].x = 0;
        s->corners[i].y = 0;
        s->corners[i].z = 0;
        s->outer[i].x = 0;
        s->outer[i].y = 0;
        s->outer[i].z = 0x1000;
    }
    for (i = 0; i < s->sideCount; i++) {
        j = i + 1;
        if (j >= s->sideCount)
            j = 0;
        s->normal[i] = wallNormal(&s->corners[i], &s->corners[j], &s->outer[j]);
        s->distance[i] = s->normal[i].x * s->corners[i].x + s->normal[i].y * s->corners[i].y + s->normal[i].z * s->corners[i].z;
    }
    for (i = 0; i < s->sideCount; i++) {
        j = i + 1;
        if (j >= s->sideCount)
            j = 0;
        s->normal2[i] = wallNormal(&s->outer[j], &s->outer[i], &s->corners[i]);
        s->distance2[i] = s->normal2[i].x * s->corners[i].x + s->normal[i].y * s->corners[i].y + s->normal[i].z * s->corners[i].z;
    }
}

void loadTunnelModels(void)
{
    SCALE scale;

    jaw1Model = loadModel("jaw1.bin");
    jaw2Model = loadModel("jaw2.bin");
    beamModel = loadModel("beam.bin");
    irisModel = loadModel("iris.bin");
    bladeModel = loadModel("blade.bin");
    fanBodyModel = loadModel("fanbody.bin");
    scale.kind = 20;
    scale.scale = 65536;
    *(SCALE *)jaw1Model = scale;
    *(SCALE *)jaw2Model = scale;
    *(SCALE *)beamModel = scale;
    *(SCALE *)bladeModel = scale;
    *(SCALE *)fanBodyModel = scale;
}

GROUNDTEXTURE mouthTextures[128];
int tunnelsFound[10];
SECTION barrierSection;

void freeTunnelModels(void)
{
}

/* Makes up a tunnel */
void loadTunnelTextures(void)
{
    int j, i, n, texture, y, turn, kind, k, x;

    turn = 0;
    kind = 0;
    tunnelTextureCount = 8;
    sprintf(tunnelTextureList[0].name, "DOOR1X.RAW");
    for (i = 1; i < 8; i++)
        sprintf(tunnelTextureList[i].name, "TUNNEL%d.RAW", i);
    tunnelLength = 127;
    tunnelSections[0].x = 0x2000;
    tunnelSections[0].y = 0x1000;
    tunnelSections[0].x2y2[0] = 0x2000;
    tunnelSections[0].x2y2[1] = 0x1000;
    tunnelSections[0].sideCount = 4;
    tunnelSections[0].radiusX1 = 0x1000;
    tunnelSections[0].radiusY1 = 0x1000;
    tunnelSections[0].startAngle1 = 0x2000;
    tunnelSections[0].endAngle1 = tunnelSections[0].startAngle1 + 0x10000;
    tunnelSections[0].rotationSpeed = 0;
    tunnelSections[0].wedge = 0;
    for (j = 0; j < 4; j++)
        tunnelSections[0].textures[j] = 0;
    for (i = 1; i < tunnelLength; i++) {
        tunnelSections[i].obstacle = 0;
        tunnelSections[i].obstacleHealth = 65535;
        tunnelSections[i].rotationSpeed = 0;
        tunnelSections[i].wedge = 0;
        tunnelSections[i].ambient = 0x8000;
        tunnelSections[i].intensity = 65535;
        tunnelSections[i].flicker = 0;
        tunnelSections[i].lightSide = 0;
    }
    for (k = 1; k < tunnelLength; k++) {
        x = fixMul(0x400, rand() - 0x4000);
        y = fixMul(0x400, rand() - 0x4000);
        if (!kind) {
            x = 0;
            y = 0;
        }
        tunnelSections[k].x = tunnelSections[k - 1].x2y2[0];
        tunnelSections[k].y = tunnelSections[k - 1].x2y2[1];
        tunnelSections[k].x2y2[0] = tunnelSections[k].x + x * 2;
        tunnelSections[k].x2y2[1] = tunnelSections[k].y + y * 2;
        if (!(k & 15)) {
            kind = rand() / 0x2000;
            tunnelSections[k].obstacle = 2;
            turn = 0x2000;
        }
        if (!tunnelSections[k].obstacle) {
            n = rand() / 0x800;
            if (n == 1 && k < tunnelLength - 4) {
                tunnelSections[k].obstacle = 4;
                tunnelSections[k + 1].obstacle = 5;
                tunnelSections[k + 2].obstacle = 4;
                tunnelSections[k + 3].obstacle = 5;
            }
            if (n == 2 && k < tunnelLength - 4) {
                tunnelSections[k].obstacle = 6;
                tunnelSections[k + 1].obstacle = 7;
                tunnelSections[k + 2].obstacle = 6;
                tunnelSections[k + 3].obstacle = 7;
            }
            if (n == 3)
                tunnelSections[k].obstacle = 9;
            if (n == 4)
                tunnelSections[k].obstacle = 8;
            if (n == 5)
                tunnelSections[k].obstacle = 10;
            if (n == 6)
                tunnelSections[k].obstacle = 11;
        }
        switch ((unsigned)kind) {
        case 0:
            tunnelSections[k].sideCount = 4;
            turn += 0x1000;
            break;
        case 1:
            tunnelSections[k].sideCount = 4;
            turn = 0x2000;
            break;
        case 2:
            tunnelSections[k].sideCount = 6;
            turn = 0;
            break;
        case 3:
            tunnelSections[k].sideCount = 8;
            turn = 0x1000;
            break;
        }
        tunnelSections[k].startAngle1 = turn;
        tunnelSections[k].endAngle1 = turn + 0x10000;
    }
    for (i = 0; i < tunnelLength; i++) {
        tunnelSections[i].radiusX1 = 0x400;
        tunnelSections[i].radiusY1 = 0x400;
        tunnelSections[i].radius2[0] = tunnelSections[i].radiusX1;
        tunnelSections[i].radius2[1] = tunnelSections[i].radiusY1;
        tunnelSections[i].startAngle2 = tunnelSections[i].startAngle1;
        tunnelSections[i].endAngle2 = tunnelSections[i].endAngle1;
        if (!(i & 15))
            texture = rand() * 7 / 32768 + 1;
        for (j = 0; j < tunnelSections[i].sideCount; j++)
            tunnelSections[i].textures[j] = texture;
        shapeSection(&tunnelSections[i]);
    }
}

void readTunnel(char *name, char *textures, int unused)
{
    FILE *g;
    SECTION *s;
    int i, j;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open save tunnel file");
    fscanf(f, "%d\n", &tunnelLength);
    if (tunnelLength > 90)
        fatalError("Tunnel is too big!");
    for (i = 0; i < tunnelLength; i++) {
        s = &tunnelSections[i];
        fscanf(f, "%d,%d,%d,%d,%d\n", &s->x, &s->y, &s->x2y2[0], &s->x2y2[1], &s->sideCount);
        fscanf(f, "%d,%d,%d\n", &s->startAngle1, &s->endAngle1, &s->rotationSpeed);
        fscanf(f, "%d,%d\n", &s->radiusX1, &s->radiusY1);
        fscanf(f, "%d,%d\n", &s->startAngle2, &s->endAngle2);
        fscanf(f, "%d,%d\n", &s->radius2[0], &s->radius2[1]);
        fscanf(f, "%d\n", &s->obstacleHealth);
        fscanf(f, "%d\n", &s->lightSide);
        fscanf(f, "%d\n", &s->wedge);
        fscanf(f, "%d\n", &s->obstacle);
        fscanf(f, "%d\n", &s->obstacleTexture);
        for (j = 0; j < s->sideCount; j++)
            fscanf(f, "%d\n", &s->textures[j]);
        fscanf(f, "%d\n", &s->flicker);
        fscanf(f, "%d\n", &s->intensity);
        fscanf(f, "%d\n", &s->ambient);
        shapeSection(s);
        s->phase = rand() & 0xffff;
        s->open = rand() & 0xffff;
    }
    fclose(f);
    if (tunnelLength < 89)
        tunnelSections[tunnelLength] = tunnelSections[tunnelLength - 1];
    g = openFile("data", textures, "rt");
    if (!g)
        fatalError("Unable to open tunnel texture");
    fscanf(g, "%d\n", &tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        tunnelTextureList[i].changed = 0;
        fscanf(g, "%s\n", tunnelTextureList[i].name);
        for (j = 0; j < strlen(tunnelTextureList[i].name); j++)
            tunnelTextureList[i].name[j] = toupper(tunnelTextureList[i].name[j]);
    }
    fclose(g);
}

void writeTunnel(char *name, char *textures)
{
    FILE *f;
    SECTION *s;
    int i, j;

    f = openFile("data", name, "wt");
    if (!f)
        fatalError("Unable to open save tunnel file");
    fprintf(f, "%d\n", tunnelLength);
    for (i = 0; i < tunnelLength; i++) {
        s = &tunnelSections[i];
        fprintf(f, "%d,%d,%d,%d,%d\n", s->x, s->y, s->x2y2[0], s->x2y2[1], s->sideCount);
        fprintf(f, "%d,%d,%d\n", s->startAngle1, s->endAngle1, s->rotationSpeed);
        fprintf(f, "%d,%d\n", s->radiusX1, s->radiusY1);
        fprintf(f, "%d,%d\n", s->startAngle2, s->endAngle2);
        fprintf(f, "%d,%d\n", s->radius2[0], s->radius2[1]);
        fprintf(f, "%d\n", s->obstacleHealth);
        fprintf(f, "%d\n", s->lightSide);
        fprintf(f, "%d\n", s->wedge);
        fprintf(f, "%d\n", s->obstacle);
        fprintf(f, "%d\n", s->obstacleTexture);
        for (j = 0; j < s->sideCount; j++)
            fprintf(f, "%d\n", s->textures[j]);
        fprintf(f, "%d\n", s->flicker);
        fprintf(f, "%d\n", s->intensity);
        fprintf(f, "%d\n", s->ambient);
    }
    fclose(f);
    f = openFile("data", textures, "wt");
    if (!f)
        fatalError("Unable to open tunnel texture write");
    fprintf(f, "%d\n", tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        tunnelTextureList[i].changed = 0;
        fprintf(f, "%s\n", tunnelTextureList[i].name);
    }
    fclose(f);
}

/* The middle of a tunnel's section */
VEC sectionMiddle(SECTION *p)
{
    VEC v;
    int i;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    for (i = 0; i < p->sideCount; i++) {
        v.x += p->corners[i].x << 8;
        v.y += p->corners[i].y << 8;
    }
    v.x = v.x / p->sideCount + (p->x << 8);
    v.y = v.y / p->sideCount + (p->y << 8);
    return v;
}

void moveShipToTunnelStart(void)
{
    VEC v;

    v = sectionMiddle(tunnelSections);
    ship.x = v.x;
    ship.y = v.y;
    ship.z = v.z;
}

/* An end that sticks out */
void drawDoorway(SECTION *s)
{
    FACE face;
    VEC p;
    SCALE scale;

    p.x = s->radiusX1 / 2;
    p.y = s->radiusY1 / 2;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y * 2;
    p.x = p.x * 2;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    scale.scale = 1;
    setModelColor(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    drawFlatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    drawFlatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    drawFlatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    drawFlatFace(&face);
}

/* The rim between two sections of different sizes */
void drawRim(SECTION *s, int n)
{
    int i;
    FACE face;
    VEC p;
    SCALE scale;

    for (i = 0; i < 4; i++) {
        p.x = s[n].corners[i].x;
        p.y = s[n].corners[i].y;
        p.z = 0;
        worldToView(i, &p);
    }
    for (i = 0; i < 4; i++) {
        p.x = fixMul(s[n].corners[i].x, 0x14000);
        p.y = fixMul(s[n].corners[i].y, 0x14000);
        p.z = 0;
        worldToView(4 + i, &p);
    }
    scale.scale = 1;
    setModelColor(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    drawFlatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    drawFlatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    drawFlatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    drawFlatFace(&face);
}

/* A wall across the tunnel */
void drawClosedDoor(SECTION *s, int clear)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = s->radiusY1;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x7f0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x7f0000;
    vertices[2].texture[1] = 0x7f0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0x7f0000;
    if (clear) {
        vertices[0].texture[0] = 0x810000;
        vertices[1].texture[0] = 0xff0000;
        vertices[2].texture[0] = 0xff0000;
        vertices[3].texture[0] = 0x810000;
    }
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (!clear) {
        if (exactTexture)
            drawPerspectiveFace(&face);
        else
            drawLitFace(&face);
    } else
        drawMaskedFace(&face);
}

/* A wall over the upper part */
void drawTopBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = s->radiusY1 / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->radiusY1;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = s->radiusY1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = -(s->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The lower part */
void drawBottomBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = -s->radiusY1 / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = -s->radiusY1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The right part */
void drawRightBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1 / 8;
    p.y = s->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->radiusX1;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = s->radiusX1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The left part */
void drawLeftBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = -s->radiusX1 / 8;
    p.y = s->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->radiusX1;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -s->radiusX1 / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The upper half */
void drawTopHalfBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->radiusY1;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The lower half */
void drawBottomHalfBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    vertices[4].texture[0] = 0xff0000;
    vertices[4].texture[1] = 0x100000;
    vertices[5].texture[0] = 0x10000;
    vertices[5].texture[1] = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The right half */
void drawRightHalfBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->radiusX1;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* The left half */
void drawLeftHalfBeam(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->radiusY1;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->radiusX1;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x800000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0x800000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

/* A half that turns */
void drawRotatingHalfBeam(SECTION *s)
{
    FACE face;
    VEC p;

    pushTurnedMatrix(0, s->startAngle1, 0, 0, 0, 0);
    p.x = s->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->radiusY1;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0x10000;
    vertices[1].texture[1] = 0x800000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0x800000;
    vertices[3].texture[0] = 0xff0000;
    vertices[3].texture[1] = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    popMatrix();
}

/* Three quarters that turn */
void drawRotatingQuarterBeam(SECTION *s)
{
    FACE face;
    VEC p;

    pushTurnedMatrix(0, s->startAngle1, 0, 0, 0, 0);
    p.x = s->radiusX1;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0;
    worldToView(1, &p);
    p.y = s->radiusY1;
    worldToView(2, &p);
    p.x = s->radiusX1;
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.x = -p.x;
    p.y = 0;
    worldToView(6, &p);
    p.x = s->radiusX1;
    p.y = 0;
    p.z = 0x200;
    worldToView(7, &p);
    p.x = 0;
    worldToView(8, &p);
    p.y = s->radiusY1;
    worldToView(9, &p);
    vertices[0].texture[0] = 0xff0000;
    vertices[0].texture[1] = 0x7f0000;
    vertices[1].texture[0] = 0x7f0000;
    vertices[1].texture[1] = 0x7f0000;
    vertices[2].texture[0] = 0x7f0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    vertices[4].texture[0] = 0x10000;
    vertices[4].texture[1] = 0x10000;
    vertices[5].texture[0] = 0xff0000;
    vertices[5].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x10000;
    vertices[6].texture[1] = 0x7f0000;
    vertices[7].texture[0] = 0xff0000;
    vertices[7].texture[1] = 0x7f0000;
    vertices[8].texture[0] = 0x7f0000;
    vertices[8].texture[1] = 0x7f0000;
    vertices[9].texture[0] = 0x7f0000;
    vertices[9].texture[1] = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 7;
    face.v[2] = 8;
    face.v[3] = 1;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 1;
    face.v[1] = 8;
    face.v[2] = 9;
    face.v[3] = 2;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 6;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 3;
    face.v[3] = 6;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    popMatrix();
}

/* A box across the whole tunnel */
void drawSlidingDoor(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->radiusX1;
    p.y = s->radiusY1;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.x = s->radiusX1;
    p.y = s->radiusY1;
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0xff0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->radiusX1 * 32767;
    face.v[0] = 0;
    face.v[1] = 4;
    face.v[2] = 7;
    face.v[3] = 3;
    vertices[0].texture[0] = -0x100000;
    vertices[0].texture[1] = 0x10000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0x10000;
    vertices[7].texture[0] = 0x100000;
    vertices[7].texture[1] = 0xff0000;
    vertices[3].texture[0] = -0x100000;
    vertices[3].texture[1] = 0xff0000;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->radiusX1 * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 6;
    face.v[3] = 2;
    vertices[1].texture[0] = -0x100000;
    vertices[1].texture[1] = 0x10000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x100000;
    vertices[6].texture[1] = 0xff0000;
    vertices[2].texture[0] = -0x100000;
    vertices[2].texture[1] = 0xff0000;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = s->radiusY1 * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 4;
    face.v[3] = 0;
    vertices[1].texture[0] = -0x100000;
    vertices[1].texture[1] = 0x10000;
    vertices[5].texture[0] = 0x100000;
    vertices[5].texture[1] = 0x10000;
    vertices[4].texture[0] = 0x100000;
    vertices[4].texture[1] = 0xff0000;
    vertices[0].texture[0] = -0x100000;
    vertices[0].texture[1] = 0xff0000;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = s->radiusY1 * 32767;
    face.v[0] = 2;
    face.v[1] = 6;
    face.v[2] = 7;
    face.v[3] = 3;
    vertices[2].texture[0] = -0x100000;
    vertices[2].texture[1] = 0x10000;
    vertices[6].texture[0] = 0x100000;
    vertices[6].texture[1] = 0x10000;
    vertices[7].texture[0] = 0x100000;
    vertices[7].texture[1] = 0xff0000;
    vertices[3].texture[0] = -0x100000;
    vertices[3].texture[1] = 0xff0000;
    if (exactTexture)
        drawPerspectiveFace(&face);
    else
        drawLitFace(&face);
}

void slideDoorRight(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->radiusX1);
    viewX += p->open;
    drawSlidingDoor(p);
}

void slideDoorLeft(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->radiusX1);
    viewX -= p->open;
    drawSlidingDoor(p);
}

void slideDoorTop(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->radiusY1);
    viewY += p->open;
    drawSlidingDoor(p);
}

void slideDoorBottom(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->radiusY1);
    viewY -= p->open;
    drawSlidingDoor(p);
}

/* A fan */
void drawFan(SECTION *p)
{
    SCALE scale;

    p->phase += frameTime / 4;
    scale.scale = 0x7fffffff / (p->radiusY1 << 8) * 2;
    scale.scale = fixMul(scale.scale, 0x12000);
    scaleView(&scale);
    drawModel(fanBodyModel);
    scale.scale = 0x14000;
    scaleView(&scale);
    pushTurnedMatrix(0, p->phase, 0, 0, 0, 0);
    drawModel(bladeModel);
    popMatrix();
}

/* Jaws that close from above and below */
void drawTopBottomJaws(SECTION *s)
{
    int a, x, y, z;
    SCALE scale;

    clearDepthBuffer();
    s->phase += frameTime / 4;
    a = s->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    y = s->radiusY1;
    s->open = fixMul(a * 2, y);
    y = s->radiusY1 << 8;
    scale.scale = 0x7fffffff / y * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewY = y + s->open;
    scaleView(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw2Model);
    popMatrix();
    viewX = x;
    viewY = y - s->open;
    viewZ = z;
    scaleView(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw1Model);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
}

/* The two jaws of a door */
void drawLeftRightJaws(SECTION *p)
{
    int a, x, y, z;
    SCALE scale;

    clearDepthBuffer();
    p->phase += frameTime / 4;
    a = p->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    x = p->radiusX1;
    p->open = fixMul(a * 2, x);
    x = p->radiusX1 << 8;
    scale.scale = 0x7fffffff / x * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewX = x + p->open;
    scaleView(&scale);
    drawModel(jaw2Model);
    viewX = x - p->open;
    viewY = y;
    viewZ = z;
    scaleView(&scale);
    drawModel(jaw1Model);
    viewX = x;
    viewY = y;
    viewZ = z;
}

void drawTopTwistedBeam(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->radiusX1 << 8) * 2;
    scaleView(scale);
    drawModel(beamModel);
}

void drawBottomTwistedBeam(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->radiusX1 << 8) * 2;
    scaleView(&scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawLeftTwistedBeam(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->radiusY1 << 8) * 2;
    scaleView(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawRightTwistedBeam(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->radiusY1 << 8) * 2;
    scaleView(&scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

/* The electric barrier across a tunnel */
void drawElectric(SECTION *s)
{
    int n;
    FACE face;
    GROUNDTEXTURE texture;
    VEC v;

    s->phase += frameTime;
    if (s->phase > 0x10000) {
        s->phase &= 0xffff;
        playSound("electric.wav");
    }
    n = s->phase / 0x2000 & 7;
    texture.changed = 0;
    switch ((unsigned)n) {
    case 0:
        strcpy(texture.name, "electri3.raw");
        break;
    case 1:
        strcpy(texture.name, "electri2.raw");
        break;
    case 2:
        strcpy(texture.name, "electri1.raw");
        break;
    case 3:
        strcpy(texture.name, "electri0.raw");
        break;
    default:
        return;
    }
    setTexture(&texture);
    v.x = s->radiusX1;
    v.y = s->radiusY1;
    v.z = 0;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.y = -v.y;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    vertices[0].texture[0] = 0x10000;
    vertices[0].texture[1] = 0x10000;
    vertices[1].texture[0] = 0xff0000;
    vertices[1].texture[1] = 0x10000;
    vertices[2].texture[0] = 0xff0000;
    vertices[2].texture[1] = 0xff0000;
    vertices[3].texture[0] = 0x10000;
    vertices[3].texture[1] = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    drawMixedFace(&face);
}

void drawTopCrystal(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->radiusX1 << 8) * 2;
    scaleView(scale);
}

void drawBottomCrystal(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->radiusX1 << 8) * 2;
    scaleView(scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void drawLeftCrystal(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->radiusY1 << 8) * 2;
    scaleView(scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void drawRightCrystal(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->radiusY1 << 8) * 2;
    scaleView(scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

/* The iris */
void drawIris(SECTION *s)
{
    SCALE scale;

    s->phase = fixDiv(irisModel[4], irisModel[2] * irisModel[3]);
    scale.scale = mulDiv(0x10000, 0x400, s->radiusX1);
    scaleView(&scale);
    drawModel(irisModel);
}

/* What is at the end of a section */
void drawObstacle(SECTION *s)
{
    switch (s->obstacle) {
    case 1:
        drawDoorway(s);
        break;
    case 2:
        drawClosedDoor(s, 0);
        break;
    case 3:
        drawClosedDoor(s, 1);
        break;
    case 4:
        drawTopBeam(s);
        break;
    case 5:
        drawBottomBeam(s);
        break;
    case 6:
        drawLeftBeam(s);
        break;
    case 7:
        drawRightBeam(s);
        break;
    case 8:
        slideDoorRight(s);
        break;
    case 9:
        slideDoorLeft(s);
        break;
    case 10:
        slideDoorTop(s);
        break;
    case 11:
        slideDoorBottom(s);
        break;
    case 12:
        drawTopHalfBeam(s);
        break;
    case 13:
        drawBottomHalfBeam(s);
        break;
    case 14:
        drawLeftHalfBeam(s);
        break;
    case 15:
        drawRightHalfBeam(s);
        break;
    case 16:
        drawRotatingHalfBeam(s);
        break;
    case 17:
        drawRotatingQuarterBeam(s);
        break;
    case 18:
        drawFan(s);
        break;
    case 19:
        drawTopBottomJaws(s);
        break;
    case 20:
        drawLeftRightJaws(s);
        break;
    case 21:
        drawTopTwistedBeam(s);
        break;
    case 22:
        drawBottomTwistedBeam(s);
        break;
    case 23:
        drawLeftTwistedBeam(s);
        break;
    case 24:
        drawRightTwistedBeam(s);
        break;
    case 25:
        drawElectric(s);
        break;
    case 26:
        drawTopCrystal(s);
        break;
    case 27:
        drawBottomCrystal(s);
        break;
    case 28:
        drawLeftCrystal(s);
        break;
    case 29:
        drawRightCrystal(s);
        break;
    case 30:
        drawIris(s);
        break;
    }
}

/* The walls of a section */
void drawSectionWalls(SECTION *s, int n, GROUNDTEXTURE *textures)
{
    int j, i, flash;
    SECTION *next;
    int light;
    FACE face;

    flash = 0;
    light = s->ambient + tunnelShotLight(n);
    if (s->obstacle == 25 && s->phase < 0x8000)
        light += rand() & 0x1fff;
    if (n < 127) {
        next = s + 1;
        if (next->obstacle == 25 && next->phase < 0x8000)
            light += rand() & 0x1fff;
    }
    if (light > 65535)
        light = 65535;
    setAmbientLight(light);
    if (s->lightSide != -1) {
        viewA = fixMul((s->normal + s->lightSide)->x, s->intensity);
        viewB = fixMul((s->normal + s->lightSide)->y, s->intensity);
        viewC = fixMul((s->normal + s->lightSide)->z, s->intensity);
    } else {
        viewA = 0;
        viewB = 0;
        viewC = 0;
    }
    if (s->flicker) {
        s->clock += frameTime;
        flash = 1;
        switch (s->flicker) {
        case 1:
            if (s->clock & 0x10000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 2:
            if (!(s->clock & 0x18000)) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 3:
            if (s->clock & 0x18000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 4:
            s->clock ^= 0x100000;
            if (s->clock & 0x100000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        }
    }
    if (s->rotationSpeed && !briefing) {
        s->startAngle1 += fixMul(s->rotationSpeed, frameTime);
        s->endAngle1 += fixMul(s->rotationSpeed, frameTime);
        s->startAngle2 += fixMul(s->rotationSpeed, frameTime);
        s->endAngle2 += fixMul(s->rotationSpeed, frameTime);
        shapeSection(s);
    }
    for (i = 0; i < s->sideCount; i++) {
        worldToView(i, &s->corners[i]);
        worldToView(100 + i, &s->outer[i]);
    }
    for (i = 0; i < s->sideCount; i++) {
        setTexture(&textures[s->textures[i]]);
        j = i + 1;
        if (j >= s->sideCount)
            j = 0;
        if (!flash || i != s->lightSide) {
            vertices[i].texture[0] = 0x10000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0xff0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0xff0000;
            vertices[100 + j].texture[1] = 0xff0000;
            vertices[100 + i].texture[0] = 0x10000;
            vertices[100 + i].texture[1] = 0xff0000;
        } else if (flash == 1) {
            vertices[i].texture[0] = 0x10000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0x7f0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0x7f0000;
            vertices[100 + j].texture[1] = 0x7f0000;
            vertices[100 + i].texture[0] = 0x10000;
            vertices[100 + i].texture[1] = 0x7f0000;
        } else {
            vertices[i].texture[0] = 0x810000;
            vertices[i].texture[1] = 0x10000;
            vertices[j].texture[0] = 0xff0000;
            vertices[j].texture[1] = 0x10000;
            vertices[100 + j].texture[0] = 0xff0000;
            vertices[100 + j].texture[1] = 0x7f0000;
            vertices[100 + i].texture[0] = 0x810000;
            vertices[100 + i].texture[1] = 0x7f0000;
        }
        if (s->normal[i].x == s->normal2[i].x && s->normal[i].y == s->normal2[i].y) {
            face.count = 4;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            face.v[3] = 100 + i;
            if (exactTexture)
                drawPerspectiveFace(&face);
            else
                drawLitFace(&face);
        } else {
            face.count = 3;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            if (exactTexture)
                drawPerspectiveFace(&face);
            else
                drawLitFace(&face);
            face.normal.x = s->normal2[i].x;
            face.normal.y = s->normal2[i].y;
            face.normal.z = s->normal2[i].z;
            face.distance = s->distance2[i];
            face.v[0] = 100 + j;
            face.v[1] = 100 + i;
            face.v[2] = i;
            if (exactTexture)
                drawPerspectiveFace(&face);
            else
                drawLitFace(&face);
        }
    }
}

void drawSectionObjects(int n)
{
    int i, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            drawObject(&objects[i]);
}

/* Draws a section of a tunnel */
void drawSection(int n)
{
    int at[4];
    SCALE scale;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    at[1] = tunnelSections[n].x << 8;
    at[2] = tunnelSections[n].y << 8;
    at[3] = n << 20;
    setModelPlace(at);
    scale.scale = 256;
    scaleView(&scale);
    if (tunnelSections[n].obstacle != 2)
        drawSectionWalls(&tunnelSections[n], n, tunnelTextureList);
    if (n > 0 && tunnelSections[n].sideCount == tunnelSections[n - 1].sideCount && tunnelSections[n].startAngle1 != tunnelSections[n - 1].endAngle1
        && tunnelSections[n].sideCount == 4 && tunnelSections[n - 1].sideCount == 4)
        drawRim(tunnelSections, n);
    drawSectionObjects(n);
    if (tunnelSections[n].obstacle) {
        setModelPlace(at);
        scaleView(&scale);
        setTexture(&tunnelTextureList[tunnelSections[n].obstacleTexture]);
        drawObstacle(&tunnelSections[n]);
    }
}

/* How far a point is outside the tunnel's walls */
VEC outsideWalls(VEC *p)
{
    int nz, e, y, nx, edge;
    SECTION *s;
    int n, ny, d, i, x;
    VEC out;
    int z;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    n = p->z / 0x100000;
    if (n >= tunnelLength || n < 0)
        return out;
    {
        s = &tunnelSections[n];
        x = p->x / 256 - s->x;
        y = p->y / 256 - s->y;
        z = p->z / 256 - (n << 12);
        for (i = 0; i < s->sideCount; i++) {
            nx = s->normal[i].x;
            ny = s->normal[i].y;
            nz = s->normal[i].z;
            edge = s->distance[i];
            d = x * nx + y * ny + z * nz;
            if (edge > d) {
                e = edge - d;
                out.x += fixMul(e, nx) / 256;
                out.y += fixMul(e, ny) / 256;
                out.z += fixMul(e, nz) / 256;
            }
        }
    }
    return out;
}

void drawFarEnd(int n)
{
    int i;
    SCALE scale;
    SCALE a;
    int at[4];
    int face[22];
    SECTION *p;

    at[1] = tunnelSections[n].x << 8;
    at[2] = tunnelSections[n].y << 8;
    at[3] = n << 20;
    setModelPlace(at);
    a.scale = 256;
    scaleView(&a);
    p = &tunnelSections[n];
    for (i = 0; i < p->sideCount; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
    setModelColor(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->sideCount;
    for (i = 0; i < p->sideCount; i++)
        face[6 + i] = 100 + i;
    drawFlatFace(face);
}

/* Draws the tunnel, the farthest sections first */
void drawTunnel(void)
{
    int i, found, n, to, from;

    n = eyeZ / 0x100000;
    from = n;
    if (from < 0)
        from = 0;
    to = n + 5;
    if (to > tunnelLength - 1) {
        to = tunnelLength - 1;
        drawTunnelExit();
    } else {
        found = 0;
        for (i = to; i > from; i--)
            if (tunnelSections[i].obstacle == 2) {
                found = 1;
                to = i;
            }
        if (!found)
            drawFarEnd(to);
    }
    if (n < 0 || n > 127 || from >= tunnelLength)
        return;
    sortObjects();
    for (i = to; i > from; i--) {
        if (perspectiveFlag)
            exactTexture = 1;
        else if (i <= from + 2)
            exactTexture = 1;
        else
            exactTexture = 0;
        squareDistance = 0;
        drawSection(i);
    }
    i = from - 1;
    if (i >= 0) {
        if (perspectiveFlag)
            exactTexture = 1;
        else if (i <= from + 2)
            exactTexture = 1;
        else
            exactTexture = 0;
        squareDistance = 0;
        drawSection(i);
    }
    i = from;
    if (perspectiveFlag)
        exactTexture = 1;
    else if (i <= from + 2)
        exactTexture = 1;
    else
        exactTexture = 0;
    squareDistance = 0;
    drawSection(i);
}

int length2d(float x, float y)
{
    return sqrt(x * x + y * y);
}

/* How far what blocks the tunnel pushes something back */
VEC hitObstacle(VEC *p, int damage)
{
    VEC at;
    AIMED v;
    int n, x, y, z, along, side, dx, dy, t, a, r, d, sinA, cosA;
    SECTION *s;

    n = p->z / 0x100000;
    if (n >= tunnelLength) {
        at.x = at.y = at.z = 0;
        return at;
    }
    at = *p;
    z = at.z / 256 - (n << 12);
    if (z > 0 && z < 0x200) {
        s = &tunnelSections[n];
        x = s->x << 8;
        dx = x - at.x;
        y = s->y << 8;
        dy = y - at.y;
        switch (s->obstacle) {
        case 2:
            at.x = p->x + 1;
            at.y = p->y + 1;
            s->obstacleHealth -= damage * 4;
            if (s->obstacleHealth <= 0) {
                s->obstacle = 3;
                v.at.x = at.x;
                v.at.y = at.y;
                v.at.z = at.z;
                startExplosion(&v, s->radiusX1 << 8, 1, 1);
            }
            break;
        case 4:
            if (-s->radiusY1 / 8 * 256 > dy)
                at.y = s->y << 8;
            break;
        case 5:
            if (s->radiusY1 / 8 * 256 < dy)
                at.y = s->y << 8;
            break;
        case 6:
            if (s->radiusX1 / 8 * 256 < dx)
                at.x = s->x << 8;
            break;
        case 7:
            if (-s->radiusX1 / 8 * 256 > dx)
                at.x = s->x << 8;
            break;
        case 8:
            t = (s->x - s->open + s->radiusX1) << 8;
            if (t > at.x)
                at.x = t;
            break;
        case 9:
            t = (s->x + s->open - s->radiusX1) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 10:
            t = (s->y - s->open + s->radiusY1) << 8;
            if (t > at.y)
                at.y = t;
            break;
        case 11:
            t = (s->y + s->open - s->radiusY1) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 12:
            if (dy < 0)
                at.y = s->y << 8;
            break;
        case 13:
            if (dy > 0)
                at.y = s->y << 8;
            break;
        case 14:
            if (dx > 0)
                at.x = s->x << 8;
            break;
        case 15:
            if (dx < 0)
                at.x = s->x << 8;
            break;
        case 1:
        case 3:
        case 16:
        case 17:
            break;
        case 18:
            sinA = fixSin(-s->phase);
            cosA = fixCos(-s->phase);
            side = -dx;
            a = fixMul(cosA, side) - fixMul(sinA, -dy);
            along = fixMul(sinA, side) + fixMul(cosA, -dy);
            if (a >= 0 && a < s->radiusX1 / 8 * 256)
                a = s->radiusX1 / 8 * 256;
            if (a < 0 && a > -s->radiusX1 / 8 * 256)
                a = -s->radiusX1 / 8 * 256;
            sinA = fixSin(s->phase);
            cosA = fixCos(s->phase);
            t = (s->x << 8) + (fixMul(cosA, a) - fixMul(sinA, along));
            a = fixMul(sinA, a) + fixMul(cosA, along);
            r = s->y << 8;
            at.x = t;
            at.y = r + a;
            break;
        case 19:
            t = (s->y - s->open) << 8;
            if (t > at.y)
                at.y = t;
            t = (s->y + s->open) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 20:
            t = (s->x - s->open) << 8;
            if (t > at.x)
                at.x = t;
            t = (s->x + s->open) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 21:
            if (-s->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 22:
            if (s->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 23:
            if (s->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 24:
            if (-s->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 25:
            if (s->phase < 0x8000) {
                at.x = x;
                at.y = y;
            }
            break;
        case 26:
            if (-s->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 27:
            if (s->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 28:
            if (s->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 29:
            if (-s->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 30:
            d = length2d(dx, dy);
            a = s->phase & 0xffff;
            if (a > 0x8000)
                a = 0x10000 - a;
            r = fixMul(s->radiusX1 << 8, a);
            if (d > r) {
                at.x = (s->x << 8) - mulDiv(dx, r, d);
                at.y = (s->y << 8) - mulDiv(dy, r, d);
            }
            break;
        }
    }
    at.x -= p->x;
    at.y -= p->y;
    at.z -= p->z;
    return at;
}

VEC tunnelPush(VEC *p, int damage)
{
    VEC b, a;

    a = hitObstacle(p, damage);
    b = outsideWalls(p);
    b.x += a.x;
    b.y += a.y;
    b.z += a.z;
    return b;
}

/* Keeps the player's ship inside the tunnel */
int keepShipInTunnel(void)
{
    VEC at;
    int hit = 0;

    at.x = ship.x + 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelPush(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    return hit;
}

/* Whether it touches the wall of the tunnel */
int touchesTunnel(VEC *p, int damage)
{
    VEC push;

    push = tunnelPush(p, damage);
    if (push.x || push.y || push.z)
        return 1;
    return 0;
}

/* Draws the end of a tunnel */
void drawMouthEnd(SECTION *sections, int n, GROUNDTEXTURE *textures)
{
    int i, face[22];
    SCALE scale;
    SECTION *p = &sections[n];

    for (i = 0; i < p->sideCount; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
    setModelColor(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->sideCount;
    for (i = 0; i < p->sideCount; i++)
        face[6 + i] = 100 + i;
    drawFlatFace(face);
}

void drawMouthSection(SECTION *p, int n, GROUNDTEXTURE *textures)
{
    SECTION *a, *b;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    if (p[n].obstacle != 2)
        drawSectionWalls(&p[n], n, textures);
    if (n > 0) {
        if (p[n].sideCount == p[n - 1].sideCount && p[n].startAngle1 != p[n - 1].endAngle1 && p[n].sideCount == 4 && p[n - 1].sideCount == 4)
            drawRim(p, n);
    }
    b = &p[n];
    if (b->obstacle) {
        setTexture(&textures[b->obstacleTexture]);
        drawObstacle(b);
    }
}

/* The mouth of a tunnel in the ground */
void drawTunnelMouth(VEC *p, SECTION *sections, GROUNDTEXTURE *textures)
{
    CAMERA camera;
    SCALE scale;
    VEC v;
    int i, d, heading, pitch;
    float length;

    v = groundNormal(p->z, p->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    d = 0x400000;
    for (i = 4; i >= 0; i--, d -= 0x100000) {
        exactTexture = i == 0;
        camera.at.x = p->x + fixMul(v.x, d);
        camera.at.y = p->y + fixMul(v.y, d);
        camera.at.z = p->z + fixMul(v.z, d);
        setModelPlace(&camera);
        scale.scale = 256;
        scaleView(&scale);
        pushTurnedMatrix(pitch, 0, heading, 0, 0, 0);
        viewX += sections->x - sections[i].x;
        viewY += sections->y - sections[i].y;
        if (i == 4)
            drawMouthEnd(sections, i, textures);
        drawMouthSection(sections, i, textures);
        popMatrix();
    }
}

/* The number of a texture of the tunnel among those that are loaded */
int findTunnelTexture(int n)
{
    int i, found;

    if (n < 0 || n >= tunnelTextureCount)
        fatalError("Bad texture index");
    found = -1;
    for (i = 0; i < mouthTextureCount; i++)
        if (!strcmp(mouthTextures[i].name, tunnelTextureList[n].name)) {
            found = i;
            break;
        }
    if (found == -1) {
        found = mouthTextureCount;
        strcpy(mouthTextures[found].name, tunnelTextureList[n].name);
        mouthTextures[found].changed = 0;
        setTexture(&mouthTextures[found]);
        mouthTextureCount++;
        if (mouthTextureCount > 128)
            fatalError("tltc too big!");
    }
    return found;
}

void swapNumbers(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

/* The list of tunnels of a mission, and how the first and last five sections of each look from outside */
void readTunnelList(char *name)
{
    LEVEL level;
    int i;
    SECTION *s;
    int k, j;
    GROUNDTEXTURE texture;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        fatalError("Unable to open tunnel list");
    fscanf(f, "%d\n", &tunnelCount);
    if (tunnelCount > 10)
        fatalError("Too many tunnels!");
    for (i = 0; i < tunnelCount; i++) {
        fscanf(f, "%s\n", tunnelFiles[i].name);
        fscanf(f, "%d,%d,%d\n", &tunnelFiles[i].from.x, &tunnelFiles[i].from.y, &tunnelFiles[i].from.z);
        fscanf(f, "%d,%d,%d\n", &tunnelFiles[i].to.x, &tunnelFiles[i].to.y, &tunnelFiles[i].to.z);
        fscanf(f, "%d\n", &tunnelFiles[i].hasStart);
        fscanf(f, "%s\n", tunnelFiles[i].startLevelFile);
        fscanf(f, "%s\n", tunnelFiles[i].startTexture);
        fscanf(f, "%d\n", &tunnelFiles[i].hasFinish);
        fscanf(f, "%s\n", tunnelFiles[i].finishLevelFile);
        fscanf(f, "%s\n", tunnelFiles[i].finishTexture);
        fscanf(f, "%d\n", &tunnelFiles[i].ceiling);
        tunnelFiles[i].from.y = groundHeight(tunnelFiles[i].from.z, tunnelFiles[i].from.x);
        tunnelFiles[i].to.y = groundHeight(tunnelFiles[i].to.z, tunnelFiles[i].to.x);
        tunnelsFound[i] = 0;
    }
    fclose(f);
    for (i = 0; i < tunnelCount; i++) {
        readLevel(tunnelFiles[i].name, &level);
        strcpy(tunnelFiles[i].sectionFile, level.files[0]);
        strcpy(tunnelFiles[i].textureFile, level.files[3]);
    }
    for (i = 0; i < tunnelCount; i++) {
        texture.changed = 0;
        strcpy(texture.name, tunnelFiles[i].startTexture);
        setTexture(&texture);
        texture.changed = 0;
        strcpy(texture.name, tunnelFiles[i].finishTexture);
        setTexture(&texture);
    }
    mouthTextureCount = 0;
    for (i = 0; i < tunnelCount; i++) {
        readTunnel(tunnelFiles[i].sectionFile, tunnelFiles[i].textureFile, 0);
        for (j = 0; j < 5; j++) {
            tunnelFiles[i].start[j] = tunnelSections[j];
            tunnelFiles[i].finish[j] = tunnelSections[tunnelLength - j - 1];
            s = &tunnelFiles[i].finish[j];      /* the end is seen from the other side */
            swapNumbers(&s->x, &s->x2y2[0]);
            swapNumbers(&s->y, &s->x2y2[1]);
            swapNumbers(&s->radiusX1, &s->radius2[0]);
            swapNumbers(&s->radiusY1, &s->radius2[1]);
            shapeSection(s);
            for (k = 0; k < tunnelFiles[i].start[j].sideCount; k++)
                tunnelFiles[i].start[j].textures[k] = findTunnelTexture(tunnelFiles[i].start[j].textures[k]);
            if (tunnelFiles[i].start[j].obstacle)
                tunnelFiles[i].start[j].obstacleTexture = findTunnelTexture(tunnelFiles[i].start[j].obstacleTexture);
            for (k = 0; k < tunnelFiles[i].finish[j].sideCount; k++)
                tunnelFiles[i].finish[j].textures[k] = findTunnelTexture(tunnelFiles[i].finish[j].textures[k]);
            if (tunnelFiles[i].finish[j].obstacle)
                tunnelFiles[i].finish[j].obstacleTexture = findTunnelTexture(tunnelFiles[i].finish[j].obstacleTexture);
        }
    }
}

void writeTunnelList(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to open tunnel list");
    fprintf(f, "%d\n", tunnelCount);
    for (i = 0; i < tunnelCount; i++) {
        fprintf(f, "%s\n", tunnelFiles[i].name);
        fprintf(f, "%d,%d,%d\n", tunnelFiles[i].from.x, tunnelFiles[i].from.y, tunnelFiles[i].from.z);
        fprintf(f, "%d,%d,%d\n", tunnelFiles[i].to.x, tunnelFiles[i].to.y, tunnelFiles[i].to.z);
        fprintf(f, "%d\n", tunnelFiles[i].hasStart);
        fprintf(f, "%s\n", tunnelFiles[i].startLevelFile);
        fprintf(f, "%s\n", tunnelFiles[i].startTexture);
        fprintf(f, "%d\n", tunnelFiles[i].hasFinish);
        fprintf(f, "%s\n", tunnelFiles[i].finishLevelFile);
        fprintf(f, "%s\n", tunnelFiles[i].finishTexture);
        fprintf(f, "%d\n", tunnelFiles[i].ceiling);
    }
    fclose(f);
}

void drawMouthBarrier(VEC *p, SECTION *s)
{
    int heading, pitch;
    VEC v;
    CAMERA camera;
    float length;
    SCALE scale;

    v = groundNormal(p->z, p->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    camera.at.x = p->x;
    camera.at.y = p->y;
    camera.at.z = p->z;
    setModelPlace(&camera);
    scale.scale = 256;
    scaleView(&scale);
    pushTurnedMatrix(pitch, 0, heading, 0, 0, 0);
    barrierSection = *s;
    barrierSection.phase = (gameTime & 0x7fff) - frameTime;
    drawElectric(&barrierSection);
    popMatrix();
}

/* Draws the tunnels' mouths near a place on the map */
void addTunnel(int x, int z)
{
    int c, a;
    VEC v;
    int b, i;
    VEC at;
    signed char dx, dz;
    int state;

    a = viewA;
    b = viewB;
    c = viewC;
    state = getAmbientLight();
    tunnelSquareCount = 0;
    if (goals[currentGoal].kind == 5)
        return;
    for (i = 0; i < tunnelCount; i++) {
        if (tunnelFiles[i].hasStart) {
            at.x = tunnelFiles[i].from.x;
            at.z = tunnelFiles[i].from.z;
            v = squareAt(at.x, at.z);
            dx = v.x - x;
            dx = abs(dx);
            dz = v.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                tunnelSquares[tunnelSquareCount] = v;
                tunnelTextures[tunnelSquareCount].changed = 0;
                strcpy(tunnelTextures[tunnelSquareCount].name, tunnelFiles[i].startTexture);
                tunnelSquareCount++;
                if (tunnelSquareCount >= 10)
                    fatalError("Too many tunnels!");
                at.y = groundHeight(at.z, at.x);
                drawTunnelMouth(&at, tunnelFiles[i].start, mouthTextures);
            }
        }
        if (tunnelFiles[i].hasFinish) {
            at.x = tunnelFiles[i].to.x;
            at.z = tunnelFiles[i].to.z;
            v = squareAt(at.x, at.z);
            dx = v.x - x;
            dx = abs(dx);
            dz = v.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                tunnelSquares[tunnelSquareCount] = v;
                tunnelTextures[tunnelSquareCount].changed = 0;
                strcpy(tunnelTextures[tunnelSquareCount].name, tunnelFiles[i].finishTexture);
                tunnelSquareCount++;
                if (tunnelSquareCount >= 10)
                    fatalError("Too many tunnels!");
                at.y = groundHeight(at.z, at.x);
                drawTunnelMouth(&at, tunnelFiles[i].finish, mouthTextures);
                at.x = tunnelFiles[i].to.x;
                at.z = tunnelFiles[i].to.z;
                at.y = groundHeight(at.z, at.x);
                drawMouthBarrier(&at, tunnelFiles[i].finish);
            }
        }
    }
    viewA = a;
    viewB = b;
    viewC = c;
    setAmbientLight(state);
}
