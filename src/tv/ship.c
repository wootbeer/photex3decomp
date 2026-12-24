#include "game.h"

/* declared by address */
extern int D_64cf0, D_64d7c, D_64f10, D_64f14, D_64f18, D_64f1c, D_64f20, D_64f24, D_7cb10, D_7cb14, D_7cb18, D_7cf4c,
    D_7cf64;
int sub_11b60();
int sub_131d0();
int sub_1cb00();
int sub_1edd0();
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
