/* wcc386 /4s /oatx /oe=22 /fpi /fp3 /zq */
#include "game.h"
int *fanBodyModel;
/* declared by address */
extern int objectCount, tunnelSquareCount, currentGoal, tunnelLength, gameTime, squareDistance;
void randomTunnel();
void popMatrix();
int setTex();
int setPlace();
void setAmbientLight();
int getAmbientLight();
int flatFace();
int litFace();
int color();
int maskFace();
int resize();
int persp();
int drawMixedFace();
void drawModel();
int *bladeModel, tunnelTextureCount;
int newExplosion();
int tunnelShotLight();
void pushTurnedMatrix();
void drawObject();
void sortObjects();
void playSFX();
int groundHeight();
void drawTunnelExit();
int clearZbuffer();

typedef struct { int command, scale; } SCALE;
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
extern struct { VEC at, turn; int model, size, kind, drawData[3], box[6]; } objects[];

VEC hitObstacle(VEC *, int);

typedef struct {
    char name[16], sectionFile[16], textureFile[16];
    VEC from, to;
    char startLevelFile[16], startTexture[16], finishLevelFile[16], finishTexture[16];
    SECTION start[5], finish[5];
    int hasStart, hasFinish, ceiling;
} TUNNEL;

#include "level.h"
void readLevel(char *name, LEVEL *l);

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

void drawElectricField(SECTION *);
void worldToView(int, VEC *);

extern int briefing;

typedef struct { int command; VEC at; } CAMERA;
typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;
int exactTexture, *irisModel;
extern VEC tunnelSquares[10];
extern GROUNDTEXTURE tunnelTextures[10];
extern struct { VEC at; int kind, restOfGoal[37]; } goals[];
VEC getGridSquare(int x, int z);
VEC groundNormal(int z, int x);
void drawElectricField(SECTION *);
#define PI 3.1415926535
VEC wallNormal(), sectionMiddle(), outsideWalls(), tunnelCollision();
void computeTunnelSectionPoints(), initTunnel(), killTunnel(), readTunnel(), saveTunnel(), moveShipToTunnelStart(),
    drawDoorway(), drawRim(), drawClosedDoor(), drawBeamTop(), drawBeamBot(), drawBeamRight(), drawBeamLeft(),
    drawHalfBeamTop();
int *beamModel, *jaw2Model;
void drawHalfBeamBot(), drawHalfBeamRight(), drawHalfBeamLeft(), drawRotatingHalfBeam(), drawRotatingQuarterBeam(),
    drawSlideDoor(), slideDoorRight(), slideDoorLeft(), slideDoorTop(), slideDoorBottom(), drawFan(), drawJawsTopBot(),
    drawJawsLeftRight(), drawTwistedBeamTop(), drawTwistedBeamBot(), drawTwistedBeamLeft(), drawTwistedBeamRight(),
    drawCrystalTop(), drawCrystalBot(), drawCrystalLeft(), drawCrystalRight(), drawIris();
void drawObstruction(), drawSectionWalls();
int *jaw1Model;
void drawTunnelObjects(), drawTunnelSection(), drawFarEnd(), drawTunnel(), drawMouthEnd(), drawMouthSection(),
    drawTunnelMouth(), swapNumbers(), loadTunnelList(), writeTunnelList(), drawMouthBarrier(), addTunnel();
int keepShipInTunnel(), touchesTunnel(), findTunnelTexture();

/* The direction a wall faces */
VEC wallNormal(VEC *cornerA, VEC *cornerB, VEC *cornerC)
{
    VEC out;
    float ax, ay, az, bx, by, bz, length, x, y, z;

    ax = cornerB->x - cornerA->x;
    ay = cornerB->y - cornerA->y;
    az = cornerB->z - cornerA->z;
    bx = cornerC->x - cornerB->x;
    by = cornerC->y - cornerB->y;
    bz = cornerC->z - cornerB->z;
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
void computeTunnelSectionPoints(SECTION *section)
{
    int i, j, angle, step, first, cosA, sinA, x, y;

    angle = 0;
    step = (section->endAngle1 - section->startAngle1) / (section->sideCount - section->wedge);
    first = section->startAngle1;
    for (i = 0; i < section->sideCount - section->wedge; i++) {
        sinA = sine(angle + first);
        cosA = cosine(angle + first);
        x = fixMul(section->radiusX1, cosA);
        y = fixMul(section->radiusY1, sinA);
        section->corners[i].x = x;
        section->corners[i].y = y;
        section->corners[i].z = 0;
        angle += step;
    }
    angle = 0;
    step = (section->endAngle2 - section->startAngle2) / (section->sideCount - section->wedge);
    first = section->startAngle2;
    for (i = 0; i < section->sideCount - section->wedge; i++) {
        sinA = sine(angle + first);
        cosA = cosine(angle + first);
        x = fixMul(section->radius2[0], cosA);
        y = fixMul(section->radius2[1], sinA);
        section->outer[i].x = section->x2y2[0] + x - section->x;
        section->outer[i].y = section->x2y2[1] + y - section->y;
        section->outer[i].z = 0x1000;
        angle += step;
    }
    if (section->wedge) {
        i = section->sideCount - section->wedge;
        section->corners[i].x = 0;
        section->corners[i].y = 0;
        section->corners[i].z = 0;
        section->outer[i].x = 0;
        section->outer[i].y = 0;
        section->outer[i].z = 0x1000;
    }
    for (i = 0; i < section->sideCount; i++) {
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        section->normal[i] = wallNormal(&section->corners[i], &section->corners[j], &section->outer[j]);
        section->distance[i] = section->normal[i].x * section->corners[i].x + section->normal[i].y * section->corners[i].y + section->normal[i].z * section->corners[i].z;
    }
    for (i = 0; i < section->sideCount; i++) {
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        section->normal2[i] = wallNormal(&section->outer[j], &section->outer[i], &section->corners[i]);
        section->distance2[i] = section->normal2[i].x * section->corners[i].x + section->normal[i].y * section->corners[i].y + section->normal[i].z * section->corners[i].z;
    }
}

void initTunnel(void)
{
    SCALE scale;

    jaw1Model = loadModel("jaw1.bin");
    jaw2Model = loadModel("jaw2.bin");
    beamModel = loadModel("beam.bin");
    irisModel = loadModel("iris.bin");
    bladeModel = loadModel("blade.bin");
    fanBodyModel = loadModel("fanbody.bin");
    scale.command = 20;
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

void killTunnel(void)
{
}

/* Makes up a tunnel */
void randomTunnel(void)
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
        computeTunnelSectionPoints(&tunnelSections[i]);
    }
}

void readTunnel(char *name, char *textures, int unused)
{
    /* wording found by trying; the original's is not known */
    SECTION *section;
    int j, i;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open save tunnel file");
    fscanf(f, "%d\n", &tunnelLength);
    if (tunnelLength > 90)
        error("Tunnel is too big!");
    for (i = 0; i < tunnelLength; i++) {
        int phase, open;

        section = &tunnelSections[i];
        fscanf(f, "%d,%d,%d,%d,%d\n", &section->x, &section->y, &section->x2y2[0], &section->x2y2[1], &section->sideCount);
        fscanf(f, "%d,%d,%d\n", &section->startAngle1, &section->endAngle1, &section->rotationSpeed);
        fscanf(f, "%d,%d\n", &section->radiusX1, &section->radiusY1);
        fscanf(f, "%d,%d\n", &section->startAngle2, &section->endAngle2);
        fscanf(f, "%d,%d\n", &section->radius2[0], &section->radius2[1]);
        fscanf(f, "%d\n", &section->obstacleHealth);
        fscanf(f, "%d\n", &section->lightSide);
        fscanf(f, "%d\n", &section->wedge);
        fscanf(f, "%d\n", &section->obstacle);
        fscanf(f, "%d\n", &section->obstacleTexture);
        for (j = 0; j < section->sideCount; j++)
            fscanf(f, "%d\n", &section->textures[j]);
        fscanf(f, "%d\n", &section->flicker);
        fscanf(f, "%d\n", &section->intensity);
        fscanf(f, "%d\n", &section->ambient);
        computeTunnelSectionPoints(section);
        phase = rand() & 0xffff;
        section->phase = phase;
        open = rand() & 0xffff;
        section->open = open;
    }
    fclose(f);
    if (tunnelLength < 89)
        tunnelSections[tunnelLength] = tunnelSections[tunnelLength - 1];
    f = openFile("data", textures, "rt");
    if (!f)
        error("Unable to open tunnel texture");
    fscanf(f, "%d\n", &tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        int c;

        tunnelTextureList[i].changed = 0;
        fscanf(f, "%s\n", tunnelTextureList[i].name);
        for (j = 0; j < strlen(tunnelTextureList[i].name); j++) {
            c = toupper(tunnelTextureList[i].name[j]);
            tunnelTextureList[i].name[j] = c;
        }
    }
    fclose(f);
}

void saveTunnel(char *name, char *textures)
{
    FILE *f;
    SECTION *section;
    int i, j;

    f = openFile("data", name, "wt");
    if (!f)
        error("Unable to open save tunnel file");
    fprintf(f, "%d\n", tunnelLength);
    for (i = 0; i < tunnelLength; i++) {
        section = &tunnelSections[i];
        fprintf(f, "%d,%d,%d,%d,%d\n", section->x, section->y, section->x2y2[0], section->x2y2[1], section->sideCount);
        fprintf(f, "%d,%d,%d\n", section->startAngle1, section->endAngle1, section->rotationSpeed);
        fprintf(f, "%d,%d\n", section->radiusX1, section->radiusY1);
        fprintf(f, "%d,%d\n", section->startAngle2, section->endAngle2);
        fprintf(f, "%d,%d\n", section->radius2[0], section->radius2[1]);
        fprintf(f, "%d\n", section->obstacleHealth);
        fprintf(f, "%d\n", section->lightSide);
        fprintf(f, "%d\n", section->wedge);
        fprintf(f, "%d\n", section->obstacle);
        fprintf(f, "%d\n", section->obstacleTexture);
        for (j = 0; j < section->sideCount; j++)
            fprintf(f, "%d\n", section->textures[j]);
        fprintf(f, "%d\n", section->flicker);
        fprintf(f, "%d\n", section->intensity);
        fprintf(f, "%d\n", section->ambient);
    }
    fclose(f);
    f = openFile("data", textures, "wt");
    if (!f)
        error("Unable to open tunnel texture write");
    fprintf(f, "%d\n", tunnelTextureCount);
    for (i = 0; i < tunnelTextureCount; i++) {
        tunnelTextureList[i].changed = 0;
        fprintf(f, "%s\n", tunnelTextureList[i].name);
    }
    fclose(f);
}

/* The middle of a tunnel's section */
VEC sectionMiddle(SECTION *section)
{
    VEC middle;
    int i;

    middle.x = 0;
    middle.y = 0;
    middle.z = 0;
    for (i = 0; i < section->sideCount; i++) {
        middle.x += section->corners[i].x << 8;
        middle.y += section->corners[i].y << 8;
    }
    middle.x = middle.x / section->sideCount + (section->x << 8);
    middle.y = middle.y / section->sideCount + (section->y << 8);
    return middle;
}

void moveShipToTunnelStart(void)
{
    VEC middle;

    middle = sectionMiddle(tunnelSections);
    ship.x = middle.x;
    ship.y = middle.y;
    ship.z = middle.z;
}

/* An end that sticks out */
void drawDoorway(SECTION *section)
{
    FACE face;
    VEC corner;
    SCALE scale;

    corner.x = section->radiusX1 / 2;
    corner.y = section->radiusY1 / 2;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -corner.x;
    worldToView(3, &corner);
    corner.y = -corner.y * 2;
    corner.x = corner.x * 2;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
    corner.y = -corner.y;
    worldToView(6, &corner);
    corner.x = -corner.x;
    worldToView(7, &corner);
    scale.scale = 1;
    color(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    flatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    flatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    flatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    flatFace(&face);
}

/* The rim between two sections of different sizes */
void drawRim(SECTION *s, int section)
{
    int i;
    FACE face;
    VEC corner;
    SCALE scale;

    for (i = 0; i < 4; i++) {
        corner.x = s[section].corners[i].x;
        corner.y = s[section].corners[i].y;
        corner.z = 0;
        worldToView(i, &corner);
    }
    for (i = 0; i < 4; i++) {
        corner.x = fixMul(s[section].corners[i].x, 0x14000);
        corner.y = fixMul(s[section].corners[i].y, 0x14000);
        corner.z = 0;
        worldToView(4 + i, &corner);
    }
    scale.scale = 1;
    color(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    flatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    flatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    flatFace(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    flatFace(&face);
}

/* A wall across the tunnel */
void drawClosedDoor(SECTION *section, int clear)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = section->radiusY1;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -corner.x;
    worldToView(3, &corner);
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
            persp(&face);
        else
            litFace(&face);
    } else
        maskFace(&face);
}

/* A wall over the upper part */
void drawBeamTop(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = section->radiusY1 / 8;
    corner.z = 0;
    worldToView(0, &corner);
    corner.y = section->radiusY1;
    worldToView(1, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.y = section->radiusY1 / 8;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The lower part */
void drawBeamBot(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = -section->radiusY1 / 8;
    corner.z = 0;
    worldToView(0, &corner);
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    worldToView(1, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.y = -section->radiusY1 / 8;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The right part */
void drawBeamRight(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1 / 8;
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = section->radiusX1;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = section->radiusX1 / 8;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.y = -corner.y;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(section->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The left part */
void drawBeamLeft(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = -section->radiusX1 / 8;
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = section->radiusX1;
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -section->radiusX1 / 8;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.y = -corner.y;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(section->radiusX1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The upper half */
void drawHalfBeamTop(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = 0;
    corner.z = 0;
    worldToView(0, &corner);
    corner.y = section->radiusY1;
    worldToView(1, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.y = 0;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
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
        persp(&face);
    else
        litFace(&face);
}

/* The lower half */
void drawHalfBeamBot(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = 0;
    corner.z = 0;
    worldToView(0, &corner);
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    worldToView(1, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.y = 0;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(section->radiusY1 * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
}

/* The right half */
void drawHalfBeamRight(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = 0;
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = section->radiusX1;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = 0;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.y = -corner.y;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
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
        persp(&face);
    else
        litFace(&face);
}

/* The left half */
void drawHalfBeamLeft(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = 0;
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = section->radiusX1;
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = 0;
    worldToView(3, &corner);
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.y = -corner.y;
    worldToView(5, &corner);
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
        persp(&face);
    else
        litFace(&face);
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
        persp(&face);
    else
        litFace(&face);
}

/* A half that turns */
void drawRotatingHalfBeam(SECTION *section)
{
    FACE face;
    VEC corner;

    pushTurnedMatrix(0, section->startAngle1, 0, 0, 0, 0);
    corner.x = section->radiusX1;
    corner.y = 0;
    corner.z = 0;
    worldToView(0, &corner);
    corner.y = section->radiusY1;
    corner.y = -corner.y;
    worldToView(1, &corner);
    corner.x = -corner.x;
    worldToView(2, &corner);
    corner.y = 0;
    worldToView(3, &corner);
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
        persp(&face);
    else
        litFace(&face);
    popMatrix();
}

/* Three quarters that turn */
void drawRotatingQuarterBeam(SECTION *section)
{
    FACE face;
    VEC corner;

    pushTurnedMatrix(0, section->startAngle1, 0, 0, 0, 0);
    corner.x = section->radiusX1;
    corner.y = 0;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0;
    worldToView(1, &corner);
    corner.y = section->radiusY1;
    worldToView(2, &corner);
    corner.x = section->radiusX1;
    corner.x = -corner.x;
    worldToView(3, &corner);
    corner.y = -corner.y;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
    corner.x = -corner.x;
    corner.y = 0;
    worldToView(6, &corner);
    corner.x = section->radiusX1;
    corner.y = 0;
    corner.z = 0x200;
    worldToView(7, &corner);
    corner.x = 0;
    worldToView(8, &corner);
    corner.y = section->radiusY1;
    worldToView(9, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 1;
    face.v[1] = 8;
    face.v[2] = 9;
    face.v[3] = 2;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 6;
    face.v[2] = 4;
    face.v[3] = 5;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 3;
    face.v[3] = 6;
    if (exactTexture)
        persp(&face);
    else
        litFace(&face);
    popMatrix();
}

/* A box across the whole tunnel */
void drawSlideDoor(SECTION *section)
{
    FACE face;
    VEC corner;

    corner.x = section->radiusX1;
    corner.y = section->radiusY1;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -corner.x;
    worldToView(3, &corner);
    corner.x = section->radiusX1;
    corner.y = section->radiusY1;
    corner.z = 0x200;
    worldToView(4, &corner);
    corner.x = -corner.x;
    worldToView(5, &corner);
    corner.y = -corner.y;
    worldToView(6, &corner);
    corner.x = -corner.x;
    worldToView(7, &corner);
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
        persp(&face);
    else
        litFace(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = section->radiusX1 * 32767;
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
        persp(&face);
    else
        litFace(&face);
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = section->radiusX1 * 32767;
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
        persp(&face);
    else
        litFace(&face);
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = section->radiusY1 * 32767;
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
        persp(&face);
    else
        litFace(&face);
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = section->radiusY1 * 32767;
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
        persp(&face);
    else
        litFace(&face);
}

void slideDoorRight(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusX1);
    viewX += section->open;
    drawSlideDoor(section);
}

void slideDoorLeft(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusX1);
    viewX -= section->open;
    drawSlideDoor(section);
}

void slideDoorTop(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusY1);
    viewY += section->open;
    drawSlideDoor(section);
}

void slideDoorBottom(SECTION *section)
{
    int n;

    section->phase += frameTime / 4;
    n = section->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    section->open = fixMul(n * 4, section->radiusY1);
    viewY -= section->open;
    drawSlideDoor(section);
}

/* A fan */
void drawFan(SECTION *section)
{
    SCALE scale;

    section->phase += frameTime / 4;
    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    scale.scale = fixMul(scale.scale, 0x12000);
    resize(&scale);
    drawModel(fanBodyModel);
    scale.scale = 0x14000;
    resize(&scale);
    pushTurnedMatrix(0, section->phase, 0, 0, 0, 0);
    drawModel(bladeModel);
    popMatrix();
}

/* Jaws that close from above and below */
void drawJawsTopBot(SECTION *section)
{
    int phase, x, y, z;
    SCALE scale;

    clearZbuffer();
    section->phase += frameTime / 4;
    phase = section->phase & 65535;
    if (phase > 32768)
        phase = 65536 - phase;
    y = section->radiusY1;
    section->open = fixMul(phase * 2, y);
    y = section->radiusY1 << 8;
    scale.scale = 0x7fffffff / y * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewY = y + section->open;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw2Model);
    popMatrix();
    viewX = x;
    viewY = y - section->open;
    viewZ = z;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(jaw1Model);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
}

/* The two jaws of a door */
void drawJawsLeftRight(SECTION *section)
{
    int phase, x, y, z;
    SCALE scale;

    clearZbuffer();
    section->phase += frameTime / 4;
    phase = section->phase & 65535;
    if (phase > 32768)
        phase = 65536 - phase;
    x = section->radiusX1;
    section->open = fixMul(phase * 2, x);
    x = section->radiusX1 << 8;
    scale.scale = 0x7fffffff / x * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewX = x + section->open;
    resize(&scale);
    drawModel(jaw2Model);
    viewX = x - section->open;
    viewY = y;
    viewZ = z;
    resize(&scale);
    drawModel(jaw1Model);
    viewX = x;
    viewY = y;
    viewZ = z;
}

void drawTwistedBeamTop(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
    drawModel(beamModel);
}

void drawTwistedBeamBot(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawTwistedBeamLeft(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

void drawTwistedBeamRight(SECTION *section)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(&scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    drawModel(beamModel);
    popMatrix();
}

/* The electric barrier across a tunnel */
void drawElectricField(SECTION *section)
{
    int n;
    FACE face;
    GROUNDTEXTURE texture;
    VEC corner;

    section->phase += frameTime;
    if (section->phase > 0x10000) {
        section->phase &= 0xffff;
        playSFX("electric.wav");
    }
    n = section->phase / 0x2000 & 7;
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
    setTex(&texture);
    corner.x = section->radiusX1;
    corner.y = section->radiusY1;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = -corner.x;
    worldToView(1, &corner);
    corner.y = -corner.y;
    worldToView(2, &corner);
    corner.x = -corner.x;
    worldToView(3, &corner);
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

void drawCrystalTop(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
}

void drawCrystalBot(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusX1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void drawCrystalLeft(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void drawCrystalRight(SECTION *section)
{
    int scale[2];

    scale[1] = 0x7fffffff / (section->radiusY1 << 8) * 2;
    resize(scale);
    pushTurnedMatrix(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

/* The iris */
void drawIris(SECTION *section)
{
    SCALE scale;

    section->phase = fixDiv(irisModel[4], irisModel[2] * irisModel[3]);
    scale.scale = mulDiv(0x10000, 0x400, section->radiusX1);
    resize(&scale);
    drawModel(irisModel);
}

/* What is at the end of a section */
void drawObstruction(SECTION *section)
{
    switch (section->obstacle) {
    case 1:
        drawDoorway(section);
        break;
    case 2:
        drawClosedDoor(section, 0);
        break;
    case 3:
        drawClosedDoor(section, 1);
        break;
    case 4:
        drawBeamTop(section);
        break;
    case 5:
        drawBeamBot(section);
        break;
    case 6:
        drawBeamLeft(section);
        break;
    case 7:
        drawBeamRight(section);
        break;
    case 8:
        slideDoorRight(section);
        break;
    case 9:
        slideDoorLeft(section);
        break;
    case 10:
        slideDoorTop(section);
        break;
    case 11:
        slideDoorBottom(section);
        break;
    case 12:
        drawHalfBeamTop(section);
        break;
    case 13:
        drawHalfBeamBot(section);
        break;
    case 14:
        drawHalfBeamLeft(section);
        break;
    case 15:
        drawHalfBeamRight(section);
        break;
    case 16:
        drawRotatingHalfBeam(section);
        break;
    case 17:
        drawRotatingQuarterBeam(section);
        break;
    case 18:
        drawFan(section);
        break;
    case 19:
        drawJawsTopBot(section);
        break;
    case 20:
        drawJawsLeftRight(section);
        break;
    case 21:
        drawTwistedBeamTop(section);
        break;
    case 22:
        drawTwistedBeamBot(section);
        break;
    case 23:
        drawTwistedBeamLeft(section);
        break;
    case 24:
        drawTwistedBeamRight(section);
        break;
    case 25:
        drawElectricField(section);
        break;
    case 26:
        drawCrystalTop(section);
        break;
    case 27:
        drawCrystalBot(section);
        break;
    case 28:
        drawCrystalLeft(section);
        break;
    case 29:
        drawCrystalRight(section);
        break;
    case 30:
        drawIris(section);
        break;
    }
}

/* The walls of a section */
void drawSectionWalls(SECTION *section, int n, GROUNDTEXTURE *textures)
{
    int j, i, flash;
    SECTION *next;
    int light;
    FACE face;

    flash = 0;
    light = section->ambient + tunnelShotLight(n);
    if (section->obstacle == 25 && section->phase < 0x8000)
        light += rand() & 0x1fff;
    if (n < 127) {
        next = section + 1;
        if (next->obstacle == 25 && next->phase < 0x8000)
            light += rand() & 0x1fff;
    }
    if (light > 65535)
        light = 65535;
    setAmbientLight(light);
    if (section->lightSide != -1) {
        viewA = fixMul((section->normal + section->lightSide)->x, section->intensity);
        viewB = fixMul((section->normal + section->lightSide)->y, section->intensity);
        viewC = fixMul((section->normal + section->lightSide)->z, section->intensity);
    } else {
        viewA = 0;
        viewB = 0;
        viewC = 0;
    }
    if (section->flicker) {
        section->clock += frameTime;
        flash = 1;
        switch (section->flicker) {
        case 1:
            if (section->clock & 0x10000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 2:
            if (!(section->clock & 0x18000)) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 3:
            if (section->clock & 0x18000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 4:
            section->clock ^= 0x100000;
            if (section->clock & 0x100000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        }
    }
    if (section->rotationSpeed && !briefing) {
        section->startAngle1 += fixMul(section->rotationSpeed, frameTime);
        section->endAngle1 += fixMul(section->rotationSpeed, frameTime);
        section->startAngle2 += fixMul(section->rotationSpeed, frameTime);
        section->endAngle2 += fixMul(section->rotationSpeed, frameTime);
        computeTunnelSectionPoints(section);
    }
    for (i = 0; i < section->sideCount; i++) {
        worldToView(i, &section->corners[i]);
        worldToView(100 + i, &section->outer[i]);
    }
    for (i = 0; i < section->sideCount; i++) {
        setTex(&textures[section->textures[i]]);
        j = i + 1;
        if (j >= section->sideCount)
            j = 0;
        if (!flash || i != section->lightSide) {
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
        if (section->normal[i].x == section->normal2[i].x && section->normal[i].y == section->normal2[i].y) {
            face.count = 4;
            face.normal.x = section->normal[i].x;
            face.normal.y = section->normal[i].y;
            face.normal.z = section->normal[i].z;
            face.distance = section->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            face.v[3] = 100 + i;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
        } else {
            face.count = 3;
            face.normal.x = section->normal[i].x;
            face.normal.y = section->normal[i].y;
            face.normal.z = section->normal[i].z;
            face.distance = section->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
            face.normal.x = section->normal2[i].x;
            face.normal.y = section->normal2[i].y;
            face.normal.z = section->normal2[i].z;
            face.distance = section->distance2[i];
            face.v[0] = 100 + j;
            face.v[1] = 100 + i;
            face.v[2] = i;
            if (exactTexture)
                persp(&face);
            else
                litFace(&face);
        }
    }
}

void drawTunnelObjects(int section)
{
    int i, from = section << 20, to = (section + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            drawObject(&objects[i]);
}

/* Draws a section of a tunnel */
void drawTunnelSection(int section)
{
    int at[4];
    SCALE scale;

    if (section < 0 || section > 127)
        error("Bad tunnel draw");
    at[1] = tunnelSections[section].x << 8;
    at[2] = tunnelSections[section].y << 8;
    at[3] = section << 20;
    setPlace(at);
    scale.scale = 256;
    resize(&scale);
    if (tunnelSections[section].obstacle != 2)
        drawSectionWalls(&tunnelSections[section], section, tunnelTextureList);
    if (section > 0 && tunnelSections[section].sideCount == tunnelSections[section - 1].sideCount && tunnelSections[section].startAngle1 != tunnelSections[section - 1].endAngle1
        && tunnelSections[section].sideCount == 4 && tunnelSections[section - 1].sideCount == 4)
        drawRim(tunnelSections, section);
    drawTunnelObjects(section);
    if (tunnelSections[section].obstacle) {
        setPlace(at);
        resize(&scale);
        setTex(&tunnelTextureList[tunnelSections[section].obstacleTexture]);
        drawObstruction(&tunnelSections[section]);
    }
}

/* How far a point is outside the tunnel's walls */
VEC outsideWalls(VEC *place)
{
    int normalZ, outside, y, normalX, edge;
    SECTION *section;
    int n, normalY, along, i, x;
    VEC out;
    int z;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    n = place->z / 0x100000;
    if (n >= tunnelLength || n < 0)
        return out;
    {
        section = &tunnelSections[n];
        x = place->x / 256 - section->x;
        y = place->y / 256 - section->y;
        z = place->z / 256 - (n << 12);
        for (i = 0; i < section->sideCount; i++) {
            normalX = section->normal[i].x;
            normalY = section->normal[i].y;
            normalZ = section->normal[i].z;
            edge = section->distance[i];
            along = x * normalX + y * normalY + z * normalZ;
            if (edge > along) {
                outside = edge - along;
                out.x += fixMul(outside, normalX) / 256;
                out.y += fixMul(outside, normalY) / 256;
                out.z += fixMul(outside, normalZ) / 256;
            }
        }
    }
    return out;
}

void drawFarEnd(int number)
{
    int i;
    SCALE scale;
    SCALE size;
    int at[4];
    int face[22];
    SECTION *section;

    at[1] = tunnelSections[number].x << 8;
    at[2] = tunnelSections[number].y << 8;
    at[3] = number << 20;
    setPlace(at);
    size.scale = 256;
    resize(&size);
    section = &tunnelSections[number];
    for (i = 0; i < section->sideCount; i++)
        worldToView(100 + i, &section->outer[i]);
    scale.scale = 14;
    color(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = section->sideCount;
    for (i = 0; i < section->sideCount; i++)
        face[6 + i] = 100 + i;
    flatFace(face);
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
        drawTunnelSection(i);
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
        drawTunnelSection(i);
    }
    i = from;
    if (perspectiveFlag)
        exactTexture = 1;
    else if (i <= from + 2)
        exactTexture = 1;
    else
        exactTexture = 0;
    squareDistance = 0;
    drawTunnelSection(i);
}

int length2d(float x, float y)
{
    return sqrt(x * x + y * y);
}

/* How far what blocks the tunnel pushes something back */
VEC hitObstacle(VEC *place, int damage)
{
    VEC at;
    BODY body;
    int n, x, y, z, along, side, dx, dy, limit, across, r, distance, sinA, cosA;
    SECTION *section;

    n = place->z / 0x100000;
    if (n >= tunnelLength) {
        at.x = at.y = at.z = 0;
        return at;
    }
    at = *place;
    z = at.z / 256 - (n << 12);
    if (z > 0 && z < 0x200) {
        section = &tunnelSections[n];
        x = section->x << 8;
        dx = x - at.x;
        y = section->y << 8;
        dy = y - at.y;
        switch (section->obstacle) {
        case 2:
            at.x = place->x + 1;
            at.y = place->y + 1;
            section->obstacleHealth -= damage * 4;
            if (section->obstacleHealth <= 0) {
                section->obstacle = 3;
                body.at.x = at.x;
                body.at.y = at.y;
                body.at.z = at.z;
                newExplosion(&body, section->radiusX1 << 8, 1, 1);
            }
            break;
        case 4:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = section->y << 8;
            break;
        case 5:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = section->y << 8;
            break;
        case 6:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = section->x << 8;
            break;
        case 7:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = section->x << 8;
            break;
        case 8:
            limit = (section->x - section->open + section->radiusX1) << 8;
            if (limit > at.x)
                at.x = limit;
            break;
        case 9:
            limit = (section->x + section->open - section->radiusX1) << 8;
            if (limit < at.x)
                at.x = limit;
            break;
        case 10:
            limit = (section->y - section->open + section->radiusY1) << 8;
            if (limit > at.y)
                at.y = limit;
            break;
        case 11:
            limit = (section->y + section->open - section->radiusY1) << 8;
            if (limit < at.y)
                at.y = limit;
            break;
        case 12:
            if (dy < 0)
                at.y = section->y << 8;
            break;
        case 13:
            if (dy > 0)
                at.y = section->y << 8;
            break;
        case 14:
            if (dx > 0)
                at.x = section->x << 8;
            break;
        case 15:
            if (dx < 0)
                at.x = section->x << 8;
            break;
        case 1:
        case 3:
        case 16:
        case 17:
            break;
        case 18:
            sinA = sine(-section->phase);
            cosA = cosine(-section->phase);
            side = -dx;
            across = fixMul(cosA, side) - fixMul(sinA, -dy);
            along = fixMul(sinA, side) + fixMul(cosA, -dy);
            if (across >= 0 && across < section->radiusX1 / 8 * 256)
                across = section->radiusX1 / 8 * 256;
            if (across < 0 && across > -section->radiusX1 / 8 * 256)
                across = -section->radiusX1 / 8 * 256;
            sinA = sine(section->phase);
            cosA = cosine(section->phase);
            limit = (section->x << 8) + (fixMul(cosA, across) - fixMul(sinA, along));
            across = fixMul(sinA, across) + fixMul(cosA, along);
            r = section->y << 8;
            at.x = limit;
            at.y = r + across;
            break;
        case 19:
            limit = (section->y - section->open) << 8;
            if (limit > at.y)
                at.y = limit;
            limit = (section->y + section->open) << 8;
            if (limit < at.y)
                at.y = limit;
            break;
        case 20:
            limit = (section->x - section->open) << 8;
            if (limit > at.x)
                at.x = limit;
            limit = (section->x + section->open) << 8;
            if (limit < at.x)
                at.x = limit;
            break;
        case 21:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 22:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 23:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 24:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 25:
            if (section->phase < 0x8000) {
                at.x = x;
                at.y = y;
            }
            break;
        case 26:
            if (-section->radiusY1 / 8 * 256 > dy)
                at.y = y;
            break;
        case 27:
            if (section->radiusY1 / 8 * 256 < dy)
                at.y = y;
            break;
        case 28:
            if (section->radiusX1 / 8 * 256 < dx)
                at.x = x;
            break;
        case 29:
            if (-section->radiusX1 / 8 * 256 > dx)
                at.x = x;
            break;
        case 30:
            distance = length2d(dx, dy);
            across = section->phase & 0xffff;
            if (across > 0x8000)
                across = 0x10000 - across;
            r = fixMul(section->radiusX1 << 8, across);
            if (distance > r) {
                at.x = (section->x << 8) - mulDiv(dx, r, distance);
                at.y = (section->y << 8) - mulDiv(dy, r, distance);
            }
            break;
        }
    }
    at.x -= place->x;
    at.y -= place->y;
    at.z -= place->z;
    return at;
}

VEC tunnelCollision(VEC *place, int damage)
{
    VEC out, push;

    push = hitObstacle(place, damage);
    out = outsideWalls(place);
    out.x += push.x;
    out.y += push.y;
    out.z += push.z;
    return out;
}

/* Keeps the player's ship inside the tunnel */
int keepShipInTunnel(void)
{
    VEC at;
    int hit = 0;

    at.x = ship.x + 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z - 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y + 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x - 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    at.x = ship.x + 0x8000;
    at.y = ship.y - 0x8000;
    at.z = ship.z + 0x8000;
    at = tunnelCollision(&at, 0x10000);
    ship.x += at.x;
    ship.y += at.y;
    ship.z += at.z;
    if (at.x || at.y || at.z)
        hit = 1;
    return hit;
}

/* Whether it touches the wall of the tunnel */
int touchesTunnel(VEC *place, int damage)
{
    VEC push;

    push = tunnelCollision(place, damage);
    if (push.x || push.y || push.z)
        return 1;
    return 0;
}

/* Draws the end of a tunnel */
void drawMouthEnd(SECTION *sections, int number, GROUNDTEXTURE *textures)
{
    int i, face[22];
    SCALE scale;
    SECTION *section = &sections[number];

    for (i = 0; i < section->sideCount; i++)
        worldToView(100 + i, &section->outer[i]);
    scale.scale = 14;
    color(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = section->sideCount;
    for (i = 0; i < section->sideCount; i++)
        face[6 + i] = 100 + i;
    flatFace(face);
}

void drawMouthSection(SECTION *sections, int section, GROUNDTEXTURE *textures)
{
    SECTION *a, *drawn;

    if (section < 0 || section > 127)
        error("Bad tunnel draw");
    if (sections[section].obstacle != 2)
        drawSectionWalls(&sections[section], section, textures);
    if (section > 0) {
        if (sections[section].sideCount == sections[section - 1].sideCount && sections[section].startAngle1 != sections[section - 1].endAngle1 && sections[section].sideCount == 4 && sections[section - 1].sideCount == 4)
            drawRim(sections, section);
    }
    drawn = &sections[section];
    if (drawn->obstacle) {
        setTex(&textures[drawn->obstacleTexture]);
        drawObstruction(drawn);
    }
}

/* The mouth of a tunnel in the ground */
void drawTunnelMouth(VEC *mouth, SECTION *sections, GROUNDTEXTURE *textures)
{
    CAMERA camera;
    SCALE scale;
    VEC normal;
    int i, depth, heading, pitch;
    float length;

    normal = groundNormal(mouth->z, mouth->x);
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
    length = sqrt((float)normal.x * (float)normal.x + (float)normal.z * (float)normal.z);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    pitch = -atan2(normal.y, length) / PI * 32768.0;
    depth = 0x400000;
    for (i = 4; i >= 0; i--, depth -= 0x100000) {
        exactTexture = i == 0;
        camera.at.x = mouth->x + fixMul(normal.x, depth);
        camera.at.y = mouth->y + fixMul(normal.y, depth);
        camera.at.z = mouth->z + fixMul(normal.z, depth);
        setPlace(&camera);
        scale.scale = 256;
        resize(&scale);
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
int findTunnelTexture(int texture)
{
    int i, found;

    if (texture < 0 || texture >= tunnelTextureCount)
        error("Bad texture index");
    found = -1;
    for (i = 0; i < mouthTextureCount; i++)
        if (!strcmp(mouthTextures[i].name, tunnelTextureList[texture].name)) {
            found = i;
            break;
        }
    if (found == -1) {
        found = mouthTextureCount;
        strcpy(mouthTextures[found].name, tunnelTextureList[texture].name);
        mouthTextures[found].changed = 0;
        setTex(&mouthTextures[found]);
        mouthTextureCount++;
        if (mouthTextureCount > 128)
            error("tltc too big!");
    }
    return found;
}

void swapNumbers(int *a, int *b)
{
    int old = *a;

    *a = *b;
    *b = old;
}

/* The list of tunnels of a mission, and how the first and last five sections of each look from outside */
void loadTunnelList(char *name)
{
    FILE *f;
    int i, j, k;
    LEVEL level;

    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open tunnel list");
    fscanf(f, "%d\n", &tunnelCount);
    if (tunnelCount > 10)
        error("Too many tunnels!");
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
        GROUNDTEXTURE texture;

        texture.changed = 0;
        strcpy(texture.name, tunnelFiles[i].startTexture);
        setTex(&texture);
        texture.changed = 0;
        strcpy(texture.name, tunnelFiles[i].finishTexture);
        setTex(&texture);
    }
    mouthTextureCount = 0;
    for (i = 0; i < tunnelCount; i++) {
        readTunnel(tunnelFiles[i].sectionFile, tunnelFiles[i].textureFile, 0);
        for (j = 0; j < 5; j++) {
            tunnelFiles[i].start[j] = tunnelSections[j];
            tunnelFiles[i].finish[j] = tunnelSections[tunnelLength - j - 1];
            /* the end is seen from the other side */
            swapNumbers(&tunnelFiles[i].finish[j].x, &tunnelFiles[i].finish[j].x2y2[0]);
            swapNumbers(&tunnelFiles[i].finish[j].y, &tunnelFiles[i].finish[j].x2y2[1]);
            swapNumbers(&tunnelFiles[i].finish[j].radiusX1, &tunnelFiles[i].finish[j].radius2[0]);
            swapNumbers(&tunnelFiles[i].finish[j].radiusY1, &tunnelFiles[i].finish[j].radius2[1]);
            computeTunnelSectionPoints(&tunnelFiles[i].finish[j]);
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
        error("Unable to open tunnel list");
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

void drawMouthBarrier(VEC *mouth, SECTION *section)
{
    int heading, pitch;
    VEC normal;
    CAMERA camera;
    float length;
    SCALE scale;

    normal = groundNormal(mouth->z, mouth->x);
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
    length = sqrt((float)normal.x * (float)normal.x + (float)normal.z * (float)normal.z);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    pitch = -atan2(normal.y, length) / PI * 32768.0;
    camera.at.x = mouth->x;
    camera.at.y = mouth->y;
    camera.at.z = mouth->z;
    setPlace(&camera);
    scale.scale = 256;
    resize(&scale);
    pushTurnedMatrix(pitch, 0, heading, 0, 0, 0);
    barrierSection = *section;
    barrierSection.phase = (gameTime & 0x7fff) - frameTime;
    drawElectricField(&barrierSection);
    popMatrix();
}

/* Draws the tunnels' mouths near a place on the map */
void addTunnel(int x, int z)
{
    int oldViewC, oldViewA;
    VEC square;
    int oldViewB, i;
    VEC at;
    signed char dx, dz;
    int oldAmbientLight;

    oldViewA = viewA;
    oldViewB = viewB;
    oldViewC = viewC;
    oldAmbientLight = getAmbientLight();
    tunnelSquareCount = 0;
    if (goals[currentGoal].kind == GOAL_BOSS)
        return;
    for (i = 0; i < tunnelCount; i++) {
        if (tunnelFiles[i].hasStart) {
            at.x = tunnelFiles[i].from.x;
            at.z = tunnelFiles[i].from.z;
            square = getGridSquare(at.x, at.z);
            dx = square.x - x;
            dx = abs(dx);
            dz = square.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                tunnelSquares[tunnelSquareCount] = square;
                tunnelTextures[tunnelSquareCount].changed = 0;
                strcpy(tunnelTextures[tunnelSquareCount].name, tunnelFiles[i].startTexture);
                tunnelSquareCount++;
                if (tunnelSquareCount >= 10)
                    error("Too many tunnels!");
                at.y = groundHeight(at.z, at.x);
                drawTunnelMouth(&at, tunnelFiles[i].start, mouthTextures);
            }
        }
        if (tunnelFiles[i].hasFinish) {
            at.x = tunnelFiles[i].to.x;
            at.z = tunnelFiles[i].to.z;
            square = getGridSquare(at.x, at.z);
            dx = square.x - x;
            dx = abs(dx);
            dz = square.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                tunnelSquares[tunnelSquareCount] = square;
                tunnelTextures[tunnelSquareCount].changed = 0;
                strcpy(tunnelTextures[tunnelSquareCount].name, tunnelFiles[i].finishTexture);
                tunnelSquareCount++;
                if (tunnelSquareCount >= 10)
                    error("Too many tunnels!");
                at.y = groundHeight(at.z, at.x);
                drawTunnelMouth(&at, tunnelFiles[i].finish, mouthTextures);
                at.x = tunnelFiles[i].to.x;
                at.z = tunnelFiles[i].to.z;
                at.y = groundHeight(at.z, at.x);
                drawMouthBarrier(&at, tunnelFiles[i].finish);
            }
        }
    }
    viewA = oldViewA;
    viewB = oldViewB;
    viewC = oldViewC;
    setAmbientLight(oldAmbientLight);
}
