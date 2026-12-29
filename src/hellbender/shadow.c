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
    EDGE *edge;
    int top, bottom, f, i;
    unsigned height, scale;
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
        edge = &edges[edgeCount];
        edge->top = top;
        edge->bottom = bottom;
        if (top < firstScanline)
            firstScanline = top;
        if (bottom > lastScanline)
            lastScanline = bottom;
        edge->x = a->sx;
        edge->u = a->texture[0];
        edge->v = a->texture[1];
        edge->light = a->texture[2];
        edge->fog = a->fog;
        edge->depth = a->z;
        height = b->sy - a->sy;
        if (height < 65536)
            scale = 0;
        else
            scale = 0xffffffff / height;
        edge->stepX = fixMul(b->sx - a->sx, scale);
        edge->stepU = fixMul(b->texture[0] - a->texture[0], scale);
        edge->stepV = fixMul(b->texture[1] - a->texture[1], scale);
        edge->stepLight = fixMul(b->texture[2] - a->texture[2], scale);
        edge->stepFog = fixMul(b->fog - a->fog, scale);
        edge->stepDepth = fixMul(b->z - a->z, scale);
        f = (a->sy & 65535) ^ 65535;
        edge->x += fixMul(edge->stepX, f);
        edge->u += fixMul(edge->stepU, f);
        edge->v += fixMul(edge->stepV, f);
        edge->light += fixMul(edge->stepLight, f);
        edge->fog += fixMul(edge->stepFog, f);
        edge->depth += fixMul(edge->stepDepth, f);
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
    VERTEX *corner;
    EDGE *left, *right;
    int i, y, next;

    polygonCount++;
    corner = vertex;
    for (i = 0; i < count; i++, corner++)
        if (corner->sx & 0x80000000) {
            corner->sx = mulDiv(corner->x, scaleX, corner->z) + centerX;
            corner->sy = mulDiv(corner->y, scaleY, corner->z) + centerY;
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
