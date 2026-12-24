#include "game.h"

extern int perspectiveFlag;
/* declared by address */
extern int D_104e18, D_104e1c, D_7cf10, D_81c38;
int sub_1e410();
int sub_3bcb0();
int sub_3c940();
int sub_3caf0();
int sub_3d0a0();

extern unsigned char *D_104e2c;
extern struct { VEC at; int unknown[15]; } objects[];
extern struct { int x, z; } D_102bac[];

typedef struct { unsigned short selector, segment; } DOSBLOCK;
extern DOSBLOCK D_104e28, D_104e14;
DOSBLOCK sub_50230(int size);
extern unsigned char *D_104e24;
extern struct { void *data; int changed; char name[16]; } D_1033ac[];
extern struct { int u, v, unknown[6]; } D_69290[4];

/* The lists of textures and lights of the ground: under 1 MB if there is room */
void allocGround(void)
{
    D_104e28 = sub_50230(65536);
    if (!D_104e28.segment) {
        D_104e24 = malloc(65536);
        if (!D_104e24)
            fatalError("GL:Out of mem!");
    } else
        D_104e24 = (unsigned char *)(D_104e28.segment << 4);
    D_104e14 = sub_50230(65536);
    if (!D_104e14.segment) {
        D_104e2c = malloc(65536);
        if (!D_104e2c)
            fatalError("GA:Out of mem!");
    } else
        D_104e2c = (unsigned char *)(D_104e14.segment << 4);
}

void loadCityTextures(void)
{
    int i, j;

    D_104e18 = 6;
    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++)
            D_104e24[j * 256 + i] = rand() * D_104e18 / 32768;
    for (i = 0; i < D_104e18; i++)
        sprintf(D_1033ac[i].name, "city%d.raw", i + 1);
}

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

/* How a tile is drawn, by the light and by how steep it is */
void sub_3bb50(int x, int z, int a, int b, int c, int d, int e, int f)
{
    int n, m;

    n = abs(a + c + a + e + a);
    m = abs(b + d + f);
    if (n > m)
        D_7cf10 = m / 2 + n;
    else
        D_7cf10 = n / 2 + m;
    D_7cf10 -= 5;
    if (D_7cf10 < 0)
        D_7cf10 = 0;
    if (D_7cf10 > 15)
        D_7cf10 = 15;
    if (abs(x) < 2 && abs(z) < 2)
        D_7cf10 = 0;
    if (D_7cf10)
        D_104e1c = perspectiveFlag;
    else
        D_104e1c = 1;
}

/* The corners of a tile's texture */
void sub_3bc20(void)
{
    if (!D_81c38) {
        D_69290[0].u = 0x4000;
        D_69290[0].v = 0x4000;
        D_69290[1].u = 0x4000;
        D_69290[1].v = 0xffc000;
        D_69290[2].u = 0xffc000;
        D_69290[2].v = 0xffc000;
        D_69290[3].u = 0xffc000;
        D_69290[3].v = 0x4000;
    } else {
        D_69290[0].u = 0x20000;
        D_69290[0].v = 0x20000;
        D_69290[1].u = 0x20000;
        D_69290[1].v = 0xfe0000;
        D_69290[2].u = 0xfe0000;
        D_69290[2].v = 0xfe0000;
        D_69290[3].u = 0xfe0000;
        D_69290[3].v = 0x20000;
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

VEC sub_3e5f0(int x, int z)
{
    VEC v;

    v.x = (x & 0xfffffff) / 0x100000;
    v.z = (z & 0xfffffff) / 0x100000;
    v.y = 0;
    return v;
}

int sub_3e650(int x)
{
    return (x & 0xfffffff) / 1048576;
}
