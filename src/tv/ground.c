#include "game.h"

/* declared by address */
int sub_1e410();
int sub_3bcb0();
int sub_3c940();
int sub_3caf0();
int sub_3d0a0();

extern unsigned char *D_104e2c;
extern struct { VEC at; int unknown[15]; } objects[];
extern struct { int x, z; } D_102bac[];

void sub_3b780(void)
{
    int i;
    unsigned c;

    for (i = 0; i < 65536; i++) {
        c = D_104e2c[i];
        c = (int)c * 7 / 8;
        D_104e2c[i] = c;
    }
}

void sub_3c500(int x, int z)
{
    int i;

    x &= 255;
    z &= 255;
    for (i = 0; i < objectCount; i++)
        if (x == D_102bac[i].x && z == D_102bac[i].z)
            sub_1e410(&objects[i]);
}

void sub_3c570(int x, int z, int a, int b)
{
    sub_3bcb0(x, z, a, b);
    sub_3c500(x, z, a, b);
}

int sub_3cad0(int x, int z)
{
    return 0xff0000 - sub_3c940(x, z);
}

void sub_3d560(int x, int z, int a, int b)
{
    sub_3caf0(x, z, a, b);
    sub_3c500(x, z, a, b);
}

void sub_3d5a0(int x, int z, int a, int b)
{
    sub_3d0a0(x, z, a, b);
    sub_3c500(x, z, a, b);
}

int sub_3e650(int x)
{
    return (x & 0xfffffff) / 1048576;
}
