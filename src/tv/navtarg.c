#include "game.h"

/* declared by address */
extern int D_64d08, D_64d3c, D_68190, D_68194, D_68198, D_6819c, D_7cee8, D_7cfb8;
int sub_29f00();
int sub_2a240();
int sub_2a4c0();
int sub_40550();
void sub_2a7b0();

extern int *D_db184;

/* A small diamond, for a target */
void sub_29da0(int x, int y, int hollow)
{
    unsigned char *p, color = D_93574[D_7cfb8 & 255], black = D_93574[0];

    if (!hollow)
        rows[y - 2][x] = black;
    p = rows[y - 1] + x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    p = rows[y] + x;
    p -= 2;
    p[0] = black;
    p[1] = color;
    p[2] = color;
    p[3] = color;
    p[4] = black;
    p = rows[y + 1] + x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    if (!hollow)
        rows[y + 2][x] = black;
}

void sub_29e40(int x, int y, int z, int hollow)
{
    int sx, sy;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        sx = centerX + mulDiv(x, scaleX, z);
        sy = centerY + mulDiv(y, scaleY, z);
        sx >>= 16;
        sy >>= 16;
        if (sx <= D_64da0 - 5 && sx >= 5 && sy >= 5 && sy <= D_64da4 - 5)
            sub_29da0(sx, sy, hollow);
    }
}

void loadNavTarget(void)
{
    D_db184 = loadModel("navtarg.bin");
}

void sub_29ef0(void)
{
    sub_40550(D_db184);
}

void sub_2a040(void)
{
    switch (D_64d3c) {
    default:
        if (!D_64d08) {
            sub_2a4c0(D_7cee8);
            sub_29f00();
            sub_2a240();
            return;
        }
    case 1:
        sub_29f00();
        sub_2a240();
        sub_2a4c0(D_7cee8);
    case 2:
        break;
    }
}

void sub_2a460(int color)
{
    int i;
    unsigned char *p;

    for (i = 0; i < D_6819c; i++) {
        p = rows[D_68194 + i] + D_68190;
        memset(p, D_93574[color], D_68198);
    }
}

void sub_2a7a0(int n)
{
    sub_2a4c0(n);
    sub_2a7b0();
}

void sub_2a7b0(void)
{
}
