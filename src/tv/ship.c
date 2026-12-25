#include "game.h"

/* declared by address */
extern int D_64cdc, D_64ce4, D_64ce8, D_64cf0, D_64cfc, D_64d48, D_64d54, D_64d5c, D_64d7c, D_64d80, D_64d84, D_64f10,
    D_64f14, D_64f18, D_64f1c, D_64f20, D_64f24, D_64f28, D_64f30, D_64f34, D_64f38, D_67888, D_68a80, D_7cb10,
    D_7cb14, D_7cb18, D_7cb28, D_7cb34, D_7cb40, D_7ced4, D_7cf4c, D_7cf64, D_7cf8c, D_7cf90, D_7cf94, D_7cfb4,
    D_7cfdc, D_7cfe0, D_81d5c;
void playExplosionSound();
void popMatrix();
int sub_107a0();
int sub_157c0();
int sub_15c20();
int sub_16510();
int sub_16f30();
void sub_17270();
void sub_1cb00();
void sub_1cd00();
void sub_1d220();
void sub_1edd0();
void sub_2edf0();
int sub_3c940();
void sub_401a0();
void sub_40550();
void sub_4ee30();
void worldToView();

typedef struct { int kind; float m[9]; } TEN;
extern TEN D_81d1c;
extern int *D_7cf50, *D_7cf54;
TEN sub_115e0(int, int, int);

TEN sub_116d0(TEN, TEN);

#ifndef PI
#define PI 3.1415926535
#endif

typedef struct { VEC at; int pitch, bank, heading, unknown18; int m[9]; } TURNED;

typedef struct { int unknown; VEC at; } CAMERA;
/* A command that draws another model, turned: its address is relative to the command */
typedef struct { int unknown, offset, pitch, bank, heading, x, y, z; } PIECE;
typedef struct { int unknown, scale; } SCALE;
/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int unknown00, count, vertex, flag, unknown10, unknown14, v[4]; } FACE;
extern struct { int u, v, unknown[6]; } D_69290[4];
void drawShieldHit(void);

/* A matrix out of three angles */
TEN sub_115e0(int pitch, int bank, int heading)
{
    TEN out;
    float a, sinA, cosA, sinB, cosB, sinC, cosC, t;

    a = pitch / 32768.0 * PI;
    sinA = sin(a);
    cosA = cos(a);
    a = bank / 32768.0 * PI;
    sinB = sin(a);
    cosB = cos(a);
    a = heading / 32768.0 * PI;
    sinC = sin(a);
    cosC = cos(a);
    out.kind = 0;
    t = sinC * sinA;
    out.m[0] = t * sinB + cosC * cosB;
    out.m[1] = t * cosB + -cosC * sinB;
    out.m[2] = sinC * cosA;
    out.m[3] = sinB * cosA;
    out.m[4] = cosB * cosA;
    out.m[5] = -sinA;
    t = cosC * sinA;
    out.m[6] = t * sinB + -sinC * cosB;
    out.m[7] = t * cosB + sinB * sinC;
    out.m[8] = cosC * cosA;
    return out;
}

TEN sub_116d0(TEN a, TEN b)
{
    TEN out;

    out.m[0] = a.m[0] * b.m[0] + a.m[1] * b.m[3] + a.m[2] * b.m[6];
    out.m[1] = a.m[0] * b.m[1] + a.m[1] * b.m[4] + a.m[2] * b.m[7];
    out.m[2] = a.m[0] * b.m[2] + a.m[1] * b.m[5] + a.m[2] * b.m[8];
    out.m[3] = a.m[3] * b.m[0] + a.m[4] * b.m[3] + a.m[5] * b.m[6];
    out.m[4] = a.m[3] * b.m[1] + a.m[4] * b.m[4] + a.m[5] * b.m[7];
    out.m[5] = a.m[3] * b.m[2] + a.m[4] * b.m[5] + a.m[5] * b.m[8];
    out.m[6] = a.m[6] * b.m[0] + a.m[7] * b.m[3] + a.m[8] * b.m[6];
    out.m[7] = a.m[6] * b.m[1] + a.m[7] * b.m[4] + a.m[8] * b.m[7];
    out.m[8] = a.m[6] * b.m[2] + a.m[7] * b.m[5] + a.m[8] * b.m[8];
    return out;
}

void loadShipModel(void)
{
    D_64f10 = 0;
    D_64f14 = 0;
    D_64f18 = 0;
    D_64f1c = 0;
    D_64f20 = 0;
    D_64f24 = 0;
    D_7cf50 = loadModel("ship.bin");
    D_7cf54 = loadModel("target.bin");
}

void sub_11860(void)
{
    sub_40550(D_7cf50);
    sub_40550(D_7cf54);
}

/* The three angles of a matrix */
VEC sub_11920(TEN *t)
{
    float cosH;
    int a;
    float cosP;
    int b;
    float sinH, sinP, heading, bank, pitch;
    VEC out;
    float cosB;
    int c;
    float sinB;

    sinP = -t->m[5];
    cosP = sqrt(1.0 - sinP * sinP);
    if (sinP > -1.0 && sinP < 1.0)
        pitch = asin(sinP);
    else if (sinP <= -1.0)
        pitch = -16383.0;
    else
        pitch = 16383.0;
    sinH = t->m[2] / cosP;
    cosH = t->m[8] / cosP;
    if (cosH > 1.0)
        cosH = 1.0;
    if (cosH < -1.0)
        cosH = -1.0;
    if (sinH < 0.707 && sinH > -0.707) {
        heading = asin(sinH);
        if (cosH < 0)
            heading = PI - heading;
    } else {
        heading = acos(cosH);
        if (sinH < 0)
            heading = -heading;
    }
    sinB = t->m[3] / cosP;
    cosB = t->m[4] / cosP;
    if (cosB > 1.0)
        cosB = 1.0;
    if (cosB < -1.0)
        cosB = -1.0;
    if (sinB < 0.707 && sinB > -0.707) {
        bank = asin(sinB);
        if (cosB < 0)
            bank = PI - bank;
    } else {
        bank = acos(cosB);
        if (sinB < 0)
            bank = -bank;
    }
    a = pitch / PI * 32768.0;
    b = bank / PI * 32768.0;
    c = heading / PI * 32767.0;
    out.x = a & 65535;
    out.x = out.x << 16 >> 16;
    out.y = b & 65535;
    out.z = c & 65535;
    return out;
}

/* The matrix of an object's angles */
void sub_11b60(TURNED *o)
{
    int sinP = fixSin(o->pitch), cosP = fixCos(o->pitch);
    int sinB = fixSin(o->bank), cosB = fixCos(o->bank);
    int sinH = fixSin(o->heading), cosH = fixCos(o->heading);

    o->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    o->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    o->m[2] = fixMul(sinH, cosP);
    o->m[3] = fixMul(sinB, cosP);
    o->m[4] = fixMul(cosB, cosP);
    o->m[5] = -sinP;
    o->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    o->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    o->m[8] = fixMul(cosH, cosP);
}

void sub_12570(void)
{
    D_81d1c = sub_115e0(D_7cb10, D_7cb14, D_7cb18);
    sub_11b60(&D_7cb04);
}

void sub_125c0(void)
{
    sub_1cb00(&D_7cb04, 65536);
    sub_401a0(1);
}

/* The ship that was hit falls, until it is on the ground */
void sub_125e0(void)
{
    int d, y;

    D_7cf8c = 0;
    D_7cf90 = 0;
    D_7cf94 = 0;
    D_7cb10 += frameTime / 4;
    if (D_7cb10 > 0x1fff)
        D_7cb10 = 0x1fff;
    D_7cb14 += frameTime / 4;
    D_64cdc = D_7cb10;
    sub_11b60(&D_7cb04);
    d = fixMul(500000, frameTime);
    D_7cb04.x += fixMul(d, D_7cb28);
    D_7cb04.y += fixMul(d, D_7cb34);
    D_7cb04.z += fixMul(d, D_7cb40);
    y = sub_3c940(D_7cb04.z, D_7cb04.x) + 65536;
    if (y > D_7cb04.y) {
        D_7cb04.y = y;
        D_81d5c = 0;
        sub_1cb00(&D_7cb04, 65536);
        sub_401a0(1);
        D_64d7c = 65536;
    } else
        sub_1edd0(&D_7cb04, 65536, D_7cf50);
}

/* The shield, seen for a moment after a hit */
void drawShieldHit(void)
{
    struct { int unknown, loaded; char name[16]; } t;
    CAMERA c;
    SCALE scale;
    VEC v;
    FACE f;
    int n;

    if (D_64f28 != -1 && D_7cf64 > 0) {
        n = D_64f28 / 4096;
        if (n > 3)
            D_64f28 = -1;
        else if (D_64ce8) {
            D_64f28 += frameTime;
            t.loaded = 0;
            switch ((unsigned)n) {
            case 0:
                strcpy(t.name, "sheild0.raw");
                break;
            case 1:
                strcpy(t.name, "sheild1.raw");
                break;
            case 2:
                strcpy(t.name, "sheild2.raw");
                break;
            case 3:
                strcpy(t.name, "sheild3.raw");
                break;
            }
            sub_107a0(&t);
            c.at.x = D_7cb04.x;
            c.at.y = D_7cb04.y;
            c.at.z = D_7cb04.z;
            sub_157c0(&c);
            D_69290[0].u = 0x40000;
            D_69290[0].v = 0x40000;
            D_69290[1].u = 0xfb0000;
            D_69290[1].v = 0x40000;
            D_69290[2].u = 0xfb0000;
            D_69290[2].v = 0xfb0000;
            D_69290[3].u = 0x40000;
            D_69290[3].v = 0xfb0000;
            scale.scale = 256;
            sub_16510(&scale);
            sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
            v.x = -256;
            v.y = -256;
            v.z = 0;
            worldToView(0, &v);
            v.x = 256;
            v.y = -256;
            worldToView(1, &v);
            v.x = 256;
            v.y = 256;
            worldToView(2, &v);
            v.x = -256;
            v.y = 256;
            worldToView(3, &v);
            f.count = 4;
            f.vertex = 0;
            f.flag = 0;
            f.unknown10 = 0xffff0001;
            f.unknown14 = 0;
            f.v[0] = 0;
            f.v[1] = 1;
            f.v[2] = 2;
            f.v[3] = 3;
            sub_16f30(&f);
            popMatrix();
        }
    }
}

/* Draws the player's ship and its shadow */
void sub_12fe0(void)
{
    CAMERA c;
    PIECE m;

    if (D_64d7c > 65536)
        return;
    if (D_7cf64 <= 0 && !D_81d5c)
        return;
    c.at.x = D_7cb04.x;
    c.at.y = D_7cb04.y;
    c.at.z = D_7cb04.z;
    sub_157c0(&c);
    if (D_64cfc) {
        D_64f34 += D_64f38;
        if (D_64f34 > 63) {
            D_64f38 = -1;
            D_64f34 += D_64f38;
        }
        if (D_64f34 < 32) {
            D_64f38 = 1;
            D_64f34 += D_64f38;
        }
        D_7cfb4 = D_64f34;
        D_7cfb4 = -D_7cfb4;
        if (!D_64ce8 && !D_64d5c && !D_64d54) {
            sub_1d220(0, 0, 0, 0, 0, 0);
            sub_1cd00(0, 0, 0);
            sub_157c0(&c);
            sub_17270(D_7cf54);
            popMatrix();
        } else {
            m.offset = (char *)D_7cf54 - (char *)&m;
            m.pitch = D_7cb10;
            m.bank = D_7cb14;
            m.heading = D_7cb18;
            m.x = 0;
            m.y = 0;
            m.z = 0;
            sub_15c20(&m);
        }
    }
    if (D_7cf4c)
        D_64f30 = 1 - D_64f30;
    if (D_68a80 <= 1) {
        if (D_64ce8 && (!D_7cf4c || !D_64f30)) {
            m.offset = (char *)D_7cf50 - (char *)&m;
            m.pitch = D_7cb10;
            m.bank = D_7cb14;
            m.heading = D_7cb18;
            m.x = 0;
            m.y = 0;
            m.z = 0;
            sub_15c20(&m);
        }
        drawShieldHit();
    }
}

/* The player was hit */
void sub_131d0(int damage)
{
    VEC at;
    int height, a, b, c;

    if (!D_64d84 && !D_64d80) {
        sub_2edf0(0);
        if (!difficulty)
            damage = damage / 2 + 1;
        D_64f28 = 0;
        if (!D_64cf0) {
            at.x = D_7cb04.x;
            at.y = D_7cb04.y;
            at.z = D_7cb04.z;
            playExplosionSound(&at);
            D_7cf64 -= damage;
            if (D_7cf64 <= 0) {
                D_7cf64 = 0;
                D_64d7c = 0;
                height = D_7cb04.y - sub_3c940(D_7cb04.z, D_7cb04.x);
                if (D_64d48 != 1 && rand() > 16384 && height < D_67888 / 2 && !D_7ced4) {
                    D_81d5c = 1;
                    return;
                }
                D_81d5c = 0;
                D_64cdc = 0;
                D_64ce4 = 0;
                sub_1cb00(&D_7cb04, 65536);
                sub_401a0(1);
                if (D_7ced4)
                    sub_4ee30();
            }
            D_7cf4c = 65536;
            a = rand() * 2 - 32768;
            b = rand() * 2 - 32768;
            c = rand() * 2 - 32768;
            D_64f1c += mulDiv(b, 8192, frameTime + 1);
            D_64f20 += mulDiv(c, 8192, frameTime + 1);
            D_64f24 += mulDiv(a, 8192, frameTime + 1);
        }
    }
}

/* Is something so near the ship that it hits? */
int sub_133b0(VEC *at, int hit)
{
    if (!D_7cf4c && !D_64d7c && !D_64cf0 && DISTANCE(D_7cb04.x, at->x) < 65536 && DISTANCE(D_7cb04.y, at->y) < 65536
        && DISTANCE(D_7cb04.z, at->z) < 65536) {
        sub_131d0(hit);
        return 1;
    }
    return 0;
}

/* Turns the ship */
void sub_13460(int a, int b, int c)
{
    TEN turn = sub_115e0(a, b, c);
    int first = D_81d1c.kind;

    D_81d1c = sub_116d0(D_81d1c, turn);
    D_81d1c.kind = first;
}

void sub_134e0(TEN *p)
{
    int a = D_81d1c.kind;

    D_81d1c = *p;
    D_81d1c.kind = a;
}

void sub_13500(void)
{
    if (D_7cf64 > 0)
        sub_1edd0(&D_7cb04, 65536, D_7cf50);
}
