#include "game.h"

/* declared by address */
extern int D_ad970;
int sub_19a30();
int sub_19c40();
int sub_19e00();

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
void sub_1e720(void (*draw)(PUFF *), PUFF *p, VEC *at, int size);
void sub_19860(PLACE *p, int size, int a, int b);

extern struct { int unknown0[2], used, unknown[20]; } D_a7d40[256];
extern struct { int used, unknown[7]; } D_a7af8[16];
typedef struct { int unknown0[2], used, unknown0c, model, unknown14[8]; } TRAIL;
extern TRAIL D_a68d0[16];
extern int D_679c4[23];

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

int sub_1a820(void)
{
    int i, n = 0;

    for (i = 0; i < 256; i++)
        if (D_a7d40[i].used)
            n += 4096;
    for (i = 0; i < 16; i++)
        if (D_a7af8[i].used)
            n += 16384;
    return n;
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
