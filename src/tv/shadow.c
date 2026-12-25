#include "game.h"

/* declared by address */
extern int D_1050b4, D_1050b8, D_1050bc, D_1050c0, D_1050c4;

typedef struct { int unknown[10]; } SHADOW;
extern SHADOW D_104e34[];

SHADOW *sub_3e840(int n, SHADOW *not);
void sub_49867(SHADOW *right, int y, SHADOW *left);
#pragma aux sub_49867 parm [edi] [ebx] [esi] modify [eax ebx ecx edx esi edi];

/* One edge of what is drawn, from its upper end down */
void sub_3e670(VERTEX *a, VERTEX *b)
{
    int top, bottom, h, f;
    SHADOW *e;
    int i;
    VERTEX *t;

    top = a->sy >> 16;
    bottom = b->sy >> 16;
    if (top != bottom) {
        if (a->sy > b->sy) {
            t = a;
            a = b;
            b = t;
            i = top;
            top = bottom;
            bottom = i;
        }
        e = &D_104e34[D_1050c0];
        e->unknown[0] = top;
        e->unknown[1] = bottom;
        if (top < D_1050c4)
            D_1050c4 = top;
        if (bottom > D_1050bc)
            D_1050bc = bottom;
        e->unknown[2] = a->sx;
        e->unknown[6] = a->unknown[0];
        e->unknown[8] = a->unknown[1];
        e->unknown[4] = a->unknown[2];
        h = b->sy - a->sy;
        e->unknown[3] = fixDiv(b->sx - a->sx, h);
        e->unknown[7] = fixDiv(b->unknown[0] - a->unknown[0], h);
        e->unknown[9] = fixDiv(b->unknown[1] - a->unknown[1], h);
        e->unknown[5] = fixDiv(b->unknown[2] - a->unknown[2], h);
        f = (a->sy & 65535) ^ 65535;
        e->unknown[2] += fixMul(e->unknown[3], f);
        e->unknown[6] += fixMul(e->unknown[7], f);
        e->unknown[8] += fixMul(e->unknown[9], f);
        e->unknown[4] += fixMul(e->unknown[5], f);
        D_1050c0++;
    }
}

SHADOW *sub_3e840(int n, SHADOW *not)
{
    int i;
    SHADOW *p = D_104e34;

    for (i = 0; i < D_1050c0; i++, p++)
        if (n == p->unknown[0] && p != not)
            return p;
    return 0;
}

/* Draws a polygon of n corners, line by line between its left and right edges */
void sub_3e880(VERTEX *v, int n)
{
    int i, y;
    VERTEX *p;
    SHADOW *l, *r;

    D_1050b8++;
    p = v;
    for (i = 0; i < n; i++, p++)
        if (p->sx == -1) {
            p->sx = mulDiv(p->x, scaleX, p->z) + centerX;
            p->sy = mulDiv(p->y, scaleY, p->z) + centerY;
        }
    D_1050c4 = D_64da4;
    D_1050bc = 0;
    D_1050c0 = 0;
    for (i = 0; i < n; i++)
        sub_3e670(&v[i], &v[i + 1 < n ? i + 1 : 0]);
    l = sub_3e840(D_1050c4, 0);
    if (!l)
        return;
    r = sub_3e840(D_1050c4, l);
    if (!r)
        return;
    y = D_1050c4;
    for (;; y++) {
        if (y >= l->unknown[1]) {
            l->unknown[0] = -1;
            l = sub_3e840(y, r);
            if (!l)
                return;
        }
        if (y >= r->unknown[1]) {
            r->unknown[0] = -1;
            r = sub_3e840(y, l);
            if (!r)
                return;
        }
        sub_49867(r, y, l);
        D_1050b4++;
        l->unknown[2] += l->unknown[3];
        l->unknown[6] += l->unknown[7];
        l->unknown[8] += l->unknown[9];
        l->unknown[4] += l->unknown[5];
        r->unknown[2] += r->unknown[3];
        r->unknown[6] += r->unknown[7];
        r->unknown[8] += r->unknown[9];
        r->unknown[4] += r->unknown[5];
    }
}
