#include "game.h"

/* declared by address */
extern int D_64d48, D_7cf18, D_7cf1c, D_7cf20, D_7cf4c;
void loadEnemies();
void loadMod();
void loadNav();
void loadPalette();
void loadSky();
void readGround();
void readLevel();
void readPowerUps();
void readTextureAnim();
void readTunnel();
int readTunnelList();
void sub_11890();
int sub_140d0();
void sub_14f60();
void sub_15220();
void sub_153f0();
void sub_158e0();
void sub_1e400();
void sub_296f0();
void sub_29700();
void sub_34f70();
void sub_3fad0();
void startLevel();

typedef struct { int kind; char title[40], names[15][40]; VEC at; int music; VEC start; int unknown2a0, unknown2a4; char story[5][40]; } LEVEL;
extern LEVEL D_e3544;

void sub_32d10(void)
{
}

void readLevel(char *name, LEVEL *l)
{
    int c;
    FILE *f;
    char s[80];

    f = openFile("levels", name, "rt");
    if (!f)
        fatalError("Unable to read level");
    fscanf(f, "%d\n", &l->kind);
    fscanf(f, "%s\n", l->title);
    fscanf(f, "%s\n", l->names[0]);
    fscanf(f, "%s\n", l->names[1]);
    fscanf(f, "%s\n", l->names[2]);
    fscanf(f, "%s\n", l->names[3]);
    fscanf(f, "%s\n", l->names[11]);
    fscanf(f, "%s\n", l->names[12]);
    fscanf(f, "%s\n", l->names[13]);
    fscanf(f, "%s\n", l->names[14]);
    fscanf(f, "%s\n", l->names[4]);
    fscanf(f, "%s\n", l->names[5]);
    fscanf(f, "%s\n", l->names[6]);
    fscanf(f, "%s\n", l->names[7]);
    fscanf(f, "%s\n", l->names[8]);
    fscanf(f, "%s\n", l->names[9]);
    fscanf(f, "%s\n", l->names[10]);
    fscanf(f, "%d,%d,%d\n", &l->at.x, &l->at.y, &l->at.z);
    fscanf(f, "%d\n", &l->music);
    fscanf(f, "%d,%d,%d\n", &l->start.x, &l->start.y, &l->start.z);
    fscanf(f, "%d\n", &l->unknown2a0);
    fscanf(f, "%d\n", &l->unknown2a4);
    c = getc(f);
    ungetc(c, f);
    if (c == ';') {
        fgets(s, 79, f);
        fscanf(f, "%s\n", l->story[0]);
        fscanf(f, "%s\n", l->story[1]);
        fscanf(f, "%s\n", l->story[2]);
        fscanf(f, "%s\n", l->story[3]);
        fscanf(f, "%s\n", l->story[4]);
    } else {
        sprintf(l->story[0], "null");
        sprintf(l->story[1], "null");
        sprintf(l->story[2], "null");
        sprintf(l->story[3], "null");
        sprintf(l->story[4], "null");
    }
    fclose(f);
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
    sub_158e0(D_e3544.music);
    readTextureAnim(D_e3544.names[13]);
    if (D_64d48 != 1) {
        loadNav(D_e3544.names[7]);
        readTunnelList(D_e3544.names[14]);
    }
    sub_14f60(D_e3544.names[9]);
    sub_15220(D_e3544.names[10]);
    D_7cf4c = 65536;
}

void writeLevel(char *name, LEVEL *l)
{
    FILE *f;

    f = openFile("levels", name, "wt");
    if (!f)
        fatalError("Unable to write level");
    fprintf(f, "%d\n", l->kind);
    fprintf(f, "%s\n", l->title);
    fprintf(f, "%s\n", l->names[0]);
    fprintf(f, "%s\n", l->names[1]);
    fprintf(f, "%s\n", l->names[2]);
    fprintf(f, "%s\n", l->names[3]);
    fprintf(f, "%s\n", l->names[11]);
    fprintf(f, "%s\n", l->names[12]);
    fprintf(f, "%s\n", l->names[13]);
    fprintf(f, "%s\n", l->names[14]);
    fprintf(f, "%s\n", l->names[4]);
    fprintf(f, "%s\n", l->names[5]);
    fprintf(f, "%s\n", l->names[6]);
    fprintf(f, "%s\n", l->names[7]);
    fprintf(f, "%s\n", l->names[8]);
    fprintf(f, "%s\n", l->names[9]);
    fprintf(f, "%s\n", l->names[10]);
    fprintf(f, "%d,%d,%d\n", l->at.x, l->at.y, l->at.z);
    fprintf(f, "%d\n", l->music);
    fprintf(f, "%d,%d,%d\n", l->start.x, l->start.y, l->start.z);
    fprintf(f, "%d\n", l->unknown2a0);
    fprintf(f, "%d\n", l->unknown2a4);
    fprintf(f, ";New story stuff\n");
    fprintf(f, "%s\n", l->story[0]);
    fprintf(f, "%s\n", l->story[1]);
    fprintf(f, "%s\n", l->story[2]);
    fprintf(f, "%s\n", l->story[3]);
    fprintf(f, "%s\n", l->story[4]);
    fclose(f);
}

void sub_33490(char *name)
{
    writeLevel(name, &D_e3544);
}
