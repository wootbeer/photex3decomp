#include "game.h"
#include "double.h"
/* declared by address */

typedef struct { int edge[10]; } SHADOW;
SHADOW edges[16];
int lineCount, polygonCount, lastScanline, edgeCount, firstScanline;

SHADOW *findEdge(int n, SHADOW *not);
void drawSpan(SHADOW *right, int y, SHADOW *left);
#pragma aux drawSpan parm [edi] [ebx] [esi] modify [eax ebx ecx edx esi edi];

/* One edge of what is drawn, from its upper end down */
void addEdge(VERTEX *a, VERTEX *b)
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
        e = &edges[edgeCount];
        e->edge[0] = top;
        e->edge[1] = bottom;
        if (top < firstScanline)
            firstScanline = top;
        if (bottom > lastScanline)
            lastScanline = bottom;
        e->edge[2] = a->sx;
        e->edge[6] = a->texture[0];
        e->edge[8] = a->texture[1];
        e->edge[4] = a->texture[2];
        h = b->sy - a->sy;
        e->edge[3] = fixDiv(b->sx - a->sx, h);
        e->edge[7] = fixDiv(b->texture[0] - a->texture[0], h);
        e->edge[9] = fixDiv(b->texture[1] - a->texture[1], h);
        e->edge[5] = fixDiv(b->texture[2] - a->texture[2], h);
        f = (a->sy & 65535) ^ 65535;
        e->edge[2] += fixMul(e->edge[3], f);
        e->edge[6] += fixMul(e->edge[7], f);
        e->edge[8] += fixMul(e->edge[9], f);
        e->edge[4] += fixMul(e->edge[5], f);
        edgeCount++;
    }
}

SHADOW *findEdge(int n, SHADOW *not)
{
    int i;
    SHADOW *p = edges;

    for (i = 0; i < edgeCount; i++, p++)
        if (n == p->edge[0] && p != not)
            return p;
    return 0;
}

/* Draws a polygon of n corners, line by line between its left and right edges */
void fillPolygon(VERTEX *v, int count)
{
    int i, y;
    VERTEX *p;
    SHADOW *l, *r;

    polygonCount++;
    p = v;
    for (i = 0; i < count; i++, p++)
        if (p->sx == -1) {
            p->sx = mulDiv(p->x, scaleX, p->z) + centerX;
            p->sy = mulDiv(p->y, scaleY, p->z) + centerY;
        }
    firstScanline = screenHeight;
    lastScanline = 0;
    edgeCount = 0;
    for (i = 0; i < count; i++)
        addEdge(&v[i], &v[i + 1 < count ? i + 1 : 0]);
    l = findEdge(firstScanline, 0);
    if (!l)
        return;
    r = findEdge(firstScanline, l);
    if (!r)
        return;
    y = firstScanline;
    for (;; y++) {
        if (y >= l->edge[1]) {
            l->edge[0] = -1;
            l = findEdge(y, r);
            if (!l)
                return;
        }
        if (y >= r->edge[1]) {
            r->edge[0] = -1;
            r = findEdge(y, l);
            if (!r)
                return;
        }
        drawSpan(r, y, l);
        lineCount++;
        l->edge[2] += l->edge[3];
        l->edge[6] += l->edge[7];
        l->edge[8] += l->edge[9];
        l->edge[4] += l->edge[5];
        r->edge[2] += r->edge[3];
        r->edge[6] += r->edge[7];
        r->edge[8] += r->edge[9];
        r->edge[4] += r->edge[5];
    }
}
