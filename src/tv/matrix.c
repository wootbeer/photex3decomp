#include <math.h>
#include "matrix.h"

extern int aspectRatio, D_64da0, D_64cd0;

void initSinTables(void)
{
    int i;

    for (i = 0; i < 257; i++) {
        sinTable[i] = sin(i * 3.1415926535 / 128) * 65536.;
        cosTable[i] = cos(i * 3.1415926535 / 128) * 65536.;
    }
}

void nullMatrix(void)
{
}

int fixSin(int angle)
{
    int i = angle >> 8 & 255, f = angle & 255;
    int a = sinTable[i], b = sinTable[i + 1];

    return a + (b - a) * f / 256;
}

int fixCos(int angle)
{
    int i = angle >> 8 & 255, f = angle & 255;
    int a = cosTable[i], b = cosTable[i + 1];

    return a + (b - a) * f / 256;
}

/* The matrix of the camera's angles, with the screen's proportions */
void sub_1cd00(int pitch, int bank, int heading)
{
    int sinP = fixSin(pitch), cosP = fixCos(pitch);
    int sinB = fixSin(bank), cosB = fixCos(bank);
    int sinH = fixSin(heading), cosH = fixCos(heading);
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
    else if (D_64da0 == 320)
    {
        r = -mulDiv(65536, scaleY, scaleX);
        r = r * 4 / 3;
    }
    else {
        a = scaleX >> 16;
        b = scaleY >> 16;
        if (D_64da0 == 640)
            r = -(b << 17) / a;
        else
            r = -(b << 16) / a;
    }
    m00 = fixMul(m00, r);
    m10 = fixMul(m10, r);
    m20 = fixMul(m20, r);
    m02 = fixMul(m02, D_64cd0);
    m12 = fixMul(m12, D_64cd0);
    m22 = fixMul(m22, D_64cd0);
}

VEC viewPoint(VEC *p)
{
    VEC v;
    int x, y, z;

    x = p->x - viewX;
    y = p->y - viewY;
    z = p->z - viewZ;
    v.x = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    v.y = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    v.z = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    v.x <<= viewShift;
    v.y <<= viewShift;
    v.z <<= viewShift;
    return v;
}

/* Puts a point where the camera sees it, as vertex n */
void worldToView(int n, VEC *p)
{
    VERTEX *v = &vertices[n];
    int x = p->x - viewX, y = p->y - viewY, z = p->z - viewZ;

    v->x = fixMul(x, m00) + fixMul(y, m10) + fixMul(z, m20);
    v->y = fixMul(x, m01) + fixMul(y, m11) + fixMul(z, m21);
    v->z = fixMul(x, m02) + fixMul(y, m12) + fixMul(z, m22);
    v->x <<= viewShift;
    v->y <<= viewShift;
    v->z <<= viewShift;
    if (v->z > 0 && v->x < v->z && -v->z < v->x && v->y < v->z && -v->z < v->y) {
        v->sx = mulDiv(v->x, scaleX, v->z) + centerX;
        v->sy = mulDiv(v->y, scaleY, v->z) + centerY;
    } else
        v->sx = -1;
}

void projectVertex(int i)
{
    vertices[i].sx = mulDiv(vertices[i].x, scaleX, vertices[i].z) + centerX;
    vertices[i].sy = mulDiv(vertices[i].y, scaleY, vertices[i].z) + centerY;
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
        fatalError("Matrix unbalance");
}

void popMatrix(void)
{
    matrixDepth--;
    if (matrixDepth < 0)
        fatalError("Matrix unbalance2");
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
    int r;

    if (n < 1)
        fatalError("sqrt out of domain!");
    r = n / 200 + 2;
    r = (n / r + r) / 2;
    r = (n / r + r) / 2;
    r = (n / r + r) / 2;
    r = (n / r + r) / 2;
    r = (n / r + r) / 2;
    r = (n / r + r) / 2;
    return r;
}

VEC unitVector(VEC *p)
{
    VEC v;
    int n = fixSqrt(p->x * p->x + p->y * p->y + p->z * p->z);

    v.x = mulDiv(p->x, 32767, n) * 2;
    v.y = mulDiv(p->y, 32767, n) * 2;
    v.z = mulDiv(p->z, 32767, n) * 2;
    return v;
}

VEC unitVectorFloat(VEC *p)
{
    VEC v;
    float x = p->x, y = p->y, z = p->z;
    float n = sqrt(x * x + y * y + z * z);

    v.x = x / n * 65535.;
    v.y = y / n * 65535.;
    v.z = z / n * 65535.;
    return v;
}
