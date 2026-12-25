#include "game.h"

/* declared by address */
extern int D_64d48, D_7cf18, D_7cf1c, D_7cf20, D_7cf4c;
int loadEnemies();
int loadLevel();
int loadMod();
int loadNav();
int loadPalette();
int loadSky();
int readGround();
int readLevel();
int readPowerUps();
int readTextureAnim();
int readTunnel();
int readTunnelList();
int sub_11890();
int sub_140d0();
int sub_14f60();
int sub_15220();
int sub_153f0();
int sub_158e0();
int sub_1e400();
int sub_296f0();
int sub_29700();
int sub_34f70();
int sub_3fad0();
int writeLevel();
void startLevel();

typedef struct { int kind; char title[40], names[15][40]; VEC at; int unknown290[56]; } LEVEL;
extern LEVEL D_e3544;

void sub_32d10(void)
{
}

void loadLevel(char *name)
{
    readLevel(name, &D_e3544);
    sub_11890();
    sub_1e400();
    startLevel();
}

/* Loads what the level names */
void startLevel(void)
{
    sub_29700();
    sub_296f0();
    D_7cf20 = D_e3544.at.x;
    D_7cf1c = D_e3544.at.y;
    D_7cf18 = D_e3544.at.z;
    D_64d48 = D_e3544.kind;
    loadPalette(D_e3544.names[2]);
    sub_153f0(D_e3544.names[2]);
    if (D_64d48 == 1) {
        readTunnel(D_e3544.names[0], D_e3544.names[3], 0);
        sub_34f70();
    }
    if (D_64d48 == 4) {
        loadSky(D_e3544.names[4], D_e3544.names[5]);
        readGround(D_e3544.names[0], D_e3544.names[1], D_e3544.names[3]);
        setPalette();
        sub_3fad0(D_e3544.names[11]);
    }
    setPalette();
    sub_140d0(D_e3544.names[2]);
    loadEnemies(D_e3544.names[6]);
    loadMod(D_e3544.names[8]);
    readPowerUps(D_e3544.names[12]);
    sub_158e0(D_e3544.unknown290[0]);
    readTextureAnim(D_e3544.names[13]);
    if (D_64d48 != 1) {
        loadNav(D_e3544.names[7]);
        readTunnelList(D_e3544.names[14]);
    }
    sub_14f60(D_e3544.names[9]);
    sub_15220(D_e3544.names[10]);
    D_7cf4c = 65536;
}

void sub_33490(char *name)
{
    writeLevel(name, &D_e3544);
}
