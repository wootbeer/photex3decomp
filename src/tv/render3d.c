/* Draws a model: a list of commands, each a number and its data. Each function returns where the next one is. */
#include "game.h"

/* declared by address */
extern int D_1050b4, D_1050b8, D_64dbc, D_64e64, D_67884, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb4, D_7cfb8,
    D_7cfc4;
void allocTextureCache();
void freeTextureCache();
void projectVertex();
int sub_107a0();
void sub_10880();
void sub_13d40();
void sub_29730();
void sub_3ab90();
void sub_3ac50();
void sub_3ad10();
void sub_3add0();
void sub_3b400();
void sub_3b570();
void sub_3b5a0();
void sub_3b5f0();
int sub_4303f();
void worldToView();
void sub_17270();
void sub_172a0();

extern int D_67800[], D_67840[];
extern void (*D_7cfa0)();
extern int *(*D_67774[])(int *);
VEC unitVector(VEC *);
extern VEC *D_9e274;
void sub_49663(), sub_43078(), sub_4331e(), sub_43852(), sub_4981c(), sub_496aa(), sub_487f3(), sub_466b2(),
    sub_4748e(), sub_46ef8(), sub_4465a(), sub_44df7(), sub_45a34(), sub_440a6();
void sub_492f1(), sub_43073(), sub_48234(), sub_46255(), sub_484d9();
extern int D_9e234[];

extern int D_67880[];
void sub_48bf0();

void init3D(void)
{
    printf("Initialize 3D graphics system\n");
    allocTextureCache();
}

void sub_15790(void)
{
    freeTextureCache();
}

int *drawModel(int *p)
{
    fatalError("Bad MRGL struct");
    return p;
}

int *sub_157c0(int *p)
{
    viewX = ((D_7cfe4 << 4) - (p[1] << 4)) >> 4;
    viewY = ((D_7cfe8 << 4) - (p[2] << 4)) >> 4;
    viewZ = ((D_7cfec << 4) - (p[3] << 4)) >> 4;
    return p + 4;
}

int *sub_15820(int *p)
{
    int i;
    VEC *v = (VEC *)(p + 3);

    D_1050b4 = 0;
    D_1050b8 = 0;
    D_9e274 = v;
    for (i = 0; i < p[2]; i++)
        worldToView(p[1] + i, v++);
    return p + 3 + p[2] * 3;
}

/* Does a face with this normal look at the camera? */
int sub_15880(int *p)
{
    return fixMul(viewX, p[0]) + fixMul(viewY, p[1]) + fixMul(viewZ, p[2]) >= p[3] / 65536;
}

void sub_158e0(int n)
{
    D_67884 = n;
}

int sub_158f0(void)
{
    return D_67884;
}

int sub_15900(int x, int y, int z)
{
    int n = -(fixMul(viewA, x) + fixMul(viewB, y) + fixMul(viewC, z));

    if (n < 0)
        n = 0;
    if (n > 65535)
        n = 65535;
    return (fixMul(65535 - D_67884, n) + D_67884) & 65535;
}

int sub_15970(int a, int b)
{
    int color;

    if (a < 0)
        a = -a;
    else
        a = D_67800[a] + fixMul(D_67840[a] - D_67800[a], b);
    color = (a << 8) + a;
    color += a << 16;
    color += a << 24;
    return color;
}

int *sub_159c0(int *p)
{
    int i;
    VEC *v = (VEC *)(p + 3);

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].unknown[0] = sub_15900(v[i].x, v[i].y, v[i].z) * 31;
    return p + 3 + p[2] * 3;
}

int *sub_15a30(int *p)
{
    int i;
    struct { int u, v; } *q = (void *)(p + 3);

    for (i = 0; i < p[2]; i++) {
        vertices[p[1] + i].unknown[0] = q[i].u;
        vertices[p[1] + i].unknown[1] = q[i].v;
    }
    return p + 3 + p[2] * 2;
}

int *sub_15a80(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_49663;
        D_7cfc4 = sub_15900(p[2], p[3], p[4]);
        D_7cfb8 = sub_15970(D_7cfb4, D_7cfc4);
        sub_3b400(p[1], q);
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_15b00(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_492f1;
        sub_3b400(p[1], q);
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_15b50(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_43078;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_15bd0(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_43073;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

/* A model inside another: at p[5..7], turned by the angles p[2..4], p[1] bytes further on */
int *sub_15c20(int *p)
{
    int oldX, oldY, oldZ, oldA, oldB, sinB, old01, old02, old10, old11, old12, old20, oldC, old21;
    int old22, x, y, z, sinP, cosP, r11, cosB, sinH, cosH, r00, old00, r01, r02, r10, r12, r20;
    int r21, r22;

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
    sinP = fixSin(p[2]);
    cosP = fixCos(p[2]);
    sinB = fixSin(p[3]);
    cosB = fixCos(p[3]);
    sinH = fixSin(p[4]);
    cosH = fixCos(p[4]);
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
    sub_17270((int *)((char *)p + p[1]));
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

int *sub_16200(int *p)
{
    D_7cfb4 = p[1];
    return p + 2;
}

int *sub_16210(int *p)
{
    sub_17270((char *)p + p[1]);
    return p + 2;
}

int *sub_16230(int *p)
{
    if (sub_15880(p + 1)) {
        sub_17270((char *)p + p[6]);
        return (int *)((char *)p + p[5]);
    } else {
        sub_17270((char *)p + p[5]);
        return (int *)((char *)p + p[6]);
    }
}

int *sub_16270(int *p)
{
    int i, n, *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_43078;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            D_9e234[n] = q[i];
            vertices[q[i]].unknown[0] = q[i + 1];
            vertices[q[i]].unknown[1] = q[i + 2];
            n++;
        }
        sub_3b400(n, D_9e234);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1] * 3;
}

int *sub_16350(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_48234;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

/* A part of the model, somewhere else */
int *sub_163b0(int *p)
{
    int x = viewX, y = viewY, z = viewZ;

    viewX = x - p[2];
    viewY = y - p[3];
    viewZ = z - p[4];
    sub_17270((char *)p + p[1]);
    viewX = x;
    viewY = y;
    viewZ = z;
    return p + 5;
}

int *sub_16420(int *p)
{
    int i, n, *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_48234;
        D_7cfc4 = sub_15900(p[2], p[3], p[4]);
        D_7cfb8 = sub_15970(D_7cfb4, D_7cfc4);
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            D_9e234[n] = q[i];
            vertices[q[i]].unknown[0] = q[i + 1];
            vertices[q[i]].unknown[1] = q[i + 2];
            n++;
        }
        sub_3b400(n, D_9e234);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1] * 3;
}

int *sub_16500(int *p)
{
    return (int *)((char *)p + p[1]);
}

int *sub_16510(int *p)
{
    viewX = fixMul(viewX, p[1]);
    viewY = fixMul(viewY, p[1]);
    viewZ = fixMul(viewZ, p[1]);
    return p + 2;
}

int *sub_16560(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        if (D_64da0 == 320)
            D_7cfa0 = sub_4331e;
        else
            D_7cfa0 = sub_43852;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16600(int *p)
{
    int i, *q = p + 2;
    VERTEX a, b;

    D_7cfb8 = D_67840[D_7cfb4];
    for (i = 0; i < p[1] - 1; i++) {
        a = vertices[q[i]];
        b = vertices[q[i + 1]];
        sub_172a0(b, a);
    }
    return p + 2 + p[1];
}

/* Narrows the window to what these vertices cover; with nothing to see, the model ends here */
int *sub_166a0(int *p)
{
    int n, i, right = D_7cfa8 << 16, left = D_7cfac << 16, bottom = D_7cf98 << 16, top = D_7cf9c << 16;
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
    if (left == D_7cfac || top == D_7cf9c || right == D_7cfa8 || bottom == D_7cf98)
        return D_67880;
    sub_4303f(right, left, bottom, top);
    return p + 3;
}

int *sub_16800(int *p)
{
    int i, n, *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        if (D_64dbc)
            D_7cfa0 = sub_4981c;
        else if (!D_64e64)
            D_7cfa0 = sub_487f3;
        else {
            D_7cfa0 = sub_496aa;
            D_7cfb8 = sub_15970(D_7cfb4, D_7cfc4);
        }
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            D_9e234[n] = q[i];
            vertices[q[i]].unknown[0] = q[i + 1];
            vertices[q[i]].unknown[1] = q[i + 2];
            n++;
        }
        sub_3b400(n, D_9e234);
        sub_10880();
        sub_3b5a0();
        sub_3b5f0();
    }
    return p + 6 + p[1] * 3;
}

int *sub_16920(int *p)
{
    int i, n, *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        if (D_64dbc)
            D_7cfa0 = sub_4981c;
        else if (!D_64e64)
            D_7cfa0 = sub_48bf0;
        else {
            D_7cfa0 = sub_496aa;
            D_7cfb8 = sub_15970(D_7cfb4, D_7cfc4);
        }
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            D_9e234[n] = q[i];
            vertices[q[i]].unknown[0] = q[i + 1];
            vertices[q[i]].unknown[1] = q[i + 2];
            n++;
        }
        sub_3b400(n, D_9e234);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1] * 3;
}

int *sub_16a40(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        if (D_64dbc)
            D_7cfa0 = sub_4981c;
        else
            D_7cfa0 = sub_496aa;
        D_7cfc4 = sub_15900(p[2], p[3], p[4]);
        D_7cfb8 = sub_15970(D_7cfb4, D_7cfc4);
        sub_3b400(p[1], q);
        sub_3b5a0();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16ae0(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_487f3;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b5a0();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16b60(int *p)
{
    return p + 6 + p[1];
}

int *sub_16b80(int *p)
{
    return (int *)((char *)p + 24 + p[1] * 8);
}

int *sub_16ba0(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        if (D_64da0 == 320)
            D_7cfa0 = sub_466b2;
        else
            D_7cfa0 = sub_4748e;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16c10(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        if (D_64da0 == 320)
            D_7cfa0 = sub_46ef8;
        else
            D_7cfa0 = sub_466b2;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16c80(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        if (D_64da0 == 320)
            D_7cfa0 = sub_4465a;
        else
            D_7cfa0 = sub_44df7;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16cf0(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_46255;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

/* A texture of several pictures */
int *sub_16d50(int *p)
{
    int n;
    char *name;
    struct { int kind, unknown; char name[16]; } texture;

    p[5] += frameTime;
    n = p[5] / p[4] % p[2];
    if (n != p[3]) {
        p[6] = 1;
        p[3] = n;
    }
    texture.unknown = 0;
    name = (char *)(p + 7) + p[3] * 32;
    strcpy(texture.name, name);
    sub_107a0(&texture);
    if (p[6]) {
        p[6] = 0;
        name += 16;
        if (*name)
            sub_29730(name);
    }
    return (int *)((char *)p + p[2] * 32 + 28);
}

int *sub_16e00(int *p)
{
    int i, n, *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_43078;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        n = 0;
        for (i = 0; i < p[1] * 3; i += 3) {
            D_9e234[n] = q[i];
            vertices[q[i]].unknown[0] = q[i + 1];
            vertices[q[i]].unknown[1] = q[i + 2];
            n++;
        }
        sub_3b400(n, D_9e234);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1] * 3;
}

int *sub_16ee0(int *p)
{
    int i, *q = p + 3;

    for (i = 0; i < p[2]; i++)
        vertices[p[1] + i].unknown[0] = *q++ << 16;
    return p + 3 + p[2];
}

int *sub_16f30(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_484d9;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_16f90(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = unitVector(&n);
    q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_43078;
        D_7cfc4 = (sub_15900(n.x, n.y, n.z) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_17050(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = unitVector(&n);
    q = p + 6;
    if (sub_15880(p + 2)) {
        if (D_64da0 == 320)
            D_7cfa0 = sub_4331e;
        else
            D_7cfa0 = sub_43852;
        D_7cfc4 = (sub_15900(n.x, n.y, n.z) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_17130(int *p)
{
    int *q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_45a34;
        D_7cfc4 = (sub_15900(p[2], p[3], p[4]) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

int *sub_171b0(int *p)
{
    int *q;
    VEC n;

    n.x = p[2];
    n.y = p[3];
    n.z = p[4];
    n = unitVector(&n);
    q = p + 6;

    if (sub_15880(p + 2)) {
        D_7cfa0 = sub_440a6;
        D_7cfc4 = (sub_15900(n.x, n.y, n.z) ^ 65535) / 16;
        sub_3b400(p[1], q);
        sub_10880();
        sub_3b570();
        sub_3b5f0();
    }
    return p + 6 + p[1];
}

void sub_17270(int *p)
{
    int v265, v437, n;

    if (p)
        for (;;) {
            n = *p;
            if (!n || 0 > n || 34 < n)
                break;
            v265 = D_67774[n](p);
            v437 = v265;
            p = v437;
        }
}

/* Draws a line between two points, cut off at the edges of the window */
void sub_172a0(VERTEX a, VERTEX b)
{
    VERTEX t;
    int i;

    for (i = 0; i < 2; i++) {
        if (b.x > b.z) {
            sub_3ab90(&a, &b, &t);
            b = t;
        }
        if (-b.z > b.x) {
            sub_3ac50(&a, &b, &t);
            b = t;
        }
        if (b.y > b.z) {
            sub_3ad10(&a, &b, &t);
            b = t;
        }
        if (-b.z > b.y) {
            sub_3add0(&a, &b, &t);
            b = t;
        }
        if (a.x > a.z) {
            sub_3ab90(&b, &a, &t);
            a = t;
        }
        if (-a.z > a.x) {
            sub_3ac50(&b, &a, &t);
            a = t;
        }
        if (a.y > a.z) {
            sub_3ad10(&b, &a, &t);
            a = t;
        }
        if (-a.z > a.y) {
            sub_3add0(&b, &a, &t);
            a = t;
        }
    }
    if (a.x < a.z && -a.z < a.x && a.y < a.z && -a.z < a.y && b.x < b.z && -b.z < b.x && b.y < b.z && -b.z < b.y) {
        vertices[2046] = a;
        vertices[2047] = b;
        projectVertex(2046);
        projectVertex(2047);
        sub_13d40(vertices[2046].sx >> 16, vertices[2046].sy >> 16, vertices[2047].sx >> 16, vertices[2047].sy >> 16);
    }
}
