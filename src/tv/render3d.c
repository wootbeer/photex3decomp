/* Draws a model: a list of commands, each a number and its data. Each function returns where the next one is. */
#include "game.h"
#include "double.h"
int faceVertices[16];
VEC *modelVertices;
/* declared by address */
extern int lineCount, polygonCount, drawingShadow, flatModels, viewBottom, viewTop, viewRight, viewLeft, faceColor,
    penColor, faceLight;
void initTexture();
void killTexture();
void projectVertex();
int *setTex(int *);
void scaleTextureCorners();
void drawLine();
void playSFX();
void rightClip();
void leftClip();
void topClip();
void botClip();
void clipPoly();
void divideCorners();
void computeZbuffer();
void displayClippedPoly();
int clearDepthRectangle();
void worldToView();
void drawModel();
void drawLine3D();

extern void (*lineFunction)();

VEC normalizeVector(VEC *);
void lineFlat(), lineLit(), linePerspective16(), linePerspective32(), lineShadow(), lineDepthFlat(), lineDepth(), lineSky16(),
    lineSky32(), lineSky8(), lineFog16(), lineFog32(), lineFogMasked(), lineMaskedPerspective();
void lineShaded(), lineNothing(), lineMasked(), lineFogFlat(), lineMixed();

void lineDepthPerspective();

/* The commands of a model. The original's names were as short: the first 23 have 144 or 145 letters together (docs/LINK.md) */
int *badType(int *), *setPlace(int *), *turnAll(int *), *lightUp(int *),
    *setUV(int *), *flatFace(int *), *shadeFace(int *), *litFace(int *), *noFace(int *),
    *subModel(int *), *color(int *), *doModel(int *), *byPlane(int *), *litUV(int *),
    *maskFace(int *), *move(int *), *maskUV(int *), *jump(int *), *resize(int *),
    *persp(int *), *lines(int *), *wipe(int *), *drawDepthFaceUV(int *), *drawDepthFlatFace(int
    *), *displayZbufferFace(int *), *skipFace(int *), *skipPairs(int *), *setAnimatedTexture(int *), *drawLitFaceUV2(int *),
    *setVertexColors(int *), *keyFrame(int *), *drawMixedFace(int *), *drawDepthPerspectiveFace(int *);
int *(*modelCommands[])(int *) = {
    badType, setPlace, turnAll, lightUp, setUV, flatFace, shadeFace,
    litFace, noFace, subModel, color, doModel, byPlane, setTex, litUV,
    maskFace, move, maskUV, jump, badType, resize, persp,
    lines, wipe, drawDepthFaceUV, drawDepthFlatFace, displayZbufferFace, skipFace, skipPairs, setAnimatedTexture,
    drawLitFaceUV2, setVertexColors, keyFrame, drawMixedFace, drawDepthPerspectiveFace
};
int shadesDark[] = { 0, 0, 32, 64, 144, 152, 160, 168, 176, 184, 0, 0, 240, 255, 0, 216 };
int shadesLight[] = { 31, 15, 63, 95, 151, 159, 167, 175, 183, 191, 7, 24, 240, 255, 0, 216 };
int emptyModel[] = { 0 };
int ambientLight = 0x8000;

void init3d(void)
{
    printf("Initialize 3D graphics system\n");
    initTexture();
}

void freeTextures(void)
{
    killTexture();
}

int *badType(int *command)
{
    error("Bad MRGL struct");
    return command;
}

int *setPlace(int *command)
{
    viewX = ((eyeX << 4) - (command[1] << 4)) >> 4;
    viewY = ((eyeY << 4) - (command[2] << 4)) >> 4;
    viewZ = ((eyeZ << 4) - (command[3] << 4)) >> 4;
    return command + 4;
}

int *turnAll(int *command)
{
    int i;
    VEC *angles = (VEC *)(command + 3);

    lineCount = 0;
    polygonCount = 0;
    modelVertices = angles;
    for (i = 0; i < command[2]; i++)
        worldToView(command[1] + i, angles++);
    return command + 3 + command[2] * 3;
}

/* Does a face with this normal look at the camera? */
int facesCamera(int *command)
{
    return fixMul(viewX, command[0]) + fixMul(viewY, command[1]) + fixMul(viewZ, command[2]) >= command[3] / 65536;
}

void setAmbientLight(int light)
{
    ambientLight = light;
}

int getAmbientLight(void)
{
    return ambientLight;
}

int lightAt(int x, int y, int z)
{
    int n = -(fixMul(viewA, x) + fixMul(viewB, y) + fixMul(viewC, z));

    if (n < 0)
        n = 0;
    if (n > 65535)
        n = 65535;
    return (fixMul(65535 - ambientLight, n) + ambientLight) & 65535;
}

int shadeColor(int shade, int light)
{
    int color;

    if (shade < 0)
        shade = -shade;
    else
        shade = shadesDark[shade] + fixMul(shadesLight[shade] - shadesDark[shade], light);
    color = (shade << 8) + shade;
    color += shade << 16;
    color += shade << 24;
    return color;
}

int *lightUp(int *command)
{
    int i;
    VEC *angles = (VEC *)(command + 3);

    for (i = 0; i < command[2]; i++)
        vertices[command[1] + i].texture[0] = lightAt(angles[i].x, angles[i].y, angles[i].z) * 31;
    return command + 3 + command[2] * 3;
}

int *setUV(int *command)
{
    int i;
    struct { int u, v; } *uv = (void *)(command + 3);

    for (i = 0; i < command[2]; i++) {
        vertices[command[1] + i].texture[0] = uv[i].u;
        vertices[command[1] + i].texture[1] = uv[i].v;
    }
    return command + 3 + command[2] * 2;
}

int *flatFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineFlat;
        faceLight = lightAt(command[2], command[3], command[4]);
        penColor = shadeColor(faceColor, faceLight);
        clipPoly(command[1], corners);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *shadeFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineShaded;
        clipPoly(command[1], corners);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *litFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *noFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineNothing;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

/* A model inside another: at p[5..7], turned by the angles p[2..4], p[1] bytes further on */
int *subModel(int *command)
{
    int sinP, cosP, sinB, cosB, sinH, cosH, old00, old01, old02, old10, old11, old12, old20, old21, old22;
    int r00, r10, r20, r01, r11, r21, r02, r12, r22, oldX, oldY, oldZ, oldA, oldB, oldC, x, y, z;

    oldX = viewX;
    oldY = viewY;
    oldZ = viewZ;
    oldA = viewA;
    oldB = viewB;
    oldC = viewC;
    old00 = m00;
    old01 = m01;
    old02 = m02;
    old10 = m10;
    old11 = m11;
    old12 = m12;
    old20 = m20;
    old21 = m21;
    old22 = m22;
    x = oldX - command[5];
    y = oldY - command[6];
    z = oldZ - command[7];
    sinP = sine(command[2]);
    cosP = cosine(command[2]);
    sinB = sine(command[3]);
    cosB = cosine(command[3]);
    sinH = sine(command[4]);
    cosH = cosine(command[4]);
    r00 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    r01 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    r02 = fixMul(sinH, cosP);
    r10 = fixMul(sinB, cosP);
    r11 = fixMul(cosB, cosP);
    r12 = -sinP;
    r20 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    r21 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    r22 = fixMul(cosH, cosP);
    viewX = fixMul(x, r00) + fixMul(y, r10) + fixMul(z, r20);
    viewY = fixMul(x, r01) + fixMul(y, r11) + fixMul(z, r21);
    viewZ = fixMul(x, r02) + fixMul(y, r12) + fixMul(z, r22);
    viewA = fixMul(oldA, r00) + fixMul(oldB, r10) + fixMul(oldC, r20);
    viewB = fixMul(oldA, r01) + fixMul(oldB, r11) + fixMul(oldC, r21);
    viewC = fixMul(oldA, r02) + fixMul(oldB, r12) + fixMul(oldC, r22);
    m00 = fixMul(r00, old00) + fixMul(r10, old10) + fixMul(r20, old20);
    m01 = fixMul(r00, old01) + fixMul(r10, old11) + fixMul(r20, old21);
    m02 = fixMul(r00, old02) + fixMul(r10, old12) + fixMul(r20, old22);
    m10 = fixMul(r01, old00) + fixMul(r11, old10) + fixMul(r21, old20);
    m11 = fixMul(r01, old01) + fixMul(r11, old11) + fixMul(r21, old21);
    m12 = fixMul(r01, old02) + fixMul(r11, old12) + fixMul(r21, old22);
    m20 = fixMul(r02, old00) + fixMul(r12, old10) + fixMul(r22, old20);
    m21 = fixMul(r02, old01) + fixMul(r12, old11) + fixMul(r22, old21);
    m22 = fixMul(r02, old02) + fixMul(r12, old12) + fixMul(r22, old22);
    drawModel((int *)((char *)command + command[1]));
    m00 = old00;
    m01 = old01;
    m02 = old02;
    m10 = old10;
    m11 = old11;
    m12 = old12;
    m20 = old20;
    m21 = old21;
    m22 = old22;
    viewX = oldX;
    viewY = oldY;
    viewZ = oldZ;
    viewA = oldA;
    viewB = oldB;
    viewC = oldC;
    return command + 8;
}

int *color(int *command)
{
    faceColor = command[1];
    return command + 2;
}

int *doModel(int *command)
{
    drawModel((char *)command + command[1]);
    return command + 2;
}

int *byPlane(int *command)
{
    if (facesCamera(command + 1)) {
        drawModel((char *)command + command[6]);
        return (int *)((char *)command + command[5]);
    } else {
        drawModel((char *)command + command[5]);
        return (int *)((char *)command + command[6]);
    }
}

int *litUV(int *command)
{
    int i, n, *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corners[i];
            vertices[corners[i]].texture[0] = corners[i + 1];
            vertices[corners[i]].texture[1] = corners[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1] * 3;
}

int *maskFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineMasked;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

/* A part of the model, somewhere else */
int *move(int *command)
{
    int x = viewX, y = viewY, z = viewZ;

    viewX = x - command[2];
    viewY = y - command[3];
    viewZ = z - command[4];
    drawModel((char *)command + command[1]);
    viewX = x;
    viewY = y;
    viewZ = z;
    return command + 5;
}

int *maskUV(int *command)
{
    int i, n, *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineMasked;
        faceLight = lightAt(command[2], command[3], command[4]);
        penColor = shadeColor(faceColor, faceLight);
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corners[i];
            vertices[corners[i]].texture[0] = corners[i + 1];
            vertices[corners[i]].texture[1] = corners[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1] * 3;
}

int *jump(int *command)
{
    return (int *)((char *)command + command[1]);
}

int *resize(int *command)
{
    viewX = fixMul(viewX, command[1]);
    viewY = fixMul(viewY, command[1]);
    viewZ = fixMul(viewZ, command[1]);
    return command + 2;
}

int *persp(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        if (screenWidth == 320)
            lineFunction = linePerspective16;
        else
            lineFunction = linePerspective32;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *lines(int *command)
{
    int i, *corners = command + 2;
    VERTEX from, to;

    penColor = shadesLight[faceColor];
    for (i = 0; i < command[1] - 1; i++) {
        from = vertices[corners[i]];
        to = vertices[corners[i + 1]];
        drawLine3D(from, to);
    }
    return command + 2 + command[1];
}

/* Narrows the window to what these vertices cover; with nothing to see, the model ends here */
int *wipe(int *command)
{
    int n, i, right = viewRight << 16, left = viewLeft << 16, bottom = viewBottom << 16, top = viewTop << 16;
    VERTEX *corner;

    for (i = 0; i < command[2]; i++) {
        corner = &vertices[command[1] + i];
        if (corner->sx == -1) {
            if (corner->x >= corner->z)
                left = scaleX + centerX;
            n = -corner->z;
            if (corner->x <= n)
                right = centerX - scaleX;
            if (corner->y >= corner->z)
                bottom = scaleY + centerY;
            if (corner->y <= -corner->z)
                top = centerY - scaleY;
        } else {
            if (right > corner->sx)
                right = corner->sx;
            if (left < corner->sx)
                left = corner->sx;
            if (bottom > corner->sy)
                bottom = corner->sy;
            if (top < corner->sy)
                top = corner->sy;
        }
    }
    right >>= 16;
    left >>= 16;
    bottom >>= 16;
    top >>= 16;
    if (left == viewLeft || top == viewTop || right == viewRight || bottom == viewBottom)
        return emptyModel;
    clearDepthRectangle(right, left, bottom, top);
    return command + 3;
}

int *drawDepthFaceUV(int *command)
{
    int i, n, *corners = command + 6;

    if (facesCamera(command + 2)) {
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        if (drawingShadow)
            lineFunction = lineShadow;
        else if (!flatModels)
            lineFunction = lineDepth;
        else {
            lineFunction = lineDepthFlat;
            penColor = shadeColor(faceColor, faceLight);
        }
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corners[i];
            vertices[corners[i]].texture[0] = corners[i + 1];
            vertices[corners[i]].texture[1] = corners[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        computeZbuffer();
        displayClippedPoly();
    }
    return command + 6 + command[1] * 3;
}

int *drawDepthPerspectiveFace(int *command)
{
    int i, n, *corners = command + 6;

    if (facesCamera(command + 2)) {
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        if (drawingShadow)
            lineFunction = lineShadow;
        else if (!flatModels)
            lineFunction = lineDepthPerspective;
        else {
            lineFunction = lineDepthFlat;
            penColor = shadeColor(faceColor, faceLight);
        }
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corners[i];
            vertices[corners[i]].texture[0] = corners[i + 1];
            vertices[corners[i]].texture[1] = corners[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1] * 3;
}

int *drawDepthFlatFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        if (drawingShadow)
            lineFunction = lineShadow;
        else
            lineFunction = lineDepthFlat;
        faceLight = lightAt(command[2], command[3], command[4]);
        penColor = shadeColor(faceColor, faceLight);
        clipPoly(command[1], corners);
        computeZbuffer();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *displayZbufferFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineDepth;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        computeZbuffer();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *skipFace(int *command)
{
    return command + 6 + command[1];
}

int *skipPairs(int *command)
{
    return (int *)((char *)command + 24 + command[1] * 8);
}

int *drawSkyFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky16;
        else
            lineFunction = lineSky32;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *displayCloudPolygon(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky8;
        else
            lineFunction = lineSky16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        if (screenWidth == 320)
            lineFunction = lineFog16;
        else
            lineFunction = lineFog32;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFlatFogFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineFogFlat;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

/* A texture of several pictures */
int *setAnimatedTexture(int *command)
{
    int n;
    char *name;
    struct { int kind, loaded; char name[16]; } texture;

    command[5] += frameTime;
    n = command[5] / command[4] % command[2];
    if (n != command[3]) {
        command[6] = 1;
        command[3] = n;
    }
    texture.loaded = 0;
    name = (char *)(command + 7) + command[3] * 32;
    strcpy(texture.name, name);
    setTex(&texture);
    if (command[6]) {
        command[6] = 0;
        name += 16;
        if (*name)
            playSFX(name);
    }
    return (int *)((char *)command + command[2] * 32 + 28);
}

int *drawLitFaceUV2(int *command)
{
    int i, n, *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corners[i];
            vertices[corners[i]].texture[0] = corners[i + 1];
            vertices[corners[i]].texture[1] = corners[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1] * 3;
}

int *setVertexColors(int *command)
{
    int i, *corners = command + 3;

    for (i = 0; i < command[2]; i++)
        vertices[command[1] + i].texture[0] = *corners++ << 16;
    return command + 3 + command[2];
}

int *drawMixedFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineMixed;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawLitFaceAny(int *command)
{
    int *corners;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawPerspectiveFaceAny(int *command)
{
    int *corners;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corners = command + 6;
    if (facesCamera(command + 2)) {
        if (screenWidth == 320)
            lineFunction = linePerspective16;
        else
            lineFunction = linePerspective32;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogMaskedFace(int *command)
{
    int *corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineFogMasked;
        faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawMaskedPerspectiveFace(int *command)
{
    int *corners;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corners = command + 6;

    if (facesCamera(command + 2)) {
        lineFunction = lineMaskedPerspective;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(command[1], corners);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

void drawModel(int *command)
{
    int next, nextCommand, n;

    if (command)
        for (;;) {
            n = *command;
            if (!n || 0 > n || 34 < n)
                break;
            next = modelCommands[n](command);
            nextCommand = next;
            command = nextCommand;
        }
}

/* Draws a line between two points, cut off at the edges of the window */
void drawLine3D(VERTEX a, VERTEX b)
{
    VERTEX clipped;
    int i;

    for (i = 0; i < 2; i++) {
        if (b.x > b.z) {
            rightClip(&a, &b, &clipped);
            b = clipped;
        }
        if (-b.z > b.x) {
            leftClip(&a, &b, &clipped);
            b = clipped;
        }
        if (b.y > b.z) {
            topClip(&a, &b, &clipped);
            b = clipped;
        }
        if (-b.z > b.y) {
            botClip(&a, &b, &clipped);
            b = clipped;
        }
        if (a.x > a.z) {
            rightClip(&b, &a, &clipped);
            a = clipped;
        }
        if (-a.z > a.x) {
            leftClip(&b, &a, &clipped);
            a = clipped;
        }
        if (a.y > a.z) {
            topClip(&b, &a, &clipped);
            a = clipped;
        }
        if (-a.z > a.y) {
            botClip(&b, &a, &clipped);
            a = clipped;
        }
    }
    if (a.x < a.z && -a.z < a.x && a.y < a.z && -a.z < a.y && b.x < b.z && -b.z < b.x && b.y < b.z && -b.z < b.y) {
        vertices[2046] = a;
        vertices[2047] = b;
        projectVertex(2046);
        projectVertex(2047);
        drawLine(vertices[2046].sx >> 16, vertices[2046].sy >> 16, vertices[2047].sx >> 16, vertices[2047].sy >> 16);
    }
}
