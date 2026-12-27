/* Draws a model: a list of commands, each a number and its data. Each function returns where the next one is. */
#include "game.h"

extern int faceLight;

extern void (*lineFunction)();

/* A face that waits to be drawn, the far ones first: the texture and the colour command before it, how far it is */
typedef struct { int *face, *texture, *color; int depth, first, a, b, c; } WAITING;

int waitingCount;
WAITING *waitingFaces[500];
WAITING waitingList[500];
int faceVertices[32];

void lineFlat(), lineLit(), lineShaded(), lineTextureShaded(), linePerspective16(), lineMasked(), lineLitMasked(),
    lineShadow(), lineDepthFlat(), lineDepthFog(), lineDepthPerspective(), lineSky16(), lineSky8(), lineFog16(),
    lineFogFlat(), lineMixed(), lineFogMasked(), lineMaskedPerspective(), lineFogTextureShaded(), lineFogShaded16(),
    linePerspectiveShaded16(), lineDepthOnly();

/* The vertices of this model begin here; the faces of a model without depth buffer are sorted; how many were looked at */
int firstVertex = 0, sortFlag = 1, facesTested = 0;

int *(*modelCommands[40])(int *) = {
    badType, setPlace, turnAll, lightUp, setUV, flatFace, shadeFace,
    litFace, drawTextureShadedFace, subModel, color, doModel, byPlane, setTex, litUV,
    maskFace, oldCommand, maskUV, jump, badType, resize, persp,
    lines, wipe, drawDepthFaceUV, drawDepthFlatFace, displayZbufferFace, oldFace, oldPairs, setAnimatedTexture,
    drawLitFaceUV2, setVertexColors, keyFrame, drawMixedFace, drawDepthPerspectiveFaceUV, drawDepthPerspectiveFace,
    drawFogTextureShadedFace, drawFogShadedFace, drawSmoothModel, 0
};
int shadesDark[16] = { 0, 0, 32, 64, 96, 128, 144, 160, 176, 192, 208, 224, 240, 255, 0, 216 };
int shadesLight[16] = { 31, 15, 63, 95, 127, 143, 159, 175, 191, 207, 223, 239, 240, 255, 0, 216 };
int emptyModel[1] = { 0 };

VEC modelAt;
int modelFog;

void init3d(void)
{
    initTexture();
}

void freeTextures(void)
{
    killTexture();
}

/* For the commands of older model files */
static __inline int *complain(int *p)
{
    char s[80];

    sprintf(s, "Old func : %d", *p);
    error(s);
    return emptyModel;
}

int *badType(int *p)
{
    error("Bad MRGL struct");
    return p;
}

int *setPlace(int *p)
{
    modelAt.x = p[1];
    modelAt.y = p[2];
    modelAt.z = p[3];
    viewX = ((eyeX << 6) - (p[1] << 6)) >> 6;
    viewY = ((eyeY << 6) - (p[2] << 6)) >> 6;
    viewZ = ((eyeZ << 6) - (p[3] << 6)) >> 6;
    return p + 4;
}

/* Without depth buffer, a model whose first face is of the kind that uses one is drawn here to its end, sorted */
int *turnAll(int *p)
{
    int i, n, *q;
    VEC *v = (VEC *)(p + 3);

    for (i = 0; i < p[2]; i++) {
        worldToView(firstVertex + (p[1] + i), v);
        v++;
    }
    if (!firstVertex)
        waitingCount = 0;
    if (!useZFlag) {
        n = p[2] * 3 + 3;
        q = &p[n];
        if (p[n] == 23)
            q += modelStructSize(q) / 4;
        if (*q == 13) {
            q += modelStructSize(q) / 4;
            if (*q == 24) {
                n = p[2] * 3 + 3;
                drawWaitingFaces(&p[n]);
                if (!sortFlag)
                    firstVertex += p[2];
                return emptyModel;
            }
        }
    }
    p += p[2] * 3 + 3;
    return p;
}

/* Does a face with this normal look at the camera? One without a normal always does. In 64 bits, as nothing may be lost */
int facesCamera(int *p)
{
    __asm {
        push esi
        mov esi, p
        mov eax, [esi]
        or eax, [esi + 4]
        or eax, [esi + 8]
        or eax, [esi + 12]
        mov eax, 1
        je done
        mov eax, [esi]
        imul viewX
        mov ebx, eax
        mov ecx, edx
        mov eax, [esi + 4]
        imul viewY
        add ebx, eax
        adc ecx, edx
        mov eax, [esi + 8]
        imul viewZ
        add ebx, eax
        adc ecx, edx
        mov eax, [esi + 12]
        cdq
        sub eax, ebx
        sbb edx, ecx
        mov eax, 1
        jl done
        mov eax, 0
    done:
        pop esi
    }
}

int faceSeen(int *p)
{
    facesTested++;
    return facesCamera(p);
}

int shadeColor(int a, int b)
{
    if (a < 0)
        a = -a;
    else
        a = shadesDark[a] + fixMul(shadesLight[a] - shadesDark[a], b);
    return ((((a << 8) + a << 8) + a) << 8) + a;
}

void setFaceLight(int *p)
{
    faceLight = (lightAt(p[2], p[3], p[4]) ^ 65535) / 16 + 256;
}

int *lightUp(int *p)
{
    int i;
    VEC *v = (VEC *)(p + 3);

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].texture[0] = lightAt(v[i].x, v[i].y, v[i].z) * 31;
    p += p[2] * 3 + 3;
    return p;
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

    if (faceSeen(p + 2)) {
        lineFunction = lineFlat;
        polygonKind3D = 0x10;
        cornerMode = 0;
        faceLight = lightAt(p[2], p[3], p[4]);
        penColor = shadeColor(flatColor, faceLight);
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *shadeFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineShaded;
        polygonKind3D = 4;
        cornerMode = 0;
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *litFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawTextureShadedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineTextureShaded;
        polygonKind3D = 5;
        cornerMode = 4;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

/* A model inside another: at p[5..7], turned by the angles p[2..4], p[1] bytes further on */
int *subModel(int *p)
{
    int x, y, z, r00, r01, r02, r10, r11, r12, r20, r21, r22, sinP, cosP, sinB, cosB, sinH, cosH;
    int oldX, oldY, oldZ, oldA, oldB, oldC, old00, old01, old02, old10, old11, old12, old20, old21, old22;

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
    flatColor = p[1];
    return p + 2;
}

int *doModel(int *p)
{
    drawModel((char *)p + p[1]);
    return p + 2;
}

int *byPlane(int *p)
{
    if (faceSeen(p + 1)) {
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

    if (faceSeen(p + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(p);
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    p += p[1] * 3 + 6;
    return p;
}

int *drawWaitingFace(int *p)
{
    int i, *to, *q = p + 6;

    lineFunction = lineLit;
    polygonKind3D = 1;
    cornerMode = 0;
    setFaceLight(p);
    to = faceVertices;
    for (i = 0; i < p[1] * 3; i += 3) {
        *to++ = q[i] + firstVertex;
        vertices[q[i] + firstVertex].texture[0] = q[i + 1];
        vertices[q[i] + firstVertex].texture[1] = q[i + 2];
    }
    clipPoly(p[1], faceVertices);
    scaleTextureCorners();
    displayClippedPoly();
    p += p[1] * 3 + 6;
    return p;
}

int *maskFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineMasked;
        polygonKind3D = 3;
        cornerMode = 2;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *oldCommand(int *p)
{
    return complain(p);
}

int *maskUV(int *p)
{
    int i, n, u, v, *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineLitMasked;
        polygonKind3D = 3;
        cornerMode = 0;
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            u = q[i + 1];
            v = q[i + 2];
            if (u < 0x40000)
                u = 0x40000;
            if (v < 0x40000)
                v = 0x40000;
            if (u > 0xfbffff)
                u = 0xfbffff;
            if (v > 0xfbffff)
                v = 0xfbffff;
            vertices[q[i]].texture[0] = u;
            vertices[q[i]].texture[1] = v;
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    p += p[1] * 3 + 6;
    return p;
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

    if (faceSeen(p + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *lines(int *p)
{
    int i, *q = p + 2;
    VERTEX a, b;

    if (flatColor < 0)
        penColor = -flatColor;
    else
        penColor = shadesLight[flatColor];
    for (i = 0; i < p[1] - 1; i++) {
        a = vertices[q[i]];
        b = vertices[q[i + 1]];
        drawLine3D(a, b);
    }
    return p + 2 + p[1];
}

/* What comes now is before all that has been drawn: as good as a new depth buffer */
int *wipe(int *p)
{
    depthBias += 0x1000000;
    if (depthBias > 0x7e000000) {
        depthBias = 0;
        clearZbuffer();
    }
    return p + 3;
}

/* A face is as far as its farthest corner */
void setFaceDepth(int *p)
{
    int nearest;
    int i, z;

    nearest = vertices[p[6] + firstVertex].z;
    z = nearest;
    for (i = 1; i < p[1]; i++)
        if (vertices[p[6 + i * 3] + firstVertex].z < z)
            z = vertices[p[6 + i * 3] + firstVertex].z;
    waitingList[waitingCount].depth = z;
    waitingList[waitingCount].first = firstVertex;
    waitingList[waitingCount].a = viewA;
    waitingList[waitingCount].b = viewB;
    waitingList[waitingCount].c = viewC;
}

int compareDepths(WAITING **a, WAITING **b)
{
    int d = (*b)->depth;

    if ((*a)->depth < d)
        return 1;
    if ((*a)->depth == d)
        return 0;
    return -1;
}

void forgetFaces(void)
{
    waitingCount = 0;
    sortFlag = 1;
}

void addFace(int *p, int *texture, int *color)
{
    if (waitingCount < 500 && faceSeen(p + 2)) {
        waitingList[waitingCount].face = p;
        waitingList[waitingCount].texture = texture;
        waitingList[waitingCount].color = color;
        setFaceDepth(p);
        waitingFaces[waitingCount] = &waitingList[waitingCount];
        waitingCount++;
    }
}

void drawAddedFaces(void)
{
    drawWaitingFaces(0);
}

/* Adds the faces of a model, then draws all that wait */
void drawWaitingFaces(int *p)
{
    int i, *texture = 0, *color, *last;

    if (!p)
        p = emptyModel;
    while (*p) {
        switch (*p) {
        case 10:
            color = p;
            break;
        case 13:
            texture = p;
            break;
        case 24:
            addFace(p, texture, color);
            break;
        }
        p += modelStructSize(p) / 4;
    }
    if (!sortFlag)
        return;
    if (!drawingShadow) {
        qsort(waitingFaces, waitingCount, 4, compareDepths);
        last = 0;
        for (i = 0; i < waitingCount; i++) {
            if (waitingFaces[i]->texture && waitingFaces[i]->texture != last) {
                setTex(waitingFaces[i]->texture);
                last = waitingFaces[i]->texture;
            }
            firstVertex = waitingFaces[i]->first;
            viewA = waitingFaces[i]->a;
            viewB = waitingFaces[i]->b;
            viewC = waitingFaces[i]->c;
            drawWaitingFace(waitingFaces[i]->face);
        }
    } else
        for (i = 0; i < waitingCount; i++) {
            firstVertex = waitingFaces[i]->first;
            drawDepthFaceUV(waitingFaces[i]->face);
        }
}

int *drawDepthFaceUV(int *p)
{
    int i, *to, *q = p + 6;

    if (faceSeen(p + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else if (!flatShadeFlag) {
            setFaceLight(p);
            lineFunction = lineDepthFog;
            polygonKind3D = 0x51;
            cornerMode = 1;
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x51;
            cornerMode = 1;
            lightAt(p[2], p[3], p[4]);
            penColor = shadeColor(flatColor, faceLight);
        }
        to = faceVertices;
        for (i = 0; i < p[1] * 3; i += 3) {
            *to++ = q[i] + firstVertex;
            vertices[q[i] + firstVertex].texture[0] = q[i + 1];
            vertices[q[i] + firstVertex].texture[1] = q[i + 2];
        }
        clipPoly(p[1], faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    p += p[1] * 3 + 6;
    return p;
}

int *drawDepthPerspectiveFaceUV(int *p)
{
    int i, n, *q = p + 6;

    if (faceSeen(p + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else if (!flatShadeFlag) {
            lineFunction = lineDepthPerspective;
            polygonKind3D = 0x51;
            cornerMode = 3;
            setFaceLight(p);
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x50;
            cornerMode = 1;
            lightAt(p[2], p[3], p[4]);
            penColor = shadeColor(flatColor, faceLight);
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
        displayClippedPoly();
    }
    p += p[1] * 3 + 6;
    return p;
}

int *drawDepthPerspectiveFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineDepthPerspective;
        polygonKind3D = 0x11;
        cornerMode = 3;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawDepthFlatFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x50;
            cornerMode = 1;
        }
        faceLight = lightAt(p[2], p[3], p[4]);
        penColor = shadeColor(flatColor, faceLight);
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *displayZbufferFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineDepthFog;
        polygonKind3D = 0x11;
        cornerMode = 1;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *oldFace(int *p)
{
    return complain(p);
}

int *oldPairs(int *p)
{
    return complain(p);
}

int *drawSkyFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineSky16;
        polygonKind3D = 9;
        cornerMode = 3;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *displayCloudPolygon(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky8;
        else
            lineFunction = lineSky16;
        polygonKind3D = 9;
        cornerMode = 3;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineFog16;
        polygonKind3D = 9;
        cornerMode = 2;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFlatFogFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineFogFlat;
        polygonKind3D = 9;
        cornerMode = 2;
        clipPoly(p[1], q);
        scaleTextureCorners();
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

    if (faceSeen(p + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(p);
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            faceVertices[n] = q[i];
            vertices[q[i]].texture[0] = q[i + 1];
            vertices[q[i]].texture[1] = q[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    p += p[1] * 3 + 6;
    return p;
}

int *setVertexColors(int *p)
{
    int i, *q = p + 3;

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].texture[0] = q[i] << 16;
    return p + 3 + p[2];
}

int *drawMixedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineMixed;
        polygonKind3D = 0x23;
        cornerMode = 2;
        clipPoly(p[1], q);
        scaleTextureCorners();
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

    if (faceSeen(p + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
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
    if (faceSeen(p + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogMaskedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineFogMasked;
        polygonKind3D = 9;
        cornerMode = 2;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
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

    if (faceSeen(p + 2)) {
        lineFunction = lineMaskedPerspective;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(p);
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogTextureShadedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineFogTextureShaded;
        polygonKind3D = 13;
        cornerMode = 4;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawFogShadedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineFogShaded16;
        polygonKind3D = 13;
        cornerMode = 5;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawPerspectiveShadedFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = linePerspectiveShaded16;
        polygonKind3D = 5;
        cornerMode = 5;
        clipPoly(p[1], q);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

int *drawDepthOnlyFace(int *p)
{
    int *q = p + 6;

    if (faceSeen(p + 2)) {
        lineFunction = lineDepthOnly;
        polygonKind3D = 0x40;
        cornerMode = 1;
        clipPoly(p[1], q);
        displayClippedPoly();
    }
    return p + 6 + p[1];
}

void drawModel(int *p)
{
    int n;

    if (p)
        while ((n = *p) && n >= 0 && n <= 38)
            p = modelCommands[n](p);
}

/* Draws a line between two points, cut off at the edges of the window */
void drawLine3D(VERTEX a, VERTEX b)
{
    VERTEX t;
    int i;

    if ((a.sx & b.sx & 0x80000000) && (a.sx & b.sx & 255))
        return;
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
    if (a.x <= a.z && -a.z <= a.x && a.y <= a.z && -a.z <= a.y && b.x <= b.z && -b.z <= b.x && b.y <= b.z && -b.z <= b.y
        && a.z > 0 && b.z > 0) {
        vertices[2046] = a;
        vertices[2047] = b;
        projectVertex(2046);
        projectVertex(2047);
        drawLine(vertices[2046].sx >> 16, vertices[2046].sy >> 16, vertices[2047].sx >> 16, vertices[2047].sy >> 16);
    }
}
