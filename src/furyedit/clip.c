/* Fury3's clip.c. Changed in the editor: faceClippedTop has half the room */
#include "game.h"

/* A triangle that goes out of view is cut where its edge meets the border */
__inline int clipDiv(int a, int b)
{
    __asm {
        mov edx, a
        mov ebx, b
        cmp edx, ebx
        jge over
        neg ebx
        cmp edx, ebx
        jle under
        neg ebx
        xor eax, eax
        sar edx, 1
        rcr eax, 1
        idiv ebx
        jmp done
    over:
        mov eax, 7fffffffh
        jmp done
    under:
        neg ebx
        mov eax, 80000000h
    done:
    }
}

__inline int clipMul(int a, int b)
{
    __asm {
        mov eax, a
        mov edx, b
        imul edx
        adc eax, eax
        adc edx, edx
        mov eax, edx
    }
}

void rightClip(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int fraction = clipDiv(a->z - a->x, b->x + a->z - (a->x + b->z));

    to->x = to->z = clipMul(b->z - a->z, fraction) + a->z;
    to->y = clipMul(b->y - a->y, fraction) + a->y;
    to->texture[0] = clipMul(b->texture[0] - a->texture[0], fraction) + a->texture[0];
    to->texture[1] = clipMul(b->texture[1] - a->texture[1], fraction) + a->texture[1];
    to->texture[2] = clipMul(b->texture[2] - a->texture[2], fraction) + a->texture[2];
    to->sx = -1;
}

void leftClip(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int fraction = clipDiv(a->x + a->z, a->x + a->z - b->x - b->z);

    to->z = clipMul(b->z - a->z, fraction) + a->z;
    to->x = -to->z;
    to->y = clipMul(b->y - a->y, fraction) + a->y;
    to->texture[2] = clipMul(b->texture[2] - a->texture[2], fraction) + a->texture[2];
    to->texture[0] = clipMul(b->texture[0] - a->texture[0], fraction) + a->texture[0];
    to->texture[1] = clipMul(b->texture[1] - a->texture[1], fraction) + a->texture[1];
    to->sx = -1;
}

void topClip(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int fraction = clipDiv(a->z - a->y, b->y + a->z - (a->y + b->z));

    to->y = to->z = clipMul(b->z - a->z, fraction) + a->z;
    to->x = clipMul(b->x - a->x, fraction) + a->x;
    to->texture[2] = clipMul(b->texture[2] - a->texture[2], fraction) + a->texture[2];
    to->texture[0] = clipMul(b->texture[0] - a->texture[0], fraction) + a->texture[0];
    to->texture[1] = clipMul(b->texture[1] - a->texture[1], fraction) + a->texture[1];
    to->sx = -1;
}

void botClip(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int fraction = clipDiv(a->y + a->z, a->y + a->z - (b->y + b->z));

    to->z = clipMul(b->z - a->z, fraction) + a->z;
    to->y = -to->z;
    to->x = clipMul(b->x - a->x, fraction) + a->x;
    to->texture[2] = clipMul(b->texture[2] - a->texture[2], fraction) + a->texture[2];
    to->texture[0] = clipMul(b->texture[0] - a->texture[0], fraction) + a->texture[0];
    to->texture[1] = clipMul(b->texture[1] - a->texture[1], fraction) + a->texture[1];
    to->sx = -1;
}

VERTEX faceClippedRight[32], faceClippedLeft[32], faceClippedTop[32];
int clippedCornerCount, cornersToClip, botCorners, leftCorners, topCorners, rightCorners;
VERTEX clippedFace[32], faceToClip[32];

void rightClipEdge(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < cornersToClip; i++) {
        j = i + 1;
        if (j == cornersToClip)
            j = 0;
        a = &faceToClip[i];
        b = &faceToClip[j];
        sides = 0;
        if (a->x >= a->z)
            sides = 1;
        if (b->x >= b->z)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedRight[rightCorners] = *a;
            rightCorners++;
            break;
        case 1:
            rightClip(b, a, &faceClippedRight[rightCorners]);
            rightCorners++;
            faceClippedRight[rightCorners] = *b;
            rightCorners++;
            break;
        case 2:
            faceClippedRight[rightCorners] = *a;
            rightCorners++;
            rightClip(a, b, &faceClippedRight[rightCorners]);
            rightCorners++;
            break;
        case 3:
            break;
        }
    }
}

void leftClipEdge(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < rightCorners; i++) {
        j = i + 1;
        if (j == rightCorners)
            j = 0;
        a = &faceClippedRight[i];
        b = &faceClippedRight[j];
        sides = 0;
        if (-a->z >= a->x)
            sides = 1;
        if (-b->z >= b->x)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedLeft[leftCorners] = *a;
            leftCorners++;
            break;
        case 1:
            leftClip(b, a, &faceClippedLeft[leftCorners]);
            leftCorners++;
            faceClippedLeft[leftCorners] = *b;
            leftCorners++;
            break;
        case 2:
            faceClippedLeft[leftCorners] = *a;
            leftCorners++;
            leftClip(a, b, &faceClippedLeft[leftCorners]);
            leftCorners++;
            break;
        case 3:
            break;
        }
    }
}

void topClipEdge(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < leftCorners; i++) {
        j = i + 1;
        if (j == leftCorners)
            j = 0;
        a = &faceClippedLeft[i];
        b = &faceClippedLeft[j];
        sides = 0;
        if (a->y >= a->z)
            sides = 1;
        if (b->y >= b->z)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedTop[topCorners] = *a;
            topCorners++;
            break;
        case 1:
            topClip(b, a, &faceClippedTop[topCorners]);
            topCorners++;
            faceClippedTop[topCorners] = *b;
            topCorners++;
            break;
        case 2:
            faceClippedTop[topCorners] = *a;
            topCorners++;
            topClip(a, b, &faceClippedTop[topCorners]);
            topCorners++;
            break;
        case 3:
            break;
        }
    }
}

void botClipEdge(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < topCorners; i++) {
        j = i + 1;
        if (j == topCorners)
            j = 0;
        a = &faceClippedTop[i];
        b = &faceClippedTop[j];
        sides = 0;
        if (-a->z >= a->y)
            sides = 1;
        if (-b->z >= b->y)
            sides |= 2;
        switch (sides) {
        case 0:
            clippedFace[clippedCornerCount] = *a;
            clippedCornerCount++;
            break;
        case 1:
            botClip(b, a, &clippedFace[clippedCornerCount]);
            clippedCornerCount++;
            clippedFace[clippedCornerCount] = *b;
            clippedCornerCount++;
            break;
        case 2:
            clippedFace[clippedCornerCount] = *a;
            clippedCornerCount++;
            botClip(a, b, &clippedFace[clippedCornerCount]);
            clippedCornerCount++;
            break;
        case 3:
            break;
        }
    }
}

void clampCorners(void)
{
    int i;
    VERTEX *corner;

    for (i = 0; i < clippedCornerCount; i++) {
        corner = &clippedFace[i];
        if (corner->z == 0) {
            corner->z = 1;
            corner->x = 0;
            corner->y = 0;
        } else if (corner->x > corner->z)
            corner->x = corner->z;
        else if (corner->x < -corner->z)
            corner->x = -corner->z;
        else if (corner->y > corner->z)
            corner->y = corner->z;
        else if (corner->y < -corner->z)
            corner->y = -corner->z;
    }
}

/* The part of a polygon that is in view, cut at each side in turn */
void clipPoly(int count, int *cornerList)
{
    int i, out = 0;

    for (i = 0; i < count; i++)
        if (vertices[cornerList[i]].sx == -1)
            out++;
    if (out == 0) {
        clippedCornerCount = 0;
        for (i = 0; i < count; i++) {
            clippedFace[clippedCornerCount] = vertices[cornerList[i]];
            clippedCornerCount++;
        }
    } else {
        cornersToClip = 0;
        rightCorners = 0;
        leftCorners = 0;
        topCorners = 0;
        clippedCornerCount = 0;
        for (i = 0; i < count; i++) {
            faceToClip[cornersToClip] = vertices[cornerList[i]];
            cornersToClip++;
        }
        rightClipEdge();
        if (rightCorners < 3)
            return;
        leftClipEdge();
        if (leftCorners < 3)
            return;
        topClipEdge();
        if (topCorners < 3)
            return;
        botClipEdge();
        if (clippedCornerCount < 3)
            return;
        clampCorners();
    }
}

void divideByDepth(VERTEX *corner)
{
    int z = corner->z >> 8;

    if (z)
        corner->texture[2] = 0x7fffffff / z;
    else
        corner->texture[2] = 0x7fffffff;
    corner->texture[0] = fixMul(corner->texture[0] >> 8, corner->texture[2]);
    corner->texture[1] = fixMul(corner->texture[1] >> 8, corner->texture[2]);
}

void divideCorners(void)
{
    int i;

    for (i = 0; i < clippedCornerCount; i++)
        divideByDepth(&clippedFace[i]);
}

void computeZbuffer(void)
{
    int i;

    for (i = 0; i < clippedCornerCount; i++) {
        int z;

        z = clippedFace[i].z >> 8;
        if (z)
            clippedFace[i].texture[2] = 0x7fffffff / z;
        else
            clippedFace[i].texture[2] = 0x7fffffff;
    }
}

void displayClippedPoly(void)
{
    if (clippedCornerCount > 2)
        fillPolygon(clippedFace, clippedCornerCount);
}
