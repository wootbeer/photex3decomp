#include "game.h"

/* declared by address */
extern int D_101360, D_1070f4, D_64d08, D_64d3c, D_64d48, D_68190, D_68194, D_68198, D_6819c, D_681b8, D_681bc,
    D_7ced4, D_7cee8, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8, D_7cfdc, D_db060;
void sub_2a4c0(int angle);
void sub_40550();
void sub_4fc30();
void sub_2a240();
void drawNavCode(void);
void sub_2a7b0();
void popMatrix(), sub_147e0(), sub_157c0(), sub_17270(), sub_1cd00(), sub_1d220(), sub_2a460();

extern int *D_db184;
extern int D_64cd0, D_64d54, D_64d5c, D_7cf70;
extern unsigned char D_7ce44[128];

typedef struct { VEC at; int pitch, bank, heading, type, health, unknown20[17], state, unknown68[7], unknown84, unknown88[11]; } ENEMY;
extern ENEMY *D_68158;
typedef struct { int unknown[3], behaviour, unknown10[141]; } TYPE;
extern TYPE *D_68154;
extern struct { VEC at; int unknown[1484]; } D_e450c[];
extern struct { VEC at; int flags, unknown[2]; } D_106604[];

/* The view turns while the keys or the stick's hat ask for it, and comes back */
void pickPlace(void)
{
    int hat;

    if (D_64d3c == 2)
        return;
    drawNavCode();
    hat = (char)(joystickActive > 3);
    if (D_7cf70 == 15 && hat || D_7ce44[74])
        if (D_64d54 >= 0) {
            D_64d54 += fixMul(0x8000, frameTime);
            if (D_64d54 > 0x4000)
                D_64d54 = 0x4000;
        }
    if (D_7cf70 == 7 && hat || D_7ce44[78])
        if (D_64d54 <= 0) {
            D_64d54 -= fixMul(0x8000, frameTime);
            if (D_64d54 < -0x4000)
                D_64d54 = -0x4000;
        }
    if (D_7cf70 == 11 && hat || D_7ce44[83])
        if (D_64d5c >= 0) {
            D_64d5c += fixMul(0x8000, frameTime);
            if (D_64d5c > 0x4000)
                D_64d5c = 0x4000;
        }
    if (D_7cf70 == 3 && hat || D_7ce44[82])
        if (D_64d5c <= 0) {
            D_64d5c -= fixMul(0x8000, frameTime);
            if (D_64d5c < -0x4000)
                D_64d5c = -0x4000;
        }
    if (D_64d54 > 0) {
        D_64d54 -= fixMul(0x4000, frameTime);
        if (D_64d54 < 0)
            D_64d54 = 0;
    }
    if (D_64d54 < 0) {
        D_64d54 += fixMul(0x4000, frameTime);
        if (D_64d54 > 0)
            D_64d54 = 0;
    }
    if (D_64d5c > 0) {
        D_64d5c -= fixMul(0x4000, frameTime);
        if (D_64d5c < 0)
            D_64d5c = 0;
    }
    if (D_64d5c < 0) {
        D_64d5c += fixMul(0x4000, frameTime);
        if (D_64d5c > 0)
            D_64d5c = 0;
    }
}

/* A small diamond, for a target */
void sub_29da0(int x, int y, int hollow)
{
    unsigned char *p, color = D_93574[D_7cfb8 & 255], black = D_93574[0];

    if (!hollow)
        rows[y - 2][x] = black;
    p = rows[y - 1] + x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    p = rows[y] + x;
    p -= 2;
    p[0] = black;
    p[1] = color;
    p[2] = color;
    p[3] = color;
    p[4] = black;
    p = rows[y + 1];
    p += x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    if (!hollow)
        rows[y + 2][x] = black;
}

void sub_29e40(int x, int y, int z, int hollow)
{
    int sx, sy;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        sx = centerX + mulDiv(x, scaleX, z);
        sy = centerY + mulDiv(y, scaleY, z);
        sx >>= 16;
        sy >>= 16;
        if (sx <= D_64da0 - 5 && sx >= 5 && sy >= 5 && sy <= D_64da4 - 5)
            sub_29da0(sx, sy, hollow);
    }
}

void loadNavTarget(void)
{
    D_db184 = loadModel("navtarg.bin");
}

void sub_29ef0(void)
{
    sub_40550(D_db184);
}

/* Where the map is on the screen, and how large */
void sub_29f00(void)
{
    if (!D_64d08) {
        D_68190 = 254;
        D_68194 = 7;
        D_68198 = 57;
        D_6819c = 47;
        if (D_64da0 != 320) {
            D_68190 = 508;
            D_68198 = 114;
        }
    } else {
        D_68198 = fixMul(D_64da0 * 256 / 320, boomZoom);
        D_6819c = fixMul(D_64da4 * 192 / 200, boomZoom);
        D_68190 = (D_64da0 - D_68198) / 2;
        D_68194 = (D_64da4 - D_6819c) / 2;
    }
    if (D_64d3c && !D_64d08) {
        D_68190 -= D_64da0 - D_7cfa8;
        D_68194 += D_7cf9c;
    }
}

void sub_2a040(void)
{
    switch (D_64d3c) {
    default:
        if (!D_64d08) {
            sub_2a4c0(D_7cee8);
            sub_29f00();
            sub_2a240();
            return;
        }
    case 1:
        sub_29f00();
        sub_2a240();
        sub_2a4c0(D_7cee8);
    case 2:
        break;
    }
}

/* A target on the map: hollow when it is higher than the player */
void sub_2a090(int x, int y, int z, int s, int c)
{
    int dx, dz, px, pz;

    dx = (x << 4) - (D_7cb04.x << 4) >> 4;
    dz = (z << 4) - (D_7cb04.z << 4) >> 4;
    px = fixMul(dx, c) - fixMul(dz, s);
    pz = fixMul(dx, s) + fixMul(dz, c);
    px /= 4096;
    pz = -pz / 4096;
    if (D_64d08) {
        px /= 4;
        pz /= 4;
    }
    px = D_68190 + D_68198 * px / 2048 + D_68198 / 2;
    pz = D_68194 + D_6819c * pz / 2048 + D_6819c / 2;
    if (px >= D_68190 && px <= D_68190 + D_68198 && pz >= D_68194 && pz <= D_68194 + D_6819c) {
        if (D_64d08) {
            if (pz < D_7cf9c + 3)
                return;
            if (pz > D_7cf98 - 3)
                return;
            if (px < D_7cfac + 3)
                return;
            if (px > D_7cfa8 - 3)
                return;
        }
        if (y < D_7cb04.y)
            sub_29da0(px, pz, 1);
        else
            sub_29da0(px, pz, 0);
    }
}

/* The map of what is near the ship: enemies, tunnels and power-ups, which blink */
void sub_2a240(void)
{
    int i, s, c;
    ENEMY *p;
    TYPE *t;

    if (D_64d48 == 1)
        return;
    s = fixSin(D_7cfdc);
    c = fixCos(D_7cfdc);
    D_7cfb8 = 151;
    for (i = 0; i < D_db060; i++) {
        p = &D_68158[i];
        if ((D_64d08 || p->unknown84) && p->health > 0 && p->state != 301) {
            t = &D_68154[p->type];
            if (t->behaviour != 18 && t->behaviour != 33) {
                switch ((unsigned)t->behaviour) {
                case 2:
                case 4:
                case 7:
                case 8:
                case 16:
                case 38:
                case 39:
                    D_7cfb8 = 148;
                    break;
                default:
                    D_7cfb8 = 63;
                    break;
                }
                sub_2a090(p->at.x, p->at.y, p->at.z, s, c);
            }
        }
    }
    for (i = 0; i < D_101360; i++) {
        D_7cfb8 = 155;
        sub_2a090(D_e450c[i].at.x, D_e450c[i].at.y, D_e450c[i].at.z, s, c);
    }
    D_681b8 += D_681bc;
    if (D_681b8 > 127) {
        D_681b8 = 126;
        D_681bc = -1;
    }
    if (D_681b8 < 96) {
        D_681b8 = 97;
        D_681bc = 1;
    }
    for (i = 0; i < D_1070f4; i++) {
        D_7cfb8 = D_681b8;
        if (!(D_106604[i].flags & 0x80000000))
            sub_2a090(D_106604[i].at.x, D_106604[i].at.y, D_106604[i].at.z, s, c);
    }
    if (D_7ced4)
        sub_4fc30(s, c);
}

void sub_2a460(int color)
{
    int i;
    unsigned char *p;

    for (i = 0; i < D_6819c; i++) {
        p = rows[D_68194 + i] + D_68190;
        memset(p, D_93574[color], D_68198);
    }
}

/* The ship, seen from behind and turned by the angle, in the corner of the screen; upside down it has a mark */
void sub_2a4c0(int angle)
{
    int oldX, oldY, at[4], oldZ, oldCenterX, oldScaleX, y, oldScaleY, oldCenterY, x, oldZoom;

    oldX = D_7cfe4;
    oldY = D_7cfe8;
    oldZ = D_7cfec;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = D_64cd0;
    D_68190 = 254;
    D_68194 = 7;
    D_68198 = 57;
    D_6819c = 47;
    if (D_64da0 != 320) {
        D_68190 = 508;
        D_68198 = 114;
    }
    if (D_64d3c) {
        D_68190 -= D_64da0 - D_7cfa8;
        D_68194 += D_7cf9c;
    }
    if (!D_64d3c) {
        if (D_64d08)
            sub_2a460(36);
        else
            sub_2a460(44);
    }
    scaleX = (D_68198 << 16) / 2;
    scaleY = (-D_6819c << 16) / 2;
    centerX = D_68198 / 2 + D_68190 << 16;
    centerY = D_6819c / 2 + D_68194 << 16;
    D_64cd0 = 65536;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    sub_1cd00(0, 0, 0);
    sub_1d220(0, 0x8000 - angle, 0, 0, 0, 0);
    D_7cfe4 = 0;
    D_7cfe8 = 0;
    D_7cfec = -0xc000;
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    sub_157c0(at);
    sub_17270(D_db184);
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    D_64cd0 = oldZoom;
    D_7cfe4 = oldX;
    D_7cfe8 = oldY;
    D_7cfec = oldZ;
    angle &= 65535;
    if (angle > 0x7800 && angle < 0x8800) {
        x = D_68190 + D_68198 / 2;
        y = D_68194 + 1;
        D_7cfb8 = 138;
        sub_147e0(x, y);
        sub_147e0(x - 2, y);
        sub_147e0(x - 1, y);
        sub_147e0(x + 1, y);
        sub_147e0(x + 2, y);
        y++;
        sub_147e0(x - 1, y);
        sub_147e0(x, y);
        sub_147e0(x + 1, y);
        y++;
        sub_147e0(x, y);
    }
}

void sub_2a7a0(int n)
{
    sub_2a4c0(n);
    sub_2a7b0();
}

void sub_2a7b0(void)
{
}
