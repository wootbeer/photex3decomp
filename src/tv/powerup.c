#include "game.h"

/* declared by address */
extern int D_1070f4, D_64d48, D_64d80, D_64d84, D_7cfdc, D_7cfe0, D_ad970;
int popMatrix();
int sub_157c0();
int sub_17270();
int sub_1d220();
int sub_3c940();
int sub_40550();
void sub_401a0();

extern int *D_106f64[12];
extern char *D_68514[12];
extern struct { int have, unknown; } D_a7a10[23];

extern struct { VEC at; int kind, unknown[2]; } D_106604[];

typedef struct { int unknown[9], size, unknown2[3]; } MODELBOX;
MODELBOX readModelVertices(int *);

void sub_3fae0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        D_106f64[i] = loadModel(D_68514[i]);
    sub_401a0(1);
}

void sub_3fb20(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        sub_40550(D_106f64[i]);
        D_106f64[i] = 0;
    }
}

void readPowerUps(char *name)
{
    int i;
    MODELBOX b;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        fatalError("Unable to load powerUp");
    fscanf(f, "%d\n", &D_1070f4);
    for (i = 0; i < D_1070f4; i++) {
        fscanf(f, "%d,%d,%d,%d\n", &D_106604[i].at.x, &D_106604[i].at.y, &D_106604[i].at.z, &D_106604[i].kind);
        b = readModelVertices(D_106f64[D_106604[i].kind]);
        D_106604[i].unknown[0] = b.size;
        if (D_64d48 != 1)
            D_106604[i].at.y = D_106604[i].unknown[0] * 2 + sub_3c940(D_106604[i].at.z, D_106604[i].at.x);
    }
    fclose(f);
}

void writePowerUps(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to save powerUp");
    fprintf(f, "%d\n", D_1070f4);
    for (i = 0; i < D_1070f4; i++)
        fprintf(f, "%d,%d,%d,%d\n", D_106604[i].at.x, D_106604[i].at.y, D_106604[i].at.z, D_106604[i].kind);
    fclose(f);
}

void sub_3fd60(int *p)
{
    int at[4];

    at[1] = p[0];
    at[2] = p[1];
    at[3] = p[2];
    sub_157c0(at);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    sub_17270(D_106f64[p[3]]);
    popMatrix();
}

void sub_3fdd0(int n)
{
    if (D_a7a10[n].have) {
        D_a7a10[n].unknown *= 2;
        D_a7a10[n].have += 100;
        if (D_a7a10[n].unknown > 4)
            D_a7a10[n].unknown = 4;
    } else {
        D_a7a10[n].unknown = 1;
        D_a7a10[n].have = -1;
    }
}

void sub_401a0(int all)
{
    int i;

    D_64d80 = 0;
    D_64d84 = 0;
    if (all) {
        for (i = 0; i < 23; i++) {
            D_a7a10[i].have = 0;
            D_a7a10[i].unknown = 1;
        }
        D_ad970 = 1;
        D_a7a10[1].have = -1;
    }
}

/* Leaves something to pick up */
void sub_401f0(VEC *at, int kind)
{
    MODELBOX b;
    int y;

    if (D_1070f4 < 99) {
        D_106604[D_1070f4].at.x = at->x;
        D_106604[D_1070f4].at.y = at->y;
        D_106604[D_1070f4].at.z = at->z;
        D_106604[D_1070f4].kind = kind;
        b = readModelVertices(D_106f64[kind]);
        D_106604[D_1070f4].unknown[0] = b.size;
        if (D_64d48 != 1) {
            y = b.size * 2 + sub_3c940(at->z, at->x);
            if (y > at->y)
                D_106604[D_1070f4].at.y = y;
        }
        D_1070f4++;
    }
}
