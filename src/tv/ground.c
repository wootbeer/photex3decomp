#include "game.h"

/* declared by address */
extern int D_102b94, D_102b9c, D_102ba0, D_102ba4, D_102ba8, D_104e18, D_104e1c, D_7cf10, D_81c38;
int loadCityTextures();
int sub_1e410();
int sub_3aea0();
int sub_3afe0();
int sub_3b120();
int sub_3b260();
int sub_3b390();
int sub_3bcb0();
int sub_3c940();
int sub_3caf0();
int sub_3d0a0();

extern int perspectiveFlag;
extern unsigned char *D_104e2c;
extern struct { VEC at; int unknown[15]; } objects[];
extern struct { int x, z; } D_102bac[];

typedef struct { unsigned short selector, segment; } DOSBLOCK;
extern DOSBLOCK D_104e28, D_104e14;
DOSBLOCK sub_50230(int size);
extern unsigned char *D_104e24;
extern struct { void *data; int changed; char name[16]; } D_1033ac[];
extern struct { int u, v, unknown[6]; } D_69290[4];

extern VERTEX D_102794[], D_101394[];

/* The part of a polygon that is in view, cut at each side in turn */
void sub_3b400(int n, int *list)
{
    int i, out = 0;

    for (i = 0; i < n; i++)
        if (vertices[list[i]].sx == -1)
            out++;
    if (out == 0) {
        D_102b9c = 0;
        for (i = 0; i < n; i++) {
            D_102794[i] = vertices[list[i]];
            D_102b9c++;
        }
    } else {
        D_102b94 = 0;
        D_102ba0 = 0;
        D_102ba8 = 0;
        D_102ba4 = 0;
        D_102b9c = 0;
        for (i = 0; i < n; i++) {
            D_101394[i] = vertices[list[i]];
            D_102b94++;
        }
        sub_3aea0();
        if (D_102ba0 < 3)
            return;
        sub_3afe0();
        if (D_102ba8 < 3)
            return;
        sub_3b120();
        if (D_102ba4 < 3)
            return;
        sub_3b260();
        if (D_102b9c < 3)
            return;
        sub_3b390();
    }
}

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

/* The game ends: nothing to do */
void sub_3b6c0(void)
{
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

/* The names of the textures, the heights and the textures of the squares */
void writeGround(char *heights, char *squares, char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Bad ground filename!");
    fprintf(f, "%d\n", D_104e18);
    for (i = 0; i < D_104e18; i++) {
        fprintf(f, "%s\n", D_1033ac[i].name);
        D_1033ac[i].changed = 0;
    }
    fclose(f);
    f = openFile("data", heights, "wb");
    if (!f)
        fatalError("Cannot open ground alt file!");
    fwrite(D_104e2c, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "wb");
    if (!f)
        fatalError("Cannot open ground clr file!");
    fwrite(D_104e24, 65536, 1, f);
    fclose(f);
}

void sub_3bb50(int x, int z, int a, int b, int c, int d, int e, int f)
{
    int n, m;

    c += a;
    d += b;
    e += a;
    f += b;
    n = abs(a + c + e);
    m = abs(b + d + f);
    if (n > m)
        n = m / 2 + n;
    else
        n = n / 2 + m;
    n -= 5;
    if (n < 0)
        n = 0;
    D_7cf10 = n;
    if (n > 15)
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
        if (x == D_102bac[i].x && D_102bac[i].z == z)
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
