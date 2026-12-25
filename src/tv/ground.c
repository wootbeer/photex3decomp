#include "game.h"

/* declared by address */
extern int D_102b94, D_102b9c, D_102ba0, D_102ba4, D_102ba8, D_104e18, D_104e1c, D_64d8c, D_64e0c, D_67888, D_7ceec,
    D_7cf0c, D_7cf10, D_81c38;
void loadCityTextures();
int sub_107a0();
void sub_1e410();
void sub_1e7d0();
void sub_3aea0();
void sub_3afe0();
void sub_3b120();
void sub_3b260();
void sub_3b390();

extern unsigned char *D_104e2c;
extern struct { int x, z; } D_102bac[];

typedef struct { unsigned short selector, segment; } DOSBLOCK;
extern DOSBLOCK D_104e28, D_104e14;
DOSBLOCK sub_50230(int size);
extern unsigned char *D_104e24;
typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern GROUNDTEXTURE D_1033ac[], D_104c24[10];      /* the second: the ground at the tunnels, which are at D_104bac */
extern VEC D_104bac[10];
extern struct { int u, v, unknown[6]; } D_69290[4];

extern VERTEX D_102794[], D_101394[];

typedef struct { VEC at; int unknown[9], box[6]; } OBJECT;
extern OBJECT objects[];

extern unsigned char D_104d14[256], *D_7cfa4;

/* what the functions that draw a polygon take */
typedef struct { int unknown, count; VEC normal; int distance, corner[4]; } FACE;
extern int D_104e20, D_64d40, D_64d48, D_68510, D_e37d8, D_e37dc, D_e37e0, D_e37e4;
VEC unitVectorFloat(VEC *);
void addTunnel();
int sub_157c0();
void sub_158e0();
int sub_16510();
int sub_16560();
int sub_16c80();
int sub_16cf0();
int sub_16f90();
int sub_17050();
int sub_17130();
int sub_171b0();
int sub_1a820();
void worldToView();
void sub_3d5e0(void);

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
            {
                int n = rand() * D_104e18 / 32768;
                D_104e24[j * 256 + i] = n;
            }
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

/* The ground: its textures' names, then the height and the texture of each of 256 x 256 squares */
void readGround(char *heights, char *squares, char *name)
{
    int i, j;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Bad ground filename!");
    fscanf(f, "%d\n", &D_104e18);
    for (i = 0; i < D_104e18; i++) {
        fscanf(f, "%s\n", D_1033ac[i].name);
        D_1033ac[i].changed = 0;
        for (j = 0; j < strlen(D_1033ac[i].name); j++)
            D_1033ac[i].name[j] = toupper((unsigned char)D_1033ac[i].name[j]);
    }
    fclose(f);
    f = openFile("data", heights, "rb");
    if (!f)
        fatalError("Cannot open ground alt file!");
    fread(D_104e2c, 65536, 1, f);
    fclose(f);
    f = openFile("data", squares, "rb");
    if (!f)
        fatalError("Cannot open ground clr file!");
    fread(D_104e24, 65536, 1, f);
    fclose(f);
    for (i = 0; i < D_104e18; i++) {
        sub_107a0(&D_1033ac[i]);
        D_104d14[i] = D_7cfa4[(D_7ceec / 65536 << 8) + D_7cf0c / 65536];
    }
    D_67888 = 0x7f8000;
    D_64d8c = 0;
    if (D_64e0c)
        for (j = 0; j < 65536; j++)
            D_104e2c[j] = D_104e2c[j] * 7 / 8;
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
void sub_3bc20(int x, int z)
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

/* A square of the ground: two triangles, whose common side goes the other way in every second one */
void sub_3bcb0(int x, int z, int cameraX, int cameraZ)
{
    FACE face;
    int d;
    VEC p;
    int b, a, scale[2], dx, i, at[4], c, dz;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    sub_157c0(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    sub_16510(scale);
    x &= 255;
    z &= 255;
    a = D_104e2c[(z << 8) + x];
    b = D_104e2c[(z << 8) + (x + 1 & 255)];
    c = D_104e2c[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = D_104e2c[((z + 1 & 255) << 8) + x];
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = D_104e24[(z << 8) + x];
    sub_107a0(&D_1033ac[i]);
    sub_3bc20(x, z);
    D_68510 = 0;
    for (i = 0; i < D_104e20; i++)
        if (x == D_104bac[i].x && z == D_104bac[i].z) {
            D_68510 = 1;
            sub_107a0(&D_104c24[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        face.count = 3;
        face.normal.x = (a - b) << 5;
        face.normal.y = 0x400;
        face.normal.z = (b - c) << 5;
        face.distance = a << 23;
        face.corner[0] = 0;
        face.corner[1] = 1;
        face.corner[2] = 2;
        sub_3bb50(dx, dz, dx, dz, 1, 0, 1, 1);
        if (!D_64d40) {
            if (D_68510)
                sub_17130(&face);
            else if (D_104e1c)
                sub_16c80(&face);
            else
                sub_16cf0(&face);
        } else
            sub_16560(&face);
        face.count = 3;
        face.normal.x = (d - c) << 5;
        face.normal.y = 0x400;
        face.normal.z = (a - d) << 5;
        face.distance = a << 23;
        face.corner[0] = 0;
        face.corner[1] = 2;
        face.corner[2] = 3;
        sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
        if (!D_64d40) {
            if (D_68510)
                sub_17130(&face);
            else if (D_104e1c)
                sub_16c80(&face);
            else
                sub_16cf0(&face);
        } else
            sub_16560(&face);
    } else {
        face.count = 3;
        face.normal.x = (a - b) << 5;
        face.normal.y = 0x400;
        face.normal.z = (a - d) << 5;
        face.distance = a << 23;
        face.corner[0] = 0;
        face.corner[1] = 1;
        face.corner[2] = 3;
        sub_3bb50(dx, dz, dx, dz, 1, 0, 0, 1);
        if (!D_64d40) {
            if (D_68510)
                sub_17130(&face);
            else if (D_104e1c)
                sub_16c80(&face);
            else
                sub_16cf0(&face);
        } else
            sub_16560(&face);
        face.count = 3;
        face.normal.x = (d - c) << 5;
        face.normal.y = 0x400;
        face.normal.z = (b - c) << 5;
        face.distance = (b + d - c) << 23;
        face.corner[0] = 1;
        face.corner[1] = 2;
        face.corner[2] = 3;
        sub_3bb50(dx, dz, dx + 1, dz, 0, 1, -1, 1);
        if (!D_64d40) {
            if (D_68510)
                sub_17130(&face);
            else if (D_104e1c)
                sub_16c80(&face);
            else
                sub_16cf0(&face);
        } else
            sub_16560(&face);
    }
}

/* The square of the ground to draw each object with */
void sub_3c200(int x, int z)
{
    int i, x0, z0, x1, z1, a, b;
    signed char d0, d1;
    OBJECT *o;

    sub_1e7d0();
    for (i = 0; i < objectCount; i++) {
        o = &objects[i];
        x0 = ((o->at.x + o->box[0]) & 0xfffffff) / 0x100000;
        z0 = ((o->box[2] + o->at.z) & 0xfffffff) / 0x100000;
        x1 = ((o->at.x + o->box[3]) & 0xfffffff) / 0x100000;
        z1 = ((o->at.z + o->box[5]) & 0xfffffff) / 0x100000;
        d0 = x0 - x;
        d1 = x1 - x;
        if (d0 < 0 && d1 > 0)
            D_102bac[i].x = x;
        else {
            a = abs(d0);
            b = abs(d1);
            if (o->at.y + o->box[1] < D_7cfe8) {
                if (a < b)
                    D_102bac[i].x = x0;
                else
                    D_102bac[i].x = x1;
            } else if (a > b)
                D_102bac[i].x = x0;
            else
                D_102bac[i].x = x1;
        }
        d0 = z0 - z;
        d1 = z1 - z;
        if (d0 < 0 && d1 > 0)
            D_102bac[i].z = z;
        else {
            a = abs(d0);
            b = abs(d1);
            if (o->at.y + o->box[1] < D_7cfe8) {
                if (a < b)
                    D_102bac[i].z = z0;
                else
                    D_102bac[i].z = z1;
            } else if (a > b)
                D_102bac[i].z = z0;
            else
                D_102bac[i].z = z1;
        }
    }
}

/* The same for the ceiling */
void sub_3c380(int x, int z)
{
    int i, x0, z0, x1, z1, a, b;
    signed char d0, d1;
    OBJECT *o;

    sub_1e7d0();
    for (i = 0; i < objectCount; i++) {
        o = &objects[i];
        x0 = ((o->at.x + o->box[0]) & 0xfffffff) / 0x100000;
        z0 = ((o->box[2] + o->at.z) & 0xfffffff) / 0x100000;
        x1 = ((o->at.x + o->box[3]) & 0xfffffff) / 0x100000;
        z1 = ((o->box[5] + o->at.z) & 0xfffffff) / 0x100000;
        d0 = x0 - x;
        d1 = x1 - x;
        if (d0 < 0 && d1 > 0)
            D_102bac[i].x = x;
        else {
            a = abs(d0);
            b = abs(d1);
            if (o->at.y + o->box[4] > D_7cfe8) {
                if (a < b)
                    D_102bac[i].x = x0;
                else
                    D_102bac[i].x = x1;
            } else if (a > b)
                D_102bac[i].x = x0;
            else
                D_102bac[i].x = x1;
        }
        d0 = z0 - z;
        d1 = z1 - z;
        if (d0 < 0 && d1 > 0)
            D_102bac[i].z = z;
        else {
            a = abs(z0 - z);
            b = abs(z1 - z);
            if (o->at.y + o->box[4] > D_7cfe8) {
                if (a < b)
                    D_102bac[i].z = z0;
                else
                    D_102bac[i].z = z1;
            } else if (a > b)
                D_102bac[i].z = z0;
            else
                D_102bac[i].z = z1;
        }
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

/* The ground around the camera, from far to near: the squares at a distance of five, then four ... */
void sub_3c5b0(void)
{
    int m, n, atZ, z, x, atX;

    if (D_64d8c)
        sub_3d5e0();
    else {
        atX = D_7cfe4 & 0xfffffff;
        atX /= 0x100000;
        x = atX;
        atZ = D_7cfec & 0xfffffff;
        atZ /= 0x100000;
        z = atZ;
        if (D_64d48 != 1)
            addTunnel(atX, atZ);
        sub_3c200(x, z);
        for (n = 5; n > 0; n--) {
            sub_3c570(x + n, z + n, x, z);
            sub_3c570(x - n, z + n, x, z);
            sub_3c570(x - n, z - n, x, z);
            sub_3c570(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                sub_3c570(x - m, z + n, x, z);
                sub_3c570(x + m, z + n, x, z);
                sub_3c570(x - m, z - n, x, z);
                sub_3c570(x + m, z - n, x, z);
                sub_3c570(x - n, z + m, x, z);
                sub_3c570(x + n, z + m, x, z);
                sub_3c570(x - n, z - m, x, z);
                sub_3c570(x + n, z - m, x, z);
            }
            sub_3c570(x, z + n, x, z);
            sub_3c570(x, z - n, x, z);
            sub_3c570(x - n, z, x, z);
            sub_3c570(x + n, z, x, z);
        }
        sub_3c570(x, z, x, z);
    }
}

/* How high the ground is */
int sub_3c940(unsigned x, unsigned z)
{
    int fx = (x & 0xfffff) >> 4, fz = (z & 0xfffff) >> 4;
    int a, b, c, d;
    int oddX, oddZ, x1, z1;

    x >>= 20;
    z >>= 20;
    oddZ = z & 1;
    oddX = x & 1;
    x &= 255;
    z &= 255;
    x1 = (x + 1) & 255;
    z1 = (z + 1) & 255;
    a = (x << 8) + z;
    b = (x << 8) + z1;
    c = (x1 << 8) + z1;
    d = (x1 << 8) + z;
    if (oddZ == oddX) {
        if (fz > fx) {
            a = D_104e2c[a] << 15;
            b = D_104e2c[b] << 15;
            c = D_104e2c[c] << 15;
            return a + fixMul(b - a, fz) + fixMul(c - b, fx);
        } else {
            a = D_104e2c[a] << 15;
            c = D_104e2c[c] << 15;
            d = D_104e2c[d] << 15;
            return a + fixMul(c - d, fz) + fixMul(d - a, fx);
        }
    } else {
        fz = 65536 - fz;
        if (fz > fx) {
            a = D_104e2c[a] << 15;
            b = D_104e2c[b] << 15;
            d = D_104e2c[d] << 15;
            return b + fixMul(a - b, fz) + fixMul(d - a, fx);
        } else {
            b = D_104e2c[b] << 15;
            c = D_104e2c[c] << 15;
            d = D_104e2c[d] << 15;
            return b + fixMul(d - c, fz) + fixMul(c - b, fx);
        }
    }
}

int sub_3cad0(int x, int z)
{
    return 0xff0000 - sub_3c940(x, z);
}

/* The same seen from above the clouds or below them: squares of height 255 have nothing to draw */
void sub_3caf0(int x, int z, int cameraX, int cameraZ)
{
    int scale[2];
    FACE face;
    int at[4];
    VEC p;
    int i, dz, a, tile, b, c, d, dx;

    at[1] = x << 20;
    at[2] = 0;
    at[3] = z << 20;
    sub_157c0(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    scale[1] = 0x4000;
    sub_16510(scale);
    x &= 255;
    z &= 255;
    a = D_104e2c[(z << 8) + x];
    b = D_104e2c[(z << 8) + (x + 1 & 255)];
    c = D_104e2c[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = D_104e2c[((z + 1 & 255) << 8) + x];
    if (a == 255 && b == 255 && c == 255 && d == 255)
        return;
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = D_104e24[(z << 8) + x];
    sub_107a0(&D_1033ac[i]);
    sub_3bc20(x, z);
    D_68510 = 0;
    for (i = 0; i < D_104e20; i++)
        if (x == D_104bac[i].x && z == D_104bac[i].z) {
            D_68510 = 1;
            sub_107a0(&D_104c24[i]);
            break;
        }
    if ((x & 1) == (z & 1)) {
        if (a != 255 || b != 255 || c != 255) {
            face.count = 3;
            face.normal.x = (a - b) << 5;
            face.normal.y = 0x400;
            face.normal.z = (b - c) << 5;
            face.distance = a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 2;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40) {
                if (D_68510)
                    sub_171b0(&face);
                else if (!D_104e1c)
                    sub_16f90(&face);
                else
                    sub_17050(&face);
            } else
                sub_17050(&face);
        }
        if (a != 255 || c != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (d - c) << 5;
            face.normal.y = 0x400;
            face.normal.z = (a - d) << 5;
            face.distance = a << 23;
            face.corner[0] = 0;
            face.corner[1] = 2;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40) {
                if (D_68510)
                    sub_171b0(&face);
                else if (!D_104e1c)
                    sub_16f90(&face);
                else
                    sub_17050(&face);
            } else
                sub_17050(&face);
        }
    } else {
        if (a != 255 || b != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (a - b) << 5;
            face.normal.y = 0x400;
            face.normal.z = (a - d) << 5;
            face.distance = a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40) {
                if (D_68510)
                    sub_171b0(&face);
                else if (!D_104e1c)
                    sub_16f90(&face);
                else
                    sub_17050(&face);
            } else
                sub_17050(&face);
        }
        if (b != 255 || c != 255 || d != 255) {
            face.count = 3;
            face.normal.x = (d - c) << 5;
            face.normal.y = 0x400;
            face.normal.z = (b - c) << 5;
            face.distance = (b + d - c) << 23;
            face.corner[0] = 1;
            face.corner[1] = 2;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40) {
                if (D_68510)
                    sub_171b0(&face);
                else if (D_104e1c)
                    sub_17050(&face);
                else
                    sub_16f90(&face);
            } else
                sub_17050(&face);
        }
    }
}

/* A square of the ceiling: the ground upside down */
void sub_3d0a0(int x, int z, int cameraX, int cameraZ)
{
    int oddZ, a, b;
    VEC p;
    int dz;
    FACE face;
    int i, scale[2], oddX, at[4], d, dx, c;

    at[1] = x << 20;
    at[2] = 0x7f8000;
    at[3] = z << 20;
    sub_157c0(at);
    dx = x - cameraX;
    dz = z - cameraZ;
    x &= 255;
    z &= 255;
    scale[1] = 0x4000;
    sub_16510(scale);
    a = D_104e2c[(z << 8) + x];
    b = D_104e2c[(z << 8) + (x + 1 & 255)];
    c = D_104e2c[((z + 1 & 255) << 8) + (x + 1 & 255)];
    d = D_104e2c[((z + 1 & 255) << 8) + x];
    a = 255 - a;
    b = 255 - b;
    c = 255 - c;
    d = 255 - d;
    if (!(a | b | c | d))
        return;
    p.x = 0;
    p.y = (a << 15) / 4;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0x40000;
    p.y = (b << 15) / 4;
    p.z = 0;
    worldToView(1, &p);
    p.x = 0x40000;
    p.y = (c << 15) / 4;
    p.z = 0x40000;
    worldToView(2, &p);
    p.x = 0;
    p.y = (d << 15) / 4;
    p.z = 0x40000;
    worldToView(3, &p);
    if (vertices[0].z < 0 && vertices[1].z < 0 && vertices[2].z < 0 && vertices[3].z < 0)
        return;
    i = D_104e24[(z << 8) + x + 10];
    sub_107a0(&D_1033ac[i]);
    sub_3bc20(x, z);
    oddX = x & 1;
    oddZ = z & 1;
    if (oddX == oddZ) {
        if (a | b | c) {
            face.count = 3;
            face.normal.x = -(a - b) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(b - c) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 2;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40 && !D_104e1c)
                sub_16f90(&face);
            else
                sub_17050(&face);
        }
        if (a | c | d) {
            face.count = 3;
            face.normal.x = -(d - c) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(a - d) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
            face.corner[1] = 2;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40 && !D_104e1c)
                sub_16f90(&face);
            else
                sub_17050(&face);
        }
    } else {
        if (a | b | d) {
            face.count = 3;
            face.normal.x = -(a - b) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(a - d) << 5;
            face.distance = -a << 23;
            face.corner[0] = 0;
            face.corner[1] = 1;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40 && !D_104e1c)
                sub_16f90(&face);
            else
                sub_17050(&face);
        }
        if (b | c | d) {
            face.count = 3;
            face.normal.x = -(d - c) << 5;
            face.normal.y = -0x400;
            face.normal.z = -(b - c) << 5;
            face.distance = -(d + b - c) << 23;
            face.corner[0] = 1;
            face.corner[1] = 2;
            face.corner[2] = 3;
            sub_3bb50(dx, dz, dx, dz, 1, 1, 0, 1);
            if (!D_64d40) {
                if (D_104e1c)
                    sub_17050(&face);
                else
                    sub_16f90(&face);
            } else
                sub_17050(&face);
        }
    }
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

/* The same for a level with a ceiling: the one of the two that is farther from the camera first */
void sub_3d5e0(void)
{
    int light, n, m, i, x, z, atX, atZ;

    light = sub_1a820() + D_e37e4;
    if (light > 65535)
        light = 65535;
    sub_158e0(light);
    viewA = D_e37d8;
    viewB = D_e37dc;
    viewC = D_e37e0;
    atX = D_7cfe4 & 0xfffffff;
    atX /= 0x100000;
    x = atX;
    atZ = D_7cfec & 0xfffffff;
    atZ /= 0x100000;
    z = atZ;
    for (i = -7; i <= 7; i++) {
        if (D_104e2c[((atZ + i & 255) << 8) + (atX - 7 & 255)] != 255) {
            clearFrame();
            break;
        }
        if (D_104e2c[((atZ + i & 255) << 8) + (atX + 7 & 255)] != 255) {
            clearFrame();
            break;
        }
        if (D_104e2c[((atZ - 7 & 255) << 8) + (atX + i & 255)] != 255) {
            clearFrame();
            break;
        }
        if (D_104e2c[((atZ + 7 & 255) << 8) + (atX + i & 255)] != 255) {
            clearFrame();
            break;
        }
    }
    if (D_7cfe8 < 0x7f8000) {
        sub_3c200(x, z);
        for (n = 7; n > 0; n--) {
            sub_3d0a0(x + n, z + n, x, z);
            sub_3d0a0(x - n, z + n, x, z);
            sub_3d0a0(x - n, z - n, x, z);
            sub_3d0a0(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                sub_3d0a0(x - m, z + n, x, z);
                sub_3d0a0(x + m, z + n, x, z);
                sub_3d0a0(x - m, z - n, x, z);
                sub_3d0a0(x + m, z - n, x, z);
                sub_3d0a0(x - n, z + m, x, z);
                sub_3d0a0(x + n, z + m, x, z);
                sub_3d0a0(x - n, z - m, x, z);
                sub_3d0a0(x + n, z - m, x, z);
            }
            sub_3d0a0(x, z + n, x, z);
            sub_3d0a0(x, z - n, x, z);
            sub_3d0a0(x - n, z, x, z);
            sub_3d0a0(x + n, z, x, z);
        }
        sub_3d0a0(x, z, x, z);
        if (D_64d48 != 1)
            addTunnel(x, z);
        for (n = 7; n > 0; n--) {
            sub_3d560(x + n, z + n, x, z);
            sub_3d560(x - n, z + n, x, z);
            sub_3d560(x - n, z - n, x, z);
            sub_3d560(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                sub_3d560(x - m, z + n, x, z);
                sub_3d560(x + m, z + n, x, z);
                sub_3d560(x - m, z - n, x, z);
                sub_3d560(x + m, z - n, x, z);
                sub_3d560(x - n, z + m, x, z);
                sub_3d560(x + n, z + m, x, z);
                sub_3d560(x - n, z - m, x, z);
                sub_3d560(x + n, z - m, x, z);
            }
            sub_3d560(x, z + n, x, z);
            sub_3d560(x, z - n, x, z);
            sub_3d560(x - n, z, x, z);
            sub_3d560(x + n, z, x, z);
        }
        sub_3d560(x, z, x, z);
    } else {
        if (D_64d48 != 1)
            addTunnel(x, z);
        sub_3c380(x, z);
        for (n = 7; n > 0; n--) {
            sub_3caf0(x + n, z + n, x, z);
            sub_3caf0(x - n, z + n, x, z);
            sub_3caf0(x - n, z - n, x, z);
            sub_3caf0(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                sub_3caf0(x - m, z + n, x, z);
                sub_3caf0(x + m, z + n, x, z);
                sub_3caf0(x - m, z - n, x, z);
                sub_3caf0(x + m, z - n, x, z);
                sub_3caf0(x - n, z + m, x, z);
                sub_3caf0(x + n, z + m, x, z);
                sub_3caf0(x - n, z - m, x, z);
                sub_3caf0(x + n, z - m, x, z);
            }
            sub_3caf0(x, z + n, x, z);
            sub_3caf0(x, z - n, x, z);
            sub_3caf0(x - n, z, x, z);
            sub_3caf0(x + n, z, x, z);
        }
        sub_3caf0(x, z, x, z);
        for (n = 7; n > 0; n--) {
            sub_3d5a0(x + n, z + n, x, z);
            sub_3d5a0(x - n, z + n, x, z);
            sub_3d5a0(x - n, z - n, x, z);
            sub_3d5a0(x + n, z - n, x, z);
            for (m = n - 1; m > 0; m--) {
                sub_3d5a0(x - m, z + n, x, z);
                sub_3d5a0(x + m, z + n, x, z);
                sub_3d5a0(x - m, z - n, x, z);
                sub_3d5a0(x + m, z - n, x, z);
                sub_3d5a0(x - n, z + m, x, z);
                sub_3d5a0(x + n, z + m, x, z);
                sub_3d5a0(x - n, z - m, x, z);
                sub_3d5a0(x + n, z - m, x, z);
            }
            sub_3d5a0(x, z + n, x, z);
            sub_3d5a0(x, z - n, x, z);
            sub_3d5a0(x - n, z, x, z);
            sub_3d5a0(x + n, z, x, z);
        }
        sub_3d5a0(x, z, x, z);
    }
}

/* Which way the ground looks */
VEC sub_3e3b0(unsigned x, unsigned z)
{
    int fx = (x & 0xfffff) >> 4, fz = (z & 0xfffff) >> 4;
    int a, b, c, d;
    int oddX, oddZ, x1, z1;
    VEC v, n;

    x >>= 20;
    z >>= 20;
    oddX = x & 1;
    oddZ = z & 1;
    x &= 255;
    z &= 255;
    x1 = (x + 1) & 255;
    z1 = (z + 1) & 255;
    a = (x << 8) + z;
    b = (x << 8) + z1;
    c = (x1 << 8) + z1;
    d = (x1 << 8) + z;
    if (oddX == oddZ) {
        if (fz > fx) {
            a = D_104e2c[a] << 7;
            b = D_104e2c[b] << 7;
            c = D_104e2c[c] << 7;
            v.x = a - b;
            v.y = 0x1000;
            v.z = b - c;
            n = v = unitVectorFloat(&v);
        } else {
            a = D_104e2c[a] << 7;
            c = D_104e2c[c] << 7;
            d = D_104e2c[d] << 7;
            v.x = d - c;
            v.y = 0x1000;
            v.z = a - d;
            n = v = unitVectorFloat(&v);
        }
    } else {
        fz = 65536 - fz;
        if (fz > fx) {
            a = D_104e2c[a] << 7;
            b = D_104e2c[b] << 7;
            d = D_104e2c[d] << 7;
            v.x = a - b;
            v.y = 0x1000;
            v.z = a - d;
            n = v = unitVectorFloat(&v);
        } else {
            b = D_104e2c[b] << 7;
            c = D_104e2c[c] << 7;
            d = D_104e2c[d] << 7;
            v.x = d - c;
            v.y = 0x1000;
            v.z = b - c;
            n = v = unitVectorFloat(&v);
        }
    }
    return n;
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
