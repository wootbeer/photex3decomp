#include "game.h"

/* declared by address */
extern int D_64d0c, D_64d10, D_64d14, D_64d18, D_681c0, D_681c4, D_681c8, D_681cc, D_681d0, D_681d4, D_681d8, D_7cf98,
    D_7cf9c, D_7cfa8, D_7cfac, D_db414, D_db418;
int sub_147e0();

extern unsigned char D_7ce44[128];

void sub_2aa70(void)
{
    union REGS in, out;

    if (D_64d0c) {
        in.w.ax = 0;
        int386(0x33, &in, &out);
    }
}

void sub_2aaa0(void)
{
    union REGS in, out;

    in.w.ax = 15;
    in.w.cx = mouseSenseX;
    in.w.dx = mouseSenseY;
    int386(0x33, &in, &out);
}

void sub_2aae0(void)
{
    int x, y;

    D_64d18 = D_681d0;
    D_db418 = D_681d4;
    D_db414 = D_681d8;
    x = D_681c8;
    y = D_681cc;
    if (x > D_64da0 - 1)
        x = D_64da0 - 1;
    if (y > D_64da4 - 1)
        y = D_64da4 - 1;
    D_64d10 = x;
    D_64d14 = y;
}

void sub_2ab40(int x, int y)
{
    if (x > D_7cfac && y > D_7cf9c && x < D_7cfa8 && y < D_7cf98)
        sub_147e0(x, y);
}

void sub_2ac80(void)
{
    D_681c4 = 0;
    D_681c0 = 0;
}

VEC sub_2acd0(void)
{
    union REGS r;
    VEC v;

    r.x.eax = 11;
    int386(0x33, &r, &r);
    v.x = r.x.ecx;
    v.y = r.x.edx;
    return v;
}
