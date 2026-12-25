#include "game.h"

/* declared by address */
extern int clippedCornerCount;
void drawPolygon();

/* A corner of a face, cut off at the edges of the view */
typedef struct { int x, y, z, u, v, scale, screen[2]; } CORNER;
extern CORNER clippedFace[];

void clampCorners(void)
{
    int i;
    CORNER *p;

    for (i = 0; i < clippedCornerCount; i++) {
        p = &clippedFace[i];
        if (p->z == 0) {
            p->z = 1;
            p->x = 0;
            p->y = 0;
        } else if (p->x > p->z)
            p->x = p->z;
        else if (p->x < -p->z)
            p->x = -p->z;
        else if (p->y > p->z)
            p->y = p->z;
        else if (p->y < -p->z)
            p->y = -p->z;
    }
}

void divideByDepth(CORNER *p)
{
    int z = p->z >> 8;

    if (z)
        p->scale = 0x7fffffff / z;
    else
        p->scale = 0x7fffffff;
    p->u = fixMul(p->u >> 8, p->scale);
    p->v = fixMul(p->v >> 8, p->scale);
}

void divideCorners(void)
{
    int i;

    for (i = 0; i < clippedCornerCount; i++)
        divideByDepth(&clippedFace[i]);
}

void invertDepths(void)
{
    int i, z;

    for (i = 0; i < clippedCornerCount; i++) {
        z = clippedFace[i].z >> 8;
        if (z)
            clippedFace[i].scale = 0x7fffffff / z;
        else
            clippedFace[i].scale = 0x7fffffff;
    }
}

void drawClippedFace(void)
{
    if (clippedCornerCount > 2)
        drawPolygon(clippedFace, clippedCornerCount);
}
