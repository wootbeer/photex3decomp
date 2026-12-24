#include <stdlib.h>
#include "matrix.h"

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
extern int frameTime;
extern int D_ad948, D_ad94c;
extern struct { int used; int unknown[15]; } D_b46e4[];
void sub_1c610(PUFF *p);
void sub_1e720(void (*draw)(PUFF *), PUFF *p, VEC *at, int size);
void sub_19860(PLACE *p, int size, int a, int b);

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
