/* Draws a model: a list of commands, each a number and its data. Each function returns where the next one is. */
#include "game.h"

/* declared by address */
extern int D_67884, D_7cfb4;
int allocTextureCache();
int freeTextureCache();
int sub_10880();
int sub_3b400();
int sub_3b570();
int sub_3b5f0();
void sub_17270();

extern int D_67800[], D_67840[];
extern void (*D_7cfa0)();
extern int *(*D_67774[])(int *);
void sub_492f1(), sub_43073(), sub_48234(), sub_46255(), sub_484d9();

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

/* Does a face with this normal look at the camera? */
int sub_15880(int *p)
{
    return fixMul(p[0], viewX) + fixMul(p[1], viewY) + fixMul(p[2], viewZ) >= p[3] / 65536;
}

void sub_158e0(int n)
{
    D_67884 = n;
}

int sub_158f0(void)
{
    return D_67884;
}

int sub_15970(int a, int b)
{
    int color;

    if (a < 0)
        a = -a;
    else
        a = D_67800[a] + fixMul(b, D_67840[a] - D_67800[a]);
    color = (a << 8) + a;
    color += a << 16;
    color += a << 24;
    return color;
}

int *sub_15a30(int *p)
{
    int i, *q = p + 3;

    for (i = 0; i < p[2]; i++) {
        vertices[p[1] + i].unknown[0] = *q++;
        vertices[p[1] + i].unknown[1] = *q++;
    }
    return p + 3 + p[2] * 2;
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

int *sub_16500(int *p)
{
    return (int *)((char *)p + p[1]);
}

int *sub_16510(int *p)
{
    viewX = fixMul(p[1], viewX);
    viewY = fixMul(p[1], viewY);
    viewZ = fixMul(p[1], viewZ);
    return p + 2;
}

int *sub_16b60(int *p)
{
    return p + 6 + p[1];
}

int *sub_16b80(int *p)
{
    return (int *)((char *)p + 24 + p[1] * 8);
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

void sub_17270(int *p)
{
    while (p && *p && *p > 0 && *p <= 34)
        p = D_67774[*p](p);
}
