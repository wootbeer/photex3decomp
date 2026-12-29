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
    int top, bottom, height, f;
    SHADOW *shadow;
    int i;
    VERTEX *swap;

    top = a->sy >> 16;
    bottom = b->sy >> 16;
    if (top != bottom) {
        if (a->sy > b->sy) {
            swap = a;
            a = b;
            b = swap;
            i = top;
            top = bottom;
            bottom = i;
        }
        shadow = &edges[edgeCount];
        shadow->edge[0] = top;
        shadow->edge[1] = bottom;
        if (top < firstScanline)
            firstScanline = top;
        if (bottom > lastScanline)
            lastScanline = bottom;
        shadow->edge[2] = a->sx;
        shadow->edge[6] = a->texture[0];
        shadow->edge[8] = a->texture[1];
        shadow->edge[4] = a->texture[2];
        height = b->sy - a->sy;
        shadow->edge[3] = fixDiv(b->sx - a->sx, height);
        shadow->edge[7] = fixDiv(b->texture[0] - a->texture[0], height);
        shadow->edge[9] = fixDiv(b->texture[1] - a->texture[1], height);
        shadow->edge[5] = fixDiv(b->texture[2] - a->texture[2], height);
        f = (a->sy & 65535) ^ 65535;
        shadow->edge[2] += fixMul(shadow->edge[3], f);
        shadow->edge[6] += fixMul(shadow->edge[7], f);
        shadow->edge[8] += fixMul(shadow->edge[9], f);
        shadow->edge[4] += fixMul(shadow->edge[5], f);
        edgeCount++;
    }
}

SHADOW *findEdge(int n, SHADOW *not)
{
    int i;
    SHADOW *shadow = edges;

    for (i = 0; i < edgeCount; i++, shadow++)
        if (n == shadow->edge[0] && shadow != not)
            return shadow;
    return 0;
}

/* Draws a polygon of n corners, line by line between its left and right edges */
void fillPolygon(VERTEX *corners, int count)
{
    int i, y;
    VERTEX *corner;
    SHADOW *shadow, *r;

    polygonCount++;
    corner = corners;
    for (i = 0; i < count; i++, corner++)
        if (corner->sx == -1) {
            corner->sx = mulDiv(corner->x, scaleX, corner->z) + centerX;
            corner->sy = mulDiv(corner->y, scaleY, corner->z) + centerY;
        }
    firstScanline = screenHeight;
    lastScanline = 0;
    edgeCount = 0;
    for (i = 0; i < count; i++)
        addEdge(&corners[i], &corners[i + 1 < count ? i + 1 : 0]);
    shadow = findEdge(firstScanline, 0);
    if (!shadow)
        return;
    r = findEdge(firstScanline, shadow);
    if (!r)
        return;
    y = firstScanline;
    for (;; y++) {
        if (y >= shadow->edge[1]) {
            shadow->edge[0] = -1;
            shadow = findEdge(y, r);
            if (!shadow)
                return;
        }
        if (y >= r->edge[1]) {
            r->edge[0] = -1;
            r = findEdge(y, shadow);
            if (!r)
                return;
        }
        drawSpan(r, y, shadow);
        lineCount++;
        shadow->edge[2] += shadow->edge[3];
        shadow->edge[6] += shadow->edge[7];
        shadow->edge[8] += shadow->edge[9];
        shadow->edge[4] += shadow->edge[5];
        r->edge[2] += r->edge[3];
        r->edge[6] += r->edge[7];
        r->edge[8] += r->edge[9];
        r->edge[4] += r->edge[5];
    }
}
