#include "game.h"

/* A triangle that goes out of view is cut where its edge meets the border */
int clipDiv(int a, int b);
#pragma aux clipDiv = "xor eax,eax" "sar edx,1" "rcr eax,1" "idiv ebx" parm [edx] [ebx] value [eax] modify [edx];
int clipMul(int a, int b);
#pragma aux clipMul = "imul edx" "add eax,eax" "adc edx,edx" "mov eax,edx" parm [eax] [edx] value [eax] modify [edx];

void sub_3ab90(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int t = clipDiv(a->z - a->x, b->x + a->z - (a->x + b->z));

    to->x = to->z = clipMul(b->z - a->z, t) + a->z;
    to->y = clipMul(b->y - a->y, t) + a->y;
    to->unknown[0] = clipMul(b->unknown[0] - a->unknown[0], t) + a->unknown[0];
    to->unknown[1] = clipMul(b->unknown[1] - a->unknown[1], t) + a->unknown[1];
    to->unknown[2] = clipMul(b->unknown[2] - a->unknown[2], t) + a->unknown[2];
    to->sx = -1;
}

void sub_3ac50(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int t = clipDiv(a->x + a->z, a->x + a->z - b->x - b->z);

    to->z = clipMul(b->z - a->z, t) + a->z;
    to->x = -to->z;
    to->y = clipMul(b->y - a->y, t) + a->y;
    to->unknown[2] = clipMul(b->unknown[2] - a->unknown[2], t) + a->unknown[2];
    to->unknown[0] = clipMul(b->unknown[0] - a->unknown[0], t) + a->unknown[0];
    to->unknown[1] = clipMul(b->unknown[1] - a->unknown[1], t) + a->unknown[1];
    to->sx = -1;
}

void sub_3ad10(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int t = clipDiv(a->z - a->y, b->y + a->z - (a->y + b->z));

    to->y = to->z = clipMul(b->z - a->z, t) + a->z;
    to->x = clipMul(b->x - a->x, t) + a->x;
    to->unknown[2] = clipMul(b->unknown[2] - a->unknown[2], t) + a->unknown[2];
    to->unknown[0] = clipMul(b->unknown[0] - a->unknown[0], t) + a->unknown[0];
    to->unknown[1] = clipMul(b->unknown[1] - a->unknown[1], t) + a->unknown[1];
    to->sx = -1;
}

void sub_3add0(VERTEX *a, VERTEX *b, VERTEX *to)
{
    int t = clipDiv(a->y + a->z, a->y + a->z - (b->y + b->z));

    to->z = clipMul(b->z - a->z, t) + a->z;
    to->y = -to->z;
    to->x = clipMul(b->x - a->x, t) + a->x;
    to->unknown[2] = clipMul(b->unknown[2] - a->unknown[2], t) + a->unknown[2];
    to->unknown[0] = clipMul(b->unknown[0] - a->unknown[0], t) + a->unknown[0];
    to->unknown[1] = clipMul(b->unknown[1] - a->unknown[1], t) + a->unknown[1];
    to->sx = -1;
}
