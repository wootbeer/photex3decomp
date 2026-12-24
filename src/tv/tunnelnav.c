#include "game.h"

/* declared by address */
extern int D_64d8c, D_7ced8;
int loadEnemies();
int loadEnemyState();
int readLevel();
int readPowerUps();
int readTextureAnim();
int readTunnel();
int saveEnemies();
int saveEnemyState();
int sub_11890();
int sub_12570();
int sub_158e0();
int sub_1e400();
int sub_34f70();
int sub_3f9f0();
int sub_42800();

typedef struct { char name[28]; int unknown[2]; } NAMES;
extern int D_112d54, D_7cb10, D_7cb14, D_7cb18, D_64d48, D_1065f8, D_7cf18, D_7cf1c, D_7cf20, D_64d60;
extern struct { int unknown[1481]; VEC at; } D_e2de8[];
extern struct { VEC at; int unknown[1484]; } D_e450c[];
extern int D_e37c8, D_e37cc, D_e37d0, D_e37d4;
extern char D_e3750[], D_e3778[];
VEC sub_42160(VEC *, VEC *);

typedef struct { int kind; char title[40], names[15][40]; VEC at; int unknown290[56]; } LEVEL;
extern LEVEL D_e3544, D_1129e4;
extern int D_e44b4[10];
typedef struct { char name[5940]; int unknown1734, unknown1738; } TUNNEL;
extern TUNNEL D_e44dc[];

void sub_42410(void)
{
    VEC move, from, to;

    from.x = D_7cb04.x;
    from.y = D_7cb04.y;
    from.z = D_7cb04.z;
    to.x = D_e450c[D_112d54].at.x;
    to.y = D_e450c[D_112d54].at.y;
    to.z = D_e450c[D_112d54].at.z;
    move = sub_42160(&from, &to);
    sub_34f70();
    D_7cb18 = 0;
    D_7cb14 = 0;
    D_7cb10 = 0;
    D_7cb04.x += move.x;
    D_7cb04.y += move.y;
    D_7cb04.z += move.z;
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
