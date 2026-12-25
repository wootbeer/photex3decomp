#include "game.h"
void popMatrix();
int setModelPlace();
void drawModel();
void addPuff();
void pushTurnedMatrix();
void addDrawing();
void playSound();
void showMessage(char *s, int time);
int groundHeight();
void loadPowerUpModels();
void freeModel();
void sendPowerUpTaken();
void upgradeWeapon(int n);
void resetWeapons();

extern int *powerUpModels[12];
extern char *powerUpModelNames[12];
extern struct { int have, guns; } weapons[23];

typedef struct { VEC at; int kind, size, time; } POWERUP;
extern POWERUP powerUps[];

typedef struct { int limits[9], size, hitBox[3]; } MODELBOX;
MODELBOX measureModel(int *);

typedef struct { VEC at; int turnAndMatrix[13]; } PLACE;

void initPowerUps(void)
{
}

void loadPowerUpModels(void)
{
    int i;

    for (i = 0; i < 12; i++)
        powerUpModels[i] = loadModel(powerUpModelNames[i]);
    resetWeapons(1);
}

void freePowerUpModels(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        freeModel(powerUpModels[i]);
        powerUpModels[i] = 0;
    }
}

/* declared by address */
extern int skyHeight, powerUpCount, briefing, inTunnel, invisibleTime, invincibleTime, netGame, shield, cameraHeading, cameraPitch, currentWeapon;

void readPowerUps(char *name)
{
    int i;
    MODELBOX b;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        fatalError("Unable to load powerUp");
    fscanf(f, "%d\n", &powerUpCount);
    for (i = 0; i < powerUpCount; i++) {
        fscanf(f, "%d,%d,%d,%d\n", &powerUps[i].at.x, &powerUps[i].at.y, &powerUps[i].at.z, &powerUps[i].kind);
        b = measureModel(powerUpModels[powerUps[i].kind]);
        powerUps[i].size = b.size;
        if (inTunnel != 1)
            powerUps[i].at.y = powerUps[i].size * 2 + groundHeight(powerUps[i].at.z, powerUps[i].at.x);
    }
    fclose(f);
}

void writePowerUps(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to save powerUp");
    fprintf(f, "%d\n", powerUpCount);
    for (i = 0; i < powerUpCount; i++)
        fprintf(f, "%d,%d,%d,%d\n", powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, powerUps[i].kind);
    fclose(f);
}

void drawPowerUp(int *p)
{
    int at[4];

    at[1] = p[0];
    at[2] = p[1];
    at[3] = p[2];
    setModelPlace(at);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    drawModel(powerUpModels[p[3]]);
    popMatrix();
}

void upgradeWeapon(int n)
{
    if (weapons[n].have) {
        weapons[n].guns *= 2;
        weapons[n].have += 100;
        if (weapons[n].guns > 4)
            weapons[n].guns = 4;
    } else {
        weapons[n].guns = 1;
        weapons[n].have = -1;
    }
}

/* What the player gets. False if it is of no use now */
__inline void showTaken(char *text)
{
    showMessage(text, 65536);
    playSound("power-1.wav");
}

int takePowerUp(POWERUP *p)
{
    switch ((unsigned)p->kind) {
    case 0:
        upgradeWeapon(3);
        showTaken("Rapid-Fire Lasers! (3)");
        break;
    case 1:
        upgradeWeapon(1);
        showTaken("ServoKinetic Lasers! (1)");
        break;
    case 2:
        weapons[2].have += 100;
        showTaken("Dispersion Cannons! (2)");
        break;
    case 3:
        weapons[18].have += 40;
        showTaken("Dead-On Missiles! (4)");
        break;
    case 4:
        weapons[19].have += 20;
        showTaken("Vipers! (5)");
        break;
    case 5:
        weapons[20].have += 20;
        showTaken("Bion Fury Missiles! (6)");
        break;
    case 6:
        if (shield > 60000)
            return 0;
        shield = 65535;
        showTaken("Shields Restored!");
        break;
    case 7:
        invisibleTime = 30 << 16;
        showTaken("Invisibility!");
        break;
    case 8:
        invincibleTime = 30 << 16;
        showTaken("Invincibility!");
        break;
    case 9:
        if (weapons[21].have)
            return 0;
        weapons[21].have = 1;
        showTaken("FFF! (7)");
        break;
    case 10:
        weapons[22].have += 120;
        showTaken("Turbo!");
        break;
    case 11:
        if (shield >= 65535)
            return 0;
        shield += 0x4000;
        if (shield > 65535)
            shield = 65535;
        showTaken("Shield Boost!");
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

    for (i = 0; i < powerUpCount; i++) {
        p = &powerUps[i];
        if (p->kind & 0x80000000) {
            if (!netGame)
                continue;
            p->time += frameTime;
            if (p->time <= 30 << 16)
                continue;
            p->kind &= 0x7fffffff;
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            addPuff(&place, p->size);
        }
        if (!briefing && abs((p->at.x << 4) - (ship.x << 4) >> 4) < p->size
            && abs((p->at.y << 4) - (ship.y << 4) >> 4) < p->size
            && abs((p->at.z << 4) - (ship.z << 4) >> 4) < p->size) {
            took = takePowerUp(p);
            if (netGame && took)
                sendPowerUpTaken(i);
        } else {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            addDrawing(drawPowerUp, p, &at, p->size);
        }
    }
}

void resetWeapons(int all)
{
    int i;

    invisibleTime = 0;
    invincibleTime = 0;
    if (all) {
        for (i = 0; i < 23; i++) {
            weapons[i].have = 0;
            weapons[i].guns = 1;
        }
        currentWeapon = 1;
        weapons[1].have = -1;
    }
}

/* Leaves something to pick up */
void dropPowerUp(VEC *at, int kind)
{
    MODELBOX b;
    int y;

    if (powerUpCount < 99) {
        powerUps[powerUpCount].at.x = at->x;
        powerUps[powerUpCount].at.y = at->y;
        powerUps[powerUpCount].at.z = at->z;
        powerUps[powerUpCount].kind = kind;
        if (powerUps[powerUpCount].at.y > skyHeight * 2)
            powerUps[powerUpCount].at.y = skyHeight * 2;
        b = measureModel(powerUpModels[kind]);
        powerUps[powerUpCount].size = b.size;
        if (inTunnel != 1) {
            y = b.size * 2 + groundHeight(at->z, at->x);
            if (at->y < y)
                powerUps[powerUpCount].at.y = y;
        }
        powerUpCount++;
    }
}

void giveWeapon(int kind)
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
