/* ground.c: the ground and the caverns below it: how high they are, which way they look, what is above and below a point.
   Each square of 0x80000 is two triangles; the boxes on it are 256ths high, as the ground. From far to near everything
   around the camera is drawn, square by square with the objects on it */

#include "game.h"

/* A face with room for the corners that the clouds add when they cut it */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[8]; } BIGFACE;

/* The part of a unit vector for so many 256ths up or down over a square */
#define SLOPE(h) (((h) << 8) / 256 / 64)

extern int direct3DActive, skyKind, noGround;

int lengthOfVector(VEC *v);
void projectCorner(int number), showLoadingText(char *s), addLightTextures(void), shadeGround(void);

int cavernHoles, groundHoles, groundHolesSeen, groundTypeCount, fogRange, cavernHolesSeen, groundTextureCount, fogStart;
BOXSQUARE groundBoxes[128][128], cavernBoxes[128][128];
CAVERNSQUARE cavernSquares[128][128];
GROUNDSQUARE groundSquares[128][128];
GROUNDTEXTURE groundTextures[1024];
struct { int x, z; } objectSquares[256];
GROUNDTYPE groundTypes[1088];
int textureTypes[1024];
unsigned char groundColors[1024];
static VERTEX floorCorners[22][22];
static int ceilingLights[22][22], shadowLight, fileTextureCount;
static VERTEX groundCorners[22][22];
static int squareHeights[4], floorLights[22][22];
static VERTEX ceilingCorners[22][22];
static int groundCornerLights[22][22];
/* the program keeps this much room, but nothing uses it */
static char unusedGround1[22][22], unusedGround2[22][22], unusedGround3[22][22];

void resetFog(void)
{
    fogStart = 0x300000;
    fogRange = 0x100000;
}

void killGround(void)
{
}

/* Empty in the program, and nothing calls them; the names are ours */
void emptyGround1(void)
{
}

void emptyGround2(void)
{
}

/* The colour of each texture for the map: that of the point that its first corner has */
void findGroundColors(void)
{
    int i, u, v;

    for (i = 0; i < groundTextureCount; i++) {
        setTex((int *)&groundTextures[i]);
        v = textureV / 65536;
        u = textureU / 65536;
        groundColors[i] = texturePage[(v << 8) + u];
    }
}

/* The ground's textures, the heights and the textures of the squares, then the same for the boxes and the caverns: they
   have the first file's name with other endings. Last the light and the shadows, worked out if there is no .lte */
void loadGround(char *heights, char *squares, char *name)
{
    int i, j, x, z, k, pageX, pageY, size;
    char file[80], base[80], *p;
    FILE *f;

    if (noGround)
        return;
    f = openFile("data", name, "rt");
    if (!f)
        error("Bad ground filename!");
    fscanf(f, "%d\n", &groundTextureCount);
    fileTextureCount = groundTextureCount;
    for (i = 0; i < groundTextureCount; i++) {
        fscanf(f, "%s\n", groundTextures[i].name);
        groundTextures[i].changed = 0;
        for (j = 0; j < strlen(groundTextures[i].name); j++)
            groundTextures[i].name[j] = toupper(groundTextures[i].name[j]);
    }
    fclose(f);
    f = openFile("data", heights, "rb");
    if (!f)
        error("Cannot open ground alt file!");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            groundSquares[z][x].height = getc(f) << 7;
    fclose(f);
    size = fileSize("data", squares);
    f = openFile("data", squares, "rb");
    if (!f)
        error("Cannot open ground clr file!");
    if (size == 128 * 128) {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                groundSquares[z][x].texture = getc(f);
    } else {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                fread(&groundSquares[z][x].texture, 1, 2, f);
    }
    fclose(f);
    for (i = 0; i < groundTextureCount; i++) {
        setTex((int *)&groundTextures[i]);
        pageY = textureV / 65536;
        pageX = textureU / 65536;
        groundColors[i] = texturePage[(pageY << 8) + pageX];
    }
    worldTop = 0x1000000;
    ceilingFlag = 0;
    strcpy(base, heights);
    p = strchr(base, '.');
    if (!p)
        error("Cannot find extention in altitude file");
    *p = 0;
    sprintf(file, "%s.ra0", base);
    f = openFile("data", file, "rb");
    if (!f)
        return;
    if (!f)                             /* can't be: only the text of it is left in the program */
        error("Unable to read ground box layer 0");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            groundBoxes[z][x].bottom = getc(f) << 7;
    fclose(f);
    sprintf(file, "%s.ra1", base);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read ground box layer 1");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            groundBoxes[z][x].top = getc(f) << 7;
    fclose(f);
    sprintf(file, "%s.cl0", base);
    size = fileSize("data", file);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read ground box texture");
    if (size == 128 * 128 * 6) {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                for (k = 0; k < 6; k++)
                    groundBoxes[z][x].textures[k] = getc(f);
    } else {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                fread(groundBoxes[z][x].textures, 6, 2, f);
    }
    fclose(f);
    sprintf(file, "%s.ra2", base);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read chamber ground layer");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            cavernSquares[z][x].floor = getc(f) - 255 << 7;
    fclose(f);
    sprintf(file, "%s.ra3", base);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read chamber ceiling layer");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            cavernSquares[z][x].ceiling = getc(f) - 255 << 7;
    fclose(f);
    sprintf(file, "%s.cl1", base);
    size = fileSize("data", file);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read chamber texture");
    if (size == 128 * 128 * 2) {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                for (k = 0; k < 2; k++)
                    (&cavernSquares[z][x].floorTexture)[k] = getc(f);
    } else {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                fread(&cavernSquares[z][x].floorTexture, 2, 2, f);
    }
    fclose(f);
    sprintf(file, "%s.ra4", base);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read ground box layer 0");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            cavernBoxes[z][x].bottom = getc(f) - 255 << 7;
    fclose(f);
    sprintf(file, "%s.ra5", base);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read ground box layer 1");
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            cavernBoxes[z][x].top = getc(f) - 255 << 7;
    fclose(f);
    sprintf(file, "%s.cl2", base);
    size = fileSize("data", file);
    f = openFile("data", file, "rb");
    if (!f)
        error("Unable to read ground box texture");
    if (size == 128 * 128 * 6) {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                for (k = 0; k < 6; k++)
                    cavernBoxes[z][x].textures[k] = getc(f);
    } else {
        for (z = 0; z < 128; z++)
            for (x = 0; x < 128; x++)
                fread(cavernBoxes[z][x].textures, 6, 2, f);
    }
    fclose(f);
    groundTypeCount = 0;
    showLoadingText("Light source shading the world...");
    addLightTextures();
    sprintf(file, "%s.lte", base);
    f = openFile("data", file, "rb");
    if (!f) {
        clearFrame();
        drawText("No .LTE file.  Shading database for the last", 0, 0);
        drawText("time during loading.  Phew!", 0, 7);
        flipFrame();
        shadeGround();
        return;
    }
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++) {
            groundSquares[z][x].shades[0] = getc(f);
            groundSquares[z][x].shades[1] = getc(f);
            groundBoxes[z][x].shade = getc(f);
            cavernSquares[z][x].shades[0] = getc(f);
            cavernSquares[z][x].shades[1] = getc(f);
            cavernSquares[z][x].shades[2] = getc(f);
            cavernBoxes[z][x].shade = getc(f);
        }
    fclose(f);
}

void initGround(int x, int z, int unused)
{
}

/* Is the ground or a ceiling between two points? */
int groundBetween(VEC *from, VEC *to)
{
    VEC way;
    int i, n, x, y, z, ceiling;

    x = from->x;
    y = from->y;
    z = from->z;
    way.y = 0;
    way.x = to->x - x;
    way.z = to->z - z;
    n = lengthOfVector(&way) / 65536;
    if (!n)
        return 0;
    way.x = way.x / n;
    way.y = (to->y - y) / n;
    way.z = way.z / n;
    for (i = 0; i < n - 1; i++) {
        x += way.x;
        y += way.y;
        z += way.z;
        ceiling = ceilingHeight(z, x, y);
        if (ceiling == worldTop)
            ceiling = 0x7fffffff;
        if (ceiling < y)
            return 1;
        if (heightBelow(z, x, y) > y)
            return 1;
    }
    return 0;
}

int isInShadow(VEC *point)
{
    int hit;
    VEC sun;

    sun = *point;
    sun.x -= fixMul(0x300000, lightX);
    sun.y -= fixMul(0x300000, lightY);
    sun.z -= fixMul(0x300000, lightZ);
    hit = groundBetween(point, &sun);
    if (hit)
        return 1;
    return 0;
}

/* Triangles that reach far need the slow perspective */
void drawSquareFace(BIGFACE *face)
{
    int i, nearest, farthest, z;

    if (flatShadeFlag) {
        flatFace((int *)face);
        return;
    }
    if (!perspectiveFlag) {
        drawFogTextureShadedFace((int *)face);
        return;
    }
    if (perspectiveFlag == 2) {
        drawFogShadedFace((int *)face);
        return;
    }
    nearest = 0x7fffffff;
    farthest = 0x80000000;
    for (i = 0; i < face->count; i++) {
        z = vertices[face->v[i]].z;
        if (z < nearest)
            nearest = z;
        if (z > farthest)
            farthest = z;
    }
    if (nearest < 0)
        drawFogShadedFace((int *)face);
    else if ((double)nearest / farthest < 0.5)
        drawFogShadedFace((int *)face);
    else
        drawFogTextureShadedFace((int *)face);
}

void drawBoxFace(BIGFACE *face)
{
    int i, nearest, farthest, z;

    if (flatShadeFlag) {
        flatFace((int *)face);
        return;
    }
    if (!perspectiveFlag) {
        drawFogTextureShadedFace((int *)face);
        return;
    }
    if (perspectiveFlag == 2) {
        drawFogShadedFace((int *)face);
        return;
    }
    nearest = 0x7fffffff;
    farthest = 0x80000000;
    for (i = 0; i < face->count; i++) {
        z = vertices[face->v[i]].z;
        if (z < nearest)
            nearest = z;
        if (z > farthest)
            farthest = z;
    }
    if (nearest < 0)
        drawFogShadedFace((int *)face);
    else if ((double)nearest / farthest < 0.5)
        drawFogShadedFace((int *)face);
    else
        drawFogTextureShadedFace((int *)face);
}

void swapTwo(int *a, int *b)
{
    int t;

    t = *a;
    *a = *b;
    *b = t;
}

/* The high four bits of a square's texture: a quarter turn up to three times, and mirrored in two ways */
void turnTexture(int a, int b, int c, int d, unsigned texture)
{
    int u[4], v[4], turn;

    texture = (texture & 0xf000) >> 12;
    turn = (int)texture >> 2;
    if (turn) {
        u[0] = vertices[a].texture[0];
        v[0] = vertices[a].texture[1];
        u[1] = vertices[b].texture[0];
        v[1] = vertices[b].texture[1];
        u[2] = vertices[c].texture[0];
        v[2] = vertices[c].texture[1];
        u[3] = vertices[d].texture[0];
        v[3] = vertices[d].texture[1];
        vertices[a].texture[0] = u[turn];
        vertices[a].texture[1] = v[turn];
        vertices[b].texture[0] = u[turn + 1 & 3];
        vertices[b].texture[1] = v[turn + 1 & 3];
        vertices[c].texture[0] = u[turn + 2 & 3];
        vertices[c].texture[1] = v[turn + 2 & 3];
        vertices[d].texture[0] = u[turn + 3 & 3];
        vertices[d].texture[1] = v[turn + 3 & 3];
    }
    if (texture & 2) {
        swapTwo(&vertices[a].texture[0], &vertices[b].texture[0]);
        swapTwo(&vertices[a].texture[1], &vertices[b].texture[1]);
        swapTwo(&vertices[d].texture[0], &vertices[c].texture[0]);
        swapTwo(&vertices[d].texture[1], &vertices[c].texture[1]);
    }
    if (texture & 1) {
        swapTwo(&vertices[a].texture[0], &vertices[d].texture[0]);
        swapTwo(&vertices[a].texture[1], &vertices[d].texture[1]);
        swapTwo(&vertices[b].texture[0], &vertices[c].texture[0]);
        swapTwo(&vertices[b].texture[1], &vertices[c].texture[1]);
    }
}

/* The farther away, the less detail */
void setFaceDetail(int a, int b, int c, int d)
{
    int z;

    z = (vertices[a].z + vertices[b].z + vertices[c].z + vertices[d].z) / 4;
    z >>= viewShift;
    setTextureDetail(65535 - mulDiv(z + 0x100000, 65535, 0x500000));
}

void setSquareTexture(int texture)
{
    setTex((int *)&groundTextures[texture & 0xfff]);
    if (textureSize == 256) {
        vertices[1].texture[0] = 0xffc000;
        vertices[1].texture[1] = 0xffc000;
        vertices[0].texture[0] = 0x4000;
        vertices[0].texture[1] = 0xffc000;
        vertices[3].texture[0] = 0x4000;
        vertices[3].texture[1] = 0x4000;
        vertices[2].texture[0] = 0xffc000;
        vertices[2].texture[1] = 0x4000;
    } else if (!direct3DActive) {
        vertices[1].texture[0] = 0xfe0000;
        vertices[1].texture[1] = 0xfe0000;
        vertices[0].texture[0] = 0x20000;
        vertices[0].texture[1] = 0xfe0000;
        vertices[3].texture[0] = 0x20000;
        vertices[3].texture[1] = 0x20000;
        vertices[2].texture[0] = 0xfe0000;
        vertices[2].texture[1] = 0x20000;
    } else {
        vertices[1].texture[0] = 0xf70000;
        vertices[1].texture[1] = 0xf70000;
        vertices[0].texture[0] = 0x20000;
        vertices[0].texture[1] = 0xf70000;
        vertices[3].texture[0] = 0x20000;
        vertices[3].texture[1] = 0x20000;
        vertices[2].texture[0] = 0xf70000;
        vertices[2].texture[1] = 0x20000;
    }
    turnTexture(0, 1, 2, 3, texture);
    setFaceDetail(0, 1, 2, 3);
}

/* Two squares, each x and z as a byte */
int areNextSquares(int a, int b)
{
    int x1 = a & 255, z1 = a >> 8 & 255, x2 = b & 255, z2 = b >> 8 & 255;
    char apart;

    apart = (char)x1 - (char)x2 << 1 >> 1;
    if (abs(apart) < 2) {
        apart = (char)z1 - (char)z2 << 1 >> 1;
        if (abs(apart) < 2)
            return 1;
    }
    return 0;
}

/* The corners of the 21 x 21 squares around the camera */
void viewGroundCorners(int x, int z)
{
    int x1, z1;
    VEC p, at;
    CAMERA camera;

    p.x = p.y = p.z = 0;
    for (z1 = z - 10; z1 <= z + 11; z1++)
        for (x1 = x - 10; x1 <= x + 11; x1++) {
            camera.at.x = x1 << 19;
            camera.at.z = z1 << 19;
            camera.at.y = groundSquares[z1 & 127][x1 & 127].height << 8;
            setPlace((int *)&camera);
            worldToView(0, &p);
            groundCorners[z1 - z + 10][x1 - x + 10] = vertices[0];
            at.x = camera.at.x;
            at.y = camera.at.y;
            at.z = camera.at.z;
            groundCornerLights[z1 - z + 10][x1 - x + 10] = groundLightAt(&at);
        }
}

/* Which way the ground looks at a corner, by the four corners next to it */
VEC groundCornerNormal(int x, int z)
{
    VEC n;

    n.x = SLOPE((groundSquares[z & 127][x - 1 & 127].height - groundSquares[z & 127][x + 1 & 127].height) / 2);
    n.y = 32;
    n.z = SLOPE((groundSquares[z - 1 & 127][x & 127].height - groundSquares[z + 1 & 127][x & 127].height) / 2);
    n = unitVectorFloat(&n);
    return n;
}

/* The point of an edge that is as high as the clouds: where it is, its texture, light and fog */
void cutEdge(int heightA, int heightB, int height, int a, int b, int to)
{
    VERTEX *p = &vertices[a], *q = &vertices[b], *r = &vertices[to];
    int part;

    part = (double)(height - heightA) / (heightB - heightA) * 65536.0;
    r->x = p->x + fixMul(part, q->x - p->x);
    r->y = p->y + fixMul(part, q->y - p->y);
    r->z = p->z + fixMul(part, q->z - p->z);
    r->texture[0] = p->texture[0] + fixMul(part, q->texture[0] - p->texture[0]);
    r->texture[1] = p->texture[1] + fixMul(part, q->texture[1] - p->texture[1]);
    r->texture[2] = p->texture[2] + fixMul(part, q->texture[2] - p->texture[2]);
    r->fog = p->fog + fixMul(part, q->fog - p->fog);
    r->sx = 0x80000000;
}

/* What of a face is below the clouds */
void clipBelowSky(BIGFACE *face, int *heights, int sky)
{
    int j, i, kind, corner, nextCorner, n;

    n = 0;
    sky = skyHeight / 256;
    for (i = 0; i < face->count; i++) {
        j = i + 1;
        if (face->count == j)
            j = 0;
        corner = face->v[i];
        nextCorner = face->v[j];
        kind = 0;
        if (heights[corner] > sky)
            kind = 1;
        if (heights[nextCorner] > sky)
            kind |= 2;
        switch (kind) {
        case 0:
            vertices[n + 16] = vertices[corner];
            n++;
            break;
        case 1:
            cutEdge(heights[corner], heights[nextCorner], sky, corner, nextCorner, n + 16);
            n++;
            break;
        case 2:
            vertices[n + 16] = vertices[corner];
            n++;
            cutEdge(heights[nextCorner], heights[corner], sky, nextCorner, corner, n + 16);
            n++;
            break;
        }
    }
    if (n > 8)
        error("Sky clip overflow!");
    face->count = n;
    for (i = 0; i < n; i++)
        face->v[i] = i + 16;
}

/* What of a face is above the clouds */
void clipAboveSky(BIGFACE *face, int *heights, int sky)
{
    int i, j, n, corner, nextCorner, kind;

    n = 0;
    for (i = 0; i < face->count; i++) {
        j = i + 1;
        if (face->count == j)
            j = 0;
        corner = face->v[i];
        nextCorner = face->v[j];
        kind = 0;
        if (heights[corner] < sky)
            kind = 1;
        if (heights[nextCorner] < sky)
            kind |= 2;
        switch (kind) {
        case 0:
            vertices[n + 16] = vertices[corner];
            n++;
            break;
        case 1:
            cutEdge(heights[corner], heights[nextCorner], sky, corner, nextCorner, n + 16);
            n++;
            break;
        case 2:
            vertices[n + 16] = vertices[corner];
            n++;
            cutEdge(heights[nextCorner], heights[corner], sky, nextCorner, corner, n + 16);
            n++;
            break;
        }
    }
    if (n > 8)
        error("Sky clip overflow!");
    face->count = n;
    for (i = 0; i < n; i++)
        face->v[i] = i + 16;
}

void clipAtSky(BIGFACE *face, int *heights)
{
    int sky;

    if (eyeY >= 0) {
        sky = skyHeight / 256;
        if (skyHeight < eyeY)
            clipAboveSky(face, heights, sky);
        else
            clipBelowSky(face, heights, sky);
    }
}

/* How much of a corner disappears in the fog */
int fogOfVertex(int number)
{
    int z, depth;

    z = vertices[number].z >> viewShift;
    if (z < fogStart)
        return 0;
    depth = z - fogStart;
    if (depth > fogRange)
        depth = fogRange;
    return mulDiv(depth, 65535, fogRange);
}

/* A square between four corners, which are in the vertices 0 to 3: two triangles, or both at once if all corners are 0
   high. The squares go to and fro as a chess board, which way they are divided */
void drawSquare(int x, int z, int a, int b, int c, int d, int texture, int upsideDown, int *lights, int *unused)
{
    BIGFACE two, one;
    int seen, odd, seenToo;
    CAMERA camera;

    squareHeights[0] = a;
    squareHeights[1] = b;
    squareHeights[2] = c;
    squareHeights[3] = d;
    camera.at.x = x << 19;
    camera.at.z = z << 19;
    camera.at.y = a << 8;
    setPlace((int *)&camera);
    b -= a;
    c -= a;
    d -= a;
    odd = (x ^ z) & 1;
    if (!odd) {
        one.normalX = -SLOPE(b);
        one.normalY = 32;
        one.normalZ = SLOPE(b - c);
        one.distance = 0;
        two.normalX = SLOPE(d - c);
        two.normalY = 32;
        two.normalZ = -SLOPE(d);
        two.distance = 0;
    } else {
        one.normalX = -SLOPE(b);
        one.normalY = 32;
        one.normalZ = -SLOPE(d);
        one.distance = 0;
        two.normalX = SLOPE(d - c);
        two.normalY = 32;
        two.normalZ = SLOPE(b - c);
        two.distance = d - c + b << 13;
    }
    if (upsideDown) {
        one.normalX = -one.normalX;
        one.normalY = -one.normalY;
        one.normalZ = -one.normalZ;
        one.distance = -one.distance;
        two.normalX = -two.normalX;
        two.normalY = -two.normalY;
        two.normalZ = -two.normalZ;
        two.distance = -two.distance;
    }
    seen = faceSeen(&one.normalX);
    seenToo = faceSeen(&two.normalX);
    if (!seen && !seenToo)
        return;
    vertices[0].fog = fogOfVertex(0);
    vertices[1].fog = fogOfVertex(1);
    vertices[2].fog = fogOfVertex(2);
    vertices[3].fog = fogOfVertex(3);
    vertices[0].texture[2] += lights[0];
    vertices[1].texture[2] = lights[1] + vertices[1].texture[2];
    vertices[2].texture[2] += lights[2];
    vertices[3].texture[2] += lights[3];
    setSquareTexture(texture);
    if (b == 0 && c == b && d == c) {
        one.normalX = 0;
        one.normalY = 1;
        one.normalZ = 0;
        one.distance = 0;
        one.count = 4;
        one.v[3] = 0;
        one.v[2] = 1;
        one.v[1] = 2;
        one.v[0] = 3;
        if (upsideDown)
            one.normalY = -1;
        clipAtSky(&one, squareHeights);
        drawSquareFace(&one);
        return;
    }
    if (!odd) {
        if (squareHeights[1] | squareHeights[2] | squareHeights[0]) {
            one.count = 3;
            one.v[2] = 0;
            one.v[1] = 1;
            one.v[0] = 2;
            clipAtSky(&one, squareHeights);
            drawSquareFace(&one);
        }
        if (squareHeights[2] | squareHeights[3] | squareHeights[0]) {
            two.count = 3;
            two.v[2] = 0;
            two.v[1] = 2;
            two.v[0] = 3;
            clipAtSky(&two, squareHeights);
            drawSquareFace(&two);
        }
    } else {
        if (squareHeights[1] | squareHeights[3] | squareHeights[0]) {
            one.count = 3;
            one.v[2] = 0;
            one.v[1] = 1;
            one.v[0] = 3;
            clipAtSky(&one, squareHeights);
            drawSquareFace(&one);
        }
        if (squareHeights[1] | squareHeights[2] | squareHeights[3]) {
            two.count = 3;
            two.v[2] = 1;
            two.v[1] = 2;
            two.v[0] = 3;
            clipAtSky(&two, squareHeights);
            drawSquareFace(&two);
        }
    }
}

/* The light at a corner of a square near the camera: worked out before for the ground, the floors and the ceilings */
static int groundCornerLight(int x, int z)
{
    return groundCornerLights[z + 10 & 127][x + 10 & 127];
}

/* A square of the ground, unless a box covers it or it is a hole */
void drawGroundTile(int x, int z, int cameraX, int cameraZ)
{
    int bottom, lights[4], a, b, c, d, flags, gridX, gridZ, top;

    x &= 127;
    z &= 127;
    gridZ = z - cameraZ + 10 & 127;
    gridX = x - cameraX + 10 & 127;
    flags = groundCorners[gridZ + 1 & 127][gridX + 1 & 127].sx & groundCorners[gridZ + 1 & 127][gridX].sx & groundCorners[gridZ][gridX + 1 & 127].sx
        & groundCorners[gridZ][gridX].sx;
    if (flags & 0x80000000 && flags & 255)
        return;
    a = groundSquares[z][x].height;
    b = groundSquares[z][x + 1 & 127].height;
    c = groundSquares[z + 1 & 127][x + 1 & 127].height;
    d = groundSquares[z + 1 & 127][x].height;
    bottom = groundBoxes[z][x].bottom;
    top = groundBoxes[z][x].top;
    if (bottom != top && a >= bottom && b >= bottom && c >= bottom && d >= bottom && a <= top && b <= top && c <= top
        && d <= top)
        return;
    if (!(d | c | b | a))
        return;
    vertices[0] = groundCorners[gridZ][gridX];
    vertices[1] = groundCorners[gridZ][gridX + 1 & 127];
    vertices[2] = groundCorners[gridZ + 1 & 127][gridX + 1 & 127];
    vertices[3] = groundCorners[gridZ + 1 & 127][gridX];
    if (groundSquares[z][x].shades[1] & 1)
        vertices[0].texture[2] = shadowLight;
    else
        vertices[0].texture[2] = groundSquares[z][x].shades[0] << 8;
    if (groundSquares[z][x + 1 & 127].shades[1] & 1)
        vertices[1].texture[2] = shadowLight;
    else
        vertices[1].texture[2] = groundSquares[z][x + 1 & 127].shades[0] << 8;
    if (groundSquares[z + 1 & 127][x + 1 & 127].shades[1] & 1)
        vertices[2].texture[2] = shadowLight;
    else
        vertices[2].texture[2] = groundSquares[z + 1 & 127][x + 1 & 127].shades[0] << 8;
    if (groundSquares[z + 1 & 127][x].shades[1] & 1)
        vertices[3].texture[2] = shadowLight;
    else
        vertices[3].texture[2] = groundSquares[z + 1 & 127][x].shades[0] << 8;
    lights[0] = groundCornerLight(x - cameraX, z - cameraZ);
    lights[1] = groundCornerLight(x - cameraX + 1, z - cameraZ);
    lights[2] = groundCornerLight(x - cameraX + 1, z - cameraZ + 1);
    lights[3] = groundCornerLight(x - cameraX, z - cameraZ + 1);
    {
        int unused;             /* a guess: something is handed over that nobody sets or reads */

        drawSquare(x, z, a, b, c, d, groundSquares[z][x].texture, 0, lights, &unused);
    }
}

/* The texture of a side of a box, on its four corners */
void setBoxTexture(BIGFACE *face, int texture)
{
    int d, a, b, c;

    setTex((int *)&groundTextures[texture & 0xfff]);
    a = face->v[0];
    b = face->v[1];
    c = face->v[2];
    d = face->v[3];
    if (textureSize == 256) {
        vertices[b].texture[0] = 0xffc000;
        vertices[b].texture[1] = 0xffc000;
        vertices[a].texture[0] = 0x4000;
        vertices[a].texture[1] = 0xffc000;
        vertices[d].texture[0] = 0x4000;
        vertices[d].texture[1] = 0x4000;
        vertices[c].texture[0] = 0xffc000;
        vertices[c].texture[1] = 0x4000;
    } else {
        vertices[b].texture[0] = 0xfe0000;
        vertices[b].texture[1] = 0xfe0000;
        vertices[a].texture[0] = 0x20000;
        vertices[a].texture[1] = 0xfe0000;
        vertices[d].texture[0] = 0x20000;
        vertices[d].texture[1] = 0x20000;
        vertices[c].texture[0] = 0xfe0000;
        vertices[c].texture[1] = 0x20000;
    }
    turnTexture(a, b, c, d, texture);
    setFaceDetail(a, b, c, d);
}

/* The point of a box's edge at a height; its light comes later */
void cutBoxEdge(int heightA, int heightB, int height, int a, int b, int to)
{
    VERTEX *p = &vertices[a], *q = &vertices[b], *r = &vertices[to];
    int part;

    part = (double)(height - heightA) / (heightB - heightA) * 65536.0;
    r->x = p->x + fixMul(part, q->x - p->x);
    r->y = p->y + fixMul(part, q->y - p->y);
    r->z = p->z + fixMul(part, q->z - p->z);
    r->texture[0] = p->texture[0] + fixMul(part, q->texture[0] - p->texture[0]);
    r->texture[1] = p->texture[1] + fixMul(part, q->texture[1] - p->texture[1]);
    r->fog = p->fog + fixMul(part, q->fog - p->fog);
    r->texture[2] = -1;
    r->sx = 0x80000000;
}

/* The light of such a point: the shadow's or, as -1, what the side gets. (It goes to 8 corners farther than the point is) */
void shadeBoxCorner(int x, int y, int z, int corner)
{
    VEC p;

    x &= 127;
    z &= 127;
    p.x = x << 19;
    p.y = y << 8;
    p.z = z << 19;
    if (isInShadow(&p))
        vertices[corner + 8].texture[2] = shadowLight;
    else
        vertices[corner + 8].texture[2] = -1;
}

/* A side of a box at the clouds: how high the two ends of its lower and its upper edge are */
void clipBoxAtSky(BIGFACE *face, int *low, int *high)
{
    int heights[16];

    if (eyeY >= 0) {
        heights[face->v[0]] = low[0];
        heights[face->v[1]] = low[1];
        heights[face->v[2]] = high[1];
        heights[face->v[3]] = high[0];
        clipAtSky(face, heights);
    }
}

/* A box: the corners 0 to 3 are its bottom's, 4 to 7 its top's. Of a side only what the next box and the ground, whose
   heights at the four corners are given, do not hide */
void drawBox3d(int x, int z, int cameraX, int cameraZ, BOXSQUARE *squares, int height0, int height1, int height2, int height3)
{
    BIGFACE face;
    CAMERA camera;
    VEC p;
    int bottom[2], top[2];
    BOXSQUARE *square, *next;
    int texture;
    int low, high, low2, high2, flags, height, light;
    int light0, light1, light2, light3, light4, light5, light6, light7;

    x &= 127;
    z &= 127;
    square = &squares[(z << 7) + x];
    low = square->bottom;
    high = square->top;
    if (low == high)
        return;
    camera.at.x = x << 19;
    camera.at.z = z << 19;
    camera.at.y = low << 8;
    setPlace((int *)&camera);
    p.x = 0;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x80000;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0;
    p.z = 0x80000;
    worldToView(3, &p);
    height = high - low << 8;
    p.x = 0;
    p.y = height;
    p.z = 0;
    worldToView(4, &p);
    vertices[2].x = vertices[1].x - vertices[0].x + vertices[3].x;
    vertices[2].y = vertices[1].y - vertices[0].y + vertices[3].y;
    vertices[2].z = vertices[1].z - vertices[0].z + vertices[3].z;
    projectCorner(2);
    vertices[5].x = vertices[1].x - vertices[0].x + vertices[4].x;
    vertices[5].y = vertices[1].y - vertices[0].y + vertices[4].y;
    vertices[5].z = vertices[1].z - vertices[0].z + vertices[4].z;
    projectCorner(5);
    vertices[6].x = vertices[3].x - vertices[0].x + vertices[5].x;
    vertices[6].y = vertices[3].y - vertices[0].y + vertices[5].y;
    vertices[6].z = vertices[3].z - vertices[0].z + vertices[5].z;
    projectCorner(6);
    vertices[7].x = vertices[3].x - vertices[0].x + vertices[4].x;
    vertices[7].y = vertices[3].y - vertices[0].y + vertices[4].y;
    vertices[7].z = vertices[3].z - vertices[0].z + vertices[4].z;
    projectCorner(7);
    flags = vertices[0].sx & vertices[1].sx & vertices[2].sx & vertices[3].sx & vertices[4].sx & vertices[5].sx & vertices[6].sx
        & vertices[7].sx;
    if (flags & 0x80000000 && flags & 255)
        return;
    vertices[0].texture[2] = square->shade & 1 ? shadowLight : -1;
    vertices[1].texture[2] = square->shade & 2 ? shadowLight : -1;
    vertices[2].texture[2] = square->shade & 4 ? shadowLight : -1;
    vertices[3].texture[2] = square->shade & 8 ? shadowLight : -1;
    vertices[4].texture[2] = square->shade & 16 ? shadowLight : -1;
    vertices[5].texture[2] = square->shade & 32 ? shadowLight : -1;
    vertices[6].texture[2] = square->shade & 64 ? shadowLight : -1;
    vertices[7].texture[2] = square->shade & 128 ? shadowLight : -1;
    p.x = x << 19;
    p.y = low << 8;
    p.z = z << 19;
    light0 = groundLightAt(&p);
    p.x += 0x80000;
    light1 = groundLightAt(&p);
    p.z += 0x80000;
    light2 = groundLightAt(&p);
    p.x -= 0x80000;
    light3 = groundLightAt(&p);
    p.y = high << 8;
    p.z -= 0x80000;
    light4 = groundLightAt(&p);
    p.x += 0x80000;
    light5 = groundLightAt(&p);
    p.z += 0x80000;
    light6 = groundLightAt(&p);
    p.x -= 0x80000;
    light7 = groundLightAt(&p);
    vertices[0].fog = fogOfVertex(0);
    vertices[1].fog = fogOfVertex(1);
    vertices[2].fog = fogOfVertex(2);
    vertices[3].fog = fogOfVertex(3);
    vertices[4].fog = fogOfVertex(4);
    vertices[5].fog = fogOfVertex(5);
    vertices[6].fog = fogOfVertex(6);
    vertices[7].fog = fogOfVertex(7);

    /* to the south */
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -1;
    face.distance = 0;
    if (faceSeen(&face.normalX)) {
        next = &squares[((z - 1 & 127) << 7) + x];
        low2 = next->bottom;
        high2 = next->top;
        if (low2 > low || high2 < high) {
            face.count = 4;
            face.v[0] = 0;
            face.v[1] = 1;
            texture = square->textures[0];
            face.v[2] = 5;
            face.v[3] = 4;
            setBoxTexture(&face, texture);
            memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
            bottom[0] = low;
            bottom[1] = low;
            top[0] = high;
            top[1] = high;
            if (low < height0 && low < height1) {
                cutBoxEdge(low, high, height0, 0, 4, 8);
                shadeBoxCorner(x, height0, z, 8);
                bottom[0] = height0;
                cutBoxEdge(low, high, height1, 1, 5, 9);
                shadeBoxCorner(x + 1, height1, z, 9);
                bottom[1] = height1;
            }
            if (low2 < high && high2 >= high) {
                cutBoxEdge(high, low, low2, 4, 0, 12);
                shadeBoxCorner(x, low2, z, 12);
                cutBoxEdge(high, low, low2, 5, 1, 13);
                shadeBoxCorner(x + 1, low2, z, 13);
                top[0] = low2;
                top[1] = low2;
            }
            if (high2 < high && high2 > low && low2 <= low) {
                cutBoxEdge(low, high, high2, 0, 4, 8);
                shadeBoxCorner(x, high2, z, 8);
                cutBoxEdge(low, high, high2, 1, 5, 9);
                shadeBoxCorner(x + 1, high2, z, 9);
                bottom[0] = high2;
                bottom[1] = high2;
            }
            face.v[0] = 8;
            face.v[1] = 9;
            face.v[2] = 13;
            face.v[3] = 12;
            light = lightAt(0, 0, -65535);
            if (vertices[8].texture[2] == -1)
                vertices[8].texture[2] = light;
            if (vertices[9].texture[2] == -1)
                vertices[9].texture[2] = light;
            if (vertices[13].texture[2] == -1)
                vertices[13].texture[2] = light;
            if (vertices[12].texture[2] == -1)
                vertices[12].texture[2] = light;
            vertices[8].texture[2] += light0;
            vertices[9].texture[2] += light1;
            vertices[13].texture[2] += light5;
            vertices[12].texture[2] += light4;
            if (eyeY >= 0) {
                int heights[16];

                heights[face.v[0]] = bottom[0];
                heights[face.v[1]] = bottom[1];
                heights[face.v[2]] = top[1];
                heights[face.v[3]] = top[0];
                clipAtSky(&face, heights);
            }
            drawBoxFace(&face);
        }
    }

    /* to the north */
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 1;
    face.distance = 0x80000;
    if (faceSeen(&face.normalX)) {
        next = &squares[((z + 1 & 127) << 7) + x];
        low2 = next->bottom;
        high2 = next->top;
        if (low2 > low || high2 < high) {
            face.count = 4;
            face.v[0] = 2;
            face.v[1] = 3;
            texture = square->textures[1];
            face.v[2] = 7;
            face.v[3] = 6;
            setBoxTexture(&face, texture);
            memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
            bottom[0] = low;
            bottom[1] = low;
            top[0] = high;
            top[1] = high;
            if (low < height2 && low < height3) {
                cutBoxEdge(low, high, height2, 2, 6, 10);
                shadeBoxCorner(x + 1, height2, z + 1, 10);
                bottom[0] = height2;
                cutBoxEdge(low, high, height3, 3, 7, 11);
                shadeBoxCorner(x, height3, z + 1, 11);
                bottom[1] = height3;
            }
            if (low2 < high && high2 >= high) {
                cutBoxEdge(high, low, low2, 6, 2, 14);
                shadeBoxCorner(x + 1, low2, z + 1, 14);
                cutBoxEdge(high, low, low2, 7, 3, 15);
                shadeBoxCorner(x, low2, z + 1, 15);
                top[0] = low2;
                top[1] = low2;
            }
            if (high2 < high && high2 > low && low2 <= low) {
                cutBoxEdge(low, high, high2, 2, 6, 10);
                shadeBoxCorner(x + 1, high2, z + 1, 10);
                cutBoxEdge(low, high, high2, 3, 7, 11);
                shadeBoxCorner(x, high2, z + 1, 11);
                bottom[0] = high2;
                bottom[1] = high2;
            }
            face.v[0] = 10;
            face.v[1] = 11;
            face.v[2] = 15;
            face.v[3] = 14;
            light = lightAt(0, 0, 65535);
            if (vertices[10].texture[2] == -1)
                vertices[10].texture[2] = light;
            if (vertices[11].texture[2] == -1)
                vertices[11].texture[2] = light;
            if (vertices[15].texture[2] == -1)
                vertices[15].texture[2] = light;
            if (vertices[14].texture[2] == -1)
                vertices[14].texture[2] = light;
            vertices[10].texture[2] += light2;
            vertices[11].texture[2] += light3;
            vertices[15].texture[2] += light7;
            vertices[14].texture[2] += light6;
            if (eyeY >= 0) {
                int heights[16];

                heights[face.v[0]] = bottom[0];
                heights[face.v[1]] = bottom[1];
                heights[face.v[2]] = top[1];
                heights[face.v[3]] = top[0];
                clipAtSky(&face, heights);
            }
            drawBoxFace(&face);
        }
    }

    /* to the east */
    face.normalX = 1;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0x80000;
    if (faceSeen(&face.normalX)) {
        next = &squares[(z << 7) + (x + 1 & 127)];
        low2 = next->bottom;
        high2 = next->top;
        if (low2 > low || high2 < high) {
            face.count = 4;
            face.v[0] = 1;
            face.v[1] = 2;
            texture = square->textures[2];
            face.v[2] = 6;
            face.v[3] = 5;
            setBoxTexture(&face, texture);
            memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
            bottom[0] = low;
            bottom[1] = low;
            top[0] = high;
            top[1] = high;
            if (low < height1 && low < height2) {
                cutBoxEdge(low, high, height1, 1, 5, 9);
                shadeBoxCorner(x + 1, height1, z, 9);
                bottom[0] = height1;
                cutBoxEdge(low, high, height2, 2, 6, 10);
                shadeBoxCorner(x + 1, height2, z + 1, 10);
                bottom[1] = height2;
            }
            if (low2 < high && high2 >= high) {
                cutBoxEdge(high, low, low2, 5, 1, 13);
                shadeBoxCorner(x + 1, low2, z, 13);
                cutBoxEdge(high, low, low2, 6, 2, 14);
                shadeBoxCorner(x + 1, low2, z + 1, 14);
                top[0] = low2;
                top[1] = low2;
            }
            if (high2 < high && high2 > low && low2 <= low) {
                cutBoxEdge(low, high, high2, 1, 5, 9);
                shadeBoxCorner(x + 1, high2, z, 9);
                cutBoxEdge(low, high, high2, 2, 6, 10);
                shadeBoxCorner(x + 1, high2, z + 1, 10);
                bottom[0] = high2;
                bottom[1] = high2;
            }
            face.v[0] = 9;
            face.v[1] = 10;
            face.v[2] = 14;
            face.v[3] = 13;
            light = lightAt(65535, 0, 0);
            if (vertices[9].texture[2] == -1)
                vertices[9].texture[2] = light;
            if (vertices[10].texture[2] == -1)
                vertices[10].texture[2] = light;
            if (vertices[14].texture[2] == -1)
                vertices[14].texture[2] = light;
            if (vertices[13].texture[2] == -1)
                vertices[13].texture[2] = light;
            vertices[9].texture[2] += light1;
            vertices[10].texture[2] += light2;
            vertices[14].texture[2] += light6;
            vertices[13].texture[2] += light5;
            if (eyeY >= 0) {
                int heights[16];

                heights[face.v[0]] = bottom[0];
                heights[face.v[1]] = bottom[1];
                heights[face.v[2]] = top[1];
                heights[face.v[3]] = top[0];
                clipAtSky(&face, heights);
            }
            drawBoxFace(&face);
        }
    }

    /* to the west */
    face.normalX = -1;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    if (faceSeen(&face.normalX)) {
        next = &squares[(z << 7) + (x - 1 & 127)];
        low2 = next->bottom;
        high2 = next->top;
        if (low2 > low || high2 < high) {
            face.count = 4;
            face.v[0] = 3;
            face.v[1] = 0;
            texture = square->textures[3];
            face.v[2] = 4;
            face.v[3] = 7;
            setBoxTexture(&face, texture);
            memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
            bottom[0] = low;
            bottom[1] = low;
            top[0] = high;
            top[1] = high;
            if (low < height0 && low < height3) {
                cutBoxEdge(low, high, height0, 0, 4, 8);
                shadeBoxCorner(x, height0, z, 8);
                bottom[0] = height0;
                cutBoxEdge(low, high, height3, 3, 7, 11);
                shadeBoxCorner(x, height3, z + 1, 11);
                bottom[1] = height3;
            }
            if (low2 < high && high2 >= high) {
                cutBoxEdge(high, low, low2, 4, 0, 12);
                shadeBoxCorner(x, low2, z, 12);
                cutBoxEdge(high, low, low2, 7, 3, 15);
                shadeBoxCorner(x, low2, z + 1, 15);
                top[0] = low2;
                top[1] = low2;
            }
            if (high2 < high && high2 > low && low2 <= low) {
                cutBoxEdge(low, high, high2, 0, 4, 8);
                shadeBoxCorner(x, high2, z, 8);
                cutBoxEdge(low, high, high2, 3, 7, 11);
                shadeBoxCorner(x, high2, z + 1, 11);
                bottom[0] = high2;
                bottom[1] = high2;
            }
            face.v[0] = 11;
            face.v[1] = 8;
            face.v[2] = 12;
            face.v[3] = 15;
            light = lightAt(-65535, 0, 0);
            if (vertices[11].texture[2] == -1)
                vertices[11].texture[2] = light;
            if (vertices[8].texture[2] == -1)
                vertices[8].texture[2] = light;
            if (vertices[12].texture[2] == -1)
                vertices[12].texture[2] = light;
            if (vertices[15].texture[2] == -1)
                vertices[15].texture[2] = light;
            vertices[11].texture[2] += light3;
            vertices[8].texture[2] += light0;
            vertices[12].texture[2] += light4;
            vertices[15].texture[2] += light7;
            if (eyeY >= 0) {
                int heights[16];

                heights[face.v[0]] = bottom[0];
                heights[face.v[1]] = bottom[1];
                heights[face.v[2]] = top[1];
                heights[face.v[3]] = top[0];
                clipAtSky(&face, heights);
            }
            drawBoxFace(&face);
        }
    }

    /* from above */
    face.normalX = 0;
    face.normalY = 1;
    face.normalZ = 0;
    face.distance = height;
    if (faceSeen(&face.normalX)) {
        texture = square->textures[4];
        memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
        face.count = 4;
        face.v[0] = 12;
        face.v[1] = 13;
        face.v[2] = 14;
        face.v[3] = 15;
        setBoxTexture(&face, texture);
        light = lightAt(0, 65535, 0);
        if (vertices[12].texture[2] == -1)
            vertices[12].texture[2] = light;
        if (vertices[13].texture[2] == -1)
            vertices[13].texture[2] = light;
        if (vertices[14].texture[2] == -1)
            vertices[14].texture[2] = light;
        if (vertices[15].texture[2] == -1)
            vertices[15].texture[2] = light;
        vertices[12].texture[2] += light4;
        vertices[13].texture[2] += light5;
        vertices[14].texture[2] += light6;
        vertices[15].texture[2] += light7;
        if (eyeY >= 0) {
            int heights[16];

            heights[face.v[0]] = high;
            heights[face.v[1]] = high;
            heights[face.v[2]] = high;
            heights[face.v[3]] = high;
            clipAtSky(&face, heights);
        }
        drawBoxFace(&face);
    }

    /* from below */
    face.normalX = 0;
    face.normalY = -1;
    face.normalZ = 0;
    face.distance = 0;
    if (faceSeen(&face.normalX)) {
        memcpy(&vertices[8], vertices, 8 * sizeof(VERTEX));
        face.count = 4;
        face.v[0] = 8;
        texture = square->textures[5];
        face.v[1] = 9;
        face.v[2] = 10;
        face.v[3] = 11;
        setBoxTexture(&face, texture);
        light = lightAt(0, -65535, 0);
        if (vertices[8].texture[2] == -1)
            vertices[8].texture[2] = light;
        if (vertices[9].texture[2] == -1)
            vertices[9].texture[2] = light;
        if (vertices[10].texture[2] == -1)
            vertices[10].texture[2] = light;
        if (vertices[11].texture[2] == -1)
            vertices[11].texture[2] = light;
        vertices[8].texture[2] += light0;
        vertices[9].texture[2] += light1;
        vertices[10].texture[2] += light2;
        vertices[11].texture[2] += light3;
        if (eyeY >= 0) {
            int heights[16];

            heights[face.v[0]] = low;
            heights[face.v[1]] = low;
            heights[face.v[2]] = low;
            heights[face.v[3]] = low;
            clipAtSky(&face, heights);
        }
        drawBoxFace(&face);
    }
}

void drawGroundBox(int x, int z, int cameraX, int cameraZ)
{
    int a, c, b, d;

    x &= 127;
    z &= 127;
    a = groundSquares[z][x].height;
    b = groundSquares[z][x + 1 & 127].height;
    c = groundSquares[z + 1 & 127][x + 1 & 127].height;
    d = groundSquares[z + 1 & 127][x].height;
    drawBox3d(x, z, cameraX, cameraZ, groundBoxes[0], a, b, c, d);
}

/* The corners of the squares around the camera of a cavern: its floor and its ceiling */
void viewCavernCorners(int x, int z)
{
    int x1, z1;
    CAMERA camera;
    VEC p, at;

    p.x = p.y = p.z = 0;
    for (z1 = z - 10; z1 <= z + 11; z1++)
        for (x1 = x - 10; x1 <= x + 11; x1++) {
            camera.at.x = x1 << 19;
            camera.at.z = z1 << 19;
            camera.at.y = cavernSquares[z1 & 127][x1 & 127].floor << 8;
            setPlace((int *)&camera);
            worldToView(0, &p);
            floorCorners[z1 - z + 10][x1 - x + 10] = vertices[0];
            at.x = camera.at.x;
            at.y = camera.at.y;
            at.z = camera.at.z;
            floorLights[z1 - z + 10][x1 - x + 10] = groundLightAt(&at);
            camera.at.y = cavernSquares[z1 & 127][x1 & 127].ceiling << 8;
            setPlace((int *)&camera);
            worldToView(0, &p);
            ceilingCorners[z1 - z + 10][x1 - x + 10] = vertices[0];
            at.x = camera.at.x;
            at.y = camera.at.y;
            at.z = camera.at.z;
            ceilingLights[z1 - z + 10][x1 - x + 10] = groundLightAt(&at);
        }
}

VEC cavernFloorCornerNormal(int x, int z)
{
    VEC n;

    n.x = SLOPE((cavernSquares[z & 127][x - 1 & 127].floor - cavernSquares[z & 127][x + 1 & 127].floor) / 2);
    n.y = 32;
    n.z = SLOPE((cavernSquares[z - 1 & 127][x & 127].floor - cavernSquares[z + 1 & 127][x & 127].floor) / 2);
    n = unitVectorFloat(&n);
    return n;
}

static int floorCornerLight(int x, int z)
{
    return floorLights[z + 10 & 127][x + 10 & 127];
}

/* The floor of a cavern, unless it has none or a box covers it */
void drawCavernFloor(int x, int z, int cameraX, int cameraZ)
{
    int lights[4], a, b, c, d, flags, gridX, gridZ, bottom, top;

    if (skyKind == 2)
        return;
    x &= 127;
    z &= 127;
    gridZ = z - cameraZ + 10 & 127;
    gridX = x - cameraX + 10 & 127;
    flags = floorCorners[gridZ + 1 & 127][gridX + 1 & 127].sx & floorCorners[gridZ + 1 & 127][gridX].sx & floorCorners[gridZ][gridX + 1 & 127].sx
        & floorCorners[gridZ][gridX].sx;
    if (flags & 0x80000000 && flags & 255)
        return;
    a = cavernSquares[z][x].floor;
    b = cavernSquares[z][x + 1 & 127].floor;
    c = cavernSquares[z + 1 & 127][x + 1 & 127].floor;
    d = cavernSquares[z + 1 & 127][x].floor;
    bottom = cavernBoxes[z][x].bottom;
    top = cavernBoxes[z][x].top;
    if (bottom != top && a >= bottom && b >= bottom && c >= bottom && d >= bottom && a <= top && b <= top && c <= top
        && d <= top)
        return;
    if (cavernSquares[z][x].ceiling == a && cavernSquares[z][x + 1 & 127].ceiling == b && cavernSquares[z + 1 & 127][x + 1 & 127].ceiling == c
        && cavernSquares[z + 1 & 127][x].ceiling == d)
        return;
    vertices[0] = floorCorners[gridZ][gridX];
    vertices[1] = floorCorners[gridZ][x - cameraX + 11 & 127];
    vertices[2] = floorCorners[z - cameraZ + 11 & 127][x - cameraX + 11 & 127];
    vertices[3] = floorCorners[z - cameraZ + 11 & 127][gridX];
    if (cavernSquares[z][x].shades[2] & 1)
        vertices[0].texture[2] = shadowLight;
    else
        vertices[0].texture[2] = cavernSquares[z][x].shades[0] << 8;
    if (cavernSquares[z][x + 1 & 127].shades[2] & 1)
        vertices[1].texture[2] = shadowLight;
    else
        vertices[1].texture[2] = cavernSquares[z][x + 1 & 127].shades[0] << 8;
    if (cavernSquares[z + 1 & 127][x + 1 & 127].shades[2] & 1)
        vertices[2].texture[2] = shadowLight;
    else
        vertices[2].texture[2] = cavernSquares[z + 1 & 127][x + 1 & 127].shades[0] << 8;
    if (cavernSquares[z + 1 & 127][x].shades[2] & 1)
        vertices[3].texture[2] = shadowLight;
    else
        vertices[3].texture[2] = cavernSquares[z + 1 & 127][x].shades[0] << 8;
    lights[0] = floorCornerLight(x - cameraX, z - cameraZ);
    lights[1] = floorCornerLight(x - cameraX + 1, z - cameraZ);
    lights[2] = floorCornerLight(x - cameraX + 1, z - cameraZ + 1);
    lights[3] = floorCornerLight(x - cameraX, z - cameraZ + 1);
    {
        int unused;             /* a guess: something is handed over that nobody sets or reads */

        drawSquare(x, z, a, b, c, d, cavernSquares[z][x].floorTexture, 0, lights, &unused);
    }
}

VEC cavernCeilingCornerNormal(int x, int z)
{
    VEC n;

    n.x = SLOPE((cavernSquares[z & 127][x + 1 & 127].ceiling - cavernSquares[z & 127][x - 1 & 127].ceiling) / 2);
    n.y = -32;
    n.z = SLOPE((cavernSquares[z + 1 & 127][x & 127].ceiling - cavernSquares[z - 1 & 127][x & 127].ceiling) / 2);
    n = unitVectorFloat(&n);
    return n;
}

static int ceilingCornerLight(int x, int z)
{
    return ceilingLights[z + 10 & 127][x + 10 & 127];
}

/* And its ceiling */
void drawCavernCeiling(int x, int z, int cameraX, int cameraZ)
{
    int lights[4], a, b, c, d, flags, gridX, gridZ;

    x &= 127;
    z &= 127;
    gridZ = z - cameraZ + 10 & 127;
    gridX = x - cameraX + 10 & 127;
    flags = ceilingCorners[gridZ + 1 & 127][gridX + 1 & 127].sx & ceilingCorners[gridZ + 1 & 127][gridX].sx & ceilingCorners[gridZ][gridX + 1 & 127].sx
        & ceilingCorners[gridZ][gridX].sx;
    if (flags & 0x80000000 && flags & 255)
        return;
    a = cavernSquares[z][x].ceiling;
    b = cavernSquares[z][x + 1 & 127].ceiling;
    c = cavernSquares[z + 1 & 127][x + 1 & 127].ceiling;
    d = cavernSquares[z + 1 & 127][x].ceiling;
    if (!(d | c | b | a))
        return;
    if (cavernSquares[z][x].floor == a && cavernSquares[z][x + 1 & 127].floor == b && cavernSquares[z + 1 & 127][x + 1 & 127].floor == c
        && cavernSquares[z + 1 & 127][x].floor == d)
        return;
    vertices[0] = ceilingCorners[gridZ][gridX];
    vertices[1] = ceilingCorners[gridZ][x - cameraX + 11 & 127];
    vertices[2] = ceilingCorners[z - cameraZ + 11 & 127][x - cameraX + 11 & 127];
    vertices[3] = ceilingCorners[z - cameraZ + 11 & 127][gridX];
    if (cavernSquares[z][x].shades[2] & 2)
        vertices[0].texture[2] = shadowLight;
    else
        vertices[0].texture[2] = cavernSquares[z][x].shades[1] << 8;
    if (cavernSquares[z][x + 1 & 127].shades[2] & 2)
        vertices[1].texture[2] = shadowLight;
    else
        vertices[1].texture[2] = cavernSquares[z][x + 1 & 127].shades[1] << 8;
    if (cavernSquares[z + 1 & 127][x + 1 & 127].shades[2] & 2)
        vertices[2].texture[2] = shadowLight;
    else
        vertices[2].texture[2] = cavernSquares[z + 1 & 127][x + 1 & 127].shades[1] << 8;
    if (cavernSquares[z + 1 & 127][x].shades[2] & 2)
        vertices[3].texture[2] = shadowLight;
    else
        vertices[3].texture[2] = cavernSquares[z + 1 & 127][x].shades[1] << 8;
    lights[0] = ceilingCornerLight(x - cameraX, z - cameraZ);
    lights[1] = ceilingCornerLight(x - cameraX + 1, z - cameraZ);
    lights[2] = ceilingCornerLight(x - cameraX + 1, z - cameraZ + 1);
    lights[3] = ceilingCornerLight(x - cameraX, z - cameraZ + 1);
    {
        int unused;             /* a guess: something is handed over that nobody sets or reads */

        drawSquare(x, z, a, b, c, d, cavernSquares[z][x].ceilingTexture, 1, lights, &unused);
    }
}

void drawCavernBox(int x, int z, int cameraX, int cameraZ)
{
    int a, b, c, d;

    x &= 127;
    z &= 127;
    a = cavernSquares[z][x].floor;
    b = cavernSquares[z][x + 1 & 127].floor;
    c = cavernSquares[z + 1 & 127][x + 1 & 127].floor;
    d = cavernSquares[z + 1 & 127][x].floor;
    drawBox3d(x, z, cameraX, cameraZ, cavernBoxes[0], a, b, c, d);
}

/* The square to draw each object with: the camera's own, or the side of it that is nearer (farther if it is above) */
void placeObjects(int x, int z)
{
    int toFirst, i, highX, highZ, x2, z2, toSecond;
    OBJECT *object;

    sortObjects();
    for (i = 0; i < objectCount; i++) {
        object = &objects[i];
        highX = computeGridX(object->at.x + object->low.x);
        highZ = computeGridZ(object->at.z + object->low.z);
        x2 = computeGridX(object->at.x + object->high.x);
        z2 = computeGridZ(object->at.z + object->high.z);
        if (highX > x && x > x2 || x < x2 && highX < x || !x)
            objectSquares[i].x = x;
        else {
            toFirst = abs(highX - x);
            toSecond = abs(x2 - x);
            if (object->at.y + object->low.y < eyeY) {
                if (toFirst < toSecond)
                    objectSquares[i].x = highX;
                else
                    objectSquares[i].x = x2;
            } else if (toFirst > toSecond)
                objectSquares[i].x = highX;
            else
                objectSquares[i].x = x2;
        }
        if (highZ > z && z > z2 || z < z2 && highZ < z || !z)
            objectSquares[i].z = z;
        else {
            toFirst = abs(highZ - z);
            toSecond = abs(z2 - z);
            if (object->at.y + object->low.y < eyeY) {
                if (toFirst < toSecond)
                    objectSquares[i].z = highZ;
                else
                    objectSquares[i].z = z2;
            } else if (toFirst > toSecond)
                objectSquares[i].z = highZ;
            else
                objectSquares[i].z = z2;
        }
    }
}

void drawSquareObjects(int x, int z, int cameraX, int cameraZ)
{
    int i;

    x &= 127;
    z = z & 127;
    for (i = 0; i < objectCount; i++)
        if (objectSquares[i].x == x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

/* For the briefing: everything of a square, above and below the ground */
void drawAllLayers(int x, int z, int cameraX, int cameraZ)
{
    if (eyeY < 0) {
        if (cavernHolesSeen) {
            drawGroundBox(x, z, cameraX, cameraZ);
            drawGroundTile(x, z, cameraX, cameraZ);
        }
        drawCavernFloor(x, z, cameraX, cameraZ);
        drawCavernCeiling(x, z, cameraX, cameraZ);
        drawCavernBox(x, z, cameraX, cameraZ);
    } else {
        if (groundHolesSeen) {
            drawCavernFloor(x, z, cameraX, cameraZ);
            drawCavernBox(x, z, cameraX, cameraZ);
            drawCavernCeiling(x, z, cameraX, cameraZ);
        }
        drawGroundTile(x, z, cameraX, cameraZ);
        drawGroundBox(x, z, cameraX, cameraZ);
    }
    drawSquareObjects(x, z, cameraX, cameraZ);
}

/* The objects of a square that are higher than y, and those that are lower */
void groundObjectsAbove(int x, int z, int y)
{
    int i;

    x &= 127;
    z &= 127;
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > 0 && objects[i].at.y > y && objectSquares[i].x == x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

void groundObjectsBelow(int x, int z, int y)
{
    int i;

    x &= 127;
    z &= 127;
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > 0 && y > objects[i].at.y && objectSquares[i].x == x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

/* A square of the ground with its box and its objects, if it is less than 12 squares away: what is nearer to the camera
   comes last */
void drawGroundAndObjects(int x, int z, int cameraX, int cameraZ)
{
    int low, high, middle;
    int dx = x - cameraX, dz = z - cameraZ;

    if (dx * dx + dz * dz > 121)
        return;
    x &= 127;
    z &= 127;
    low = groundBoxes[z][x].bottom << 8;
    high = groundBoxes[z][x].top << 8;
    middle = (high - low) / 2 + low;
    if (high == low) {
        drawGroundTile(x, z, cameraX, cameraZ);
        groundObjectsAbove(x, z, 0);
    } else {
        drawGroundTile(x, z, cameraX, cameraZ);
        if (low <= eyeY && high >= eyeY) {
            groundObjectsBelow(x, z, middle);
            groundObjectsAbove(x, z, middle);
            drawGroundBox(x, z, cameraX, cameraZ);
        } else if (high < eyeY) {
            groundObjectsBelow(x, z, middle);
            drawGroundBox(x, z, cameraX, cameraZ);
            groundObjectsAbove(x, z, middle);
        } else {
            groundObjectsAbove(x, z, middle);
            drawGroundBox(x, z, cameraX, cameraZ);
            groundObjectsBelow(x, z, middle);
        }
    }
}

/* The ground around the camera, from far to near: the squares at a distance of ten, then nine ... */
void drawGroundRings(int x, int z)
{
    int ring, n;

    setLightVector(currentLevel.lightVector.x, currentLevel.lightVector.y, currentLevel.lightVector.z);
    setAmbientLight(currentLevel.ambientLight);
    shadowLight = currentLevel.ambientLight;
    for (n = 10; n > 0; n--) {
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

void drawGroundAlone(void)
{
    int n;

    n = objectCount;
    objectCount = 0;
    drawGround();
    objectCount = n;
}

void drawObjectsAlone(void)
{
    int i;

    sortObjects();
    for (i = 0; i < objectCount; i++)
        drawObject(&objects[i]);
}

/* The same as above for a cavern: its objects are those below 0 */
void cavernObjectsBelow(int x, int z, int y)
{
    int i;

    x &= 127;
    z &= 127;
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y <= 0 && y > objects[i].at.y && objectSquares[i].x == x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

void cavernObjectsAbove(int x, int z, int y)
{
    int i;

    x &= 127;
    z &= 127;
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y <= 0 && y < objects[i].at.y && objectSquares[i].x == x && objectSquares[i].z == z)
            drawObject(&objects[i]);
}

void drawCavernAndObjects(int x, int z, int cameraX, int cameraZ)
{
    int low, high, middle;
    int dx = x - cameraX, dz = z - cameraZ;

    if (dx * dx + dz * dz > 121)
        return;
    if (!cavernSquareSeen(x, z))
        return;
    x &= 127;
    z &= 127;
    low = cavernBoxes[z][x].bottom << 8;
    high = cavernBoxes[z][x].top << 8;
    middle = (high - low) / 2 + low;
    if (high == low) {
        drawCavernFloor(x, z, cameraX, cameraZ);
        drawCavernCeiling(x, z, cameraX, cameraZ);
        cavernObjectsBelow(x, z, 0);
    } else {
        drawCavernFloor(x, z, cameraX, cameraZ);
        drawCavernCeiling(x, z, cameraX, cameraZ);
        if (eyeY >= low && eyeY <= high) {
            cavernObjectsBelow(x, z, middle);
            cavernObjectsAbove(x, z, middle);
            drawCavernBox(x, z, cameraX, cameraZ);
        } else if (eyeY > high) {
            cavernObjectsBelow(x, z, middle);
            drawCavernBox(x, z, cameraX, cameraZ);
            cavernObjectsAbove(x, z, middle);
        } else {
            cavernObjectsAbove(x, z, middle);
            drawCavernBox(x, z, cameraX, cameraZ);
            cavernObjectsBelow(x, z, middle);
        }
    }
}

/* The cavern around the camera; its light is the one of the end boss */
void drawCavernRings(int x, int z)
{
    int ring, n;

    setLightVector(currentLevel.bossLightVector.x, currentLevel.bossLightVector.y, currentLevel.bossLightVector.z);
    setAmbientLight(currentLevel.bossAmbientLight);
    shadowLight = currentLevel.bossAmbientLight;
    for (n = 10; n > 0; n--) {
        drawCavernAndObjects(x + n, z + n, x, z);
        drawCavernAndObjects(x - n, z + n, x, z);
        drawCavernAndObjects(x - n, z - n, x, z);
        drawCavernAndObjects(x + n, z - n, x, z);
        for (ring = n - 1; ring > 0; ring--) {
            drawCavernAndObjects(x - ring, z + n, x, z);
            drawCavernAndObjects(x + ring, z + n, x, z);
            drawCavernAndObjects(x - ring, z - n, x, z);
            drawCavernAndObjects(x + ring, z - n, x, z);
            drawCavernAndObjects(x - n, z + ring, x, z);
            drawCavernAndObjects(x + n, z + ring, x, z);
            drawCavernAndObjects(x - n, z - ring, x, z);
            drawCavernAndObjects(x + n, z - ring, x, z);
        }
        drawCavernAndObjects(x, z + n, x, z);
        drawCavernAndObjects(x, z - n, x, z);
        drawCavernAndObjects(x - n, z, x, z);
        drawCavernAndObjects(x + n, z, x, z);
    }
    drawCavernAndObjects(x, z, x, z);
}

/* Is there a hole between the ground and the cavern near the camera, and can one see it? Where the ground is 0 high there
   is none, and a cavern whose ceiling is 0 high is open. Close to them everything is drawn at once */
void findHoles(void)
{
    int x, z, x1, z1, x2, z2, y, found;
    CAMERA camera;
    VEC p;

    x = computeGridX(eyeX);
    z = computeGridZ(eyeZ);
    groundHolesSeen = 0;
    cavernHolesSeen = 0;
    p.x = p.y = p.z = 0;
    groundHoles = 0;
    cavernHoles = 0;
    y = eyeY / 256 / 128;
    if (y <= 6 && y >= -6) {
        found = 0;
        for (z1 = z - 10; z1 <= z + 10; z1++)
            for (x1 = x - 10; x1 <= x + 10; x1++)
                if (!groundSquares[z1 & 127][x1 & 127].height && !cavernSquares[z1 & 127][x1 & 127].ceiling) {
                    found = 1;
                    break;
                }
        if (found) {
            groundHolesSeen = 1;
            cavernHolesSeen = 1;
            groundHoles = 1;
            cavernHoles = 1;
        }
        return;
    }
    for (z2 = z - 10; z2 <= z + 10; z2++)
        for (x2 = x - 10; x2 <= x + 10; x2++) {
            int column = x2 & 127, row = z2 & 127;

            if (!groundSquares[row][column].height && !groundHolesSeen) {
                camera.at.x = x2 << 19;
                camera.at.z = z2 << 19;
                camera.at.y = 0;
                setPlace((int *)&camera);
                worldToView(0, &p);
                if (!(vertices[0].sx & 0x80000000))
                    groundHolesSeen++;
                groundHoles++;
            }
            if (!cavernSquares[row][column].ceiling && !cavernHolesSeen) {
                camera.at.x = x2 << 19;
                camera.at.z = z2 << 19;
                camera.at.y = 0;
                setPlace((int *)&camera);
                worldToView(0, &p);
                if (!(vertices[0].sx & 0x80000000))
                    cavernHolesSeen++;
                cavernHoles++;
            }
        }
}

/* Everything around the camera: first the side of the ground where it is not, if there is a hole to see it through */
void drawGround(void)
{
    int x, n, z, ring;

    x = computeGridX(eyeX);
    z = computeGridZ(eyeZ);
    placeObjects(x, z);
    drawSkyBehind();
    if (eyeY > 0) {
        viewGroundCorners(x, z);
        if (groundHolesSeen)
            viewCavernCorners(x, z);
    } else {
        viewCavernCorners(x, z);
        if (cavernHolesSeen)
            viewGroundCorners(x, z);
    }
    if (briefing) {
        for (n = 10; n > 0; n--) {
            drawAllLayers(x + n, z + n, x, z);
            drawAllLayers(x - n, z + n, x, z);
            drawAllLayers(x - n, z - n, x, z);
            drawAllLayers(x + n, z - n, x, z);
            for (ring = n - 1; ring > 0; ring--) {
                drawAllLayers(x - ring, z + n, x, z);
                drawAllLayers(x + ring, z + n, x, z);
                drawAllLayers(x - ring, z - n, x, z);
                drawAllLayers(x + ring, z - n, x, z);
                drawAllLayers(x - n, z + ring, x, z);
                drawAllLayers(x + n, z + ring, x, z);
                drawAllLayers(x - n, z - ring, x, z);
                drawAllLayers(x + n, z - ring, x, z);
            }
            drawAllLayers(x, z + n, x, z);
            drawAllLayers(x, z - n, x, z);
            drawAllLayers(x - n, z, x, z);
            drawAllLayers(x + n, z, x, z);
        }
        drawAllLayers(x, z, x, z);
    } else if (eyeY > 0) {
        if (groundHolesSeen)
            drawCavernRings(x, z);
        drawGroundRings(x, z);
    } else {
        if (cavernHolesSeen)
            drawGroundRings(x, z);
        drawCavernRings(x, z);
    }
}

/* How high the ground is */
int groundHeight(unsigned z, unsigned x)
{
    int heightC, slopeZ, heightB, heightD, x0, fractionX, fractionZ, slopeX, heightA;
    int z0;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionZ < fractionX) {
            heightA = groundSquares[z0][x0].height << 8;
            heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
            heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            slopeX = heightB - heightA;
            slopeZ = heightC - heightB;
            return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightA = groundSquares[z0][x0].height << 8;
        heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
        heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
        slopeX = heightC - heightD;
        slopeZ = heightD - heightA;
        return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    } else {
        fractionX = 65536 - fractionX;
        if (fractionX > fractionZ) {
            heightA = groundSquares[z0][x0].height << 8;
            heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
            heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
            slopeX = heightA - heightB;
            slopeZ = heightD - heightA;
            return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
        heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
        heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
        slopeX = heightD - heightC;
        slopeZ = heightC - heightB;
        return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    }
}

/* Which way the ground looks */
VEC groundNormal(unsigned z, unsigned x)
{
    VEC normal;
    int fractionX, fractionZ, x0, z0, heightA, heightB, heightC, heightD;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = groundSquares[z0][x0].height << 8;
            heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
            heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            normal.x = heightA - heightB;
            normal.y = 0x80000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightA = groundSquares[z0][x0].height << 8;
            heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
            normal.x = heightD - heightC;
            normal.y = 0x80000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    } else {
        if (65536 - fractionX > fractionZ) {
            heightA = groundSquares[z0][x0].height << 8;
            heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
            heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
            normal.x = heightA - heightB;
            normal.y = 0x80000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightB = groundSquares[z0][x0 + 1 & 127].height << 8;
            heightC = groundSquares[z0 + 1 & 127][x0 + 1 & 127].height << 8;
            heightD = groundSquares[z0 + 1 & 127][x0].height << 8;
            normal.x = heightD - heightC;
            normal.y = 0x80000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    }
}

/* The same for the floor of the cavern */
VEC cavernFloorNormal(unsigned z, unsigned x)
{
    VEC normal;
    int fractionX, fractionZ, x0, z0, heightA, heightB, heightC, heightD;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].floor << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            normal.x = heightA - heightB;
            normal.y = 0x80000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightA = cavernSquares[z0][x0].floor << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            normal.x = heightD - heightC;
            normal.y = 0x80000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    } else {
        if (65536 - fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].floor << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            normal.x = heightA - heightB;
            normal.y = 0x80000;
            normal.z = heightA - heightD;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            normal.x = heightD - heightC;
            normal.y = 0x80000;
            normal.z = heightB - heightC;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    }
}

/* The ceiling looks down */
VEC cavernCeilingNormal(unsigned z, unsigned x)
{
    VEC normal;
    int fractionX, fractionZ, x0, z0, heightA, heightB, heightC, heightD;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].ceiling << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            normal.x = heightB - heightA;
            normal.y = -0x80000;
            normal.z = heightC - heightB;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightA = cavernSquares[z0][x0].ceiling << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            normal.x = heightC - heightD;
            normal.y = -0x80000;
            normal.z = heightD - heightA;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    } else {
        if (65536 - fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].ceiling << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            normal.x = heightB - heightA;
            normal.y = -0x80000;
            normal.z = heightD - heightA;
            normal = unitVectorFloat(&normal);
            return normal;
        } else {
            heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            normal.x = heightC - heightD;
            normal.y = -0x80000;
            normal.z = heightC - heightB;
            normal = unitVectorFloat(&normal);
            return normal;
        }
    }
}

VEC getGridSquare(int x, int z)
{
    VEC square;

    square.x = (x & 0x7f80000) >> 19;
    square.y = 0;
    square.z = (z & 0x7f80000) >> 19;
    return square;
}

int computeGridX(unsigned x)
{
    return (x & 0x3f80000) >> 19;
}

int computeGridZ(unsigned z)
{
    return (z & 0x3f80000) >> 19;
}

/* What is above a point: the ceiling (3) or a box in the cavern (4), a box on the ground (1), or nothing. 2: the point is
   below the floor. On the edge of two squares the one with the higher box counts */
int layerAbove(unsigned z, unsigned x, int y)
{
    int x0, z0, height, layer;
    short bottom;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    height = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        layer = 2;
        if (cavernSquares[z0][x0].floor < height) {
            bottom = cavernBoxes[z0][x0].bottom;
            if (bottom > height && cavernBoxes[z0][x0].top != bottom)
                return 4;
            return 3;
        }
    } else {
        if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        layer = -1;
        if (groundBoxes[z0][x0].bottom > height && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
            layer = 1;
    }
    return layer;
}

int layerAt(unsigned z, unsigned x, int y)
{
    return layerBelow(z, x, y);
}

/* What is below a point: the ground (0), a box on it (1), the floor of the cavern (2), a box on that (4). 3: neither, or
   the ground has a hole here */
int layerBelow(unsigned z, unsigned x, int y)
{
    int layer, height, x0, z0;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    height = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        if (cavernBoxes[z0][x0].bottom < height && cavernBoxes[z0][x0].top != cavernBoxes[z0][x0].bottom)
            return 4;
        if (cavernSquares[z0][x0].floor < height)
            layer = 3;
        else
            layer = 2;
        return layer;
    }
    if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
        x0 = x0 - 1 & 127;
    if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
        z0 = z0 - 1 & 127;
    if (groundBoxes[z0][x0].bottom < height && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
        return 1;
    if (groundHeight(z, x))
        return 0;
    return 3;
}

/* How high the floor of the cavern is */
int cavernHeight(unsigned z, unsigned x)
{
    int z0, heightD, heightB, heightA, fractionX, x0, slopeZ, slopeX, heightC, fractionZ;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].floor << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
            slopeX = heightB - heightA;
            slopeZ = heightC - heightB;
            return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightA = cavernSquares[z0][x0].floor << 8;
        heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
        heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
        slopeZ = heightD - heightA;
        slopeX = heightC - heightD;
        return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    } else {
        fractionX = 65536 - fractionX;
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].floor << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
            slopeX = heightA - heightB;
            slopeZ = heightD - heightA;
            return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightB = cavernSquares[z0][x0 + 1 & 127].floor << 8;
        heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].floor << 8;
        heightD = cavernSquares[z0 + 1 & 127][x0].floor << 8;
        slopeX = heightD - heightC;
        slopeZ = heightC - heightB;
        return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    }
}

/* How high its ceiling is */
int cavernTop(unsigned z, unsigned x)
{
    int x0, heightA, heightC, heightD, fractionX, z0, fractionZ, heightB, slopeX, slopeZ;

    fractionX = mulDiv(x & 0x7ffff, 65536, 0x80000);
    fractionZ = mulDiv(z & 0x7ffff, 65536, 0x80000);
    x0 = x >> 19 & 127;
    z0 = z >> 19 & 127;
    if ((x0 & 1) == (z0 & 1)) {
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].ceiling << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
            slopeX = heightB - heightA;
            slopeZ = heightC - heightB;
            return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightA = cavernSquares[z0][x0].ceiling << 8;
        heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
        heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
        slopeX = heightC - heightD;
        slopeZ = heightD - heightA;
        return heightA + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    } else {
        fractionX = 65536 - fractionX;
        if (fractionX > fractionZ) {
            heightA = cavernSquares[z0][x0].ceiling << 8;
            heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
            heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
            slopeX = heightA - heightB;
            slopeZ = heightD - heightA;
            return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
        }
        heightB = cavernSquares[z0][x0 + 1 & 127].ceiling << 8;
        heightC = cavernSquares[z0 + 1 & 127][x0 + 1 & 127].ceiling << 8;
        heightD = cavernSquares[z0 + 1 & 127][x0].ceiling << 8;
        slopeX = heightD - heightC;
        slopeZ = heightC - heightB;
        return heightB + fixMul(slopeX, fractionX) + fixMul(slopeZ, fractionZ);
    }
}

/* How high the thing below a point is */
int heightBelow(unsigned z, unsigned x, int y)
{
    int x0, z0, height;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    height = y / 256;
    if (y < 0) {
        if (x0 << 19 == x && cavernBoxes[z0][x0].top < cavernBoxes[z0][x0 - 1 & 127].top)
            x0 = x0 - 1 & 127;
        if (z0 << 19 == z && cavernBoxes[z0][x0].top < cavernBoxes[z0 - 1 & 127][x0].top)
            z0 = z0 - 1 & 127;
        if (cavernBoxes[z0][x0].bottom < height && cavernBoxes[z0][x0].top != cavernBoxes[z0][x0].bottom)
            return cavernBoxes[z0][x0].top << 8;
        return cavernHeight(z, x);
    }
    if (x0 << 19 == x && groundBoxes[z0][x0].top < groundBoxes[z0][x0 - 1 & 127].top)
        x0 = x0 - 1 & 127;
    if (z0 << 19 == z && groundBoxes[z0][x0].top < groundBoxes[z0 - 1 & 127][x0].top)
        z0 = z0 - 1 & 127;
    if (groundBoxes[z0][x0].bottom < height && groundBoxes[z0][x0].top != groundBoxes[z0][x0].bottom)
        return groundBoxes[z0][x0].top << 8;
    height = groundHeight(z, x);
    if (!height)
        height = cavernHeight(z, x);
    return height;
}

int heightBelowPoint(VEC *point)
{
    return heightBelow(point->z, point->x, point->y);
}

/* How high the thing above a point is; worldTop: the sky. */
int ceilingHeight(z, x, y)
unsigned z, x;
int y;
{
    int x0, z0, h, low;

    x0 = (x & 0x3f80000) >> 19;
    z0 = (z & 0x3f80000) >> 19;
    h = y / 256;
    if (y > 0) {
        low = groundBoxes[z0][x0].bottom;
        if (low > h)
            return low << 8;
        return worldTop;
    }
    low = cavernBoxes[z0][x0].bottom;
    if (low > h)
        return low << 8;
    h = cavernTop(z, x);
    if (!h)
        h = worldTop;
    return h;
}

int heightAbovePoint(VEC *point)
{
    return ceilingHeight(point->z, point->x, point->y);
}

/* How far one square's number is from another's: seven bits with their sign. Nothing calls these two; areNextSquares counts
   the same way. The names are ours */
int squaresApartX(char a, char b)
{
    char apart = a - b << 1 >> 1;

    return apart;
}

int squaresApartZ(char a, char b)
{
    char apart = a - b << 1 >> 1;

    return apart;
}

/* The light of every corner by the way the ground looks there, and what is in the shadow: for each box a bit for each of
   its eight corners */
void shadeGround(void)
{
    int z, x;
    VEC p;

    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++) {
            setLightVector(currentLevel.lightVector.x, currentLevel.lightVector.y, currentLevel.lightVector.z);
            setAmbientLight(currentLevel.ambientLight);
            p = groundCornerNormal(x, z);
            groundSquares[z][x].shades[0] = lightAt(p.x, p.y, p.z) >> 8;
            p.x = x << 19;
            p.y = groundSquares[z][x].height << 8;
            p.z = z << 19;
            groundSquares[z][x].shades[1] = isInShadow(&p);
            if (groundBoxes[z][x].bottom != groundBoxes[z][x].top) {
                groundBoxes[z][x].shade = 0;
                p.x = x << 19;
                p.y = groundBoxes[z][x].bottom << 8;
                p.z = z << 19;
                groundBoxes[z][x].shade |= isInShadow(&p);
                p.x = x + 1 << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 1;
                p.z = z + 1 << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 2;
                p.x = x << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 3;
                p.x = x << 19;
                p.y = groundBoxes[z][x].top << 8;
                p.z = z << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 4;
                p.x = x + 1 << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 5;
                p.z = z + 1 << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 6;
                p.x = x << 19;
                groundBoxes[z][x].shade |= isInShadow(&p) << 7;
            }
            setLightVector(currentLevel.bossLightVector.x, currentLevel.bossLightVector.y, currentLevel.bossLightVector.z);
            setAmbientLight(currentLevel.bossAmbientLight);
            p = cavernFloorCornerNormal(x, z);
            cavernSquares[z][x].shades[0] = lightAt(p.x, p.y, p.z) >> 8;
            p.x = x << 19;
            p.y = cavernSquares[z][x].floor << 8;
            p.z = z << 19;
            cavernSquares[z][x].shades[2] = isInShadow(&p);
            p = cavernCeilingCornerNormal(x, z);
            cavernSquares[z][x].shades[1] = lightAt(p.x, p.y, p.z) >> 8;
            p.x = x << 19;
            p.y = cavernSquares[z][x].ceiling << 8;
            p.z = z << 19;
            cavernSquares[z][x].shades[2] |= isInShadow(&p) << 1;
            if (cavernBoxes[z][x].top != cavernBoxes[z][x].bottom) {
                cavernBoxes[z][x].shade = 0;
                p.x = x << 19;
                p.y = cavernBoxes[z][x].bottom << 8;
                p.z = z << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p);
                p.x = x + 1 << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 1;
                p.z = z + 1 << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 2;
                p.x = x << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 3;
                p.x = x << 19;
                p.y = cavernBoxes[z][x].top << 8;
                p.z = z << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 4;
                p.x = x + 1 << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 5;
                p.z = z + 1 << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 6;
                p.x = x << 19;
                cavernBoxes[z][x].shade |= isInShadow(&p) << 7;
            }
        }
    shadowLight = getAmbientLight();
}

/* The last place on the way from one point to another that is not in the ground, in 32 steps */
VEC lastFreePoint(VEC *from, VEC *to)
{
    int ceiling;
    int i;
    int below;
    VEC step, p;

    step.x = (to->x - from->x) / 32;
    step.y = (to->y - from->y) / 32;
    step.z = (to->z - from->z) / 32;
    p = *from;
    for (i = 1; i < 32; i++) {
        p.x += step.x;
        p.y += step.y;
        p.z += step.z;
        below = heightBelow(p.z, p.x, p.y);
        if (p.y < below) {
            p.x -= step.x;
            p.y -= step.y;
            p.z -= step.z;
            return p;
        }
        ceiling = ceilingHeight(p.z, p.x, p.y);
        if (p.y > ceiling) {
            p.x -= step.x;
            p.y -= step.y;
            p.z -= step.z;
            return p;
        }
    }
    return p;
}

VEC keepOutOfGround(VEC *from, VEC *to)
{
    int height;

    height = heightBelow(to->z, to->x, to->y);
    if (height > to->y)
        return lastFreePoint(from, to);
    height = ceilingHeight(to->z, to->x, to->y);
    if (to->y > height)
        return lastFreePoint(from, to);
    return *to;
}

void forgetGroundTypes(void)
{
    groundTypeCount = 0;
}

void writeGroundTypes(void)
{
    char name[16], *p;
    int i;
    FILE *f;

    strcpy(name, currentLevel.files[3]);
    p = strchr(name, '.');
    strcpy(p, ".tty");
    f = openFile("data", name, "wt");
    if (!f)
        error("Unable to save ground type list");
    fprintf(f, "%d\n", groundTypeCount);
    for (i = 0; i < groundTypeCount; i++)
        fprintf(f, "%s,%d\n", groundTypes[i].name, groundTypes[i].kind);
    fclose(f);
}

/* The kind of the texture below a point */
int groundTypeBelow(VEC *point)
{
    int layer, x0, z0, n;

    layer = layerBelow(point->z, point->x, point->y);
    z0 = (point->z & 0x3f80000) >> 19;
    x0 = (point->x & 0x3f80000) >> 19;
    switch (layer) {
    case 0:
        n = groundSquares[z0][x0].texture;
        break;
    case 1:
        n = groundBoxes[z0][x0].textures[4];
        break;
    case 2:
        n = cavernSquares[z0][x0].floorTexture;
        break;
    case 3:
        n = cavernSquares[z0][x0].ceilingTexture;
        break;
    case 4:
        n = cavernBoxes[z0][x0].textures[4];
        break;
    }
    return textureTypes[n & 0xfff];
}
