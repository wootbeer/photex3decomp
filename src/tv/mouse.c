#include "game.h"

/* declared by address */
extern int D_64d0c, D_64d10, D_64d14, D_64d18, D_681c0, D_681c4, D_681c8, D_681cc, D_681d0, D_681d4, D_681d8, D_681dc,
    D_681e0, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8, D_db414, D_db418, D_db41c, D_db420;
int initMouse();
int int386x();
int segread();
int sub_147e0();

extern unsigned char D_7ce44[128];

void setMouse(int x, int y);
#pragma aux setMouse = "mov eax,4" "int 33h" parm [ecx] [edx] modify [eax ebx ecx edx esi edi];

void sub_2a830(void);
void sub_2aaa0(void);

/* Keeps memory from being swapped out */
int sub_2a7c0(void *p, unsigned size)
{
    union REGS r;

    r.w.bx = (unsigned)p >> 16;
    r.w.si = size >> 16;
    r.w.di = size;
    r.w.ax = 0x600;
    r.w.cx = (unsigned)p;
    int386(0x31, &r, &r);
    return r.x.cflag == 0;
}

void sub_2a820(void)
{
}

void initMouse(void)
{
    struct SREGS s;
    union REGS in, out;

    segread(&s);
    in.w.ax = 0;
    int386(0x33, &in, &out);
    if ((out.x.eax & 0xffff) == 0xffff) {
        D_64d0c = 1;
        if (!sub_2a7c0(sub_2a830, (char *)sub_2a820 - (char *)sub_2a830))
            printf("Unable to lock mouse\n");
        in.w.ax = 7;
        in.w.cx = 0;
        in.w.dx = D_64da0 - 1;
        int386(0x33, &in, &out);
        in.w.ax = 8;
        in.w.cx = 0;
        in.w.dx = D_64da4 - 1;
        int386(0x33, &in, &out);
        D_db41c = D_64da0;
        D_db420 = D_64da4;
        in.w.ax = 12;
        in.w.cx = 0xffff;
        in.x.edx = FP_OFF(sub_2a830);
        s.es = FP_SEG(sub_2a830);
        int386x(0x33, &in, &out, &s);
        {
            union REGS in2, out2;

            in2.w.ax = 15;
            in2.w.cx = mouseSenseX;
            in2.w.dx = mouseSenseY;
            int386(0x33, &in2, &out2);
        }
    } else
        mouseControl = 0;
}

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

/* Draws the cross, brighter and darker in turn */
void sub_2ab80(void)
{
    int i, x, y;

    x = D_64d10;
    if (D_64da0 == 640)
        x *= 2;
    D_681dc += D_681e0;
    if (D_681dc > 63) {
        D_681e0 = -1;
        D_681dc--;
    }
    if (D_681dc < 32) {
        D_681e0 = 1;
        D_681dc++;
    }
    D_7cfb8 = D_681dc;
    for (i = -5; i <= 5; i++) {
        y = D_64d14 + i;
        if (x > D_7cfac && y > D_7cf9c && x < D_7cfa8 && y < D_7cf98)
            sub_147e0(x, y);
    }
    i = x - 5;
    do {
        y = D_64d14;
        if (i > D_7cfac && y > D_7cf9c && i < D_7cfa8 && y < D_7cf98)
            sub_147e0(i, y);
        i++;
    } while (i != x + 6);
}

void sub_2ac80(void)
{
    D_681c4 = 0;
    D_681c0 = 0;
}

/* Puts the mouse somewhere */
void sub_2ac90(int x, int y)
{
    setMouse(x, y);
    D_681cc = y;
    D_681c8 = x;
    D_64d14 = y;
    D_64d10 = x;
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
