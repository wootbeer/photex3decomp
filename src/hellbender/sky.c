/* sky.c: what is behind the ground: clouds, drawn from below or from above, or stars */

#include "game.h"

#define SKY 0
#define STARS 1
#define SPACE 2

int skyHeight = 0x800000, cloudThickness = 0x20000, skyIsBright = 0;
struct { int kind, id; char name[16]; } skyTexture;
VEC stars[2000];
int starTones[2000];
int skyU, skyV;

static char brightSky[64 * 64], normalSky[64 * 64];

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

/* The sky and its colours; "stars.vox" and "space.vox" are black ones */
void loadSky(char *name, char *palette, int height)
{
    int i;
    FILE *f;

    if (!strcmp(name, "stars.vox")) {
        skyKind = STARS;
        for (i = 240; i < 256; i++) {
            currentPalette[i][0] = 0;
            currentPalette[i][1] = 0;
            currentPalette[i][2] = 0;
        }
    } else if (!strcmp(name, "space.vox")) {
        skyKind = SPACE;
        for (i = 240; i < 256; i++) {
            currentPalette[i][0] = 0;
            currentPalette[i][1] = 0;
            currentPalette[i][2] = 0;
        }
    } else {
        skyKind = SKY;
        f = openFile("art", palette, "rb");
        if (!f)
            error("Unable to open sky.act");
        fseek(f, 576, 1);
        fread(&currentPalette[240], 48, 1, f);
        fclose(f);
        strcpy(skyTexture.name, name);
        skyTexture.id = -1;
        setTex((int *)&skyTexture);
        setTextureDetail(65535);
        initBrightSky();
    }
    skyHeight = height << 15;
}

/* How much of a place in the sky disappears in the haze */
int skyFog(int x, int y, int z)
{
    int away;

    away = distance(x, y, z, eyeX, eyeY, eyeZ);
    if (away < 0x1000000)
        return 0;
    away -= 0x1000000;
    if (away > 0x1000000)
        away = 0x1000000;
    return mulDiv(away, 65535, 0x1000000);
}

void setSkyFog(int x, int z)
{
    int px, py, pz, fog;

    px = x << 23;
    py = skyHeight;
    pz = z << 23;
    fog = skyFog(px, py, pz);
    vertices[0].fog = fog;
    px = x + 1 << 23;
    pz = z << 23;
    fog = skyFog(px, py, pz);
    vertices[1].fog = fog;
    px = x + 1 << 23;
    pz = z + 1 << 23;
    fog = skyFog(px, py, pz);
    vertices[2].fog = fog;
    px = x << 23;
    pz = z + 1 << 23;
    fog = skyFog(px, py, pz);
    vertices[3].fog = fog;
}

/* The clouds as 9 x 9 squares, each as large as 16 x 16 of the ground */
void drawSkySquares(void)
{
    FACE face;
    CAMERA camera;
    VEC p;
    int x, z, i, eyeSquareX, eyeSquareZ;

    eyeSquareX = computeGridX(eyeX) / 16;
    eyeSquareZ = computeGridZ(eyeZ) / 16;
    vertices[1].texture[0] = 0;
    vertices[1].texture[1] = 0;
    vertices[2].texture[0] = 0;
    vertices[2].texture[1] = 0xffffff;
    vertices[3].texture[0] = 0xffffff;
    vertices[3].texture[1] = 0xffffff;
    vertices[0].texture[0] = 0xffffff;
    vertices[0].texture[1] = 0;
    vertices[0].texture[2] = 65535;
    vertices[1].texture[2] = 65535;
    vertices[2].texture[2] = 65535;
    vertices[3].texture[2] = 65535;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    setTex((int *)&skyTexture);
    setTextureDetail(65535);
    for (x = eyeSquareX - 4; x <= eyeSquareX + 4; x++)
        for (z = eyeSquareZ - 4; z <= eyeSquareZ + 4; z++) {
            camera.at.x = x << 23;
            camera.at.y = skyHeight;
            camera.at.z = z << 23;
            setPlace(&camera);
            p.x = 0;
            p.y = 0;
            p.z = 0;
            worldToView(0, &p);
            p.x = 0x800000;
            p.y = 0;
            p.z = 0;
            worldToView(1, &p);
            p.x = 0x800000;
            p.y = 0;
            p.z = 0x800000;
            worldToView(2, &p);
            p.x = 0;
            p.y = 0;
            p.z = 0x800000;
            worldToView(3, &p);
            i = vertices[0].sx & vertices[1].sx & vertices[2].sx & vertices[3].sx;
            if (!(i & 0x80000000) || !(i & 255)) {
                setSkyFog(x, z);
                drawFogShadedFace(&face);
            }
        }
}

/* The clouds, seen from below */
void drawSkyTexture(void)
{
    int u;
    FACE face;
    CAMERA camera;
    VEC corner;

    u = skyU + fixMul(currentLevel.cloudSpeedX, frameTime) & 0xffffff;
    skyU = u;
    skyV = skyV + fixMul(currentLevel.cloudSpeedZ, frameTime) & 0xffffff;
    if (!direct3DActive && textureResolution) {
        if (cavernHoles || groundHoles)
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
        vertices[0].texture[0] = skyU + 0x3fffffff;
        vertices[0].texture[1] = skyV + 0x3fffffff;
        vertices[1].texture[0] = skyU - 0x3fffffff;
        vertices[1].texture[1] = skyV + 0x3fffffff;
        vertices[2].texture[0] = skyU - 0x3fffffff;
        vertices[2].texture[1] = skyV - 0x3fffffff;
        vertices[3].texture[0] = skyU + 0x3fffffff;
        vertices[3].texture[1] = skyV - 0x3fffffff;
        face.count = 4;
        face.normalX = 0;
        face.normalY = -1;
        face.normalZ = 0;
        face.distance = 0;
        face.v[0] = 0;
        face.v[1] = 1;
        face.v[2] = 2;
        face.v[3] = 3;
        setTex((int *)&skyTexture);
        setTextureDetail(65535);
        drawSkyFace(&face);
        if (!cavernHoles && !groundHoles) {
            camera.at.x = eyeX;
            camera.at.y = 0;
            camera.at.z = eyeZ;
            setPlace(&camera);
            corner.x = 0x500000;
            corner.y = 0;
            corner.z = 0x500000;
            worldToView(4, &corner);
            corner.x = -0x500000;
            corner.y = 0;
            corner.z = 0x500000;
            worldToView(5, &corner);
            corner.x = -0x500000;
            corner.y = 0;
            corner.z = -0x500000;
            worldToView(6, &corner);
            corner.x = 0x500000;
            corner.y = 0;
            corner.z = -0x500000;
            worldToView(7, &corner);
            flatColor = 13;
            face.count = 4;
            face.normalX = 0;
            face.normalY = 0;
            face.normalZ = 0;
            face.distance = 0;
            face.v[0] = 0;
            face.v[1] = 1;
            face.v[2] = 5;
            face.v[3] = 4;
            flatFace(&face);
            face.v[0] = 0;
            face.v[1] = 4;
            face.v[2] = 7;
            face.v[3] = 3;
            flatFace(&face);
            face.v[0] = 2;
            face.v[1] = 3;
            face.v[2] = 7;
            face.v[3] = 6;
            flatFace(&face);
            face.v[0] = 1;
            face.v[1] = 2;
            face.v[2] = 6;
            face.v[3] = 5;
            flatFace(&face);
        }
    } else {
        clearWindow(-1);
        drawSkySquares();
    }
}

void fillSky(void)
{
    clearWindow(-1);
}

/* A sky of one colour, and the ground under it, a box around the camera without a lid */
void drawColorSky(void)
{
    FACE face;
    CAMERA camera;
    VEC corner;
    int y;

    camera.at.x = eyeX;
    camera.at.y = worldTop;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewX >>= 12;
    viewY >>= 12;
    viewZ >>= 12;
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
    flatColor = 12;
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
    y = 0;
    if (cavernHoles || groundHoles)
        y = -0x7f80;
    camera.at.x = eyeX;
    camera.at.y = y << 8;
    camera.at.z = eyeZ;
    setPlace(&camera);
    corner.x = 0x500000;
    corner.y = 0;
    corner.z = 0x500000;
    worldToView(4, &corner);
    corner.x = -0x500000;
    corner.y = 0;
    corner.z = 0x500000;
    worldToView(5, &corner);
    corner.x = -0x500000;
    corner.y = 0;
    corner.z = -0x500000;
    worldToView(6, &corner);
    corner.x = 0x500000;
    corner.y = 0;
    corner.z = -0x500000;
    worldToView(7, &corner);
    flatColor = 13;
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    flatFace(&face);
    face.v[0] = 0;
    face.v[1] = 4;
    face.v[2] = 7;
    face.v[3] = 3;
    flatFace(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    flatFace(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    flatFace(&face);
    camera.at.x = eyeX;
    camera.at.y = 0;
    camera.at.z = eyeZ;
    setPlace(&camera);
    viewZ = 0;
    viewY = 0;
    viewX = 0;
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
    VEC *point;
    int depth;
    int i, x, y, z, screenX, screenY;

    clearWindow(0);
    relockFrame();
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    point = stars;
    for (i = 0; i < 1000; i++) {
        x = point->x - viewX;
        y = point->y - viewY;
        z = point->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    penColor = starTones[i];
                    drawPoint3D(screenX, screenY, depth);
                }
            }
        }
        point++;
    }
}

/* Stars above and, mirrored, below too, unless the camera is in a cavern */
void drawSpace(void)
{
    int i, x, y, z, screenX, screenY, depth;
    VEC *point;

    if (ceilingHeight(eyeZ, eyeX, eyeY) < worldTop && heightBelow(eyeZ, eyeX, eyeY) > -0x380000) {
        clearWindow(0);
        relockFrame();
        return;
    }
    point = stars;
    drawSkyStars();
    relockFrame();
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    for (i = 0; i < 1000; i++) {
        x = point->z - viewX;
        y = -(point->y + viewY);
        z = point->x - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    penColor = starTones[i];
                    drawPoint3D(screenX, screenY, depth);
                }
            }
        }
        point++;
    }
}

/* The stars, some of them */
void drawSomeStars(void)
{
    int i, y, x, z, screenY, screenX, depth;
    VEC *point;

    relockFrame();
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    point = stars;
    for (i = 0; i < 1000; i++) {
        x = point->x - viewX;
        y = point->y - viewY;
        z = point->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    penColor = starTones[i];
                    drawPoint3D(screenX, screenY, depth);
                }
            }
        }
        point++;
    }
}

void drawAllStars(void)
{
    VEC *point;
    int screenY, i, y, x, screenX, depth, oldY, oldX, oldZ, z;

    relockFrame();
    oldX = viewX;
    oldY = viewY;
    oldZ = viewZ;
    viewX = 0;
    viewY = 0;
    viewZ = 0;
    point = stars;
    for (i = 0; i < 2000; i++) {
        x = point->x - viewX;
        y = point->y - viewY;
        z = point->z - viewZ;
        depth = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
        if (depth > 0) {
            screenY = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
            if (screenY > -depth && screenY < depth) {
                screenX = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
                if (screenX > -depth && screenX < depth) {
                    penColor = starTones[i];
                    drawPoint3D(screenX, screenY, depth);
                }
            }
        }
        point++;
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

    skyU += fixMul(currentLevel.cloudSpeedX, frameTime);
    skyV += fixMul(currentLevel.cloudSpeedZ, frameTime);
    if (!direct3DActive && textureResolution) {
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
        vertices[0].texture[0] = skyU + 0x3fffffff;
        vertices[0].texture[1] = skyV + 0x3fffffff;
        vertices[1].texture[0] = skyU;
        vertices[1].texture[1] = skyV + 0x3fffffff;
        vertices[2].texture[0] = skyU;
        vertices[2].texture[1] = skyV;
        vertices[3].texture[0] = skyU + 0x3fffffff;
        vertices[3].texture[1] = skyV;
        face.count = 4;
        face.normalX = 0;
        face.normalY = 1;
        face.normalZ = 0;
        face.distance = 0;
        face.v[0] = 0;
        face.v[1] = 1;
        face.v[2] = 2;
        face.v[3] = 3;
        setTex((int *)&skyTexture);
        setTextureDetail(65535);
        displayCloudPolygon(&face);
    } else {
        clearWindow(-1);
        drawSkySquares();
    }
    camera.at.x = eyeX;
    camera.at.y = worldTop * 2;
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
    flatColor = 12;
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
    corner.z = 0x7ffff;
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

/* The sky, before the ground is drawn */
void drawSkyBehind(void)
{
    if (eyeY <= 0 && !cavernHoles && !groundHoles) {
        clearWindow(-1);
        return;
    }
    if (skyKind == SKY) {
        if (skyHeight - cloudThickness > eyeY) {
            if (skyTextureFlag)
                drawSkyTexture();
            else
                drawColorSky();
        } else if (skyHeight + cloudThickness < eyeY)
            drawCloudsBelow();
        else
            clearWindow(-1);
    } else if (skyKind == STARS)
        drawSkyStars();
    else
        drawSpace();
}

/* A frame round the picture */
void drawFrame(void)
{
    penColor = 4;
    drawLine(viewLeft, viewTop, viewRight, viewTop);
    drawLine(viewLeft, viewBottom, viewRight, viewBottom);
    drawLine(viewLeft, viewTop, viewLeft, viewBottom);
    drawLine(viewRight, viewTop, viewRight, viewBottom);
}

/* A second picture of the sky, as bright as its colours allow, for lightning */
void initBrightSky(void)
{
    int x, y, r, g, b, c;
    unsigned char *from;
    char s[80];

    setTex((int *)&skyTexture);
    setTextureDetail(65535);
    if (textureSize > 64) {
        sprintf(s, "initBrightSky: sky textures cannot be %dx%d", textureSize, textureSize);
        error(s);
    }
    for (y = 0; y < textureSize; y++) {
        from = texturePage + (textureV >> 16 << 8) + (textureU >> 16) + (y << 8);
        for (x = 0; x < textureSize; from++, x++) {
            c = *from;
            normalSky[y * textureSize + x] = c;
            r = currentPalette[c][0];
            g = currentPalette[c][1];
            b = currentPalette[c][2];
            brighten(&r, &g, &b, 65536);
            c = nearestColor(r, g, b, 0, 255);
            brightSky[y * textureSize + x] = c;
        }
    }
}

void setTexturePicture(int *texture, char *from)
{
    int y;

    setTex(texture);
    for (y = 0; y < textureSize; y++) {
        memcpy(texturePage + (textureV >> 16 << 8) + (textureU >> 16) + (y << 8), from, textureSize);
        from += textureSize;
    }
    textureChanged(texture);
}

void showBrightSky(void)
{
    if (skyIsBright != 1) {
        setTexturePicture((int *)&skyTexture, brightSky);
        skyIsBright = 1;
    }
}

void showNormalSky(void)
{
    if (skyIsBright) {
        setTexturePicture((int *)&skyTexture, normalSky);
        skyIsBright = 0;
    }
}

/* A colour amount / 65536 brighter, but no part of it above 255 and all by as much */
void brighten(int *red, int *green, int *blue, int amount)
{
    int most;

    most = amount;
    if (fixMul(amount + 65536, *red) > 255) {
        int n;
        n = mulDiv(255, 65536, *red) - 65536;
        if (n < amount)
            most = n;
    }
    if (fixMul(amount + 65536, *green) > 255) {
        int n;
        n = mulDiv(255, 65536, *green) - 65536;
        if (n < most)
            most = n;
    }
    if (fixMul(amount + 65536, *blue) > 255) {
        int n;
        n = mulDiv(255, 65536, *blue) - 65536;
        if (n < most)
            most = n;
    }
    *red = fixMul(most + 65536, *red);
    *green = fixMul(most + 65536, *green);
    *blue = fixMul(most + 65536, *blue);
}
