#include "game.h"

/* declared by address */
extern int D_67b3c, D_ad970, D_db060;
int playSoundAt();
int sub_19330();
int sub_19a30();
int sub_19c40();
int sub_19e00();
int sub_1a190();
int sub_1bee0();
int sub_1c470();
int sub_40550();
void sub_1c040();
void sub_1c830();

typedef struct {
    int time;
    VEC at;
    int model;
} PUFF;

/* The start of an enemy, or something made to look like one. */
typedef struct {
    VEC at;
    int unknown[13];
} PLACE;

extern PUFF puffs[8];

extern int D_ad948, D_ad94c;

void sub_1c610(PUFF *p);
void sub_1c8e0();
void sub_1e720(void (*draw)(), void *p, VEC *at, int size);
void sub_19860(PLACE *p, int size, int a, int b);

typedef struct { int unknown0[2], used, unknown[2]; VEC at; int unknown20[15]; } SHOT;
extern SHOT D_a7d40[256];
/* An explosion */
typedef struct { int size; VEC at; int unknown10, time, end, speed; } BLAST;
extern BLAST D_a7af8[16];
extern int *D_a7cf8[18], *D_ad964, *D_ad968;
typedef struct { VEC at; int unknown[22], model, unknown2[7], alive, unknown3[11]; } TARGET;
extern TARGET *D_68158;
typedef struct { int time; VEC at; int model; } FLASH;
extern FLASH D_a5f90[8];
typedef struct { int unknown0[2], used, unknown0c, model, unknown14[8]; } TRAIL;
extern TRAIL D_a68d0[16];
extern int D_679c4[23];

void sub_18ed0(void)
{
    int i;

    for (i = 0; i < 18; i++) {
        sub_40550(D_a7cf8[i]);
        D_a7cf8[i] = 0;
    }
    sub_40550(D_ad968);
    D_ad968 = 0;
    sub_40550(D_ad964);
    D_ad964 = 0;
}

void playExplosionSound(VEC *at)
{
    switch (rand() * 5U / 32767) {
    case 0:
        playSoundAt("exp1.wav", 0, at);
        break;
    case 1:
        playSoundAt("exp2.wav", 0, at);
        break;
    case 2:
        playSoundAt("exp3.wav", 0, at);
        break;
    case 3:
        playSoundAt("exp4.wav", 0, at);
        break;
    case 4:
        playSoundAt("exp5.wav", 0, at);
        break;
    }
}

void sub_1a000(unsigned *p)
{
    switch (*p) {
    case 0:
        sub_19e00(p);
        break;
    case 3:
        sub_19c40(p);
        break;
    default:
        sub_19a30(p);
        break;
    }
}

void sub_1a030(void)
{
    BLAST *p = D_a7af8;
    VEC at;
    int i;

    for (i = 0; i < 16; i++) {
        if (p[i].end > 0) {
            at.x = p[i].at.x;
            at.y = p[i].at.y;
            at.z = p[i].at.z;
            p[i].time += fixMul(p[i].speed, frameTime);
            if (p[i].time > p[i].end)
                p[i].end = 0;
            else
                sub_1e720(sub_1a000, &p[i], &at, p[i].unknown10);
        }
    }
}

/* How much light a piece of the tunnel gets from shots and explosions */
int sub_1a7a0(int n)
{
    SHOT *p = D_a7d40;
    BLAST *q;
    int i, light = 0, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < 256; i++)
        if (p[i].used && from < p[i].at.z && to > p[i].at.z)
            light += 4096;
    q = D_a7af8;
    for (i = 0; i < 16; i++)
        if (q[i].size && from < q[i].at.z && to > q[i].at.z)
            light += 16384;
    return light;
}

int sub_1a820(void)
{
    SHOT *p = D_a7d40;
    BLAST *q;
    int i, light = 0;

    for (i = 0; i < 256; i++)
        if (p[i].used)
            light += 4096;
    q = D_a7af8;
    for (i = 0; i < 16; i++)
        if (q[i].size)
            light += 16384;
    return light;
}

int sub_1b3d0(int model)
{
    TRAIL *p = D_a68d0;
    int found = 0, i;

    for (i = 0; i < 16; i++, p++)
        if (p->used && model == p->model) {
            found = 1;
            break;
        }
    return found;
}

/* The next enemy to aim at, or -1 */
int sub_1b400(void)
{
    int i, n = D_67b3c, found = -1;
    TARGET *p;

    for (i = 0; i < D_db060; i++) {
        p = D_68158 + n;
        if (p->alive && p->model != 301 && sub_1e500(p->at.x, p->at.y, p->at.z, 0)) {
            found = n;
            break;
        }
        n++;
        if (n >= D_db060)
            n = 0;
    }
    n++;
    if (n >= D_db060)
        n = 0;
    D_67b3c = n;
    return found;
}

int sub_1ba60(void)
{
    int n = 0;

    do {
        D_ad970++;
        if (D_ad970 >= 23)
            D_ad970 = 0;
        n++;
        if (D_679c4[D_ad970])
            return D_ad970;
    } while (n < 23);
    fatalError("Weapon hose");
    return D_ad970;
}

void sub_1c020(void)
{
    sub_19330();
    sub_1a030();
    sub_1a190();
    sub_1bee0();
    sub_1c470();
    sub_1c830();
    sub_1c040();
}

void sub_1c040(void)
{
    int i;
    FLASH *p;
    VEC at;

    for (i = 0, p = D_a5f90; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            sub_1e720(sub_1c8e0, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void sub_1c5a0(VEC *at, int model)
{
    PUFF *p;
    int i, found = -1;

    for (i = 0; i < 8; i++)
        if (puffs[i].time == 0) {
            found = i;
            break;
        }
    if (found != -1) {
        p = &puffs[found];
        p->at.x = at->x;
        p->at.y = at->y;
        p->at.z = at->z;
        p->time = 32768;
        p->model = model;
    }
}

void sub_1c830(void)
{
    PUFF *p;
    int i;
    VEC at;

    for (i = 0, p = puffs; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            sub_1e720(sub_1c610, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void sub_1c8a0(VEC *at)
{
    PLACE p;

    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p, 60000, 1, 2);
}

void sub_1cb00(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(rand() - 16384, size * 4);
        p.at.y = at->y + fixMul(rand() - 16384, size * 4);
        p.at.z = at->z + fixMul(rand() - 16384, size * 4);
        sub_19860(&p, size * 2, 2, 0);
    }
    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p, size * 4, 2, 1);
}

void sub_1cbc0(void)
{
    if (D_ad948) {
        D_ad948 = 0;
        D_b46e4[D_ad94c].used = 0;
    }
}
