#include "game.h"

/* declared by address */
extern int D_64cdc, D_64cf0, D_64d7c, D_64f10, D_64f14, D_64f18, D_64f1c, D_64f20, D_64f24, D_7cb10, D_7cb14, D_7cb18,
    D_7cb28, D_7cb34, D_7cb40, D_7cf4c, D_7cf64, D_7cf8c, D_7cf90, D_7cf94, D_81d5c;
int sub_11b60();
int sub_131d0();
int sub_1cb00();
int sub_1edd0();
int sub_3c940();
int sub_401a0();

typedef struct { int a[10]; } TEN;
extern TEN D_81d1c;
extern int *D_7cf50, *D_7cf54;
TEN sub_115e0(int, int, int);

TEN sub_116d0(TEN, TEN);

void loadShipModel(void)
{
    D_64f10 = 0;
    D_64f14 = 0;
    D_64f18 = 0;
    D_64f1c = 0;
    D_64f20 = 0;
    D_64f24 = 0;
    D_7cf50 = loadModel("ship.bin");
    D_7cf54 = loadModel("target.bin");
}

void sub_12570(void)
{
    D_81d1c = sub_115e0(D_7cb10, D_7cb14, D_7cb18);
    sub_11b60(&D_7cb04);
}

void sub_125c0(void)
{
    sub_1cb00(&D_7cb04, 65536);
    sub_401a0(1);
}

/* The ship that was hit falls, until it is on the ground */
void sub_125e0(void)
{
    int d, y;

    D_7cf8c = 0;
    D_7cf90 = 0;
    D_7cf94 = 0;
    D_7cb10 += frameTime / 4;
    if (D_7cb10 > 0x1fff)
        D_7cb10 = 0x1fff;
    D_7cb14 += frameTime / 4;
    D_64cdc = D_7cb10;
    sub_11b60(&D_7cb04);
    d = fixMul(500000, frameTime);
    D_7cb04.x += fixMul(d, D_7cb28);
    D_7cb04.y += fixMul(d, D_7cb34);
    D_7cb04.z += fixMul(d, D_7cb40);
    y = sub_3c940(D_7cb04.z, D_7cb04.x) + 65536;
    if (y > D_7cb04.y) {
        D_7cb04.y = y;
        D_81d5c = 0;
        sub_1cb00(&D_7cb04, 65536);
        sub_401a0(1);
        D_64d7c = 65536;
    } else
        sub_1edd0(&D_7cb04, 65536, D_7cf50);
}

/* Is something so near the ship that it hits? */
int sub_133b0(VEC *at, int hit)
{
    if (!D_7cf4c && !D_64d7c && !D_64cf0 && DISTANCE(D_7cb04.x, at->x) < 65536 && DISTANCE(D_7cb04.y, at->y) < 65536
        && DISTANCE(D_7cb04.z, at->z) < 65536) {
        sub_131d0(hit);
        return 1;
    }
    return 0;
}

/* Turns the ship */
void sub_13460(int a, int b, int c)
{
    TEN turn = sub_115e0(a, b, c);
    int first = D_81d1c.a[0];

    D_81d1c = sub_116d0(D_81d1c, turn);
    D_81d1c.a[0] = first;
}

void sub_134e0(TEN *p)
{
    int a = D_81d1c.a[0];

    D_81d1c = *p;
    D_81d1c.a[0] = a;
}

void sub_13500(void)
{
    if (D_7cf64 > 0)
        sub_1edd0(&D_7cb04, 65536, D_7cf50);
}
