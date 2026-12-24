#include "game.h"

/* declared by address */
extern int D_10136c;
int popMatrix();
int sub_16510();
int sub_17270();
int sub_1d220();
int sub_1e410();

extern VEC D_f2d34;
extern struct { VEC at; int unknown[9]; int box[6]; } objects[];
VEC sub_34ee0(VEC *);

void sub_34f70(void)
{
    VEC v;

    v = sub_34ee0(&D_f2d34);
    D_7cb04.x = v.x;
    D_7cb04.y = v.y;
    D_7cb04.z = v.z;
}

void sub_370f0(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
    sub_17270(D_10136c);
}

void sub_37410(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
}

void sub_37440(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[11] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void sub_37490(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[12] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void sub_374e0(int *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p[12] << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

void sub_38160(int n)
{
    int i, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            sub_1e410(&objects[i]);
}

void sub_39d30(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}
