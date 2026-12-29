#include "game.h"

/* One side of what is drawn: what it is in this line, and how much that changes to the next */
typedef struct {
    int top, bottom, x, stepX, light, stepLight, u, stepU, v, stepV, depth, stepDepth, fog, stepFog;
} EDGE;

void drawSpan(int y, EDGE *left, EDGE *right);

int polygonCount;
int depthBias = 0x7e000000;

int spanCount, cornerMode, polygonKind3D;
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

EDGE *findEdge(int line, EDGE *not)
{
    int i;
    EDGE *edge = edges;

    for (i = 0; i < edgeCount; i++) {
        if (line == edge->top && edge != not)
            return edge;
        edge++;
    }
    return 0;
}

/* For the depth buffer: 1 / z */
void computeZbuffer(VERTEX *vertex, int count)
{
    int i, z;

    for (i = 0; i < count; i++) {
        z = vertex[i].z >> 8;
        if (z)
            vertex[i].z = 0x7fffff / z + depthBias;
        else
            vertex[i].z = depthBias + 0x7fffff;
    }
}

/* For a texture in perspective: u, v and 1 for each corner, divided by its depth. The nearest keeps them as they are */
void divideByNearest(VERTEX *vertex, int count)
{
    int depth;
    int i, i2, nearest = 0x7fffffff;

    for (i = 0; i < count; i++) {
        depth = vertex[i].z;
        if (nearest > depth)
            nearest = vertex[i].z;
    }
    for (i2 = 0; i2 < count; i2++) {
        if (vertex[i2].z) {
            vertex[i2].texture[0] = mulDiv(vertex[i2].texture[0], nearest, vertex[i2].z);
            vertex[i2].texture[1] = mulDiv(vertex[i2].texture[1], nearest, vertex[i2].z);
            vertex[i2].z = mulDiv(nearest, 0x1000000, vertex[i2].z);
        }
    }
}

/* The same with the depth itself, for the depth buffer */
void divideByDepth(VERTEX *vertex, int count)
{
    int depth;
    int i, z;

    for (i = 0; i < count; i++) {
        depth = vertex[i].z;
        z = depth;
        if (z > 256)
            z = 0x7fffffff / (z >> 8);
        else
            z = 0x7fffffff;
        vertex[i].texture[0] = fixMul(vertex[i].texture[0] >> 8, z);
        vertex[i].texture[1] = fixMul(vertex[i].texture[1] >> 8, z);
        vertex[i].z = z;
    }
}

/* From 0 to 1, as the lines want it: 1 is dark */
void invertLights(VERTEX *vertex, int count)
{
    int i;

    for (i = 0; i < count; i++) {
        if (vertex[i].texture[2] > 65535)
            vertex[i].texture[2] = 65535;
        if (vertex[i].texture[2] < 0)
            vertex[i].texture[2] = 0;
        vertex[i].texture[2] = ((vertex[i].texture[2] ^ 65535) << 4) + 65536;
    }
}

/* Draws a polygon of "count" corners, line by line between its left and right edges */
void fillPolygon(VERTEX *vertex, int count)
{
    VERTEX *p;
    EDGE *left, *right;
    int i, y, next;

    polygonCount++;
    p = vertex;
    for (i = 0; i < count; i++, p++)
        if (p->sx & 0x80000000) {
            p->sx = mulDiv(p->x, scaleX, p->z) + centerX;
            p->sy = mulDiv(p->y, scaleY, p->z) + centerY;
        }
    if (direct3DActive) {
        drawPolygon3D(vertex, count, polygonKind3D);
        return;
    }
    switch (cornerMode) {
    case 1:
        computeZbuffer(vertex, count);
        break;
    case 2:
        divideByNearest(vertex, count);
        break;
    case 3:
        divideByDepth(vertex, count);
        break;
    case 4:
        invertLights(vertex, count);
        break;
    case 5:
        divideByNearest(vertex, count);
        invertLights(vertex, count);
        break;
    }
    firstScanline = screenHeight;
    lastScanline = 0;
    edgeCount = 0;
    for (i = 0; i < count; i++) {
        next = i + 1;
        if (next >= count)
            next = 0;
        addEdge(&vertex[i], &vertex[next]);
    }
    left = findEdge(firstScanline, 0);
    if (!left)
        return;
    right = findEdge(firstScanline, left);
    if (!right)
        return;
    y = firstScanline;
    for (;; y++) {
        if (y >= left->bottom) {
            left->top = -1;
            left = findEdge(y, right);
            if (!left)
                return;
        }
        if (y >= right->bottom) {
            right->top = -1;
            right = findEdge(y, left);
            if (!right)
                return;
        }
        drawSpan(y, left, right);
        left->x += left->stepX;
        left->u += left->stepU;
        left->v += left->stepV;
        left->light += left->stepLight;
        left->depth += left->stepDepth;
        left->fog += left->stepFog;
        right->x += right->stepX;
        right->u += right->stepU;
        right->v += right->stepV;
        right->light += right->stepLight;
        right->depth += right->stepDepth;
        right->fog += right->stepFog;
    }
}
