#include <math.h>
#include "matrix.h"

/* The matrices that are kept, and the tables. Their order in the program is said in decomp/tv/data.txt */
int s00[10], s01[10], s02[10], s10[10], s11[10], s12[10], s20[10], s21[10], s22[10];
int sViewX[10], sViewY[10], sViewZ[10], sViewA[10], sViewB[10], sViewC[10];
int cosTable[257], sinTable[257];
extern int aspectRatio, screenWidth, zoom;

int matrixDepth = 0, unusedMatrix = 0;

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
    int r, a, b;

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
    if (aspectRatio)
        r = -mulDiv(65536, scaleY / 200 * 3, scaleX / 320 * 4);
    else if (screenWidth == 320)
    {
        r = -mulDiv(65536, scaleY, scaleX);
        r = r * 4 / 3;
    }
    else {
        a = scaleX >> 16;
        b = scaleY >> 16;
        if (screenWidth == 640)
            r = -(b << 17) / a;
        else
            r = -(b << 16) / a;
    }
    m00 = fixMul(m00, r);
    m10 = fixMul(m10, r);
    m20 = fixMul(m20, r);
    m02 = fixMul(m02, zoom);
    m12 = fixMul(m12, zoom);
    m22 = fixMul(m22, zoom);
}

VEC viewPoint(VEC *from)
{
    VEC seen;
    int x, y, z;

    x = from->x - viewX;
    y = from->y - viewY;
    z = from->z - viewZ;
    seen.x = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    seen.y = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    seen.z = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    seen.x <<= viewShift;
    seen.y <<= viewShift;
    seen.z <<= viewShift;
    return seen;
}

/* Puts a point where the camera sees it, as vertex n */
void worldToView(int n, VEC *from)
{
    VERTEX *vertex = &vertices[n];
    int x = from->x - viewX, y = from->y - viewY, z = from->z - viewZ;

    vertex->x = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    vertex->y = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    vertex->z = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    vertex->x <<= viewShift;
    vertex->y <<= viewShift;
    vertex->z <<= viewShift;
    if (vertex->z > 0 && vertex->x < vertex->z && -vertex->z < vertex->x && vertex->y < vertex->z && -vertex->z < vertex->y) {
        vertex->sx = mulDiv(vertex->x, scaleX, vertex->z) + centerX;
        vertex->sy = mulDiv(vertex->y, scaleY, vertex->z) + centerY;
    } else
        vertex->sx = -1;
}

void projectVertex(int i)
{
    vertices[i].sx = mulDiv(vertices[i].x, scaleX, vertices[i].z) + centerX;
    vertices[i].sy = mulDiv(vertices[i].y, scaleY, vertices[i].z) + centerY;
}

/* Saves the camera's place and moves into those of an object: turned by the angles, with its middle at the point */
void pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ)
{
    int sinP, r11, sinB, r00, r10, z, r22, r20, r01, r12, cosH, cosP, r21, cosB, y, r02, sinH, x;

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
    float x = ((x1 << 4) - (x2 << 4)) >> 4;
    float y = ((y1 << 4) - (y2 << 4)) >> 4;
    float z = ((z1 << 4) - (z2 << 4)) >> 4;

    return sqrt(x * x + y * y + z * z);
}

int fixSqrt(int n)
{
    int root;

    if (n < 1)
        error("sqrt out of domain!");
    root = n / 200 + 2;
    root = (n / root + root) / 2;
    root = (n / root + root) / 2;
    root = (n / root + root) / 2;
    root = (n / root + root) / 2;
    root = (n / root + root) / 2;
    root = (n / root + root) / 2;
    return root;
}

VEC normalizeVector(VEC *from)
{
    VEC unit;
    int n = fixSqrt(from->x * from->x + from->y * from->y + from->z * from->z);

    unit.x = mulDiv(from->x, 32767, n) * 2;
    unit.y = mulDiv(from->y, 32767, n) * 2;
    unit.z = mulDiv(from->z, 32767, n) * 2;
    return unit;
}

VEC unitVectorFloat(VEC *from)
{
    VEC unit;
    float x = from->x, y = from->y, z = from->z;
    float n = sqrt(x * x + y * y + z * z);

    x = x / n * 65535.;
    y = y / n * 65535.;
    z = z / n * 65535.;
    unit.x = x;
    unit.y = y;
    unit.z = z;
    return unit;
}

/* Saves the camera's place and turns it so that the direction x, y, z is ahead */
void pushMatrixToward(int dirX, int dirY, int dirZ)
{
    int sinP, r21, cosH, cosP, r00, sinH, r20, heading, z, sinB, y;
    int x, r01, r10;
    int cosB, pitch, r11, r02, r22, r12;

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
    heading = atan2(dirX, (float)dirZ) / 3.1415926535 * 32768.0;
    pitch = -atan2(dirY, (float)dirZ) / 3.1415926535 * 32768.0;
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
    r12 = sinP;
    r12 = -r12;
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
