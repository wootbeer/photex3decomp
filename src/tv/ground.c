#include "game.h"
unsigned char *groundHeights;
/* declared by address */
extern int objectCount, cornersToClip, clippedCornerCount, rightCorners, topCorners, leftCorners, ceilingFlag, netFlag,
    skyHeight, textureV, textureU, squareDistance, smallTexture;
void loadCityTextures();
int setTex();
void drawObject();
void sortObjects();
int squareNumber(int x);

void rightClipEdge();
void leftClipEdge();
unsigned char groundColors[256];
void topClipEdge();
void botClipEdge();
void clampCorners();

typedef struct { unsigned short selector, segment; } DOSBLOCK;
DOSBLOCK allocDosMemory(int size);
typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
      /* the second: the ground at the tunnels, which are at tunnelSquares */
extern VERTEX vertices[];

extern VERTEX clippedFace[], faceToClip[];

typedef struct { VEC at; int turnModelAndDraw[9], box[6]; } OBJECT;
extern OBJECT objects[];
extern unsigned char *texturePage;

/* what the functions that draw a polygon take */
typedef struct { int command, count; VEC normal; int distance, corner[4]; } FACE;
extern int briefing, levelKind;
#include "level.h"
extern LEVEL currentLevel;
VEC unitVectorFloat(VEC *);
void addTunnel();
int setPlace();
void setAmbientLight();
int resize();
int persp();
int drawFogFace();
int drawFlatFogFace();
GROUNDTEXTURE groundTextureTable[256];
VEC tunnelSquares[10];
GROUNDTEXTURE tunnelTextures[10];
int tunnelSquareCount;
unsigned char *groundTextures;
DOSBLOCK groundTextureMemory;
int drawLitFaceAny();
int drawPerspectiveFaceAny();
int drawFogMaskedFace();
int drawMaskedPerspectiveFace();
int allShotLight();
void worldToView();
void drawGroundWithCeiling(void);

int atTunnel = 0;
void initGround(), killGround(), lowerGround(), loadGround(), saveGround(), setSquareDetail(), setSquareTexture(),
    drawGroundTile(), placeObjects(), placeObjectsAbove();
void drawSquareObjects(), drawGroundAndObjects();
struct { int x, z; } objectSquares[256];
DOSBLOCK groundHeightMemory;
int groundTextureCount, squarePerspective;
void drawGround(), drawFloorSquare(), drawCeilingSquare(), drawFloorAndObjects(), drawCeilingAndObjects();
int groundHeight(), ceilingHeight();
VEC groundNormal(), getGridSquare();

/* The lists of textures and lights of the ground: under 1 MB if there is room */
void initGround(void)
{
    groundTextureMemory = allocDosMemory(65536);
    if (!groundTextureMemory.segment) {
        groundTextures = malloc(65536);
        if (!groundTextures)
            error("GL:Out of mem!");
    } else
        groundTextures = (unsigned char *)(groundTextureMemory.segment << 4);
    groundHeightMemory = allocDosMemory(65536);
    if (!groundHeightMemory.segment) {
        groundHeights = malloc(65536);
        if (!groundHeights)
            error("GA:Out of mem!");
    } else
        groundHeights = (unsigned char *)(groundHeightMemory.segment << 4);
}

/* The game ends: nothing to do */
void killGround(void)
{
}

void loadCityTextures(void)
{
    int i, j;

    groundTextureCount = 6;
    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++)
            {
                int n = rand() * groundTextureCount / 32768;
                groundTextures[j * 256 + i] = n;
            }
    for (i = 0; i < groundTextureCount; i++)
        sprintf(groundTextureTable[i].name, "city%d.raw", i + 1);
}

void lowerGround(void)
{
    int i;
    unsigned height;

    for (i = 0; i < 65536; i++) {
        height = groundHeights[i];
        height = (int)height * 7 / 8;
        groundHeights[i] = height;
    }
}

/* The ground: its textures' names, then the height and the texture of each of 256 x 256 squares */
void loadGround(char *heights, char *squares, char *name)
{
    int i, n, pageX, pageY, j;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        error("Bad ground filename!");
    fscanf(f, "%d\n", &groundTextureCount);
    for (i = 0; i < groundTextureCount; i++) {
        fscanf(f, "%s\n", groundTextureTable[i].name);
        groundTextureTable[i].changed = 0;
        for (j = 0; j < strlen(groundTextureTable[i].name); j++)
            groundTextureTable[i].name[j] = toupper((unsigned char)groundTextureTable[i].name[j]);
    }
    fclose(f);
    f = openFile("data", heights, "rb");
    if (!f)
        error("Cannot open ground alt file!");
    fread(groundHeights, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "rb");
    if (!f)
        error("Cannot open ground clr file!");
    fread(groundTextures, 65536, 1, f);
    fclose(f);
    for (i = 0; i < groundTextureCount; i++) {
        setTex(&groundTextureTable[i]);
        pageY = textureV / 65536;
        pageX = textureU / 65536;
        groundColors[i] = texturePage[(pageY << 8) + pageX];
    }
    skyHeight = 0x7f8000;
    ceilingFlag = 0;
    if (netFlag)
        for (j = 0; j < 65536; j++) {
            n = groundHeights[j];
            n = n * 7 / 8;
            groundHeights[j] = n;
        }
}

/* The names of the textures, the heights and the textures of the squares */
void saveGround(char *heights, char *squares, char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        error("Bad ground filename!");
    fprintf(f, "%d\n", groundTextureCount);
    for (i = 0; i < groundTextureCount; i++) {
        fprintf(f, "%s\n", groundTextureTable[i].name);
        groundTextureTable[i].changed = 0;
    }
    fclose(f);
    f = openFile("data", heights, "wb");
    if (!f)
        error("Cannot open ground alt file!");
    fwrite(groundHeights, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "wb");
    if (!f)
        error("Cannot open ground clr file!");
    fwrite(groundTextures, 65536, 1, f);
    fclose(f);
}

void setSquareDetail(int x, int z, int a, int b, int c, int d, int e, int f)
{
    int sumZ, n, sumX;

    c += a;
    d += b;
    e += a;
    f += b;
    sumX = abs(a + c + e);
    sumZ = abs(b + d + f);
    if (sumX > sumZ)
        n = sumZ / 2 + sumX;
    else
        n = sumX / 2 + sumZ;
    n -= 5;
    if (n < 0)
        n = 0;
    squareDistance = n;
    if (n > 15)
        squareDistance = 15;
    if (abs(x) < 2 && abs(z) < 2)
        squareDistance = 0;
    if (squareDistance)
        squarePerspective = perspectiveFlag;
    else
        squarePerspective = 1;
}

/* The corners of a tile's texture */
void setSquareTexture(int x, int z)
{
    if (!smallTexture) {
        vertices[0].texture[0] = 0x4000;
        vertices[0].texture[1] = 0x4000;
        vertices[1].texture[0] = 0x4000;
        vertices[1].texture[1] = 0xffc000;
        vertices[2].texture[0] = 0xffc000;
        vertices[2].texture[1] = 0xffc000;
        vertices[3].texture[0] = 0xffc000;
        vertices[3].texture[1] = 0x4000;
    } else {
        vertices[0].texture[0] = 0x20000;
        vertices[0].texture[1] = 0x20000;
        vertices[1].texture[0] = 0x20000;
        vertices[1].texture[1] = 0xfe0000;
        vertices[2].texture[0] = 0xfe0000;
        vertices[2].texture[1] = 0xfe0000;
        vertices[3].texture[0] = 0xfe0000;
        vertices[3].texture[1] = 0x20000;
    }
}

/* A square of the ground: two triangles, whose common side goes the other way in every second one */
void drawGroundTile(int x, int z, int cameraX, int cameraZ)
{
    FACE face;
    int heightD;
    VEC corner;
    int heightB, heightA, scale[2], dx, i, at[4], heightC, dz;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    resize(scale);
    x &= 255;
    z &= 255;
    heightA = groundHeights[(z << 8) + x];
    heightB = groundHeights[(z << 8) + (x + 1 & 255)];
    heightC = groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    heightD = groundHeights[((z + 1 & 255) << 8) + x];
    corner.x = 0;
    corner.y = (heightA << 15) / 4;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0x40000;
    corner.y = (heightB << 15) / 4;
    corner.z = 0;
    worldToView(1, &corner);
    corner.x = 0x40000;
    corner.y = (heightC << 15) / 4;
    corner.z = 0x40000;
    worldToView(2, &corner);
    corner.x = 0;
    corner.y = (heightD << 15) / 4;
    corner.z = 0x40000;
    worldToView(3, &corner);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = groundTextures[(z << 8) + x];
    setTex(&groundTextureTable[i]);
    setSquareTexture(x, z);
    atTunnel = 0;
    for (i = 0; i < tunnelSquareCount; i++)
        if (x == tunnelSquares[i].x && z == tunnelSquares[i].z) {
            atTunnel = 1;
            setTex(&tunnelTextures[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        face.count = 3;
        face.normal.x = (heightA - heightB) << 5;
        face.normal.y = 0x400;
        face.normal.z = (heightB - heightC) << 5;
        face.distance = heightA << 23;
        face.corner[0] = 0;
        face.corner[1] = 1;
        face.corner[2] = 2;
        setSquareDetail(dx, dz, dx, dz, 1, 0, 1, 1);
        if (!briefing) {
            if (atTunnel)
                drawFogMaskedFace(&face);
            else if (squarePerspective)
                drawFogFace(&face);
            else
                drawFlatFogFace(&face);
        } else
            persp(&face);
        face.count = 3;
        face.normal.x = (heightD - heightC) << 5;
        face.normal.y = 0x400;
        face.normal.z = (heightA - heightD) << 5;
        face.distance = heightA << 23;
        face.corner[0] = 0;
        face.corner[1] = 2;
        face.corner[2] = 3;
        setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
        if (!briefing) {
            if (atTunnel)
                drawFogMaskedFace(&face);
            else if (squarePerspective)
                drawFogFace(&face);
            else
                drawFlatFogFace(&face);
        } else
            persp(&face);
    } else {
        face.count = 3;
        face.normal.x = (heightA - heightB) << 5;
        face.normal.y = 0x400;
        face.normal.z = (heightA - heightD) << 5;
        face.distance = heightA << 23;
        face.corner[0] = 0;
        face.corner[1] = 1;
        face.corner[2] = 3;
        setSquareDetail(dx, dz, dx, dz, 1, 0, 0, 1);
        if (!briefing) {
            if (atTunnel)
                drawFogMaskedFace(&face);
            else if (squarePerspective)
                drawFogFace(&face);
            else
                drawFlatFogFace(&face);
        } else
            persp(&face);
        face.count = 3;
        face.normal.x = (heightD - heightC) << 5;
        face.normal.y = 0x400;
        face.normal.z = (heightB - heightC) << 5;
        face.distance = (heightB + heightD - heightC) << 23;
        face.corner[0] = 1;
        face.corner[1] = 2;
        face.corner[2] = 3;
        setSquareDetail(dx, dz, dx + 1, dz, 0, 1, -1, 1);
        if (!briefing) {
            if (atTunnel)
                drawFogMaskedFace(&face);
            else if (squarePerspective)
                drawFogFace(&face);
            else
                drawFlatFogFace(&face);
        } else
            persp(&face);
    }
}

/* The square of the ground to draw each object with */
void placeObjects(int x, int z)
{
    int i, x0, az, z0, x1, z1, ax;
    OBJECT *object;
    signed char dx0, dx1;
    int bx;
    signed char dz0, dz1;
    int bz;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        object = &objects[i];
        x0 = squareNumber(object->at.x + object->box[0]);
        z0 = squareNumber(object->at.z + object->box[2]);
        x1 = squareNumber(object->at.x + object->box[3]);
        z1 = squareNumber(object->at.z + object->box[5]);
        dx0 = x0 - x;
        dx1 = x1 - x;
        if (dx0 < 0 && dx1 > 0)
            objectSquares[i].x = x;
        else {
            ax = abs(dx0);
            bx = abs(dx1);
            if (object->at.y + object->box[1] < eyeY) {
                if (ax < bx)
                    objectSquares[i].x = x0;
                else
                    objectSquares[i].x = x1;
            } else if (ax > bx)
                objectSquares[i].x = x0;
            else
                objectSquares[i].x = x1;
        }
        dz0 = z0 - z;
        dz1 = z1 - z;
        if (dz0 < 0 && dz1 > 0)
            objectSquares[i].z = z;
        else {
            az = abs(dz0);
            bz = abs(dz1);
            if (object->at.y + object->box[1] < eyeY) {
                if (az < bz)
                    objectSquares[i].z = z0;
                else
                    objectSquares[i].z = z1;
            } else if (az > bz)
                objectSquares[i].z = z0;
            else
                objectSquares[i].z = z1;
        }
    }
}

/* The same for the ceiling */
void placeObjectsAbove(int x, int z)
{
    int i, x0, z0, x1, z1, lowAway, highAway;
    signed char d0, highOff;
    OBJECT *object;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        object = &objects[i];
        x0 = squareNumber(object->at.x + object->box[0]);
        z0 = squareNumber(object->box[2] + object->at.z);
        x1 = squareNumber(object->at.x + object->box[3]);
        z1 = squareNumber(object->box[5] + object->at.z);
        d0 = x0 - x;
        highOff = x1 - x;
        if (d0 < 0 && highOff > 0)
            objectSquares[i].x = x;
        else {
            lowAway = abs(d0);
            highAway = abs(highOff);
            if (object->at.y + object->box[4] > eyeY) {
                if (lowAway < highAway)
                    objectSquares[i].x = x0;
                else
                    objectSquares[i].x = x1;
            } else if (lowAway > highAway)
                objectSquares[i].x = x0;
            else
                objectSquares[i].x = x1;
        }
        d0 = z0 - z;
        highOff = z1 - z;
        if (d0 < 0 && highOff > 0)
            objectSquares[i].z = z;
        else {
            lowAway = abs(z0 - z);
            highAway = abs(z1 - z);
            if (object->at.y + object->box[4] > eyeY) {
                if (lowAway < highAway)
                    objectSquares[i].z = z0;
                else
                    objectSquares[i].z = z1;
            } else if (lowAway > highAway)
                objectSquares[i].z = z0;
            else
                objectSquares[i].z = z1;
        }
    }
}

void drawSquareObjects(int x, int z)
{
    int i;

    x &= 255;
    z &= 255;
    for (i = 0; i < objectCount; i++)
        if (x == objectSquares[i].x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

void drawGroundAndObjects(int x, int z, int cameraX, int cameraZ)
{
    drawGroundTile(x, z, cameraX, cameraZ);
    drawSquareObjects(x, z, cameraX, cameraZ);
}

/* The ground around the camera, from far to near: the squares at a distance of five, then four ... */
void drawGround(void)
{
    int ring, n, z, x;

    if (ceilingFlag)
        drawGroundWithCeiling();
    else {
        x = squareNumber(eyeX);
        z = squareNumber(eyeZ);
        if (levelKind != 1)
            addTunnel(x, z);
        placeObjects(x, z);
        for (n = 5; n > 0; n--) {
            drawGroundAndObjects(x + n, z + n, x, z);
            drawGroundAndObjects(x - n, z + n, x, z);
            drawGroundAndObjects(x - n, z - n, x, z);
            drawGroundAndObjects(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawGroundAndObjects(x - ring, z + n, x, z);
                drawGroundAndObjects(x + ring, z + n, x, z);
                drawGroundAndObjects(x - ring, z - n, x, z);
                drawGroundAndObjects(x + ring, z - n, x, z);
                drawGroundAndObjects(x - n, z + ring, x, z);
                drawGroundAndObjects(x + n, z + ring, x, z);
                drawGroundAndObjects(x - n, z - ring, x, z);
                drawGroundAndObjects(x + n, z - ring, x, z);
            }
            drawGroundAndObjects(x, z + n, x, z);
            drawGroundAndObjects(x, z - n, x, z);
            drawGroundAndObjects(x - n, z, x, z);
            drawGroundAndObjects(x + n, z, x, z);
        }
        drawGroundAndObjects(x, z, x, z);
    }
}

/* How high the ground is */
int groundHeight(unsigned z, unsigned x)
{
    int heightC, slopeZ, slopeX, fractionX, oddZ, fromRight, heightB, fractionZ, height, heightA, oddX, heightD;
    unsigned x0, z0;

    fractionX = (x & 0xfffff) >> 4;
    fractionZ = (z & 0xfffff) >> 4;
    x0 = x >> 20 & 255;
    z0 = z >> 20 & 255;
    oddX = x0 & 1;
    oddZ = z0 & 1;
    if (oddX == oddZ) {
        if (fractionX > fractionZ) {
            heightA = groundHeights[(z0 << 8) + x0] << 15;
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
            slopeX = heightB - heightA;
            slopeZ = heightC - heightB;
            height = heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        } else {
            heightA = groundHeights[(z0 << 8) + x0] << 15;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
            slopeX = heightC - heightD;
            slopeZ = heightD - heightA;
            height = heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
    } else {
        fromRight = 65536 - fractionX;
        if (fromRight > fractionZ) {
            heightA = groundHeights[(z0 << 8) + x0] << 15;
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
            slopeX = heightA - heightB;
            slopeZ = heightD - heightA;
            height = heightB + fixMul(slopeX, fromRight) + fixMul(slopeZ, fractionZ);
        } else {
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
            slopeX = heightD - heightC;
            slopeZ = heightC - heightB;
            height = heightB + fixMul(slopeX, fromRight) + fixMul(slopeZ, fractionZ);
        }
    }
    return height;
}

int ceilingHeight(int z, int x)
{
    return 0xff0000 - groundHeight(z, x);
}

/* The same seen from above the clouds or below them: squares of height 255 have nothing to draw */
void drawFloorSquare(int x, int z, int cameraX, int cameraZ)
{
    int scale[2];
    FACE face;
    int at[4];
    VEC corner;
    int i, dz, heightA, tile, heightB, heightC, heightD, dx;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    resize(scale);
    x &= 255;
    z &= 255;
    heightA = groundHeights[(z << 8) + x];
    heightB = groundHeights[(z << 8) + (x + 1 & 255)];
    heightC = groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    heightD = groundHeights[((z + 1 & 255) << 8) + x];
    if (heightA == 255 && heightB == 255 && heightC == 255 && heightD == 255)
        return;
    corner.x = 0;
    corner.y = (heightA << 15) / 4;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0x40000;
    corner.y = (heightB << 15) / 4;
    corner.z = 0;
    worldToView(1, &corner);
    corner.x = 0x40000;
    corner.y = (heightC << 15) / 4;
    corner.z = 0x40000;
    worldToView(2, &corner);
    corner.x = 0;
    corner.y = (heightD << 15) / 4;
    corner.z = 0x40000;
    worldToView(3, &corner);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = groundTextures[(z << 8) + x];
    setTex(&groundTextureTable[i]);
    setSquareTexture(x, z);
    atTunnel = 0;
    for (i = 0; i < tunnelSquareCount; i++)
        if (x == tunnelSquares[i].x && z == tunnelSquares[i].z) {
            atTunnel = 1;
            setTex(&tunnelTextures[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        if (heightA != 255 || heightB != 255 || heightC != 255) {
            face.count = 3;
            face.normal.x = (heightA - heightB) << 5;
            face.normal.y = 0x400;
            face.normal.z = (heightB - heightC) << 5;
            face.distance = heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 2;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (atTunnel)
                    drawMaskedPerspectiveFace(&face);
                else if (!squarePerspective)
                    drawLitFaceAny(&face);
                else
                    drawPerspectiveFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
        if (heightA != 255 || heightC != 255 || heightD != 255) {
            face.count = 3;
            face.normal.x = (heightD - heightC) << 5;
            face.normal.y = 0x400;
            face.normal.z = (heightA - heightD) << 5;
            face.distance = heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 2;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (atTunnel)
                    drawMaskedPerspectiveFace(&face);
                else if (!squarePerspective)
                    drawLitFaceAny(&face);
                else
                    drawPerspectiveFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
    } else {
        if (heightA != 255 || heightB != 255 || heightD != 255) {
            face.count = 3;
            face.normal.x = (heightA - heightB) << 5;
            face.normal.y = 0x400;
            face.normal.z = (heightA - heightD) << 5;
            face.distance = heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (atTunnel)
                    drawMaskedPerspectiveFace(&face);
                else if (!squarePerspective)
                    drawLitFaceAny(&face);
                else
                    drawPerspectiveFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
        if (heightB != 255 || heightC != 255 || heightD != 255) {
            face.count = 3;
            face.normal.x = (heightD - heightC) << 5;
            face.normal.y = 0x400;
            face.normal.z = (heightB - heightC) << 5;
            face.distance = (heightB + heightD - heightC) << 23;
            face.corner[0] = 1;
            face.corner[1] = 2;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (atTunnel)
                    drawMaskedPerspectiveFace(&face);
                else if (squarePerspective)
                    drawPerspectiveFaceAny(&face);
                else
                    drawLitFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
    }
}

/* A square of the ceiling: the ground upside down */
void drawCeilingSquare(int x, int z, int cameraX, int cameraZ)
{
    int n, at[4], oddZ, heightA, heightB, dz;
    VEC corner;
    int i;
    FACE face;
    int scale[2], heightD, oddX, heightC, dx;

    at[1] = x << 20;
    at[2] = 0x7f8000;
    at[3] = z << 20;
    setPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    x &= 255;
    z &= 255;
    scale[1] = 0x4000;
    resize(scale);
    heightA = groundHeights[(z << 8) + x];
    heightB = groundHeights[(z << 8) + (x + 1 & 255)];
    heightC = groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    heightD = groundHeights[((z + 1 & 255) << 8) + x];
    heightA = 255 - heightA;
    heightB = 255 - heightB;
    heightC = 255 - heightC;
    heightD = 255 - heightD;
    if (!(heightA | heightB | heightC | heightD))
        return;
    corner.x = 0;
    corner.y = (heightA << 15) / 4;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = 0x40000;
    corner.y = (heightB << 15) / 4;
    corner.z = 0;
    worldToView(1, &corner);
    corner.x = 0x40000;
    corner.y = (heightC << 15) / 4;
    corner.z = 0x40000;
    worldToView(2, &corner);
    corner.x = 0;
    corner.y = (heightD << 15) / 4;
    corner.z = 0x40000;
    worldToView(3, &corner);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    n = z << 8;
    n += x;
    i = groundTextures[n + 10];
    setTex(&groundTextureTable[i]);
    setSquareTexture(x, z);
    oddX = x & 1;
    oddZ = z & 1;
    if (oddX == oddZ) {
        if (heightA | heightB | heightC) {
            face.count = 3;
            face.normal.x = -(heightA - heightB) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(heightB - heightC) << 5;
            face.distance = -heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 2;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing && !squarePerspective)
                drawLitFaceAny(&face);
            else
                drawPerspectiveFaceAny(&face);
        }
        if (heightA | heightC | heightD) {
            face.count = 3;
            face.normal.x = -(heightD - heightC) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(heightA - heightD) << 5;
            face.distance = -heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 2;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing && !squarePerspective)
                drawLitFaceAny(&face);
            else
                drawPerspectiveFaceAny(&face);
        }
    } else {
        if (heightA | heightB | heightD) {
            face.count = 3;
            face.normal.x = -(heightA - heightB) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(heightA - heightD) << 5;
            face.distance = -heightA << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing && !squarePerspective)
                drawLitFaceAny(&face);
            else
                drawPerspectiveFaceAny(&face);
        }
        if (heightB | heightC | heightD) {
            face.count = 3;
            face.normal.x = -(heightD - heightC) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(heightB - heightC) << 5;
            face.distance = -(heightD + heightB - heightC) << 23;
            face.corner[0] = 1;
            face.corner[1] = 2;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (squarePerspective)
                    drawPerspectiveFaceAny(&face);
                else
                    drawLitFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
    }
}

void drawFloorAndObjects(int x, int z, int cameraX, int cameraZ)
{
    drawFloorSquare(x, z, cameraX, cameraZ);
    drawSquareObjects(x, z, cameraX, cameraZ);
}

void drawCeilingAndObjects(int x, int z, int cameraX, int cameraZ)
{
    drawCeilingSquare(x, z, cameraX, cameraZ);
    drawSquareObjects(x, z, cameraX, cameraZ);
}

/* The same for a level with a ceiling: the one of the two that is farther from the camera first */
void drawGroundWithCeiling(void)
{
    int n, x, z, ring;

    n = allShotLight();
    n += currentLevel.bossAmbientLight;
    if (n > 65535)
        n = 65535;
    setAmbientLight(n);
    viewA = currentLevel.bossLightVector.x;
    viewB = currentLevel.bossLightVector.y;
    viewC = currentLevel.bossLightVector.z;
    x = squareNumber(eyeX);
    z = squareNumber(eyeZ);
    for (n = -7; n <= 7; n++) {
        if (groundHeights[((z + n & 255) << 8) + (x - 7 & 255)] != 255) {
            clearFrame();
            break;
        }
        if (groundHeights[((z + n & 255) << 8) + (x + 7 & 255)] != 255) {
            clearFrame();
            break;
        }
        if (groundHeights[((z - 7 & 255) << 8) + (x + n & 255)] != 255) {
            clearFrame();
            break;
        }
        if (groundHeights[((z + 7 & 255) << 8) + (x + n & 255)] != 255) {
            clearFrame();
            break;
        }
    }
    if (eyeY < 0x7f8000) {
        placeObjects(x, z);
        for (n = 7; n > 0; n--) {
            drawCeilingSquare(x + n, z + n, x, z);
            drawCeilingSquare(x - n, z + n, x, z);
            drawCeilingSquare(x - n, z - n, x, z);
            drawCeilingSquare(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawCeilingSquare(x - ring, z + n, x, z);
                drawCeilingSquare(x + ring, z + n, x, z);
                drawCeilingSquare(x - ring, z - n, x, z);
                drawCeilingSquare(x + ring, z - n, x, z);
                drawCeilingSquare(x - n, z + ring, x, z);
                drawCeilingSquare(x + n, z + ring, x, z);
                drawCeilingSquare(x - n, z - ring, x, z);
                drawCeilingSquare(x + n, z - ring, x, z);
            }
            drawCeilingSquare(x, z + n, x, z);
            drawCeilingSquare(x, z - n, x, z);
            drawCeilingSquare(x - n, z, x, z);
            drawCeilingSquare(x + n, z, x, z);
        }
        drawCeilingSquare(x, z, x, z);
        if (levelKind != 1)
            addTunnel(x, z);
        for (n = 7; n > 0; n--) {
            drawFloorAndObjects(x + n, z + n, x, z);
            drawFloorAndObjects(x - n, z + n, x, z);
            drawFloorAndObjects(x - n, z - n, x, z);
            drawFloorAndObjects(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawFloorAndObjects(x - ring, z + n, x, z);
                drawFloorAndObjects(x + ring, z + n, x, z);
                drawFloorAndObjects(x - ring, z - n, x, z);
                drawFloorAndObjects(x + ring, z - n, x, z);
                drawFloorAndObjects(x - n, z + ring, x, z);
                drawFloorAndObjects(x + n, z + ring, x, z);
                drawFloorAndObjects(x - n, z - ring, x, z);
                drawFloorAndObjects(x + n, z - ring, x, z);
            }
            drawFloorAndObjects(x, z + n, x, z);
            drawFloorAndObjects(x, z - n, x, z);
            drawFloorAndObjects(x - n, z, x, z);
            drawFloorAndObjects(x + n, z, x, z);
        }
        drawFloorAndObjects(x, z, x, z);
    } else {
        if (levelKind != 1)
            addTunnel(x, z);
        placeObjectsAbove(x, z);
        for (n = 7; n > 0; n--) {
            drawFloorSquare(x + n, z + n, x, z);
            drawFloorSquare(x - n, z + n, x, z);
            drawFloorSquare(x - n, z - n, x, z);
            drawFloorSquare(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawFloorSquare(x - ring, z + n, x, z);
                drawFloorSquare(x + ring, z + n, x, z);
                drawFloorSquare(x - ring, z - n, x, z);
                drawFloorSquare(x + ring, z - n, x, z);
                drawFloorSquare(x - n, z + ring, x, z);
                drawFloorSquare(x + n, z + ring, x, z);
                drawFloorSquare(x - n, z - ring, x, z);
                drawFloorSquare(x + n, z - ring, x, z);
            }
            drawFloorSquare(x, z + n, x, z);
            drawFloorSquare(x, z - n, x, z);
            drawFloorSquare(x - n, z, x, z);
            drawFloorSquare(x + n, z, x, z);
        }
        drawFloorSquare(x, z, x, z);
        for (n = 7; n > 0; n--) {
            drawCeilingAndObjects(x + n, z + n, x, z);
            drawCeilingAndObjects(x - n, z + n, x, z);
            drawCeilingAndObjects(x - n, z - n, x, z);
            drawCeilingAndObjects(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawCeilingAndObjects(x - ring, z + n, x, z);
                drawCeilingAndObjects(x + ring, z + n, x, z);
                drawCeilingAndObjects(x - ring, z - n, x, z);
                drawCeilingAndObjects(x + ring, z - n, x, z);
                drawCeilingAndObjects(x - n, z + ring, x, z);
                drawCeilingAndObjects(x + n, z + ring, x, z);
                drawCeilingAndObjects(x - n, z - ring, x, z);
                drawCeilingAndObjects(x + n, z - ring, x, z);
            }
            drawCeilingAndObjects(x, z + n, x, z);
            drawCeilingAndObjects(x, z - n, x, z);
            drawCeilingAndObjects(x - n, z, x, z);
            drawCeilingAndObjects(x + n, z, x, z);
        }
        drawCeilingAndObjects(x, z, x, z);
    }
}

/* Which way the ground looks */
VEC groundNormal(unsigned z, unsigned x)
{
    int heightB;
    VEC normal;
    int fractionZ, x0, heightC, heightA, fractionX, heightD, z0;

    fractionX = (x & 0xfffff) >> 4;
    fractionZ = (z & 0xfffff) >> 4;
    x0 = x >> 20 & 255;
    z0 = z >> 20 & 255;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = groundHeights[(z0 << 8) + x0] << 7;
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            normal.x = heightA - heightB;
            normal.y = 0x1000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightA = groundHeights[(z0 << 8) + x0] << 7;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            normal.x = heightD - heightC;
            normal.y = 0x1000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    } else {
        if (65536 - fractionX > fractionZ) {
            heightA = groundHeights[(z0 << 8) + x0] << 7;
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            normal.x = heightA - heightB;
            normal.y = 0x1000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightB = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            normal.x = heightD - heightC;
            normal.y = 0x1000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    }
}

VEC getGridSquare(int x, int z)
{
    VEC square;
    int y;

    square.x = (x & 0xfffffff) / 0x100000;
    square.z = (z & 0xfffffff) / 0x100000;
    y = square.z;
    y ^= square.z;
    square.y = y;
    return square;
}

int squareNumber(int x)
{
    int square;

    square = x & 0xfffffff;
    square /= 0x100000;
    return square;
}
