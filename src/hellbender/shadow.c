#include "game.h"

/* One side of what is drawn: what it is in this line, and how much that changes to the next */
typedef struct {
    int top, bottom, x, stepX, light, stepLight, u, stepU, v, stepV, depth, stepDepth, fog, stepFog;
} EDGE;

void drawSpan(int y, EDGE *left, EDGE *right);

int polygonCount;
int depthBias = 0x7e000000;

int spansShown, cornerMode, polygonKind3D;
static EDGE edges[16];
static int lastScanline, firstScanline, edgeCount;

void addEdge(VERTEX *a, VERTEX *b)
{
    EDGE *e;
    int top, bottom, f, i;
    unsigned h, scale;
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
        e->top = top;
        e->bottom = bottom;
        if (top < firstScanline)
            firstScanline = top;
        if (bottom > lastScanline)
            lastScanline = bottom;
        e->x = a->sx;
        e->u = a->texture[0];
        e->v = a->texture[1];
        e->light = a->texture[2];
        e->fog = a->fog;
        e->depth = a->z;
        h = b->sy - a->sy;
        if (h < 65536)
            scale = 0;
        else
            scale = 0xffffffff / h;
        e->stepX = fixMul(b->sx - a->sx, scale);
        e->stepU = fixMul(b->texture[0] - a->texture[0], scale);
        e->stepV = fixMul(b->texture[1] - a->texture[1], scale);
        e->stepLight = fixMul(b->texture[2] - a->texture[2], scale);
        e->stepFog = fixMul(b->fog - a->fog, scale);
        e->stepDepth = fixMul(b->z - a->z, scale);
        f = (a->sy & 65535) ^ 65535;
        e->x += fixMul(e->stepX, f);
        e->u += fixMul(e->stepU, f);
        e->v += fixMul(e->stepV, f);
        e->light += fixMul(e->stepLight, f);
        e->fog += fixMul(e->stepFog, f);
        e->depth += fixMul(e->stepDepth, f);
        edgeCount++;
    }
}

EDGE *findEdge(int n, EDGE *not)
{
    int i;
    EDGE *p = edges;

    for (i = 0; i < edgeCount; i++) {
        if (n == p->top && p != not)
            return p;
        p++;
    }
    return 0;
}

/* For the depth buffer: 1 / z */
void computeZbuffer(VERTEX *v, int n)
{
    int i, z;

    for (i = 0; i < n; i++) {
        z = v[i].z >> 8;
        if (z)
            v[i].z = 0x7fffff / z + depthBias;
        else
            v[i].z = depthBias + 0x7fffff;
    }
}

/* For a texture in perspective: u, v and 1 for each corner, divided by its depth. The nearest keeps them as they are */
void divideByNearest(VERTEX *v, int n)
{
    int tmp;
    int i, i2, nearest = 0x7fffffff;

    for (i = 0; i < n; i++) {
        tmp = v[i].z;
        if (nearest > tmp)
            nearest = v[i].z;
    }
    for (i2 = 0; i2 < n; i2++) {
        if (v[i2].z) {
            v[i2].texture[0] = mulDiv(v[i2].texture[0], nearest, v[i2].z);
            v[i2].texture[1] = mulDiv(v[i2].texture[1], nearest, v[i2].z);
            v[i2].z = mulDiv(nearest, 0x1000000, v[i2].z);
        }
    }
}

/* The same with the depth itself, for the depth buffer */
void divideByDepth(VERTEX *v, int n)
{
    int tmp;
    int i, z;

    for (i = 0; i < n; i++) {
        tmp = v[i].z;
        z = tmp;
        if (z > 256)
            z = 0x7fffffff / (z >> 8);
        else
            z = 0x7fffffff;
        v[i].texture[0] = fixMul(v[i].texture[0] >> 8, z);
        v[i].texture[1] = fixMul(v[i].texture[1] >> 8, z);
        v[i].z = z;
    }
}

/* From 0 to 1, as the lines want it: 1 is dark */
void turnLights(VERTEX *v, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (v[i].texture[2] > 65535)
            v[i].texture[2] = 65535;
        if (v[i].texture[2] < 0)
            v[i].texture[2] = 0;
        v[i].texture[2] = ((v[i].texture[2] ^ 65535) << 4) + 65536;
    }
}

/* Draws a polygon of n corners, line by line between its left and right edges */
void fillPolygon(VERTEX *v, int n)
{
    VERTEX *p;
    EDGE *l, *r;
    int i, y, next;

    polygonCount++;
    p = v;
    for (i = 0; i < n; i++, p++)
        if (p->sx & 0x80000000) {
            p->sx = mulDiv(p->x, scaleX, p->z) + centerX;
            p->sy = mulDiv(p->y, scaleY, p->z) + centerY;
        }
    if (direct3DActive) {
        drawPolygon3D(v, n, polygonKind3D);
        return;
    }
    switch (cornerMode) {
    case 1:
        computeZbuffer(v, n);
        break;
    case 2:
        divideByNearest(v, n);
        break;
    case 3:
        divideByDepth(v, n);
        break;
    case 4:
        turnLights(v, n);
        break;
    case 5:
        divideByNearest(v, n);
        turnLights(v, n);
        break;
    }
    firstScanline = screenHeight;
    lastScanline = 0;
    edgeCount = 0;
    for (i = 0; i < n; i++) {
        next = i + 1;
        if (next >= n)
            next = 0;
        addEdge(&v[i], &v[next]);
    }
    l = findEdge(firstScanline, 0);
    if (!l)
        return;
    r = findEdge(firstScanline, l);
    if (!r)
        return;
    y = firstScanline;
    for (;; y++) {
        if (y >= l->bottom) {
            l->top = -1;
            l = findEdge(y, r);
            if (!l)
                return;
        }
        if (y >= r->bottom) {
            r->top = -1;
            r = findEdge(y, l);
            if (!r)
                return;
        }
        drawSpan(y, l, r);
        l->x += l->stepX;
        l->u += l->stepU;
        l->v += l->stepV;
        l->light += l->stepLight;
        l->depth += l->stepDepth;
        l->fog += l->stepFog;
        r->x += r->stepX;
        r->u += r->stepU;
        r->v += r->stepV;
        r->light += r->stepLight;
        r->depth += r->stepDepth;
        r->fog += r->stepFog;
    }
}
