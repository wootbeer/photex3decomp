#include "game.h"

/* declared by address */
extern int D_101360, D_101364, D_101374, D_101380, D_64d60;
int popMatrix();
int sub_107a0();
int sub_157c0();
int sub_158e0();
int sub_15a80();
int sub_15b50();
int sub_16200();
int sub_16350();
int sub_16510();
int sub_16560();
int sub_17270();
int sub_1a7a0();
int sub_1d220();
int sub_1e410();
int sub_33f00();
int sub_37180();
int sub_371d0();
int sub_42fc4();

typedef struct { int kind, scale; } SCALE;
typedef struct { int kind, count; VEC normal; int distance, v[4]; } FACE;
extern struct { int u, v, unknown[6]; } D_69290[];
typedef struct {
    int x, y, unknown[2], count, unknown14, turn, unknown1c, unknown20, unknown24, spin, size, height, unknown34[2], end, unknown40, texture;
    int wall, textures[8];
    VEC corners[8], outer[8];
    VEC normal[8];
    int distance[8];
    VEC normal2[8];
    int distance2[8], phase, open, blink, clock, level, light;
} SECTION;
extern SECTION D_f2d34[];
extern struct { VEC at; int unknown[9]; int box[6]; } objects[];
VEC sub_34ee0(SECTION *);
extern int *D_101368, *D_10136c, *D_101370, *D_101378, *D_10137c, *D_101384;

VEC sub_38820(VEC *, int);
VEC sub_38340(VEC *);

typedef struct {
    char name[48];
    VEC from, to;
    char unknown48[16], unknown58[16], unknown68[16], unknown78[16];
    int unknown88[1450], unknown1730, unknown1734, unknown1738;
} TUNNEL;
extern TUNNEL D_e44dc[10];

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern GROUNDTEXTURE D_e38b4[128], D_ff91c[];

void sub_34fc0(SECTION *s);
void sub_351a0(SECTION *s, int n);
void sub_35330(SECTION *s, int clear);
void sub_35480(SECTION *s);
void sub_35680(SECTION *s);
void sub_35880(SECTION *s);
void sub_35a80(SECTION *s);
void sub_35c80(SECTION *s);
void sub_35e40(SECTION *s);
void sub_36020(SECTION *s);
void sub_361f0(SECTION *s);
void sub_363c0(SECTION *s);
void sub_36500(SECTION *s);
void sub_36800(SECTION *s);
void sub_36ea0(SECTION *s);
void sub_37130(SECTION *s);
void sub_37530(SECTION *s);
void sub_37620(SECTION *s);
void sub_381c0(int n);
void drawElectric(SECTION *);
void sub_38160(int);
void worldToView(int, VEC *);

extern int D_64d40;
void sub_37bd0(SECTION *, int, GROUNDTEXTURE *);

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

    v = sub_34ee0(D_f2d34);
    D_7cb04.x = v.x;
    D_7cb04.y = v.y;
    D_7cb04.z = v.z;
}

/* An end that sticks out */
void sub_34fc0(SECTION *s)
{
    FACE face;
    VEC p;
    SCALE scale;

    p.x = s->size / 2;
    p.y = s->height / 2;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y * 2;
    p.x = p.x * 2;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    scale.scale = 1;
    sub_16200(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    sub_15a80(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    sub_15a80(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    sub_15a80(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    sub_15a80(&face);
}

/* The rim between two sections of different sizes */
void sub_351a0(SECTION *s, int n)
{
    int i;
    FACE face;
    VEC p;
    SCALE scale;

    for (i = 0; i < 4; i++) {
        p.x = s[n].corners[i].x;
        p.y = s[n].corners[i].y;
        p.z = 0;
        worldToView(i, &p);
    }
    for (i = 0; i < 4; i++) {
        p.x = fixMul(0x14000, s[n].corners[i].x);
        p.y = fixMul(0x14000, s[n].corners[i].y);
        p.z = 0;
        worldToView(4 + i, &p);
    }
    scale.scale = 1;
    sub_16200(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    sub_15a80(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    sub_15a80(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    sub_15a80(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    sub_15a80(&face);
}

/* A wall across the tunnel */
void sub_35330(SECTION *s, int clear)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x7f0000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x7f0000;
    D_69290[2].v = 0x7f0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0x7f0000;
    if (clear) {
        D_69290[0].u = 0x810000;
        D_69290[1].u = 0xff0000;
        D_69290[2].u = 0xff0000;
        D_69290[3].u = 0x810000;
    }
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (!clear) {
        if (D_101374)
            sub_16560(&face);
        else
            sub_15b50(&face);
    } else
        sub_16350(&face);
}

/* A wall over the upper part */
void sub_35480(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = s->height / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The lower part */
void sub_35680(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = -s->height / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = -s->height / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The right part */
void sub_35880(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size / 8;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = s->size / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->size * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The left part */
void sub_35a80(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = -s->size / 8;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -s->size / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->size * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The upper half */
void sub_35c80(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The lower half */
void sub_35e40(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The right half */
void sub_36020(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The left half */
void sub_361f0(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* A half that turns */
void sub_363c0(SECTION *s)
{
    FACE face;
    VEC p;

    sub_1d220(0, s->turn, 0, 0, 0, 0);
    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    popMatrix();
}

/* Three quarters that turn */
void sub_36500(SECTION *s)
{
    FACE face;
    VEC p;

    sub_1d220(0, s->turn, 0, 0, 0, 0);
    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0;
    worldToView(1, &p);
    p.y = s->height;
    worldToView(2, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = 0;
    p.x = -p.x;
    worldToView(6, &p);
    p.x = s->size;
    p.y = 0;
    p.z = 0x200;
    worldToView(7, &p);
    p.x = 0;
    worldToView(8, &p);
    p.y = s->height;
    worldToView(9, &p);
    D_69290[0].u = 0xff0000;
    D_69290[0].v = 0x7f0000;
    D_69290[1].u = 0x7f0000;
    D_69290[1].v = 0x7f0000;
    D_69290[2].u = 0x7f0000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x10000;
    D_69290[4].v = 0x10000;
    D_69290[5].u = 0xff0000;
    D_69290[5].v = 0x10000;
    D_69290[6].u = 0x10000;
    D_69290[6].v = 0x7f0000;
    D_69290[7].u = 0xff0000;
    D_69290[7].v = 0x7f0000;
    D_69290[8].u = 0x7f0000;
    D_69290[8].v = 0x7f0000;
    D_69290[9].u = 0x7f0000;
    D_69290[9].v = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 7;
    face.v[2] = 8;
    face.v[3] = 1;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 1;
    face.v[1] = 8;
    face.v[2] = 9;
    face.v[3] = 2;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 6;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 3;
    face.v[3] = 6;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    popMatrix();
}

/* A box across the whole tunnel */
void sub_36800(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.x = s->size;
    p.y = s->height;
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0xff0000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->size * 32767;
    face.v[0] = 0;
    face.v[1] = 4;
    face.v[2] = 7;
    face.v[3] = 3;
    D_69290[0].u = -0x100000;
    D_69290[0].v = 0x10000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0x10000;
    D_69290[7].u = 0x100000;
    D_69290[7].v = 0xff0000;
    D_69290[3].u = -0x100000;
    D_69290[3].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->size * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 6;
    face.v[3] = 2;
    D_69290[1].u = -0x100000;
    D_69290[1].v = 0x10000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    D_69290[6].u = 0x100000;
    D_69290[6].v = 0xff0000;
    D_69290[2].u = -0x100000;
    D_69290[2].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = s->height * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 4;
    face.v[3] = 0;
    D_69290[1].u = -0x100000;
    D_69290[1].v = 0x10000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[0].u = -0x100000;
    D_69290[0].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = s->height * 32767;
    face.v[0] = 2;
    face.v[1] = 6;
    face.v[2] = 7;
    face.v[3] = 3;
    D_69290[2].u = -0x100000;
    D_69290[2].v = 0x10000;
    D_69290[6].u = 0x100000;
    D_69290[6].v = 0x10000;
    D_69290[7].u = 0x100000;
    D_69290[7].v = 0xff0000;
    D_69290[3].u = -0x100000;
    D_69290[3].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

void sub_36c20(SECTION *p)
{
    int n, a, b;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p->size;
    p->open = fixMul(b, a);
    viewX += p->open;
    sub_36800(p);
}

void sub_36c90(SECTION *p)
{
    int n, a, b;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p->size;
    p->open = fixMul(b, a);
    viewX -= p->open;
    sub_36800(p);
}

void sub_36d00(SECTION *p)
{
    int n, a, b;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p->height;
    p->open = fixMul(b, a);
    viewY += p->open;
    sub_36800(p);
}

void sub_36d70(SECTION *p)
{
    int n, a, b;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    b = n * 4;
    a = p->height;
    p->open = fixMul(b, a);
    viewY -= p->open;
    sub_36800(p);
}

/* A fan */
void sub_36de0(SECTION *p)
{
    SCALE scale;

    p->phase += frameTime / 4;
    scale.scale = 0x7fffffff / (p->height << 8) * 2;
    scale.scale = fixMul(scale.scale, 0x12000);
    sub_16510(&scale);
    sub_17270(D_101384);
    scale.scale = 0x14000;
    sub_16510(&scale);
    sub_1d220(0, p->phase, 0, 0, 0, 0);
    sub_17270(D_10137c);
    popMatrix();
}

/* Jaws that close from above and below */
void sub_36ea0(SECTION *s)
{
    int a, x, y, z;
    SCALE scale;

    sub_42fc4();
    s->phase += frameTime / 4;
    a = s->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    s->open = fixMul(a * 2, s->height);
    scale.scale = 0x7fffffff / (s->height << 8) * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewY = y + s->open;
    sub_16510(&scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    sub_17270(D_101370);
    popMatrix();
    viewX = x;
    viewY = y - s->open;
    viewZ = z;
    sub_16510(&scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    sub_17270(D_101368);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
}

/* The two jaws of a door */
void sub_36fe0(SECTION *p)
{
    int a, x, y, z;
    SCALE scale;

    sub_42fc4();
    p->phase += frameTime / 4;
    a = p->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    p->open = fixMul(a * 2, p->size);
    scale.scale = 0x7fffffff / (p->size << 8) * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewX = x + p->open;
    sub_16510(&scale);
    sub_17270(D_101370);
    viewX = x - p->open;
    viewY = y;
    viewZ = z;
    sub_16510(&scale);
    sub_17270(D_101368);
    viewX = x;
    viewY = y;
    viewZ = z;
}

void sub_370f0(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
    sub_17270(D_10136c);
}

void sub_37130(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->size << 8) * 2;
    sub_16510(&scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    sub_17270(D_10136c);
    popMatrix();
}

void sub_37410(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
}

void sub_37440(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void sub_37490(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->height << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void sub_374e0(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->height << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

/* The iris */
void sub_37530(SECTION *s)
{
    SCALE scale;

    s->phase = fixDiv(D_101378[4], D_101378[2] * D_101378[3]);
    scale.scale = mulDiv(0x10000, 0x400, s->size);
    sub_16510(&scale);
    sub_17270(D_101378);
}

/* What is at the end of a section */
void sub_37620(SECTION *s)
{
    switch (s->end) {
    case 1:
        sub_34fc0(s);
        break;
    case 2:
        sub_35330(s, 0);
        break;
    case 3:
        sub_35330(s, 1);
        break;
    case 4:
        sub_35480(s);
        break;
    case 5:
        sub_35680(s);
        break;
    case 6:
        sub_35a80(s);
        break;
    case 7:
        sub_35880(s);
        break;
    case 8:
        sub_36c20(s);
        break;
    case 9:
        sub_36c90(s);
        break;
    case 10:
        sub_36d00(s);
        break;
    case 11:
        sub_36d70(s);
        break;
    case 12:
        sub_35c80(s);
        break;
    case 13:
        sub_35e40(s);
        break;
    case 14:
        sub_361f0(s);
        break;
    case 15:
        sub_36020(s);
        break;
    case 16:
        sub_363c0(s);
        break;
    case 17:
        sub_36500(s);
        break;
    case 18:
        sub_36de0(s);
        break;
    case 19:
        sub_36ea0(s);
        break;
    case 20:
        sub_36fe0(s);
        break;
    case 21:
        sub_370f0(s);
        break;
    case 22:
        sub_37130(s);
        break;
    case 23:
        sub_37180(s);
        break;
    case 24:
        sub_371d0(s);
        break;
    case 25:
        drawElectric(s);
        break;
    case 26:
        sub_37410(s);
        break;
    case 27:
        sub_37440(s);
        break;
    case 28:
        sub_37490(s);
        break;
    case 29:
        sub_374e0(s);
        break;
    case 30:
        sub_37530(s);
        break;
    }
}

/* The walls of a section */
void sub_37bd0(SECTION *s, int n, GROUNDTEXTURE *textures)
{
    FACE face;
    int flash, light, i, j;

    flash = 0;
    light = s->light + sub_1a7a0(n);
    if (s->end == 25 && s->phase < 0x8000)
        light += rand() & 0x1fff;
    if (n < 127 && s[1].end == 25 && s[1].phase < 0x8000)
        light += rand() & 0x1fff;
    if (light > 65535)
        light = 65535;
    sub_158e0(light);
    if (s->wall != -1) {
        viewA = fixMul(s->normal[s->wall].x, s->level);
        viewB = fixMul(s->normal[s->wall].y, s->level);
        viewC = fixMul(s->normal[s->wall].z, s->level);
    } else {
        viewA = 0;
        viewB = 0;
        viewC = 0;
    }
    if (s->blink) {
        flash = 1;
        s->clock += frameTime;
        switch (s->blink) {
        case 1:
            if (s->clock & 0x10000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 2:
            if (!(s->clock & 0x18000)) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 3:
            if (s->clock & 0x18000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 4:
            s->clock ^= 0x100000;
            if (s->clock & 0x100000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        }
    }
    if (s->spin && !D_64d40) {
        s->turn += fixMul(s->spin, frameTime);
        s->unknown1c += fixMul(s->spin, frameTime);
        s->unknown20 += fixMul(s->spin, frameTime);
        s->unknown24 += fixMul(s->spin, frameTime);
        sub_33f00(s);
    }
    for (i = 0; i < s->count; i++) {
        worldToView(i, &s->corners[i]);
        worldToView(100 + i, &s->outer[i]);
    }
    for (i = 0; i < s->count; i++) {
        sub_107a0(&textures[s->textures[i]]);
        j = i + 1;
        if (j >= s->count)
            j = 0;
        if (!flash || i != s->wall) {
            D_69290[i].u = 0x10000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0xff0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0xff0000;
            D_69290[100 + j].v = 0xff0000;
            D_69290[100 + i].u = 0x10000;
            D_69290[100 + i].v = 0xff0000;
        } else if (flash == 1) {
            D_69290[i].u = 0x10000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0x7f0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0x7f0000;
            D_69290[100 + j].v = 0x7f0000;
            D_69290[100 + i].u = 0x10000;
            D_69290[100 + i].v = 0x7f0000;
        } else {
            D_69290[i].u = 0x810000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0xff0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0xff0000;
            D_69290[100 + j].v = 0x7f0000;
            D_69290[100 + i].u = 0x810000;
            D_69290[100 + i].v = 0x7f0000;
        }
        if (s->normal[i].x == s->normal2[i].x && s->normal[i].y == s->normal2[i].y) {
            face.count = 4;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            face.v[3] = 100 + i;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
        } else {
            face.count = 3;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
            face.normal.x = s->normal2[i].x;
            face.normal.y = s->normal2[i].y;
            face.normal.z = s->normal2[i].z;
            face.distance = s->distance2[i];
            face.v[0] = 100 + j;
            face.v[1] = 100 + i;
            face.v[2] = i;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
        }
    }
}

void sub_38160(int n)
{
    int i, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            sub_1e410(&objects[i]);
}

/* Draws a section of a tunnel */
void sub_381c0(int n)
{
    int at[4];
    SCALE scale;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    at[1] = D_f2d34[n].x << 8;
    at[2] = D_f2d34[n].y << 8;
    at[3] = n << 20;
    sub_157c0(at);
    scale.scale = 256;
    sub_16510(&scale);
    if (D_f2d34[n].end != 2)
        sub_37bd0(&D_f2d34[n], n, D_ff91c);
    if (n > 0 && D_f2d34[n].count == D_f2d34[n - 1].count && D_f2d34[n].turn != D_f2d34[n - 1].unknown1c
        && D_f2d34[n].count == 4 && D_f2d34[n - 1].count == 4)
        sub_351a0(D_f2d34, n);
    sub_38160(n);
    if (D_f2d34[n].end) {
        sub_157c0(at);
        sub_16510(&scale);
        sub_107a0(&D_ff91c[D_f2d34[n].texture]);
        sub_37620(&D_f2d34[n]);
    }
}

/* How far a point is outside the tunnel's walls */
VEC sub_38340(VEC *p)
{
    VEC out;
    int n, i, x, y, z, d;
    SECTION *s;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    n = p->z / 0x100000;
    if (n < D_64d60 && n >= 0) {
        s = &D_f2d34[n];
        x = p->x / 256 - s->x;
        y = p->y / 256 - s->y;
        z = p->z / 256 - (n << 12);
        for (i = 0; i < s->count; i++) {
            d = x * s->normal[i].x + y * s->normal[i].y + z * s->normal[i].z;
            if (d < s->distance[i]) {
                d = s->distance[i] - d;
                out.x += fixMul(d, s->normal[i].x) / 256;
                out.y += fixMul(d, s->normal[i].y) / 256;
                out.z += fixMul(d, s->normal[i].z) / 256;
            }
        }
    }
    return out;
}

void sub_38500(int n)
{
    int i;
    SCALE scale;
    SCALE a;
    int at[4];
    int face[22];
    SECTION *p;

    at[1] = D_f2d34[n].x << 8;
    at[2] = D_f2d34[n].y << 8;
    at[3] = n << 20;
    sub_157c0(at);
    a.scale = 256;
    sub_16510(&a);
    p = &D_f2d34[n];
    for (i = 0; i < p->count; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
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
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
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

void sub_39970(SECTION *p, int n, GROUNDTEXTURE *textures)
{
    SECTION *a, *b;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    if (p[n].end != 2)
        sub_37bd0(&p[n], n, textures);
    if (n > 0) {
        a = &p[n - 1];
        b = &p[n];
        if (a->count == b->count && b->turn != a->unknown1c && b->count == 4 && a->count == b->count)
            sub_351a0(p, n);
    }
    b = &p[n];
    if (b->end) {
        sub_107a0(&textures[b->texture]);
        sub_37620(b);
    }
}

/* The number of a texture of the tunnel among those that are loaded */
int sub_39c20(int n)
{
    int i, found;

    if (n < 0 || n >= D_101380)
        fatalError("Bad texture index");
    found = -1;
    for (i = 0; i < D_101364; i++)
        if (!strcmp(D_e38b4[i].name, D_ff91c[n].name)) {
            found = i;
            break;
        }
    if (found == -1) {
        found = D_101364;
        strcpy(D_e38b4[found].name, D_ff91c[n].name);
        D_e38b4[found].changed = 0;
        sub_107a0(&D_e38b4[found]);
        D_101364++;
        if (D_101364 > 128)
            fatalError("tltc too big!");
    }
    return found;
}

void sub_39d30(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

void writeTunnelList(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to open tunnel list");
    fprintf(f, "%d\n", D_101360);
    for (i = 0; i < D_101360; i++) {
        fprintf(f, "%s\n", D_e44dc[i].name);
        fprintf(f, "%d,%d,%d\n", D_e44dc[i].from.x, D_e44dc[i].from.y, D_e44dc[i].from.z);
        fprintf(f, "%d,%d,%d\n", D_e44dc[i].to.x, D_e44dc[i].to.y, D_e44dc[i].to.z);
        fprintf(f, "%d\n", D_e44dc[i].unknown1730);
        fprintf(f, "%s\n", D_e44dc[i].unknown48);
        fprintf(f, "%s\n", D_e44dc[i].unknown58);
        fprintf(f, "%d\n", D_e44dc[i].unknown1734);
        fprintf(f, "%s\n", D_e44dc[i].unknown68);
        fprintf(f, "%s\n", D_e44dc[i].unknown78);
        fprintf(f, "%d\n", D_e44dc[i].unknown1738);
    }
    fclose(f);
}
