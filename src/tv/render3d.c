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

int *badType(int *p)
{
    error("Bad MRGL struct");
    return p;
}

int *setPlace(int *p)
{
    viewX = ((eyeX << 4) - (p[1] << 4)) >> 4;
    viewY = ((eyeY << 4) - (p[2] << 4)) >> 4;
    viewZ = ((eyeZ << 4) - (p[3] << 4)) >> 4;
    return p + 4;
}

int *turnAll(int *p)
{
    int i;
    VEC *v = (VEC *)(p + 3);

    lineCount = 0;
    polygonCount = 0;
    modelVertices = v;
    for (i = 0; i < p[2]; i++)
        worldToView(p[1] + i, v++);
    return p + 3 + p[2] * 3;
}

/* Does a face with this normal look at the camera? */
int facesCamera(int *p)
{
    return fixMul(viewX, p[0]) + fixMul(viewY, p[1]) + fixMul(viewZ, p[2]) >= p[3] / 65536;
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

int shadeColor(int a, int light)
{
    int color;

    if (a < 0)
        a = -a;
    else
        a = shadesDark[a] + fixMul(shadesLight[a] - shadesDark[a], light);
    color = (a << 8) + a;
    color += a << 16;
    color += a << 24;
    return color;
}

int *lightUp(int *p)
{
    int i;
    VEC *v = (VEC *)(p + 3);

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].texture[0] = lightAt(v[i].x, v[i].y, v[i].z) * 31;
    return p + 3 + p[2] * 3;
}

int *setUV(int *p)
{
    int i;
    struct { int u, v; } *q = (void *)(p + 3);

    for (i = 0; i < p[2]; i++) {
        vertices[p[1] + i].texture[0] = q[i].u;
        vertices[p[1] + i].texture[1] = q[i].v;
    }
    return p + 3 + p[2] * 2;
}

int *flatFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineFlat;
        faceLight = lightAt(p[2], p[3], p[4]);
        penColor = shadeColor(faceColor, faceLight);
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *shadeFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineShaded;
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *litFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *noFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineNothing;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

/* A model inside another: at p[5..7], turned by the angles p[2..4], p[1] bytes further on */
int *subModel(int *p)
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
    x = oldX - p[5];
    y = oldY - p[6];
    z = oldZ - p[7];
    sinP = sine(p[2]);
    cosP = cosine(p[2]);
    sinB = sine(p[3]);
    cosB = cosine(p[3]);
    sinH = sine(p[4]);
    cosH = cosine(p[4]);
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
    drawModel((int *)((char *)p + p[1]));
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
    return p + 8;
}

int *color(int *p)
{
    faceColor = p[1];
    return p + 2;
}

int *doModel(int *p)
{
    drawModel((char *)p + p[1]);
    return p + 2;
}

int *byPlane(int *p)
{
    if (facesCamera(p + 1)) {
        drawModel((char *)p + p[6]);
        return (int *)((char *)p + p[5]);
    } else {
        drawModel((char *)p + p[5]);
        return (int *)((char *)p + p[6]);
    }
}

int *litUV(int *p)
{
    int i, n, *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1] * 3;
}

int *maskFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineMasked;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

/* A part of the model, somewhere else */
int *move(int *p)
{
    int x = viewX, y = viewY, z = viewZ;

    viewX = x - p[2];
    viewY = y - p[3];
    viewZ = z - p[4];
    drawModel((char *)p + p[1]);
    viewX = x;
    viewY = y;
    viewZ = z;
    return p + 5;
}

int *maskUV(int *p)
{
    int i, n, *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineMasked;
        faceLight = lightAt(p[2], p[3], p[4]);
        penColor = shadeColor(faceColor, faceLight);
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1] * 3;
}

int *jump(int *p)
{
    return (int *)((char *)p + p[1]);
}

int *resize(int *p)
{
    viewX = fixMul(viewX, p[1]);
    viewY = fixMul(viewY, p[1]);
    viewZ = fixMul(viewZ, p[1]);
    return p + 2;
}

int *persp(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        if (screenWidth == 320)
            lineFunction = linePerspective16;
        else
            lineFunction = linePerspective32;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *lines(int *p)
{
    int i, *q = p + 2;
    VERTEX a, b;

    penColor = shadesLight[faceColor];
    for (i = 0; i < p[1] - 1; i++) {
        a = vertices[q[i]];
        b = vertices[q[i + 1]];
        drawLine3D(a, b);
    }
    return p + 2 + p[1];
}

/* Narrows the window to what these vertices cover; with nothing to see, the model ends here */
int *wipe(int *p)
{
    int n, i, right = viewRight << 16, left = viewLeft << 16, bottom = viewBottom << 16, top = viewTop << 16;
    VERTEX *v;

    for (i = 0; i < p[2]; i++) {
        v = &vertices[p[1] + i];
        if (v->sx == -1) {
            if (v->x >= v->z)
                left = scaleX + centerX;
            n = -v->z;
            if (v->x <= n)
                right = centerX - scaleX;
            if (v->y >= v->z)
                bottom = scaleY + centerY;
            if (v->y <= -v->z)
                top = centerY - scaleY;
        } else {
            if (right > v->sx)
                right = v->sx;
            if (left < v->sx)
                left = v->sx;
            if (bottom > v->sy)
                bottom = v->sy;
            if (top < v->sy)
                top = v->sy;
        }
    }
    right >>= 16;
    left >>= 16;
    bottom >>= 16;
    top >>= 16;
    if (left == viewLeft || top == viewTop || right == viewRight || bottom == viewBottom)
        return emptyModel;
    clearDepthRectangle(right, left, bottom, top);
    return p + 3;
}

int *drawDepthFaceUV(int *p)
{
    int i, n, *q = p + 6;

    if (facesCamera(p + 2)) {
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        if (drawingShadow)
            lineFunction = lineShadow;
        else if (!flatModels)
            lineFunction = lineDepth;
        else {
            lineFunction = lineDepthFlat;
            penColor = shadeColor(faceColor, faceLight);
        }
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        computeZbuffer();
        displayClippedPoly();
    }
    return p + 6 + p[1] * 3;
}

int *drawDepthPerspectiveFace(int *p)
{
    int i, n, *q = p + 6;

    if (facesCamera(p + 2)) {
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        if (drawingShadow)
            lineFunction = lineShadow;
        else if (!flatModels)
            lineFunction = lineDepthPerspective;
        else {
            lineFunction = lineDepthFlat;
            penColor = shadeColor(faceColor, faceLight);
        }
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1] * 3;
}

int *drawDepthFlatFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        if (drawingShadow)
            lineFunction = lineShadow;
        else
            lineFunction = lineDepthFlat;
        faceLight = lightAt(p[2], p[3], p[4]);
        penColor = shadeColor(faceColor, faceLight);
        clipPoly(p[1], q);
        computeZbuffer();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *displayZbufferFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineDepth;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        computeZbuffer();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *skipFace(int *p)
{
    return p + 6 + p[1];
}

int *skipPairs(int *p)
{
    return (int *)((char *)p + 24 + p[1] * 8);
}

int *drawSkyFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky16;
        else
            lineFunction = lineSky32;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *displayCloudPolygon(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky8;
        else
            lineFunction = lineSky16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        if (screenWidth == 320)
            lineFunction = lineFog16;
        else
            lineFunction = lineFog32;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFlatFogFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineFogFlat;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

/* A texture of several pictures */
int *setAnimatedTexture(int *p)
{
    int n;
    char *name;
    struct { int kind, loaded; char name[16]; } texture;

    p[5] += frameTime;
    n = p[5] / p[4] % p[2];
    if (n != p[3]) {
        p[6] = 1;
        p[3] = n;
    }
    texture.loaded = 0;
    name = (char *)(p + 7) + p[3] * 32;
    strcpy(texture.name, name);
    setTex(&texture);
    if (p[6]) {
        p[6] = 0;
        name += 16;
        if (*name)
            playSFX(name);
    }
    return (int *)((char *)p + p[2] * 32 + 28);
}

int *drawLitFaceUV2(int *p)
{
    int i, n, *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1] * 3;
}

int *setVertexColors(int *p)
{
    int i, *q = p + 3;

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].texture[0] = *q++ << 16;
    return p + 3 + p[2];
}

int *drawMixedFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineMixed;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawLitFaceAny(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = normalizeVector(&n);
    q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineLit;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawPerspectiveFaceAny(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = normalizeVector(&n);
    q = p + 6;
    if (facesCamera(p + 2)) {
        if (screenWidth == 320)
            lineFunction = linePerspective16;
        else
            lineFunction = linePerspective32;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogMaskedFace(int *p)
{
    int *q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineFogMasked;
        faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawMaskedPerspectiveFace(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = normalizeVector(&n);
    q = p + 6;

    if (facesCamera(p + 2)) {
        lineFunction = lineMaskedPerspective;
        faceLight = (lightAt(n.x, n.y, n.z) ^ 65535) / 16;
        clipPoly(p[1], q);
        scaleTextureCorners();
        divideCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

void drawModel(int *p)
{
    int v265, v437, n;

    if (p)
        for (;;) {
            n = *p;
            if (!n || 0 > n || 34 < n)
                break;
            v265 = modelCommands[n](p);
            v437 = v265;
            p = v437;
        }
}

/* Draws a line between two points, cut off at the edges of the window */
void drawLine3D(VERTEX a, VERTEX b)
{
    VERTEX t;
    int i;

    for (i = 0; i < 2; i++) {
        if (b.x > b.z) {
            rightClip(&a, &b, &t);
            b = t;
        }
        if (-b.z > b.x) {
            leftClip(&a, &b, &t);
            b = t;
        }
        if (b.y > b.z) {
            topClip(&a, &b, &t);
            b = t;
        }
        if (-b.z > b.y) {
            botClip(&a, &b, &t);
            b = t;
        }
        if (a.x > a.z) {
            rightClip(&b, &a, &t);
            a = t;
        }
        if (-a.z > a.x) {
            leftClip(&b, &a, &t);
            a = t;
        }
        if (a.y > a.z) {
            topClip(&b, &a, &t);
            a = t;
        }
        if (-a.z > a.y) {
            botClip(&b, &a, &t);
            a = t;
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
