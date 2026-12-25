#include "game.h"

#pragma function(labs)

/* declared by address */
extern int D_1070f4, D_64d40, D_64d48, D_64d80, D_64d84, D_7ced4, D_7cf64, D_7cfdc, D_7cfe0, D_ad970;
void popMatrix();
int sub_157c0();
void sub_17270();
void sub_1c5a0();
void sub_1d220();
void sub_1e720();
void sub_29730();
void sub_2cbe0();
int sub_3c940();
void sub_3fae0();
void sub_40550();
void sub_4ed50();
void sub_401a0();

extern int *D_106f64[12];
extern char *D_68514[12];
extern struct { int have, unknown; } D_a7a10[23];

typedef struct { VEC at; int kind, size, time; } POWERUP;
extern POWERUP D_106604[];

typedef struct { int unknown[9], size, unknown2[3]; } MODELBOX;
MODELBOX readModelVertices(int *);

typedef struct { VEC at; int unknown[13]; } PLACE;

void sub_3fad0(void)
{
}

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
        D_106604[i].size = b.size;
        if (D_64d48 != 1)
            D_106604[i].at.y = D_106604[i].size * 2 + sub_3c940(D_106604[i].at.z, D_106604[i].at.x);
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

/* What the player gets. False if it is of no use now */
int takePowerUp(POWERUP *p)
{
    switch ((unsigned)p->kind) {
    case 0:
        sub_3fdd0(3);
        sub_2cbe0("R.T.L. (3)", 65536);
        sub_29730("power-1.wav");
        break;
    case 1:
        sub_3fdd0(1);
        sub_2cbe0("P.A.C. (1)", 65536);
        sub_29730("power-1.wav");
        break;
    case 2:
        D_a7a10[2].have += 100;
        sub_2cbe0("I.O.N. (2)", 65536);
        sub_29730("power-1.wav");
        break;
    case 3:
        D_a7a10[18].have += 40;
        sub_2cbe0("M.A.M. (4)", 65536);
        sub_29730("power-1.wav");
        break;
    case 4:
        D_a7a10[19].have += 20;
        sub_2cbe0("S.A.D. (5)", 65536);
        sub_29730("power-1.wav");
        break;
    case 5:
        D_a7a10[20].have += 20;
        sub_2cbe0("S.W.T. (6)", 65536);
        sub_29730("power-1.wav");
        break;
    case 6:
        if (D_7cf64 > 60000)
            return 0;
        D_7cf64 = 65535;
        sub_2cbe0("Shield Restore", 65536);
        sub_29730("power-1.wav");
        break;
    case 7:
        D_64d80 = 30 << 16;
        sub_2cbe0("Invisibility!", 65536);
        sub_29730("power-1.wav");
        break;
    case 8:
        D_64d84 = 30 << 16;
        sub_2cbe0("Invincibility!", 65536);
        sub_29730("power-1.wav");
        break;
    case 9:
        if (D_a7a10[21].have)
            return 0;
        D_a7a10[21].have = 1;
        sub_2cbe0("D.A.M. (7)", 65536);
        sub_29730("power-1.wav");
        break;
    case 10:
        D_a7a10[22].have += 120;
        sub_2cbe0("Afterburner!", 65536);
        sub_29730("power-1.wav");
        break;
    case 11:
        if (D_7cf64 >= 65535)
            return 0;
        D_7cf64 += 0x4000;
        if (D_7cf64 > 65535)
            D_7cf64 = 65535;
        sub_2cbe0("Power Core!", 65536);
        sub_29730("power-1.wav");
        break;
    }
    p->kind |= 0x80000000;
    p->time = 0;
    return 1;
}

/* Draws the power-ups and gives them to the player who comes near. In a network game they come back */
void processPowerup(void)
{
    PLACE place;
    VEC at;
    POWERUP *p;
    int i, took;

    for (i = 0; i < D_1070f4; i++) {
        p = &D_106604[i];
        if (p->kind & 0x80000000) {
            if (!D_7ced4)
                continue;
            p->time += frameTime;
            if (p->time <= 30 << 16)
                continue;
            p->kind &= 0x7fffffff;
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            sub_1c5a0(&place, p->size);
        }
        if (!D_64d40 && labs((p->at.x << 4) - (D_7cb04.x << 4) >> 4) < p->size
            && labs((p->at.y << 4) - (D_7cb04.y << 4) >> 4) < p->size
            && labs((p->at.z << 4) - (D_7cb04.z << 4) >> 4) < p->size) {
            took = takePowerUp(p);
            if (D_7ced4 && took)
                sub_4ed50(i);
        } else {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            sub_1e720(sub_3fd60, p, &at, p->size);
        }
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
        D_106604[D_1070f4].size = b.size;
        if (D_64d48 != 1) {
            y = b.size * 2 + sub_3c940(at->z, at->x);
            if (y > at->y)
                D_106604[D_1070f4].at.y = y;
        }
        D_1070f4++;
    }
}

void sub_40300(int kind)
{
    POWERUP p;

    switch (kind) {
    case 1:
        p.kind = 1;
        takePowerUp(&p);
        break;
    case 2:
        p.kind = 2;
        takePowerUp(&p);
        break;
    case 3:
        p.kind = 0;
        takePowerUp(&p);
        break;
    case 4:
        p.kind = 3;
        takePowerUp(&p);
        break;
    case 5:
        p.kind = 4;
        takePowerUp(&p);
        break;
    case 6:
        p.kind = 5;
        takePowerUp(&p);
        break;
    case 7:
        p.kind = 9;
        takePowerUp(&p);
        break;
    case 8:
        p.kind = 10;
        takePowerUp(&p);
        break;
    case 9:
        p.kind = 7;
        takePowerUp(&p);
        break;
    case 10:
        p.kind = 8;
        takePowerUp(&p);
        break;
    }
}
