/* Draws a model: a list of commands, each a number and its data. Each function returns where the next one is. */
#include "game.h"

extern int faceLight;

extern void (*lineFunction)();

/* A face that waits to be drawn, the far ones first: the texture and the colour command before it, how far it is */
typedef struct { int *face, *texture, *color; int depth, first, viewA, viewB, viewC; } WAITING;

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
static __inline int *complain(int *command)
{
    char s[80];

    sprintf(s, "Old func : %d", *command);
    error(s);
    return emptyModel;
}

int *badType(int *command)
{
    error("Bad MRGL struct");
    return command;
}

int *setPlace(int *command)
{
    modelAt.x = command[1];
    modelAt.y = command[2];
    modelAt.z = command[3];
    viewX = ((eyeX << 6) - (command[1] << 6)) >> 6;
    viewY = ((eyeY << 6) - (command[2] << 6)) >> 6;
    viewZ = ((eyeZ << 6) - (command[3] << 6)) >> 6;
    return command + 4;
}

/* Without depth buffer, a model whose first face is of the kind that uses one is drawn here to its end, sorted */
int *turnAll(int *command)
{
    int i, n, *next;
    VEC *angles = (VEC *)(command + 3);

    for (i = 0; i < command[2]; i++) {
        worldToView(firstVertex + (command[1] + i), angles);
        angles++;
    }
    if (!firstVertex)
        waitingCount = 0;
    if (!useZFlag) {
        n = command[2] * 3 + 3;
        next = &command[n];
        if (command[n] == 23)
            next += modelStructSize(next) / 4;
        if (*next == 13) {
            next += modelStructSize(next) / 4;
            if (*next == 24) {
                n = command[2] * 3 + 3;
                drawWaitingFaces(&command[n]);
                if (!sortFlag)
                    firstVertex += command[2];
                return emptyModel;
            }
        }
    }
    command += command[2] * 3 + 3;
    return command;
}

/* Does a face with this normal look at the camera? One without a normal always does. In 64 bits, as nothing may be lost */
int facesCamera(int *command)
{
    __asm {
        push esi
        mov esi, command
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

int faceSeen(int *command)
{
    facesTested++;
    return facesCamera(command);
}

int shadeColor(int shade, int light)
{
    if (shade < 0)
        shade = -shade;
    else
        shade = shadesDark[shade] + fixMul(shadesLight[shade] - shadesDark[shade], light);
    return ((((shade << 8) + shade << 8) + shade) << 8) + shade;
}

void setFaceLight(int *command)
{
    faceLight = (lightAt(command[2], command[3], command[4]) ^ 65535) / 16 + 256;
}

int *lightUp(int *command)
{
    int i, light;
    VEC *angles = (VEC *)(command + 3);

    for (i = 0; i < command[2]; i++) {
        light = lightAt(angles[i].x, angles[i].y, angles[i].z);
        vertices[command[1] + i].texture[0] = light * 31;
    }
    command += command[2] * 3 + 3;
    return command;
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
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFlat;
        polygonKind3D = 0x10;
        cornerMode = 0;
        faceLight = lightAt(command[2], command[3], command[4]);
        penColor = shadeColor(flatColor, faceLight);
        clipPoly(command[1], corner);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *shadeFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineShaded;
        polygonKind3D = 4;
        cornerMode = 0;
        clipPoly(command[1], corner);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *litFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawTextureShadedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineTextureShaded;
        polygonKind3D = 5;
        cornerMode = 4;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

/* A model inside another: at command[5..7], turned by the angles command[2..4], command[1] bytes further on */
int *subModel(int *command)
{
    int sinP, cosP, sinB, cosB, sinH, cosH, old00, old01, old02, old10, old11, old12, old20, old21, old22, r00, r10, r20, r01, r11,
        r21, r02, r12, r22, oldX, oldY, oldZ, oldA, oldB, oldC, x, y, z;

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
    flatColor = command[1];
    return command + 2;
}

int *doModel(int *command)
{
    drawModel((char *)command + command[1]);
    return command + 2;
}

int *byPlane(int *command)
{
    if (faceSeen(command + 1)) {
        drawModel((char *)command + command[6]);
        return (int *)((char *)command + command[5]);
    } else {
        drawModel((char *)command + command[5]);
        return (int *)((char *)command + command[6]);
    }
}

int *litUV(int *command)
{
    int i, n, *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(command);
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corner[i];
            vertices[corner[i]].texture[0] = corner[i + 1];
            vertices[corner[i]].texture[1] = corner[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    command += command[1] * 3 + 6;
    return command;
}

int *drawWaitingFace(int *command)
{
    int i, *to, *corner = command + 6;

    lineFunction = lineLit;
    polygonKind3D = 1;
    cornerMode = 0;
    setFaceLight(command);
    to = faceVertices;
    for (i = 0; i < command[1] * 3; i += 3) {
        *to++ = corner[i] + firstVertex;
        vertices[corner[i] + firstVertex].texture[0] = corner[i + 1];
        vertices[corner[i] + firstVertex].texture[1] = corner[i + 2];
    }
    clipPoly(command[1], faceVertices);
    scaleTextureCorners();
    displayClippedPoly();
    command += command[1] * 3 + 6;
    return command;
}

int *maskFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineMasked;
        polygonKind3D = 3;
        cornerMode = 2;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *oldCommand(int *command)
{
    return complain(command);
}

int *maskUV(int *command)
{
    int i, n, u, v, *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineLitMasked;
        polygonKind3D = 3;
        cornerMode = 0;
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corner[i];
            u = corner[i + 1];
            v = corner[i + 2];
            if (u < 0x40000)
                u = 0x40000;
            if (v < 0x40000)
                v = 0x40000;
            if (u > 0xfbffff)
                u = 0xfbffff;
            if (v > 0xfbffff)
                v = 0xfbffff;
            vertices[corner[i]].texture[0] = u;
            vertices[corner[i]].texture[1] = v;
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    command += command[1] * 3 + 6;
    return command;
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
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *lines(int *command)
{
    int i, *corner = command + 2;
    VERTEX from, to;

    if (flatColor < 0)
        penColor = -flatColor;
    else
        penColor = shadesLight[flatColor];
    for (i = 0; i < command[1] - 1; i++) {
        from = vertices[corner[i]];
        to = vertices[corner[i + 1]];
        drawLine3D(from, to);
    }
    return command + 2 + command[1];
}

/* What comes now is before all that has been drawn: as good as a new depth buffer */
int *wipe(int *command)
{
    depthBias += 0x1000000;
    if (depthBias > 0x7e000000) {
        depthBias = 0;
        clearZbuffer();
    }
    return command + 3;
}

/* A face is as far as its farthest corner */
void setFaceDepth(int *command)
{
    int nearest;
    int i, z;

    nearest = vertices[command[6] + firstVertex].z;
    z = nearest;
    for (i = 1; i < command[1]; i++)
        if (vertices[command[6 + i * 3] + firstVertex].z < z)
            z = vertices[command[6 + i * 3] + firstVertex].z;
    waitingList[waitingCount].depth = z;
    waitingList[waitingCount].first = firstVertex;
    waitingList[waitingCount].viewA = viewA;
    waitingList[waitingCount].viewB = viewB;
    waitingList[waitingCount].viewC = viewC;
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

void addFace(int *command, int *texture, int *color)
{
    if (waitingCount < 500 && faceSeen(command + 2)) {
        waitingList[waitingCount].face = command;
        waitingList[waitingCount].texture = texture;
        waitingList[waitingCount].color = color;
        setFaceDepth(command);
        waitingFaces[waitingCount] = &waitingList[waitingCount];
        waitingCount++;
    }
}

void drawAddedFaces(void)
{
    drawWaitingFaces(0);
}

/* Adds the faces of a model, then draws all that wait */
void drawWaitingFaces(int *command)
{
    int i, *texture = 0, *color, *last;

    if (!command)
        command = emptyModel;
    while (*command) {
        switch (*command) {
        case 10:
            color = command;
            break;
        case 13:
            texture = command;
            break;
        case 24:
            addFace(command, texture, color);
            break;
        }
        command += modelStructSize(command) / 4;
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
            viewA = waitingFaces[i]->viewA;
            viewB = waitingFaces[i]->viewB;
            viewC = waitingFaces[i]->viewC;
            drawWaitingFace(waitingFaces[i]->face);
        }
    } else
        for (i = 0; i < waitingCount; i++) {
            firstVertex = waitingFaces[i]->first;
            drawDepthFaceUV(waitingFaces[i]->face);
        }
}

int *drawDepthFaceUV(int *command)
{
    int i, *to, *corner = command + 6;

    if (faceSeen(command + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else if (!flatShadeFlag) {
            setFaceLight(command);
            lineFunction = lineDepthFog;
            polygonKind3D = 0x51;
            cornerMode = 1;
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x51;
            cornerMode = 1;
            lightAt(command[2], command[3], command[4]);
            penColor = shadeColor(flatColor, faceLight);
        }
        to = faceVertices;
        for (i = 0; i < command[1] * 3; i += 3) {
            *to++ = corner[i] + firstVertex;
            vertices[corner[i] + firstVertex].texture[0] = corner[i + 1];
            vertices[corner[i] + firstVertex].texture[1] = corner[i + 2];
        }
        clipPoly(command[1], faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    command += command[1] * 3 + 6;
    return command;
}

int *drawDepthPerspectiveFaceUV(int *command)
{
    int i, n, *corner = command + 6;

    if (faceSeen(command + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else if (!flatShadeFlag) {
            lineFunction = lineDepthPerspective;
            polygonKind3D = 0x51;
            cornerMode = 3;
            setFaceLight(command);
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x50;
            cornerMode = 1;
            lightAt(command[2], command[3], command[4]);
            penColor = shadeColor(flatColor, faceLight);
        }
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corner[i];
            vertices[corner[i]].texture[0] = corner[i + 1];
            vertices[corner[i]].texture[1] = corner[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    command += command[1] * 3 + 6;
    return command;
}

int *drawDepthPerspectiveFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineDepthPerspective;
        polygonKind3D = 0x11;
        cornerMode = 3;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawDepthFlatFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        if (drawingShadow) {
            lineFunction = lineShadow;
            polygonKind3D = 0;
            cornerMode = 0;
        } else {
            lineFunction = lineDepthFlat;
            polygonKind3D = 0x50;
            cornerMode = 1;
        }
        faceLight = lightAt(command[2], command[3], command[4]);
        penColor = shadeColor(flatColor, faceLight);
        clipPoly(command[1], corner);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *displayZbufferFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineDepthFog;
        polygonKind3D = 0x11;
        cornerMode = 1;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *oldFace(int *command)
{
    return complain(command);
}

int *oldPairs(int *command)
{
    return complain(command);
}

int *drawSkyFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineSky16;
        polygonKind3D = 9;
        cornerMode = 3;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *displayCloudPolygon(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        if (screenWidth == 320)
            lineFunction = lineSky8;
        else
            lineFunction = lineSky16;
        polygonKind3D = 9;
        cornerMode = 3;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFog16;
        polygonKind3D = 9;
        cornerMode = 2;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFlatFogFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFogFlat;
        polygonKind3D = 9;
        cornerMode = 2;
        clipPoly(command[1], corner);
        scaleTextureCorners();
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
    int i, n, *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(command);
        n = 0;
        for (i = 0; i < command[1] * 3; i += 3) {
            faceVertices[n] = corner[i];
            vertices[corner[i]].texture[0] = corner[i + 1];
            vertices[corner[i]].texture[1] = corner[i + 2];
            n++;
        }
        clipPoly(n, faceVertices);
        scaleTextureCorners();
        displayClippedPoly();
    }
    command += command[1] * 3 + 6;
    return command;
}

int *setVertexColors(int *command)
{
    int i, *q = command + 3;

    for (i = 0; i < command[2]; i++)
        vertices[command[1] + i].texture[0] = q[i] << 16;
    return command + 3 + command[2];
}

int *drawMixedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineMixed;
        polygonKind3D = 0x23;
        cornerMode = 2;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawLitFaceAny(int *command)
{
    int *corner;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineLit;
        polygonKind3D = 1;
        cornerMode = 0;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawPerspectiveFaceAny(int *command)
{
    int *corner;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corner = command + 6;
    if (faceSeen(command + 2)) {
        lineFunction = linePerspective16;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogMaskedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFogMasked;
        polygonKind3D = 9;
        cornerMode = 2;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawMaskedPerspectiveFace(int *command)
{
    int *corner;
    VEC n;

    n.x = command[2];
    n.y = command[3];
    n.z = command[4];
    n = normalizeVector(&n);
    corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineMaskedPerspective;
        polygonKind3D = 1;
        cornerMode = 2;
        setFaceLight(command);
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogTextureShadedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFogTextureShaded;
        polygonKind3D = 13;
        cornerMode = 4;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawFogShadedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineFogShaded16;
        polygonKind3D = 13;
        cornerMode = 5;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawPerspectiveShadedFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = linePerspectiveShaded16;
        polygonKind3D = 5;
        cornerMode = 5;
        clipPoly(command[1], corner);
        scaleTextureCorners();
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

int *drawDepthOnlyFace(int *command)
{
    int *corner = command + 6;

    if (faceSeen(command + 2)) {
        lineFunction = lineDepthOnly;
        polygonKind3D = 0x40;
        cornerMode = 1;
        clipPoly(command[1], corner);
        displayClippedPoly();
    }
    return command + 6 + command[1];
}

void drawModel(int *command)
{
    int n;

    if (command)
        while ((n = *command) && n >= 0 && n <= 38)
            command = modelCommands[n](command);
}

/* Draws a line between two points, cut off at the edges of the window */
void drawLine3D(VERTEX a, VERTEX b)
{
    VERTEX clipped;
    int i;

    if ((a.sx & b.sx & 0x80000000) && (a.sx & b.sx & 255))
        return;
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
    if (a.x <= a.z && -a.z <= a.x && a.y <= a.z && -a.z <= a.y && b.x <= b.z && -b.z <= b.x && b.y <= b.z && -b.z <= b.y
        && a.z > 0 && b.z > 0) {
        vertices[2046] = a;
        vertices[2047] = b;
        projectVertex(2046);
        projectVertex(2047);
        drawLine(vertices[2046].sx >> 16, vertices[2046].sy >> 16, vertices[2047].sx >> 16, vertices[2047].sy >> 16);
    }
}
