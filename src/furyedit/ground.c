/* As in Fury3, but the editor draws the outline of the squares */
#include "game.h"

struct { int x, z; } objectSquares[256];
extern VERTEX faceToClip[];
extern int cornersToClip, rightCorners, topCorners, leftCorners, netFlag;
int squarePerspective;

unsigned char *groundHeights;
unsigned char groundHeightSpace[65536], groundTextureSpace[65536];

GROUNDTEXTURE groundTextureTable[256], tunnelTextures[10];
int tunnelSquareCount, groundTextureCount;
VEC tunnelSquares[10];
unsigned char groundColors[256], *groundTextures;

int unusedGround1 = 0, unusedGround2 = 0;
/* the lowest n bits */
int unusedMasks[13] = { 0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095 };
int atTunnel = 0;

/* The lists of textures and lights of the ground: under 1 MB if there is room */
void initGround(void)
{
    groundTextures = groundTextureSpace;
    groundHeights = groundHeightSpace;
}

/* The game ends: nothing to do */
void killGround(void)
{
}

void loadCityTextures(void)
{
    int j, i;

    groundTextureCount = 6;
    for (i = 0; i < 256; i++)
        for (j = 0; j < 65536; j += 256)
            groundTextures[j + i] = rand() * groundTextureCount / 32768;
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
    int i, pageX, pageY, j;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        error("Bad ground filename!");
    fscanf(f, "%d\n", &groundTextureCount);
    for (i = 0; i < groundTextureCount; i++) {
        fscanf(f, "%s\n", groundTextureTable[i].name);
        groundTextureTable[i].changed = 0;
        for (j = 0; j < strlen(groundTextureTable[i].name); j++)
            groundTextureTable[i].name[j] = toupper(groundTextureTable[i].name[j]);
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
        lowerGround();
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
    int sumX, sumZ, n;

    c += a;
    e += a;
    d += b;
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

/* The edges of a square of the ground, bright where a path is marked */
void drawSquareOutline(int x, int z)
{
    int at[4], size[2], column, line, square, corner, row, across, under;
    VEC at2;
    int right;

    line = z & 255;
    row = line << 8;
    column = x & 255;
    square = row + column;
    penColor = routeMap[0][square];
    if (penColor)
        penColor = 31;
    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setPlace(at);
    size[1] = 0x4000;
    resize(size);
    corner = groundHeights[square];
    right = groundHeights[row + (column + 1 & 255)];
    across = groundHeights[((line + 1 & 255) << 8) + (column + 1 & 255)];
    under = groundHeights[((line + 1 & 255) << 8) + column];
    at2.x = 0;
    at2.y = corner * 32768 / 4;
    at2.z = 0;
    worldToView(0, &at2);
    at2.x = 0x40000;
    at2.y = right * 32768 / 4;
    at2.z = 0;
    worldToView(1, &at2);
    at2.x = 0x40000;
    at2.y = across * 32768 / 4;
    at2.z = 0x40000;
    worldToView(2, &at2);
    at2.x = 0;
    at2.y = under * 32768 / 4;
    at2.z = 0x40000;
    worldToView(3, &at2);
    drawLine3D(vertices[0], vertices[1]);
    drawLine3D(vertices[1], vertices[2]);
    drawLine3D(vertices[2], vertices[3]);
    drawLine3D(vertices[3], vertices[0]);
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
    VEC corner;
    int scale[2], at[4];
    int i, heightC, dz, heightA, heightB, heightD, dx;

    at[1] = x << 20;
    at[3] = z << 20;
    at[2] = 0;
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
        face.normalX = (heightA - heightB) << 5;
        face.normalY = 0x400;
        face.normalZ = (heightB - heightC) << 5;
        face.distance = heightA << 23;
        face.v[0] = 0;
        face.v[1] = 1;
        face.v[2] = 2;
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
        face.normalX = (heightD - heightC) << 5;
        face.normalY = 0x400;
        face.normalZ = (heightA - heightD) << 5;
        face.distance = heightA << 23;
        face.v[0] = 0;
        face.v[1] = 2;
        face.v[2] = 3;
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
        face.normalX = (heightA - heightB) << 5;
        face.normalY = 0x400;
        face.normalZ = (heightA - heightD) << 5;
        face.distance = heightA << 23;
        face.v[0] = 0;
        face.v[1] = 1;
        face.v[2] = 3;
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
        face.normalX = (heightD - heightC) << 5;
        face.normalY = 0x400;
        face.normalZ = (heightB - heightC) << 5;
        face.distance = (heightB + heightD - heightC) << 23;
        face.v[0] = 1;
        face.v[1] = 2;
        face.v[2] = 3;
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
    if (briefing)
        drawSquareOutline(x, z);
}

/* The square of the ground to draw each object with */
void placeObjects(int x, int z)
{
    signed char dz0, dz1;
    int bx, bz, ax, az;
    signed char dx0, dx1;
    int highX, lowZ, highZ;
    OBJECT *object;
    int i;

    sortObjects();
    for (i = 0; objectCount > i; i++) {
        int lowX;

        object = &objects[i];
        lowX = computeGridX(object->at.x + object->low.x);
        lowZ = computeGridZ(object->at.z + object->low.z);
        highX = computeGridX(object->at.x + object->high.x);
        highZ = computeGridZ(object->at.z + object->high.z);
        dx0 = lowX - x;
        dx1 = highX - x;
        if (dx0 < 0 && dx1 > 0)
            objectSquares[i].x = x;
        else {
            ax = abs(dx0);
            bx = abs(dx1);
            if (object->at.y + object->low.y < eyeY) {
                if (ax < bx)
                    objectSquares[i].x = lowX;
                else
                    objectSquares[i].x = highX;
            } else if (ax > bx)
                objectSquares[i].x = lowX;
            else
                objectSquares[i].x = highX;
        }
        dz0 = lowZ - z;
        dz1 = highZ - z;
        if (dz0 < 0 && dz1 > 0)
            objectSquares[i].z = z;
        else {
            az = abs(dz0);
            bz = abs(dz1);
            if (object->at.y + object->low.y < eyeY) {
                if (az < bz)
                    objectSquares[i].z = lowZ;
                else
                    objectSquares[i].z = highZ;
            } else if (az > bz)
                objectSquares[i].z = lowZ;
            else
                objectSquares[i].z = highZ;
        }
    }
}

/* The same for the ceiling */
void placeObjectsAbove(int x, int z)
{
    int i, lowX, lowZ, highX, highZ, lowAway, highAway;
    signed char d0, highOff;
    OBJECT *object;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        object = &objects[i];
        lowX = computeGridX(object->at.x + object->low.x);
        lowZ = computeGridZ(object->low.z + object->at.z);
        highX = computeGridX(object->at.x + object->high.x);
        highZ = computeGridZ(object->high.z + object->at.z);
        d0 = lowX - x;
        highOff = highX - x;
        if (d0 < 0 && highOff > 0)
            objectSquares[i].x = x;
        else {
            lowAway = abs(d0);
            highAway = abs(highOff);
            if (object->at.y + object->high.y > eyeY) {
                if (lowAway < highAway)
                    objectSquares[i].x = lowX;
                else
                    objectSquares[i].x = highX;
            } else if (lowAway > highAway)
                objectSquares[i].x = lowX;
            else
                objectSquares[i].x = highX;
        }
        d0 = lowZ - z;
        highOff = highZ - z;
        if (d0 < 0 && highOff > 0)
            objectSquares[i].z = z;
        else {
            lowAway = abs(lowZ - z);
            highAway = abs(highZ - z);
            if (object->at.y + object->high.y > eyeY) {
                if (lowAway < highAway)
                    objectSquares[i].z = lowZ;
                else
                    objectSquares[i].z = highZ;
            } else if (lowAway > highAway)
                objectSquares[i].z = lowZ;
            else
                objectSquares[i].z = highZ;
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
        x = computeGridX(eyeX);
        z = computeGridZ(eyeZ);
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
    int x0, z0, fractionX, fractionZ, heightC, heightB, heightD, slopeX, heightA, slopeZ, oddX, oddZ, fromRight, height;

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
    int heightA, scale[2], tile;
    FACE face;
    int i, heightB;
    VEC corner;
    int heightD, heightC, dx, dz, at[4];

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    x &= 255;
    z &= 255;
    scale[1] = 0x4000;
    resize(scale);
    tile = (z << 8) + x;
    heightA = groundHeights[tile];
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
    i = groundTextures[tile];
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
            face.normalX = (heightA - heightB) << 5;
            face.normalY = 0x400;
            face.normalZ = (heightB - heightC) << 5;
            face.distance = heightA << 23;
            face.v[0] = 0;
            face.v[1] = 1;
            face.v[2] = 2;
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
        if (heightA != 255 || heightC != 255 || heightD != 255) {
            face.count = 3;
            face.normalX = (heightD - heightC) << 5;
            face.normalY = 0x400;
            face.normalZ = (heightA - heightD) << 5;
            face.distance = heightA << 23;
            face.v[0] = 0;
            face.v[1] = 2;
            face.v[2] = 3;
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
    } else {
        if (heightA != 255 || heightB != 255 || heightD != 255) {
            face.count = 3;
            face.normalX = (heightA - heightB) << 5;
            face.normalY = 0x400;
            face.normalZ = (heightA - heightD) << 5;
            face.distance = heightA << 23;
            face.v[0] = 0;
            face.v[1] = 1;
            face.v[2] = 3;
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
        if (heightB != 255 || heightC != 255 || heightD != 255) {
            face.count = 3;
            face.normalX = (heightD - heightC) << 5;
            face.normalY = 0x400;
            face.normalZ = (heightB - heightC) << 5;
            face.distance = (heightB + heightD - heightC) << 23;
            face.v[0] = 1;
            face.v[1] = 2;
            face.v[2] = 3;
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
    FACE face;
    VEC corner;
    int at[4], scale[2];
    int heightA, heightB, heightC, heightD, dx, dz, i, tile;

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
    heightA = 255 - groundHeights[(z << 8) + x];
    heightB = 255 - groundHeights[(z << 8) + (x + 1 & 255)];
    heightC = 255 - groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    heightD = 255 - groundHeights[((z + 1 & 255) << 8) + x];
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
    tile = (z << 8) + x;
    i = groundTextures[tile + 10];
    setTex(&groundTextureTable[i]);
    setSquareTexture(x, z);
    if (!((x ^ z) & 1)) {
        if (heightA | heightB | heightC) {
            face.count = 3;
            face.normalX = -(heightA - heightB) << 5;
            face.normalY = -0x400;
            face.normalZ = -(heightB - heightC) << 5;
            face.distance = -heightA << 23;
            face.v[0] = 0;
            face.v[1] = 1;
            face.v[2] = 2;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (squarePerspective)
                    drawPerspectiveFaceAny(&face);
                else
                    drawLitFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
        if (heightA | heightC | heightD) {
            face.count = 3;
            face.normalX = -(heightD - heightC) << 5;
            face.normalY = -0x400;
            face.normalZ = -(heightA - heightD) << 5;
            face.distance = -heightA << 23;
            face.v[0] = 0;
            face.v[1] = 2;
            face.v[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (squarePerspective)
                    drawPerspectiveFaceAny(&face);
                else
                    drawLitFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
    } else {
        if (heightA | heightB | heightD) {
            face.count = 3;
            face.normalX = -(heightA - heightB) << 5;
            face.normalY = -0x400;
            face.normalZ = -(heightA - heightD) << 5;
            face.distance = -heightA << 23;
            face.v[0] = 0;
            face.v[1] = 1;
            face.v[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing) {
                if (squarePerspective)
                    drawPerspectiveFaceAny(&face);
                else
                    drawLitFaceAny(&face);
            } else
                drawPerspectiveFaceAny(&face);
        }
        if (heightB | heightC | heightD) {
            face.count = 3;
            face.normalX = -(heightD - heightC) << 5;
            face.normalY = -0x400;
            face.normalZ = -(heightB - heightC) << 5;
            face.distance = -(heightD + heightB - heightC) << 23;
            face.v[0] = 1;
            face.v[1] = 2;
            face.v[2] = 3;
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
    int z, n, ring, x;

    n = allShotLight();
    n += currentLevel.bossAmbientLight;
    if (n > 65535)
        n = 65535;
    setAmbientLight(n);
    viewA = currentLevel.bossLightVector.x;
    viewB = currentLevel.bossLightVector.y;
    viewC = currentLevel.bossLightVector.z;
    x = computeGridX(eyeX);
    z = computeGridZ(eyeZ);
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
    int x0, z0;
    VEC normal;
    int heightB, heightC, fractionX, heightD, fractionZ, heightA;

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
            heightD = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            heightC = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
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

    square.x = computeGridX(x);
    square.z = computeGridZ(z);
    square.y = 0;
    return square;
}

int computeGridX(int x)
{
    int square;

    square = x & 0xfffffff;
    square /= 0x100000;
    return square;
}

int computeGridZ(int z)
{
    int square;

    square = z & 0xfffffff;
    square /= 0x100000;
    return square;
}

/* The squares around the ship for the satellite's map, the farthest first, all in the same light */
void drawMapSquares(void)
{
    int oldBriefing, oldViewA, oldViewB, oldViewC, light, x, z, i, ring;

    oldBriefing = briefing;
    briefing = 1;
    oldViewA = viewA;
    oldViewB = viewB;
    oldViewC = viewC;
    viewA = -37835;
    viewB = -37835;
    viewC = -37835;
    light = getAmbientLight();
    setAmbientLight(65535);
    x = computeGridX(eyeX);
    z = computeGridZ(eyeZ);
    for (ring = 20; ring > 0; ring--) {
        drawGroundTile(x + ring, z + ring, x, z);
        drawGroundTile(x - ring, z + ring, x, z);
        drawGroundTile(x - ring, z - ring, x, z);
        drawGroundTile(x + ring, z - ring, x, z);
        for (i = ring - 1; i > 0; i--) {
            drawGroundTile(x - i, z + ring, x, z);
            drawGroundTile(x + i, z + ring, x, z);
            drawGroundTile(x - i, z - ring, x, z);
            drawGroundTile(x + i, z - ring, x, z);
            drawGroundTile(x - ring, z + i, x, z);
            drawGroundTile(x + ring, z + i, x, z);
            drawGroundTile(x - ring, z - i, x, z);
            drawGroundTile(x + ring, z - i, x, z);
        }
        drawGroundTile(x, z + ring, x, z);
        drawGroundTile(x, z - ring, x, z);
        drawGroundTile(x - ring, z, x, z);
        drawGroundTile(x + ring, z, x, z);
    }
    drawGroundTile(x, z, x, z);
    briefing = oldBriefing;
    viewA = oldViewA;
    viewB = oldViewB;
    viewC = oldViewC;
    setAmbientLight(light);
}
