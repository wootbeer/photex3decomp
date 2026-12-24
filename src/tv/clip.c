#include "game.h"

/* declared by address */
extern int D_102b94, D_102b9c, D_102ba0, D_102ba4, D_102ba8;

/* A triangle that goes out of view is cut where its edge meets the border */
int clipDiv(int a, int b);
#pragma aux clipDiv = "xor eax,eax" "sar edx,1" "rcr eax,1" "idiv ebx" parm [edx] [ebx] value [eax] modify [edx];
int clipMul(int a, int b);
#pragma aux clipMul = "imul edx" "add eax,eax" "adc edx,edx" "mov eax,edx" parm [eax] [edx] value [eax] modify [edx];

extern VERTEX D_101394[], D_102394[], D_101b94[], D_101794[], D_102794[];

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

void sub_3aea0(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < D_102b94; i++) {
        j = i + 1;
        if (j == D_102b94)
            j = 0;
        a = &D_101394[i];
        b = &D_101394[j];
        sides = 0;
        if (a->x >= a->z)
            sides = 1;
        if (b->x >= b->z)
            sides |= 2;
        switch (sides) {
        case 0:
            D_102394[D_102ba0] = *a;
            D_102ba0++;
            break;
        case 1:
            sub_3ab90(b, a, &D_102394[D_102ba0]);
            D_102ba0++;
            D_102394[D_102ba0] = *b;
            D_102ba0++;
            break;
        case 2:
            D_102394[D_102ba0] = *a;
            D_102ba0++;
            sub_3ab90(a, b, &D_102394[D_102ba0]);
            D_102ba0++;
            break;
        case 3:
            break;
        }
    }
}

void sub_3afe0(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < D_102ba0; i++) {
        j = i + 1;
        if (j == D_102ba0)
            j = 0;
        a = &D_102394[i];
        b = &D_102394[j];
        sides = 0;
        if (-a->z >= a->x)
            sides = 1;
        if (-b->z >= b->x)
            sides |= 2;
        switch (sides) {
        case 0:
            D_101b94[D_102ba8] = *a;
            D_102ba8++;
            break;
        case 1:
            sub_3ac50(b, a, &D_101b94[D_102ba8]);
            D_102ba8++;
            D_101b94[D_102ba8] = *b;
            D_102ba8++;
            break;
        case 2:
            D_101b94[D_102ba8] = *a;
            D_102ba8++;
            sub_3ac50(a, b, &D_101b94[D_102ba8]);
            D_102ba8++;
            break;
        case 3:
            break;
        }
    }
}

void sub_3b120(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < D_102ba8; i++) {
        j = i + 1;
        if (j == D_102ba8)
            j = 0;
        a = &D_101b94[i];
        b = &D_101b94[j];
        sides = 0;
        if (a->y >= a->z)
            sides = 1;
        if (b->y >= b->z)
            sides |= 2;
        switch (sides) {
        case 0:
            D_101794[D_102ba4] = *a;
            D_102ba4++;
            break;
        case 1:
            sub_3ad10(b, a, &D_101794[D_102ba4]);
            D_102ba4++;
            D_101794[D_102ba4] = *b;
            D_102ba4++;
            break;
        case 2:
            D_101794[D_102ba4] = *a;
            D_102ba4++;
            sub_3ad10(a, b, &D_101794[D_102ba4]);
            D_102ba4++;
            break;
        case 3:
            break;
        }
    }
}

void sub_3b260(void)
{
    int i, j, sides;
    VERTEX *a, *b;

    for (i = 0; i < D_102ba4; i++) {
        j = i + 1;
        if (j == D_102ba4)
            j = 0;
        a = &D_101794[i];
        b = &D_101794[j];
        sides = 0;
        if (-a->z >= a->y)
            sides = 1;
        if (-b->z >= b->y)
            sides |= 2;
        switch (sides) {
        case 0:
            D_102794[D_102b9c] = *a;
            D_102b9c++;
            break;
        case 1:
            sub_3add0(b, a, &D_102794[D_102b9c]);
            D_102b9c++;
            D_102794[D_102b9c] = *b;
            D_102b9c++;
            break;
        case 2:
            D_102794[D_102b9c] = *a;
            D_102b9c++;
            sub_3add0(a, b, &D_102794[D_102b9c]);
            D_102b9c++;
            break;
        case 3:
            break;
        }
    }
}
