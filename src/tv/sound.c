#include "game.h"

/* declared by address */
extern int D_680c8, D_680cc, D_bd39c, D_bd3a8;
int sub_221e0();

extern struct { int unknown[2]; short unknown8, speed; } *D_bd38c;

void sub_218e0(union REGS *r)
{
    D_680cc++;
    int386(0x66, r, r);
    D_680cc--;
}

void sub_21910(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x6a0;
    r.x.edx = 1;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

void sub_21970(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x688;
    r.x.esi = n;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

void sub_21c90(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68f;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

void sub_22740(void)
{
    if (D_680c8)
        sub_221e0();
}

void sub_227f0(int speed)
{
    int n;

    n = speed / 8;
    mixSpeed = speed;
    D_bd38c->speed = mixSpeed;
    if (stereoFlag)
        n *= 2;
    if (D_bd3a8 == 1)
        n = 320;
    D_bd39c = n;
}
