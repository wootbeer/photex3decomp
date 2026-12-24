#include "game.h"

/* declared by address */
int popMatrix();
int sub_15a80();
int sub_16200();
int sub_16510();
int sub_17270();
int sub_1d220();
int sub_1e410();
int sub_36800();
int worldToView();

typedef struct { int kind, scale; } SCALE;
typedef struct { int x, y, unknown[2], count, unknown2[22]; VEC corners[1]; } SECTION;
extern SECTION D_f2d34;
extern struct { VEC at; int unknown[9]; int box[6]; } objects[];
VEC sub_34ee0(SECTION *);
extern int *D_101368, *D_10136c, *D_101370, *D_101378, *D_10137c, *D_101384;

VEC sub_38820(VEC *, int);
VEC sub_38340(VEC *);

void loadTunnelModels(void)
{
    SCALE scale;

    D_101368 = loadModel("jaw1.bin");
    D_101370 = loadModel("jaw2.bin");
    D_10136c = loadModel("beam.bin");
    D_101378 = loadModel("iris.bin");
    D_10137c = loadModel("blade.bin");
    D_101384 = loadModel("fanbody.bin");
    scale.kind = 20;
    scale.scale = 65536;
    *(SCALE *)D_101368 = scale;
    *(SCALE *)D_101370 = scale;
    *(SCALE *)D_10136c = scale;
    *(SCALE *)D_10137c = scale;
    *(SCALE *)D_101384 = scale;
}

void sub_342f0(void)
{
}

/* The middle of a tunnel's section */
VEC sub_34ee0(SECTION *p)
{
    VEC v;
    int i;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    for (i = 0; i < p->count; i++) {
        v.x += p->corners[i].x << 8;
        v.y += p->corners[i].y << 8;
    }
    v.x = v.x / p->count + (p->x << 8);
    v.y = v.y / p->count + (p->y << 8);
    return v;
}

void sub_34f70(void)
{
    VEC v;

    v = sub_34ee0(&D_f2d34);
    D_7cb04.x = v.x;
    D_7cb04.y = v.y;
    D_7cb04.z = v.z;
}

void sub_36c20(int *p)
{
    int n, a, b;

    p[139] += frameTime / 4;
    n = p[139] & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p[11];
    p[140] = fixMul(a, b);
    viewX += p[140];
    sub_36800(p);
}

void sub_36c90(int *p)
{
    int n, a, b;

    p[139] += frameTime / 4;
    n = p[139] & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p[11];
    p[140] = fixMul(a, b);
    viewX -= p[140];
    sub_36800(p);
}

void sub_36d00(int *p)
{
    int n, a, b;

    p[139] += frameTime / 4;
    n = p[139] & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p[12];
    p[140] = fixMul(a, b);
    viewY += p[140];
    sub_36800(p);
}

void sub_36d70(int *p)
{
    int n, a, b;

    p[139] += frameTime / 4;
    n = p[139] & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p[12];
    p[140] = fixMul(a, b);
    viewY -= p[140];
    sub_36800(p);
}

/* A fan */
void sub_36de0(int *p)
{
    SCALE scale;

    p[139] += frameTime / 4;
    scale.scale = 0x7fffffff / (p[12] << 8) * 2;
    scale.scale = fixMul(0x12000, scale.scale);
    sub_16510(&scale);
    sub_17270(D_101384);
    scale.scale = 0x14000;
    sub_16510(&scale);
    sub_1d220(0, p[139], 0, 0, 0, 0);
    sub_17270(D_10137c);
    popMatrix();
}

void sub_370f0(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
    sub_17270(D_10136c);
}

void sub_37410(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
}

void sub_37440(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void sub_37490(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[12] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void sub_374e0(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[12] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

void sub_38160(int n)
{
    int i, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            sub_1e410(&objects[i]);
}

VEC sub_38f00(VEC *p, int section)
{
    VEC a, b;

    a = sub_38820(p, section);
    b = sub_38340(p);
    b.x += a.x;
    b.y += a.y;
    b.z += a.z;
    return b;
}

/* Whether it touches the wall of the tunnel */
int sub_39820(VEC *p, int section)
{
    VEC a, b, sum;

    a = sub_38820(p, section);
    b = sub_38340(p);
    b.x += a.x;
    b.y += a.y;
    b.z += a.z;
    sum = b;
    if (sum.x || sum.y || sum.z)
        return 1;
}

/* Draws the end of a tunnel */
void sub_398c0(SECTION *sections, int n)
{
    int i, face[22];
    SCALE scale;
    SECTION *p = &sections[n];

    for (i = 0; i < p->count; i++)
        worldToView(100 + i, &p->corners[i]);
    scale.kind = 14;
    scale.scale = 0;
    sub_16200(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->count;
    for (i = 0; i < p->count; i++)
        face[6 + i] = 100 + i;
    sub_15a80(face);
}

void sub_39d30(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}
