#include "game.h"

extern int cornersToClip, rightCorners, topCorners, leftCorners;
extern VERTEX faceToClip[];
VERTEX faceClippedRight[32], faceClippedLeft[32], faceClippedTop[32];

int clippedCornerCount, cornersToClip, leftCorners, topCorners, rightCorners;
VERTEX clippedFace[32], faceToClip[64];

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
    to->fog = clipMul(b->fog - a->fog, fraction) + a->fog;
    to->sx = -1;
}

void leftClip(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int fraction = clipDiv(a->x + a->z, a->x + a->z - b->x - b->z);

    to->z = clipMul(b->z - a->z, fraction) + a->z;
    to->x = -to->z;
    to->y = clipMul(b->y - a->y, fraction) + a->y;
    to->texture[2] = clipMul(b->texture[2] - a->texture[2], fraction) + a->texture[2];
    to->fog = clipMul(b->fog - a->fog, fraction) + a->fog;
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
    to->fog = clipMul(b->fog - a->fog, fraction) + a->fog;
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
    to->fog = clipMul(b->fog - a->fog, fraction) + a->fog;
    to->texture[0] = clipMul(b->texture[0] - a->texture[0], fraction) + a->texture[0];
    to->texture[1] = clipMul(b->texture[1] - a->texture[1], fraction) + a->texture[1];
    to->sx = -1;
}

void rightClipEdge(void)
{
    int i, j, sides;
    VERTEX *corner, *nextCorner;

    for (i = 0; i < cornersToClip; i++) {
        j = i + 1;
        if (j == cornersToClip)
            j = 0;
        corner = &faceToClip[i];
        nextCorner = &faceToClip[j];
        sides = 0;
        if (corner->x >= corner->z)
            sides = 1;
        if (nextCorner->x >= nextCorner->z)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedRight[rightCorners] = *corner;
            rightCorners++;
            break;
        case 1:
            rightClip(nextCorner, corner, &faceClippedRight[rightCorners]);
            rightCorners++;
            break;
        case 2:
            faceClippedRight[rightCorners] = *corner;
            rightCorners++;
            rightClip(corner, nextCorner, &faceClippedRight[rightCorners]);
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
    VERTEX *corner, *nextCorner;

    for (i = 0; i < rightCorners; i++) {
        j = i + 1;
        if (j == rightCorners)
            j = 0;
        corner = &faceClippedRight[i];
        nextCorner = &faceClippedRight[j];
        sides = 0;
        if (-corner->z >= corner->x)
            sides = 1;
        if (-nextCorner->z >= nextCorner->x)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedLeft[leftCorners] = *corner;
            leftCorners++;
            break;
        case 1:
            leftClip(nextCorner, corner, &faceClippedLeft[leftCorners]);
            leftCorners++;
            break;
        case 2:
            faceClippedLeft[leftCorners] = *corner;
            leftCorners++;
            leftClip(corner, nextCorner, &faceClippedLeft[leftCorners]);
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
    VERTEX *corner, *nextCorner;

    for (i = 0; i < leftCorners; i++) {
        j = i + 1;
        if (j == leftCorners)
            j = 0;
        corner = &faceClippedLeft[i];
        nextCorner = &faceClippedLeft[j];
        sides = 0;
        if (corner->y >= corner->z)
            sides = 1;
        if (nextCorner->y >= nextCorner->z)
            sides |= 2;
        switch (sides) {
        case 0:
            faceClippedTop[topCorners] = *corner;
            topCorners++;
            break;
        case 1:
            topClip(nextCorner, corner, &faceClippedTop[topCorners]);
            topCorners++;
            break;
        case 2:
            faceClippedTop[topCorners] = *corner;
            topCorners++;
            topClip(corner, nextCorner, &faceClippedTop[topCorners]);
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
    VERTEX *corner, *nextCorner;

    for (i = 0; i < topCorners; i++) {
        j = i + 1;
        if (j == topCorners)
            j = 0;
        corner = &faceClippedTop[i];
        nextCorner = &faceClippedTop[j];
        sides = 0;
        if (-corner->z >= corner->y)
            sides = 1;
        if (-nextCorner->z >= nextCorner->y)
            sides |= 2;
        switch (sides) {
        case 0:
            clippedFace[clippedCornerCount] = *corner;
            clippedCornerCount++;
            break;
        case 1:
            botClip(nextCorner, corner, &clippedFace[clippedCornerCount]);
            clippedCornerCount++;
            break;
        case 2:
            clippedFace[clippedCornerCount] = *corner;
            clippedCornerCount++;
            botClip(corner, nextCorner, &clippedFace[clippedCornerCount]);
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
    int i, x, out = 0, outside = -1;

    for (i = 0; i < count; i++) {
        x = vertices[cornerList[i]].sx;
        if (x & 0x80000000)
            out++;
        outside &= x;
    }
    if (out == count && outside & 255) {
        clippedCornerCount = 0;
        return;
    }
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

void displayClippedPoly(void)
{
    if (clippedCornerCount > 2)
        fillPolygon(clippedFace, clippedCornerCount);
}
