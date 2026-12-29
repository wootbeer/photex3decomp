#include "game.h"

int cosTable[257], sinTable[257];
int s00[10], s01[10], s02[10], s10[10], s11[10], s12[10], s20[10], s21[10], s22[10];
int sViewX[10], sViewY[10], sViewZ[10], sViewA[10], sViewB[10], sViewC[10];
int pixelShape;                         /* how high a pixel of the screen is for its width */
int matrixDepth = 0;

static int savedScaleY[10], savedCenterY[10], savedCenterX[10], savedScaleX[10], savedViewC[10], savedViewB[10],
    savedViewA[10], savedBank[10], savedHeading[10], savedPitch[10], savedEyeZ[10], savedEyeY[10], savedEyeX[10],
    savedZoom[10];

void initMatrix(void)
{
    int i;

    for (i = 0; i < 257; i++) {
        sinTable[i] = sin(i * 3.1415926535 / 128) * 65536.;
        cosTable[i] = cos(i * 3.1415926535 / 128) * 65536.;
    }
}

void killMatrix(void)
{
}

int sine(int angle)
{
    int i = angle >> 8 & 255, f = angle & 255;
    int before = sinTable[i], after = sinTable[i + 1];

    return before + (after - before) * f / 256;
}

int cosine(int angle)
{
    int i = angle >> 8 & 255, f = angle & 255;
    int before = cosTable[i], after = cosTable[i + 1];

    return before + (after - before) * f / 256;
}

/* The matrix of the camera's angles, with the screen's proportions */
void setCameraMatrix(int pitch, int bank, int heading)
{
    int sinP = sine(pitch), cosP = cosine(pitch);
    int sinB = sine(bank), cosB = cosine(bank);
    int sinH = sine(heading), cosH = cosine(heading);
    int r, a, b;                        /* a and b: left over from Terminal Velocity */

    m00 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m01 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m02 = fixMul(sinH, cosP);
    m10 = fixMul(sinB, cosP);
    m11 = fixMul(cosB, cosP);
    m12 = sinP;
    m12 = -m12;
    m20 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m21 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m22 = fixMul(cosH, cosP);
    if (screenWidth == 320)
        switch (screenHeight) {
        case 200:
            pixelShape = 65536 * 4 / 3;
            break;
        case 240:
            pixelShape = 65536;
            break;
        case 400:
            pixelShape = 65536 * 2 / 3;
            break;
        }
    else
        pixelShape = 65536;
    if (screenWidth == 320) {
        r = -mulDiv(65536, scaleY, scaleX);
        r = r * 4 / 3;
        if (screenHeight == 400)
            r /= 2;
    } else if (screenWidth == 640 && screenHeight == 240)
        r = -((scaleY >> 16 << 16) * 2 / (scaleX >> 16));
    else
        r = -((scaleY >> 16 << 16) / (scaleX >> 16));
    m00 = fixMul(m00, r);
    m10 = fixMul(m10, r);
    m20 = fixMul(m20, r);
    m00 = mulDiv(m00, 65536, zoom);
    m01 = mulDiv(m01, 65536, zoom);
    m10 = mulDiv(m10, 65536, zoom);
    m11 = mulDiv(m11, 65536, zoom);
    m20 = mulDiv(m20, 65536, zoom);
    m21 = mulDiv(m21, 65536, zoom);
}

VEC viewPoint(VEC *point)
{
    VEC seen;
    int x, y, z;

    x = point->x - viewX;
    y = point->y - viewY;
    z = point->z - viewZ;
    seen.x = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    seen.y = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    seen.z = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    seen.x <<= viewShift;
    seen.y <<= viewShift;
    seen.z <<= viewShift;
    return seen;
}

/* Puts a point where the camera sees it, as vertex n. Outside the picture its place on the screen is the edges it is
   beyond: 1 right, 2 left, 4 bottom, 8 top, 16 behind the camera */
void worldToView(int number, VEC *point)
{
    VERTEX *vertex = &vertices[number];
    int x = point->x - viewX, y = point->y - viewY, z = point->z - viewZ;
    int a, b, c, outside;

    a = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    b = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    c = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    a <<= viewShift;
    b <<= viewShift;
    c <<= viewShift;
    if (c > 0) {
        outside = 0;
        if (a > c)
            outside = 1;
        if (-c > a)
            outside |= 2;
        if (b > c)
            outside |= 4;
        if (-c > b)
            outside |= 8;
        if (!outside) {
            vertex->sx = mulDiv(a, scaleX, c) + centerX;
            vertex->sy = mulDiv(b, scaleY, c) + centerY;
        } else
            vertex->sx = outside | 0x80000000;
    } else
        vertex->sx = 0x80000010;
    vertex->x = a;
    vertex->texture[2] = 0xffff;
    vertex->y = b;
    vertex->z = c;
    vertex->fog = 0;
}

/* Puts a corner of the model on the screen, or marks it when it is out of view */
void projectCorner(int number)
{
    int x, z, y, out;
    VERTEX *v;

    v = &vertices[number];

    x = v->x;
    y = v->y;
    z = v->z;
    if (z > 0) {
        out = 0;
        if (x > z)
            out = 1;
        if (x < -z)
            out |= 2;
        if (y > z)
            out |= 4;
        if (y < -z)
            out |= 8;
        if (!out) {
            v->sx = mulDiv(x, scaleX, z) + centerX;
            v->sy = mulDiv(y, scaleY, z) + centerY;
        } else
            v->sx = out | 0x80000000;
    } else
        v->sx = 0x80000010;
}

void projectVertex(int number)
{
    vertices[number].sx = mulDiv(vertices[number].x, scaleX, vertices[number].z) + centerX;
    vertices[number].sy = mulDiv(vertices[number].y, scaleY, vertices[number].z) + centerY;
}

/* Saves the camera's place and moves into those of an object: turned by the angles, with its middle at the point */
void pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ)
{
    int x, sinB, cosB, sinP, r11, r10, r00, r02, r20, r12, y, r21, r22, cosH, r01, cosP, z, sinH;

    sViewX[matrixDepth] = viewX;
    sViewY[matrixDepth] = viewY;
    sViewZ[matrixDepth] = viewZ;
    sViewA[matrixDepth] = viewA;
    sViewB[matrixDepth] = viewB;
    sViewC[matrixDepth] = viewC;
    s00[matrixDepth] = m00;
    s01[matrixDepth] = m01;
    s02[matrixDepth] = m02;
    s10[matrixDepth] = m10;
    s11[matrixDepth] = m11;
    s12[matrixDepth] = m12;
    s20[matrixDepth] = m20;
    s21[matrixDepth] = m21;
    s22[matrixDepth] = m22;
    x = viewX - atX;
    y = viewY - atY;
    z = viewZ - atZ;
    sinP = sine(pitch);
    cosP = cosine(pitch);
    sinB = sine(bank);
    cosB = cosine(bank);
    sinH = sine(heading);
    cosH = cosine(heading);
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
    viewA = fixMul(sViewA[matrixDepth], r00) + fixMul(sViewB[matrixDepth], r10) + fixMul(sViewC[matrixDepth], r20);
    viewB = fixMul(sViewA[matrixDepth], r01) + fixMul(sViewB[matrixDepth], r11) + fixMul(sViewC[matrixDepth], r21);
    viewC = fixMul(sViewA[matrixDepth], r02) + fixMul(sViewB[matrixDepth], r12) + fixMul(sViewC[matrixDepth], r22);
    m00 = fixMul(r00, s00[matrixDepth]) + fixMul(r10, s10[matrixDepth]) + fixMul(r20, s20[matrixDepth]);
    m01 = fixMul(r00, s01[matrixDepth]) + fixMul(r10, s11[matrixDepth]) + fixMul(r20, s21[matrixDepth]);
    m02 = fixMul(r00, s02[matrixDepth]) + fixMul(r10, s12[matrixDepth]) + fixMul(r20, s22[matrixDepth]);
    m10 = fixMul(r01, s00[matrixDepth]) + fixMul(r11, s10[matrixDepth]) + fixMul(r21, s20[matrixDepth]);
    m11 = fixMul(r01, s01[matrixDepth]) + fixMul(r11, s11[matrixDepth]) + fixMul(r21, s21[matrixDepth]);
    m12 = fixMul(r01, s02[matrixDepth]) + fixMul(r11, s12[matrixDepth]) + fixMul(r21, s22[matrixDepth]);
    m20 = fixMul(r02, s00[matrixDepth]) + fixMul(r12, s10[matrixDepth]) + fixMul(r22, s20[matrixDepth]);
    m21 = fixMul(r02, s01[matrixDepth]) + fixMul(r12, s11[matrixDepth]) + fixMul(r22, s21[matrixDepth]);
    m22 = fixMul(r02, s02[matrixDepth]) + fixMul(r12, s12[matrixDepth]) + fixMul(r22, s22[matrixDepth]);
    matrixDepth++;
    if (matrixDepth > 9)
        error("Matrix unbalance");
}

void pushMatrix(void)
{
    sViewX[matrixDepth] = viewX;
    sViewY[matrixDepth] = viewY;
    sViewZ[matrixDepth] = viewZ;
    sViewA[matrixDepth] = viewA;
    sViewB[matrixDepth] = viewB;
    sViewC[matrixDepth] = viewC;
    s00[matrixDepth] = m00;
    s01[matrixDepth] = m01;
    s02[matrixDepth] = m02;
    s10[matrixDepth] = m10;
    s11[matrixDepth] = m11;
    s12[matrixDepth] = m12;
    s20[matrixDepth] = m20;
    s21[matrixDepth] = m21;
    s22[matrixDepth] = m22;
    matrixDepth++;
    if (matrixDepth > 9)
        error("Matrix unbalance");
}

void popMatrix(void)
{
    matrixDepth--;
    if (matrixDepth < 0)
        error("Matrix unbalance2");
    m00 = s00[matrixDepth];
    m01 = s01[matrixDepth];
    m02 = s02[matrixDepth];
    m10 = s10[matrixDepth];
    m11 = s11[matrixDepth];
    m12 = s12[matrixDepth];
    m20 = s20[matrixDepth];
    m21 = s21[matrixDepth];
    m22 = s22[matrixDepth];
    viewX = sViewX[matrixDepth];
    viewY = sViewY[matrixDepth];
    viewZ = sViewZ[matrixDepth];
    viewA = sViewA[matrixDepth];
    viewB = sViewB[matrixDepth];
    viewC = sViewC[matrixDepth];
}

int distance(int x1, int y1, int z1, int x2, int y2, int z2)
{
    float x = ((x1 << 6) - (x2 << 6)) >> 6;
    float y = ((y1 << 6) - (y2 << 6)) >> 6;
    float z = ((z1 << 6) - (z2 << 6)) >> 6;

    return sqrt(x * x + y * y + z * z);
}

int fixSqrt(int number)
{
    int root;

    if (number < 1)
        error("sqrt out of domain!");
    root = number / 200 + 2;
    root = (number / root + root) / 2;
    root = (number / root + root) / 2;
    root = (number / root + root) / 2;
    root = (number / root + root) / 2;
    root = (number / root + root) / 2;
    root = (number / root + root) / 2;
    return root;
}

VEC normalizeVector(VEC *point)
{
    VEC unit;
    int n = fixSqrt(point->x * point->x + point->y * point->y + point->z * point->z);

    unit.x = mulDiv(point->x, 32767, n) * 2;
    unit.y = mulDiv(point->y, 32767, n) * 2;
    unit.z = mulDiv(point->z, 32767, n) * 2;
    return unit;
}

VEC unitVectorFloat(VEC *point)
{
    VEC unit;
    float x = point->x, y = point->y, z = point->z;
    float n = sqrt(x * x + y * y + z * z);

    x = x / n * 65535.;
    y = y / n * 65535.;
    z = z / n * 65535.;
    unit.x = x;
    unit.y = y;
    unit.z = z;
    return unit;
}

int lengthOfVector(VEC *v)
{
    float x = v->x, y = v->y, z = v->z;

    return sqrt(x * x + y * y + z * z);
}

/* Saves the camera's place and turns it so that the direction x, y, z is ahead */
void pushMatrixToward(int dirX, int dirY, int dirZ)
{
    int heading, pitch;
    int x, y, z, r00, r01, r02, r10, r11, r12, r20, r21, r22, sinP, cosP, sinB, cosB, sinH, cosH;

    sViewX[matrixDepth] = viewX;
    sViewY[matrixDepth] = viewY;
    sViewZ[matrixDepth] = viewZ;
    sViewA[matrixDepth] = viewA;
    sViewB[matrixDepth] = viewB;
    sViewC[matrixDepth] = viewC;
    s00[matrixDepth] = m00;
    s01[matrixDepth] = m01;
    s02[matrixDepth] = m02;
    s10[matrixDepth] = m10;
    s11[matrixDepth] = m11;
    s12[matrixDepth] = m12;
    s20[matrixDepth] = m20;
    s21[matrixDepth] = m21;
    s22[matrixDepth] = m22;
    x = viewX;
    y = viewY;
    z = viewZ;
    heading = atan2(dirX, dirZ) / 3.1415926535 * 32768.0;
    pitch = -atan2(dirY, dirZ) / 3.1415926535 * 32768.0;
    sinP = sine(pitch);
    cosP = cosine(pitch);
    sinB = sine(0);
    cosB = cosine(0);
    sinH = sine(heading);
    cosH = cosine(heading);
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
    viewA = fixMul(sViewA[matrixDepth], r00) + fixMul(sViewB[matrixDepth], r10) + fixMul(sViewC[matrixDepth], r20);
    viewB = fixMul(sViewA[matrixDepth], r01) + fixMul(sViewB[matrixDepth], r11) + fixMul(sViewC[matrixDepth], r21);
    viewC = fixMul(sViewA[matrixDepth], r02) + fixMul(sViewB[matrixDepth], r12) + fixMul(sViewC[matrixDepth], r22);
    m00 = fixMul(r00, s00[matrixDepth]) + fixMul(r10, s10[matrixDepth]) + fixMul(r20, s20[matrixDepth]);
    m01 = fixMul(r00, s01[matrixDepth]) + fixMul(r10, s11[matrixDepth]) + fixMul(r20, s21[matrixDepth]);
    m02 = fixMul(r00, s02[matrixDepth]) + fixMul(r10, s12[matrixDepth]) + fixMul(r20, s22[matrixDepth]);
    m10 = fixMul(r01, s00[matrixDepth]) + fixMul(r11, s10[matrixDepth]) + fixMul(r21, s20[matrixDepth]);
    m11 = fixMul(r01, s01[matrixDepth]) + fixMul(r11, s11[matrixDepth]) + fixMul(r21, s21[matrixDepth]);
    m12 = fixMul(r01, s02[matrixDepth]) + fixMul(r11, s12[matrixDepth]) + fixMul(r21, s22[matrixDepth]);
    m20 = fixMul(r02, s00[matrixDepth]) + fixMul(r12, s10[matrixDepth]) + fixMul(r22, s20[matrixDepth]);
    m21 = fixMul(r02, s01[matrixDepth]) + fixMul(r12, s11[matrixDepth]) + fixMul(r22, s21[matrixDepth]);
    m22 = fixMul(r02, s02[matrixDepth]) + fixMul(r12, s12[matrixDepth]) + fixMul(r22, s22[matrixDepth]);
    matrixDepth++;
    if (matrixDepth > 9)
        error("Matrix unbalance");
}

void setEye(int x, int y, int z)
{
    eyeX = x;
    eyeY = y;
    eyeZ = z;
}

void setCameraTurn(int pitch, int bank, int heading)
{
    cameraPitch = pitch;
    cameraBank = bank;
    cameraHeading = heading;
    setCameraMatrix(pitch, bank, heading);
}

int windowDepth = 0;

/* A small picture in the picture, with a view of its own, until popWindow3D */
void pushWindow3D(int x, int y, int width, int height)
{
    savedEyeX[windowDepth] = eyeX;
    savedEyeY[windowDepth] = eyeY;
    savedEyeZ[windowDepth] = eyeZ;
    savedPitch[windowDepth] = cameraPitch;
    savedBank[windowDepth] = cameraBank;
    savedHeading[windowDepth] = cameraHeading;
    savedViewA[windowDepth] = viewA;
    savedViewB[windowDepth] = viewB;
    savedViewC[windowDepth] = viewC;
    savedScaleX[windowDepth] = scaleX;
    savedScaleY[windowDepth] = scaleY;
    savedCenterX[windowDepth] = centerX;
    savedCenterY[windowDepth] = centerY;
    savedZoom[windowDepth] = zoom;
    windowDepth++;
    if (windowDepth >= 10)
        error("Too many 3D windows");
    centerX = (x + width / 2) << 16;
    centerY = (y + height / 2) << 16;
    scaleX = width / 2 << 16;
    scaleY = -(height / 2 << 16);
    zoom = 0x10000;
}

void popWindow3D(void)
{
    windowDepth--;
    if (windowDepth < 0)
        error("3D Window unbalance");
    eyeX = savedEyeX[windowDepth];
    eyeY = savedEyeY[windowDepth];
    eyeZ = savedEyeZ[windowDepth];
    cameraPitch = savedPitch[windowDepth];
    cameraBank = savedBank[windowDepth];
    cameraHeading = savedHeading[windowDepth];
    viewA = savedViewA[windowDepth];
    viewB = savedViewB[windowDepth];
    viewC = savedViewC[windowDepth];
    scaleX = savedScaleX[windowDepth];
    scaleY = savedScaleY[windowDepth];
    centerX = savedCenterX[windowDepth];
    centerY = savedCenterY[windowDepth];
    zoom = savedZoom[windowDepth];
}
