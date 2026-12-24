#include "game.h"

/* declared by address */
extern int D_64d08, D_64d3c, D_68190, D_68194, D_68198, D_6819c, D_7cee8, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8;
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
    p = rows[y + 1];
    p += x;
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

/* Where the map is on the screen, and how large */
void sub_29f00(void)
{
    if (!D_64d08) {
        D_68190 = 254;
        D_68194 = 7;
        D_68198 = 57;
        D_6819c = 47;
        if (D_64da0 != 320) {
            D_68190 = 508;
            D_68198 = 114;
        }
    } else {
        D_68198 = fixMul(D_64da0 * 256 / 320, boomZoom);
        D_6819c = fixMul(D_64da4 * 192 / 200, boomZoom);
        D_68190 = (D_64da0 - D_68198) / 2;
        D_68194 = (D_64da4 - D_6819c) / 2;
    }
    if (D_64d3c && !D_64d08) {
        D_68190 -= D_64da0 - D_7cfa8;
        D_68194 += D_7cf9c;
    }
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

/* A target on the map: hollow when it is higher than the player */
void sub_2a090(int x, int y, int z, int s, int c)
{
    int dx, dz, px, pz;

    dx = (x << 4) - (D_7cb04.x << 4) >> 4;
    dz = (z << 4) - (D_7cb04.z << 4) >> 4;
    px = fixMul(dx, c) - fixMul(dz, s);
    pz = fixMul(dx, s) + fixMul(dz, c);
    px /= 4096;
    pz = -pz / 4096;
    if (D_64d08) {
        px /= 4;
        pz /= 4;
    }
    px = D_68190 + D_68198 * px / 2048 + D_68198 / 2;
    pz = D_68194 + D_6819c * pz / 2048 + D_6819c / 2;
    if (px >= D_68190 && px <= D_68190 + D_68198 && pz >= D_68194 && pz <= D_68194 + D_6819c) {
        if (D_64d08) {
            if (pz < D_7cf9c + 3)
                return;
            if (pz > D_7cf98 - 3)
                return;
            if (px < D_7cfac + 3)
                return;
            if (px > D_7cfa8 - 3)
                return;
        }
        if (y < D_7cb04.y)
            sub_29da0(px, pz, 1);
        else
            sub_29da0(px, pz, 0);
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
