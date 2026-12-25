#include "game.h"
int setTexture();
void loadCityTextures();
void drawObject();
void sortObjects();
int sectorX(int x);
void lowerGround(void);

void clipFaceRight();
void clipFaceLeft(void);
void clipFaceBottom();
void clipFaceTop();
void clampCorners();
extern struct { int x, z; } objectSquares[];
extern unsigned char *groundTextures;

extern VERTEX clippedFace[], faceToClip[];
extern VEC tunnelSquares[10];

typedef struct { VEC at; int turnModelAndDraw[9], box[6]; } OBJECT;
extern OBJECT objects[];

extern unsigned char groundColors[256], *texturePage;
void addTunnel();
VEC squareAt(int x, int z);
int setModelPlace(int *p);
void drawSquareObjects(int x, int z);
int drawPerspectiveFace();
int drawFogFace();
int drawFlatFogFace();
int drawLitFaceAny();
int drawPerspectiveFaceAny();
int drawFogMaskedFace(int *p);
int allShotLight();
void drawGroundWithCeiling(void);

/* declared by address */
extern int cornersToClip, clippedCornerCount, rightCorners, bottomCorners, leftCorners, groundTextureCount, squarePerspective, ceilingFlag, netFlag, skyHeight, textureV,
    textureU, squareDistance, smallTexture;
void clipFace(int n, int *list);

extern unsigned char *groundHeights;
void allocGround(void);

extern unsigned char groundHeightSpace[65536], groundTextureSpace[65536];

/* The lists of textures and lights of the ground: under 1 MB if there is room */
void allocGround(void)
{
    groundTextures = groundTextureSpace;
    groundHeights = groundHeightSpace;
}

/* The game ends: nothing to do */
void freeGround(void)
{
}

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

extern GROUNDTEXTURE groundTextureTable[], tunnelTextures[10];      /* the second: the ground at the tunnels, which are at tunnelSquares */

void loadCityTextures(void)
{
    int i, j;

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
    unsigned c;

    for (i = 0; i < 65536; i++) {
        c = groundHeights[i];
        c = (int)c * 7 / 8;
        groundHeights[i] = c;
    }
}

/* The ground: its textures' names, then the height and the texture of each of 256 x 256 squares */
void readGround(char *heights, char *squares, char *name)
{
    int i, u, v, j;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Bad ground filename!");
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
        fatalError("Cannot open ground alt file!");
    fread(groundHeights, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "rb");
    if (!f)
        fatalError("Cannot open ground clr file!");
    fread(groundTextures, 65536, 1, f);
    fclose(f);
    for (i = 0; i < groundTextureCount; i++) {
        setTexture(&groundTextureTable[i]);
        v = textureV / 65536;
        u = textureU / 65536;
        groundColors[i] = texturePage[(v << 8) + u];
    }
    skyHeight = 0x7f8000;
    ceilingFlag = 0;
    if (netFlag)
        lowerGround();
}

/* The names of the textures, the heights and the textures of the squares */
void writeGround(char *heights, char *squares, char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Bad ground filename!");
    fprintf(f, "%d\n", groundTextureCount);
    for (i = 0; i < groundTextureCount; i++) {
        fprintf(f, "%s\n", groundTextureTable[i].name);
        groundTextureTable[i].changed = 0;
    }
    fclose(f);
    f = openFile("data", heights, "wb");
    if (!f)
        fatalError("Cannot open ground alt file!");
    fwrite(groundHeights, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "wb");
    if (!f)
        fatalError("Cannot open ground clr file!");
    fwrite(groundTextures, 65536, 1, f);
    fclose(f);
}

void setSquareDetail(int x, int z, int a, int b, int c, int d, int e, int f)
{
    int m, n, k;

    c += a;
    d += b;
    e += a;
    f += b;
    k = abs(a + c + e);
    m = abs(b + d + f);
    if (k > m)
        n = m / 2 + k;
    else
        n = k / 2 + m;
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

int scaleView();
void worldToView();

/* what the functions that draw a polygon take */
typedef struct { int command, count; VEC normal; int distance, corner[4]; } FACE;
extern int tunnelSquareCount, briefing, inTunnel, atTunnel;
typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;
extern LEVEL currentLevel;

/* A square of the ground: two triangles, whose common side goes the other way in every second one */
void drawGroundSquare(int x, int z, int cameraX, int cameraZ)
{
    FACE face;
    int d;
    VEC p;
    int b, a, scale[2], dx, i, at[4], c, dz;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setModelPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    scaleView(scale);
    x &= 255;
    z &= 255;
    a = groundHeights[(z << 8) + x];
    b = groundHeights[(z << 8) + (x + 1 & 255)];
    c = groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = groundHeights[((z + 1 & 255) << 8) + x];
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = groundTextures[(z << 8) + x];
    setTexture(&groundTextureTable[i]);
    setSquareTexture(x, z);
    atTunnel = 0;
    for (i = 0; i < tunnelSquareCount; i++)
        if (x == tunnelSquares[i].x && z == tunnelSquares[i].z) {
            atTunnel = 1;
            setTexture(&tunnelTextures[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        face.count = 3;
        face.normal.x = (a - b) << 5;
        face.normal.y = 0x400;
        face.normal.z = (b - c) << 5;
        face.distance = a << 23;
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
            drawPerspectiveFace(&face);
        face.count = 3;
        face.normal.x = (d - c) << 5;
        face.normal.y = 0x400;
        face.normal.z = (a - d) << 5;
        face.distance = a << 23;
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
            drawPerspectiveFace(&face);
    } else {
        face.count = 3;
        face.normal.x = (a - b) << 5;
        face.normal.y = 0x400;
        face.normal.z = (a - d) << 5;
        face.distance = a << 23;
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
            drawPerspectiveFace(&face);
        face.count = 3;
        face.normal.x = (d - c) << 5;
        face.normal.y = 0x400;
        face.normal.z = (b - c) << 5;
        face.distance = (b + d - c) << 23;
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
            drawPerspectiveFace(&face);
    }
}

/* The square of the ground to draw each object with */
void placeObjects(int x, int z)
{
    int i, x0, az, z0, x1, z1, ax;
    OBJECT *o;
    signed char dx0, dx1;
    int bx;
    signed char dz0, dz1;
    int bz;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        o = &objects[i];
        x0 = sectorX(o->at.x + o->box[0]);
        z0 = sectorZ(o->at.z + o->box[2]);
        x1 = sectorX(o->at.x + o->box[3]);
        z1 = sectorZ(o->at.z + o->box[5]);
        dx0 = x0 - x;
        dx1 = x1 - x;
        if (dx0 < 0 && dx1 > 0)
            objectSquares[i].x = x;
        else {
            ax = abs(dx0);
            bx = abs(dx1);
            if (o->at.y + o->box[1] < eyeY) {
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
            if (o->at.y + o->box[1] < eyeY) {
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
    int i, x0, z0, x1, z1, a, b;
    signed char d0, d1;
    OBJECT *o;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        o = &objects[i];
        x0 = sectorX(o->at.x + o->box[0]);
        z0 = sectorZ(o->box[2] + o->at.z);
        x1 = sectorX(o->at.x + o->box[3]);
        z1 = sectorZ(o->box[5] + o->at.z);
        d0 = x0 - x;
        d1 = x1 - x;
        if (d0 < 0 && d1 > 0)
            objectSquares[i].x = x;
        else {
            a = abs(d0);
            b = abs(d1);
            if (o->at.y + o->box[4] > eyeY) {
                if (a < b)
                    objectSquares[i].x = x0;
                else
                    objectSquares[i].x = x1;
            } else if (a > b)
                objectSquares[i].x = x0;
            else
                objectSquares[i].x = x1;
        }
        d0 = z0 - z;
        d1 = z1 - z;
        if (d0 < 0 && d1 > 0)
            objectSquares[i].z = z;
        else {
            a = abs(z0 - z);
            b = abs(z1 - z);
            if (o->at.y + o->box[4] > eyeY) {
                if (a < b)
                    objectSquares[i].z = z0;
                else
                    objectSquares[i].z = z1;
            } else if (a > b)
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

void drawGroundAndObjects(int x, int z, int a, int b)
{
    drawGroundSquare(x, z, a, b);
    drawSquareObjects(x, z, a, b);
}

/* The ground around the camera, from far to near: the squares at a distance of five, then four ... */
void drawGround(void)
{
    int m, n, z, x;

    if (ceilingFlag)
        drawGroundWithCeiling();
    else {
        x = sectorX(eyeX);
        z = sectorZ(eyeZ);
        if (inTunnel != 1)
            addTunnel(x, z);
        placeObjects(x, z);
        for (n = 5; n > 0; n--) {
            drawGroundAndObjects(x + n, z + n, x, z);
            drawGroundAndObjects(x - n, z + n, x, z);
            drawGroundAndObjects(x - n, z - n, x, z);
            drawGroundAndObjects(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                drawGroundAndObjects(x - m, z + n, x, z);
                drawGroundAndObjects(x + m, z + n, x, z);
                drawGroundAndObjects(x - m, z - n, x, z);
                drawGroundAndObjects(x + m, z - n, x, z);
                drawGroundAndObjects(x - n, z + m, x, z);
                drawGroundAndObjects(x + n, z + m, x, z);
                drawGroundAndObjects(x - n, z - m, x, z);
                drawGroundAndObjects(x + n, z - m, x, z);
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
    int hb, hc, fx, slopeX, ha, hd, x0, z0, fz, slopeZ;

    fx = (x & 0xfffff) >> 4;
    fz = (z & 0xfffff) >> 4;
    x >>= 20;
    z >>= 20;
    x0 = x & 255;
    z0 = z & 255;
    if ((x & 1) == (z & 1)) {
        if (fx > fz) {
            ha = groundHeights[(z0 << 8) + x0] << 15;
            hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
            hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
            slopeX = hb - ha;
            slopeZ = hc - hb;
            return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        ha = groundHeights[(z0 << 8) + x0] << 15;
        hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
        hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
        slopeX = hc - hd;
        slopeZ = hd - ha;
        return ha + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    } else {
        fx = 65536 - fx;
        if (fx > fz) {
            ha = groundHeights[(z0 << 8) + x0] << 15;
            hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
            hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
            slopeX = ha - hb;
            slopeZ = hd - ha;
            return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
        }
        hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 15;
        hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 15;
        hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 15;
        slopeX = hd - hc;
        slopeZ = hc - hb;
        return hb + fixMul(slopeX, fx) + fixMul(slopeZ, fz);
    }
}

int ceilingHeight(int z, int x)
{
    return 0xff0000 - groundHeight(z, x);
}

int drawMaskedPerspectiveFace();

/* The same seen from above the clouds or below them: squares of height 255 have nothing to draw */
void drawFloorSquare(int x, int z, int cameraX, int cameraZ)
{
    int scale[2];
    FACE face;
    int at[4];
    VEC p;
    int i, dz, a, tile, b, c, d, dx;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    setModelPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    scaleView(scale);
    x &= 255;
    z &= 255;
    a = groundHeights[(z << 8) + x];
    b = groundHeights[(z << 8) + (x + 1 & 255)];
    c = groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = groundHeights[((z + 1 & 255) << 8) + x];
    if (a == 255 && b == 255 && c == 255 && d == 255)
        return;
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = groundTextures[(z << 8) + x];
    setTexture(&groundTextureTable[i]);
    setSquareTexture(x, z);
    atTunnel = 0;
    for (i = 0; i < tunnelSquareCount; i++)
        if (x == tunnelSquares[i].x && z == tunnelSquares[i].z) {
            atTunnel = 1;
            setTexture(&tunnelTextures[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        if (a != 255 || b != 255 || c != 255) {
            face.count = 3;
            face.normal.x = (a - b) << 5;
            face.normal.y = 0x400;
            face.normal.z = (b - c) << 5;
            face.distance = a << 23;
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
        if (a != 255 || c != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (d - c) << 5;
            face.normal.y = 0x400;
            face.normal.z = (a - d) << 5;
            face.distance = a << 23;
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
        if (a != 255 || b != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (a - b) << 5;
            face.normal.y = 0x400;
            face.normal.z = (a - d) << 5;
            face.distance = a << 23;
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
        if (b != 255 || c != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (d - c) << 5;
            face.normal.y = 0x400;
            face.normal.z = (b - c) << 5;
            face.distance = (b + d - c) << 23;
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
    int n, at[4], a, b, dz;
    VEC p;
    int i;
    FACE face;
    int scale[2], d, c, dx;

    at[1] = x << 20;
    at[2] = 0x7f8000;
    at[3] = z << 20;
    setModelPlace(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    x &= 255;
    z &= 255;
    scale[1] = 0x4000;
    scaleView(scale);
    a = 255 - groundHeights[(z << 8) + x];
    b = 255 - groundHeights[(z << 8) + (x + 1 & 255)];
    c = 255 - groundHeights[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = 255 - groundHeights[((z + 1 & 255) << 8) + x];
    if (!(a | b | c | d))
        return;
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    n = z << 8;
    n += x;
    i = groundTextures[n + 10];
    setTexture(&groundTextureTable[i]);
    setSquareTexture(x, z);
    if (!((x ^ z) & 1)) {
        if (a | b | c) {
            face.count = 3;
            face.normal.x = -(a - b) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(b - c) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 2;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing && !squarePerspective)
                drawLitFaceAny(&face);
            else
                drawPerspectiveFaceAny(&face);
        }
        if (a | c | d) {
            face.count = 3;
            face.normal.x = -(d - c) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(a - d) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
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
    } else {
        if (a | b | d) {
            face.count = 3;
            face.normal.x = -(a - b) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(a - d) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 3;
            setSquareDetail(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!briefing && !squarePerspective)
                drawLitFaceAny(&face);
            else
                drawPerspectiveFaceAny(&face);
        }
        if (b | c | d) {
            face.count = 3;
            face.normal.x = -(d - c) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(b - c) << 5;
            face.distance = -(d + b - c) << 23;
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

void drawFloorAndObjects(int x, int z, int a, int b)
{
    drawFloorSquare(x, z, a, b);
    drawSquareObjects(x, z, a, b);
}

void drawCeilingAndObjects(int x, int z, int a, int b)
{
    drawCeilingSquare(x, z, a, b);
    drawSquareObjects(x, z, a, b);
}

void setAmbientLight();

/* The same for a level with a ceiling: the one of the two that is farther from the camera first */
void drawGroundWithCeiling(void)
{
    int n, x, z, m;

    n = allShotLight();
    n += currentLevel.bossAmbientLight;
    if (n > 65535)
        n = 65535;
    setAmbientLight(n);
    viewA = currentLevel.bossLightVector.x;
    viewB = currentLevel.bossLightVector.y;
    viewC = currentLevel.bossLightVector.z;
    x = sectorX(eyeX);
    z = sectorZ(eyeZ);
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
            for (m = n - 1; m > 0; m--) {
                drawCeilingSquare(x - m, z + n, x, z);
                drawCeilingSquare(x + m, z + n, x, z);
                drawCeilingSquare(x - m, z - n, x, z);
                drawCeilingSquare(x + m, z - n, x, z);
                drawCeilingSquare(x - n, z + m, x, z);
                drawCeilingSquare(x + n, z + m, x, z);
                drawCeilingSquare(x - n, z - m, x, z);
                drawCeilingSquare(x + n, z - m, x, z);
            }
            drawCeilingSquare(x, z + n, x, z);
            drawCeilingSquare(x, z - n, x, z);
            drawCeilingSquare(x - n, z, x, z);
            drawCeilingSquare(x + n, z, x, z);
        }
        drawCeilingSquare(x, z, x, z);
        if (inTunnel != 1)
            addTunnel(x, z);
        for (n = 7; n > 0; n--) {
            drawFloorAndObjects(x + n, z + n, x, z);
            drawFloorAndObjects(x - n, z + n, x, z);
            drawFloorAndObjects(x - n, z - n, x, z);
            drawFloorAndObjects(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                drawFloorAndObjects(x - m, z + n, x, z);
                drawFloorAndObjects(x + m, z + n, x, z);
                drawFloorAndObjects(x - m, z - n, x, z);
                drawFloorAndObjects(x + m, z - n, x, z);
                drawFloorAndObjects(x - n, z + m, x, z);
                drawFloorAndObjects(x + n, z + m, x, z);
                drawFloorAndObjects(x - n, z - m, x, z);
                drawFloorAndObjects(x + n, z - m, x, z);
            }
            drawFloorAndObjects(x, z + n, x, z);
            drawFloorAndObjects(x, z - n, x, z);
            drawFloorAndObjects(x - n, z, x, z);
            drawFloorAndObjects(x + n, z, x, z);
        }
        drawFloorAndObjects(x, z, x, z);
    } else {
        if (inTunnel != 1)
            addTunnel(x, z);
        placeObjectsAbove(x, z);
        for (n = 7; n > 0; n--) {
            drawFloorSquare(x + n, z + n, x, z);
            drawFloorSquare(x - n, z + n, x, z);
            drawFloorSquare(x - n, z - n, x, z);
            drawFloorSquare(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                drawFloorSquare(x - m, z + n, x, z);
                drawFloorSquare(x + m, z + n, x, z);
                drawFloorSquare(x - m, z - n, x, z);
                drawFloorSquare(x + m, z - n, x, z);
                drawFloorSquare(x - n, z + m, x, z);
                drawFloorSquare(x + n, z + m, x, z);
                drawFloorSquare(x - n, z - m, x, z);
                drawFloorSquare(x + n, z - m, x, z);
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
            for (m = n - 1; m > 0; m--) {
                drawCeilingAndObjects(x - m, z + n, x, z);
                drawCeilingAndObjects(x + m, z + n, x, z);
                drawCeilingAndObjects(x - m, z - n, x, z);
                drawCeilingAndObjects(x + m, z - n, x, z);
                drawCeilingAndObjects(x - n, z + m, x, z);
                drawCeilingAndObjects(x + n, z + m, x, z);
                drawCeilingAndObjects(x - n, z - m, x, z);
                drawCeilingAndObjects(x + n, z - m, x, z);
            }
            drawCeilingAndObjects(x, z + n, x, z);
            drawCeilingAndObjects(x, z - n, x, z);
            drawCeilingAndObjects(x - n, z, x, z);
            drawCeilingAndObjects(x + n, z, x, z);
        }
        drawCeilingAndObjects(x, z, x, z);
    }
}

VEC unitVectorFloat(VEC *);

/* Which way the ground looks */
VEC groundNormal(unsigned z, unsigned x)
{
    int hb;
    VEC v;
    int fz, x0, hc, ha, fx, hd, z0;

    fx = (x & 0xfffff) >> 4;
    fz = (z & 0xfffff) >> 4;
    x0 = x >> 20 & 255;
    z0 = z >> 20 & 255;
    if ((x0 & 1) == (z0 & 1)) {
        if (fx > fz) {
            ha = groundHeights[(z0 << 8) + x0] << 7;
            hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            v.x = ha - hb;
            v.y = 0x1000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        } else {
            ha = groundHeights[(z0 << 8) + x0] << 7;
            hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            v.x = hd - hc;
            v.y = 0x1000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        }
    } else {
        if (65536 - fx > fz) {
            ha = groundHeights[(z0 << 8) + x0] << 7;
            hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            v.x = ha - hb;
            v.y = 0x1000;
            v.z = ha - hd;
            v = unitVectorFloat(&v);
            return v;
        } else {
            hb = groundHeights[(z0 << 8) + (x0 + 1 & 255)] << 7;
            hc = groundHeights[((z0 + 1 & 255) << 8) + (x0 + 1 & 255)] << 7;
            hd = groundHeights[((z0 + 1 & 255) << 8) + x0] << 7;
            v.x = hd - hc;
            v.y = 0x1000;
            v.z = hb - hc;
            v = unitVectorFloat(&v);
            return v;
        }
    }
}

VEC squareAt(int x, int z)
{
    VEC v;
    int y;

    v.x = (x & 0xfffffff) / 0x100000;
    v.z = (z & 0xfffffff) / 0x100000;
    y = v.z;
    y ^= v.z;
    v.y = y;
    return v;
}

int sectorX(int x)
{
    int square;

    square = x & 0xfffffff;
    square /= 0x100000;
    return square;
}
int sectorZ(int z)
{
    int square;

    square = z & 0xfffffff;
    square /= 0x100000;
    return square;
}

/* The squares around the ship for the satellite's map, the farthest first, all in the same light */
void drawMapSquares(void)
{
    int oldBriefing, oldViewA, oldViewB, oldViewC, light, x, z, i, r;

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
    x = sectorX(eyeX);
    z = sectorZ(eyeZ);
    for (r = 20; r > 0; r--) {
        drawGroundSquare(x + r, z + r, x, z);
        drawGroundSquare(x - r, z + r, x, z);
        drawGroundSquare(x - r, z - r, x, z);
        drawGroundSquare(x + r, z - r, x, z);
        for (i = r - 1; i > 0; i--) {
            drawGroundSquare(x - i, z + r, x, z);
            drawGroundSquare(x + i, z + r, x, z);
            drawGroundSquare(x - i, z - r, x, z);
            drawGroundSquare(x + i, z - r, x, z);
            drawGroundSquare(x - r, z + i, x, z);
            drawGroundSquare(x + r, z + i, x, z);
            drawGroundSquare(x - r, z - i, x, z);
            drawGroundSquare(x + r, z - i, x, z);
        }
        drawGroundSquare(x, z + r, x, z);
        drawGroundSquare(x, z - r, x, z);
        drawGroundSquare(x - r, z, x, z);
        drawGroundSquare(x + r, z, x, z);
    }
    drawGroundSquare(x, z, x, z);
    briefing = oldBriefing;
    viewA = oldViewA;
    viewB = oldViewB;
    viewC = oldViewC;
    setAmbientLight(light);
}
