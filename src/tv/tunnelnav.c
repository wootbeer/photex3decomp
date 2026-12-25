#include "game.h"

/* declared by address */
extern int D_101360, D_104e20, D_64d8c, D_7ced8, D_7cfd8, D_7cfdc, D_7cfe0;
void loadEnemies();
void loadEnemyState();
void popMatrix();
void readLevel();
void readPowerUps();
void readTextureAnim();
void readTunnel();
void saveEnemies();
void saveEnemyState();
void sub_11890();
void sub_12570();
void sub_158e0();
void sub_18b20();
void sub_1cd00();
void sub_1d220();
void sub_1e400();
void sub_34f70();
void sub_3c5b0();
int sub_3c940();
void sub_3f9c0();
void sub_3f9f0();

typedef struct { char name[28]; int unknown[2]; } NAMES;
extern int D_112d54, D_7cb10, D_7cb14, D_7cb18, D_64d48, D_1065f8, D_7cf18, D_7cf1c, D_7cf20, D_64d60;
extern struct { int unknown[1481]; VEC at; } D_e2de8[];
extern struct { VEC at, out; int unknown[1481]; } D_e450c[];
extern int D_e37c8, D_e37cc, D_e37d0, D_e37d4;
extern char D_e3750[], D_e3778[];
VEC sub_42160(VEC *, VEC *);

typedef struct { int kind; char title[40], names[15][40]; VEC at; int unknown290[56]; } LEVEL;
extern LEVEL D_e3544, D_1129e4;
extern int D_e44b4[10];
typedef struct { int unknown[11], w, h; } MOUTH;
typedef struct {
    char name[48];
    VEC at, out;
    int unknown48[16];
    MOUTH mouth;
    char unknownbc[5752];
    int unknown1734, unknown1738; } TUNNEL;
extern TUNNEL D_e44dc[];
extern struct { VEC at; int kind, unknown10[37]; } D_105124[];

VEC sub_3e3b0(int, int), unitVectorFloat(VEC *);
extern VEC D_7cf8c;
typedef struct { int unknown[2], x, y, unknown2[141]; } SECTION;
extern SECTION D_f2d34[];


/* The way from a tunnel's mouth to a place near it, as the tunnel sees it */
VEC sub_42160(VEC *from, VEC *to)
{
    int m7, cosP, m3;
    VEC d, a;
    int heading, cosB, m2, sinP, pitch, m0;
    float len;
    int m4, m6, sinB, sinH, m8, cosH;
    VEC out;
    int m5, m1;

    d = sub_3e3b0(to->z, to->x);
    d.z = -d.z;
    d.x = -d.x;
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    d.y = -d.y;
    pitch = -atan2(d.y, len) / PI * 32768.0;
    sinP = fixSin(pitch);
    cosP = fixCos(pitch);
    sinB = fixSin(0);
    cosB = fixCos(0);
    sinH = fixSin(heading);
    cosH = fixCos(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    a.x = from->x - to->x;
    a.y = from->y - to->y;
    a.z = from->z - to->z;
    out.x = fixMul(a.x, m0) + fixMul(a.y, m3) + fixMul(a.z, m6);
    out.y = fixMul(a.x, m1) + fixMul(a.y, m4) + fixMul(a.z, m7);
    out.z = fixMul(a.x, m2) + fixMul(a.y, m5) + fixMul(a.z, m8);
    return out;
}

void sub_42410(void)
{
    VEC from;
    VEC to;
    VEC move;

    from.x = D_7cb04.x;
    from.y = D_7cb04.y;
    from.z = D_7cb04.z;
    to.x = D_e450c[D_112d54].at.x;
    to.y = D_e450c[D_112d54].at.y;
    to.z = D_e450c[D_112d54].at.z;
    move = sub_42160(&from, &to);
    sub_34f70();
    D_7cb04.x += move.x;
    D_7cb04.y += move.y;
    D_7cb04.z += move.z;
    D_7cb18 = 0;
    D_7cb14 = 0;
    D_7cb10 = 0;
    sub_12570();
}

/* Flies into a tunnel: what is outside is kept in a file */
void sub_424e0(int n)
{
    LEVEL level;

    D_112d54 = n;
    D_64d48 = 1;
    D_7ced8++;
    D_e44b4[n] = 1;
    sub_42410();
    D_1129e4 = D_e3544;
    strcpy(D_1129e4.names[6], "enemy.sav");
    saveEnemies("enemy.sav");
    saveEnemyState();
    readLevel(D_e44dc[n].name, &level);
    readTunnel(level.names[0], level.names[3], 0);
    loadEnemies(level.names[6]);
    readPowerUps(level.names[12]);
    readTextureAnim(level.names[13]);
    sub_11890();
    sub_1e400();
    sub_3f9f0(D_e44dc[D_112d54].name);
    D_64d8c = D_e44dc[n].unknown1738;
}

/* Whether the player flies against the slope a tunnel's mouth is in, and not along it */
int sub_425f0(int n)
{
    VEC at, slope, move;

    at.x = D_e450c[n].at.x;
    at.y = D_e450c[n].at.y;
    at.z = D_e450c[n].at.z;
    slope = sub_3e3b0(at.z, at.x);
    move = unitVectorFloat(&D_7cf8c);
    return fixMul(slope.x, move.x) + fixMul(slope.y, move.y) + fixMul(slope.z, move.z) < -46333;
}

/* Into the tunnel whose mouth the player flies through, unless there is something else to do first */
void sub_426a0(void)
{
    VEC to, at;
    MOUTH *m;
    int i;
    VEC d;

    if (D_105124[D_1065f8].kind == 5)
        return;
    at.x = D_7cb04.x;
    at.y = D_7cb04.y;
    at.z = D_7cb04.z;
    for (i = 0; i < D_101360; i++) {
        m = &D_e44dc[i].mouth;
        to.x = D_e450c[i].at.x;
        to.y = D_e450c[i].at.y;
        to.z = D_e450c[i].at.z;
        d = sub_42160(&at, &to);
        d.x /= 256;
        d.y /= 256;
        d.z /= 256;
        if (0 >= d.z && d.z > -256 && abs(d.x) < fixMul(m->w, 46333) && abs(d.y) < fixMul(m->h, 46333)) {
            if (sub_425f0(i))
                sub_424e0(i);
            break;
        }
    }
}

/* Puts the player outside, at the tunnel's other mouth */
void sub_42800(void)
{
    int sinH, heading;
    VEC a;
    int m2, cosH;
    float len;
    int cosB, m7, pitch, m1, sinP;
    VEC v;
    int cosP, m0, m3, m5;
    SECTION *s;
    int m8, m4;
    VEC d;
    int m6, sinB;

    v.x = D_e450c[D_112d54].out.x;
    v.z = D_e450c[D_112d54].out.z;
    v.y = sub_3c940(v.z, v.x);
    d = sub_3e3b0(v.z, v.x);
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    pitch = -atan2(d.y, len) / PI * 32768.0;
    sinP = fixSin(pitch);
    cosP = fixCos(pitch);
    sinB = fixSin(0);
    cosB = fixCos(0);
    sinH = fixSin(heading);
    cosH = fixCos(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    s = &D_f2d34[D_64d60 - 1];
    a.x = (s->x << 8) - D_7cb04.x;
    a.y = (s->y << 8) - D_7cb04.y;
    a.z = (D_64d60 << 20) - D_7cb04.z;
    D_7cb04.x = v.x - fixMul(a.x, m0) - fixMul(a.y, m1) - fixMul(a.z, m2);
    D_7cb04.y = v.y - fixMul(a.x, m3) - fixMul(a.y, m4) - fixMul(a.z, m5);
    D_7cb04.z = v.z - fixMul(a.x, m6) - fixMul(a.y, m7) - fixMul(a.z, m8);
    D_7cb10 += pitch;
    D_7cb18 += heading;
    sub_12570();
}

/* Out of the tunnel: the ground's enemies and power-ups come back */
void sub_42b20(void)
{
    int target = D_1065f8;

    D_64d48 = 4;
    D_e3544 = D_1129e4;
    loadEnemies("enemy.sav");
    loadEnemyState();
    readPowerUps(D_e3750);
    readTextureAnim(D_e3778);
    sub_11890();
    sub_1e400();
    D_1065f8 = target;
    sub_42800();
    D_7cf20 = D_e37c8;
    D_7cf1c = D_e37cc;
    D_7cf18 = D_e37d0;
    sub_158e0(D_e37d4);
}

void sub_42bc0(void)
{
    if (D_7cb04.z / 0x100000 >= D_64d60) {
        sub_42b20();
        sub_3f9c0();
    }
}

void sub_42bf0(void)
{
    if (D_64d48 == 1) {
        if (D_7cb04.z / 0x100000 >= D_64d60) {
            sub_42b20();
            sub_3f9c0();
        }
    } else
        sub_426a0();
}

/* Draws what is seen of the ground through the tunnel's mouth */
void sub_42c30(void)
{
    VEC v, d, a;
    float len;
    SECTION *s;
    int pitch, heading, oldX, oldY, oldZ, m1, m2, m3, m4, m5, m6, m7, m8, sinP, cosP, sinB, cosB, m0, sinH, cosH;

    v.x = D_e450c[D_112d54].out.x;
    v.z = D_e450c[D_112d54].out.z;
    v.y = sub_3c940(v.z, v.x);
    d = sub_3e3b0(v.z, v.x);
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    pitch = -atan2(d.y, len) / PI * 32768.0;
    sinP = fixSin(pitch);
    cosP = fixCos(pitch);
    sinB = fixSin(0);
    cosB = fixCos(0);
    sinH = fixSin(heading);
    cosH = fixCos(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    s = &D_f2d34[D_64d60 - 1];
    a.x = (s->x << 8) - D_7cb04.x;
    a.y = (s->y << 8) - D_7cb04.y;
    a.z = (D_64d60 << 20) - D_7cb04.z;
    oldX = D_7cfe4;
    oldY = D_7cfe8;
    oldZ = D_7cfec;
    D_7cfe4 = v.x - fixMul(a.x, m0) - fixMul(a.y, m1) - fixMul(a.z, m2);
    D_7cfe8 = v.y - fixMul(a.x, m3) - fixMul(a.y, m4) - fixMul(a.z, m5);
    D_7cfec = v.z - fixMul(a.x, m6) - fixMul(a.y, m7) - fixMul(a.z, m8);
    sub_1d220(0, 0, 0, 0, 0, 0);
    sub_1cd00(D_7cfe0 + pitch, D_7cfd8, D_7cfdc + heading);
    D_104e20 = 0;
    sub_18b20();
    sub_3c5b0();
    popMatrix();
    D_7cfe4 = oldX;
    D_7cfe8 = oldY;
    D_7cfec = oldZ;
}
