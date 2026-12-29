#include "game.h"
#include "double.h"
int powerUpCount;
#pragma function(labs)

/* declared by address */
extern int briefing, levelKind, invisibleTime, invincibleTime, netGame, shield, cameraHeading, cameraPitch, currentWeapon;
void popMatrix();
int setPlace();
void drawModel();
void newSmoke();
void pushTurnedMatrix();
void addDrawing();
void playSFX();
void displayMessage();
int groundHeight();
void initPowerUp();
void freeModel();
void sendPowerUpTaken();
void resetWeapons();

extern struct { int have, guns; } weapons[24];

typedef struct { VEC at; int kind, size, time; } POWERUP;
POWERUP powerUps[100];
int *powerUpModels[100];

typedef struct { int limits[9], size, hitBox[3]; } MODELBOX;
MODELBOX computeModelSize(int *);

typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;

char *powerUpModelNames[12] = {
    "powerlas.bin", "powerpla.bin", "powerant.bin", "powermis.bin", "powergmi.bin", "powersup.bin", "powershe.bin",
    "powervis.bin", "powerinv.bin", "powerfir.bin", "powerzap.bin", "powercan.bin"
};
char *powerUpNames[12] = {
    "Laser", "Plasma", "Ion Burst", "Missile", "Guided Missile", "Super Missile", "Shield Restore", "Invisibility",
    "Invincibility", "Smart Bomb", "Afterburner", "Energy can"
};

void initPowerUp(void)
{
    int i;

    for (i = 0; i < 12; i++)
        powerUpModels[i] = loadModel(powerUpModelNames[i]);
    resetWeapons(1);
}

void killPowerUp(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        freeModel(powerUpModels[i]);
        powerUpModels[i] = 0;
    }
}

void loadPowerUp(char *name)
{
    int i;
    MODELBOX box;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        error("Unable to load powerUp");
    fscanf(f, "%d\n", &powerUpCount);
    for (i = 0; i < powerUpCount; i++) {
        fscanf(f, "%d,%d,%d,%d\n", &powerUps[i].at.x, &powerUps[i].at.y, &powerUps[i].at.z, &powerUps[i].kind);
        box = computeModelSize(powerUpModels[powerUps[i].kind]);
        powerUps[i].size = box.size;
        if (levelKind != 1)
            powerUps[i].at.y = powerUps[i].size * 2 + groundHeight(powerUps[i].at.z, powerUps[i].at.x);
    }
    fclose(f);
}

void savePowerUp(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        error("Unable to save powerUp");
    fprintf(f, "%d\n", powerUpCount);
    for (i = 0; i < powerUpCount; i++)
        fprintf(f, "%d,%d,%d,%d\n", powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, powerUps[i].kind);
    fclose(f);
}

void drawPowerUp(int *place)
{
    int at[4];

    at[1] = place[0];
    at[2] = place[1];
    at[3] = place[2];
    setPlace(at);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    drawModel(powerUpModels[place[3]]);
    popMatrix();
}

void powerUpWeapon(int kind)
{
    if (weapons[kind].have) {
        weapons[kind].guns *= 2;
        weapons[kind].have += 100;
        if (weapons[kind].guns > 4)
            weapons[kind].guns = 4;
    } else {
        weapons[kind].guns = 1;
        weapons[kind].have = -1;
    }
}

/* What the player gets. False if it is of no use now */
int takePowerUp(POWERUP *powerUp)
{
    switch ((unsigned)powerUp->kind) {
    case 0:
        powerUpWeapon(3);
        displayMessage("R.T.L. (3)", 65536);
        playSFX("power-1.wav");
        break;
    case 1:
        powerUpWeapon(1);
        displayMessage("P.A.C. (1)", 65536);
        playSFX("power-1.wav");
        break;
    case 2:
        weapons[2].have += 100;
        displayMessage("I.O.N. (2)", 65536);
        playSFX("power-1.wav");
        break;
    case 3:
        weapons[18].have += 40;
        displayMessage("M.A.M. (4)", 65536);
        playSFX("power-1.wav");
        break;
    case 4:
        weapons[19].have += 20;
        displayMessage("S.A.D. (5)", 65536);
        playSFX("power-1.wav");
        break;
    case 5:
        weapons[20].have += 20;
        displayMessage("S.W.T. (6)", 65536);
        playSFX("power-1.wav");
        break;
    case 6:
        if (shield > 60000)
            return 0;
        shield = 65535;
        displayMessage("Shield Restore", 65536);
        playSFX("power-1.wav");
        break;
    case 7:
        invisibleTime = 30 << 16;
        displayMessage("Invisibility!", 65536);
        playSFX("power-1.wav");
        break;
    case 8:
        invincibleTime = 30 << 16;
        displayMessage("Invincibility!", 65536);
        playSFX("power-1.wav");
        break;
    case 9:
        if (weapons[21].have)
            return 0;
        weapons[21].have = 1;
        displayMessage("D.A.M. (7)", 65536);
        playSFX("power-1.wav");
        break;
    case 10:
        weapons[22].have += 120;
        displayMessage("Afterburner!", 65536);
        playSFX("power-1.wav");
        break;
    case 11:
        if (shield >= 65535)
            return 0;
        shield += 0x4000;
        if (shield > 65535)
            shield = 65535;
        displayMessage("Power Core!", 65536);
        playSFX("power-1.wav");
        break;
    }
    powerUp->kind |= 0x80000000;
    powerUp->time = 0;
    return 1;
}

/* Draws the power-ups and gives them to the player who comes near. In a network game they come back */
void processPowerUp(void)
{
    BODY place;
    VEC at;
    POWERUP *powerUp;
    int i, took;

    for (i = 0; i < powerUpCount; i++) {
        powerUp = &powerUps[i];
        if (powerUp->kind & 0x80000000) {
            if (!netGame)
                continue;
            powerUp->time += frameTime;
            if (powerUp->time <= 30 << 16)
                continue;
            powerUp->kind &= 0x7fffffff;
            place.at.x = powerUp->at.x;
            place.at.y = powerUp->at.y;
            place.at.z = powerUp->at.z;
            newSmoke(&place, powerUp->size);
        }
        if (!briefing && labs((powerUp->at.x << 4) - (ship.x << 4) >> 4) < powerUp->size
            && labs((powerUp->at.y << 4) - (ship.y << 4) >> 4) < powerUp->size
            && labs((powerUp->at.z << 4) - (ship.z << 4) >> 4) < powerUp->size) {
            took = takePowerUp(powerUp);
            if (netGame && took)
                sendPowerUpTaken(i);
        } else {
            at.x = powerUp->at.x;
            at.y = powerUp->at.y;
            at.z = powerUp->at.z;
            addDrawing(drawPowerUp, powerUp, &at, powerUp->size);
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
void createPowerUp(VEC *at, int kind)
{
    MODELBOX box;
    int y;

    if (powerUpCount < 99) {
        powerUps[powerUpCount].at.x = at->x;
        powerUps[powerUpCount].at.y = at->y;
        powerUps[powerUpCount].at.z = at->z;
        powerUps[powerUpCount].kind = kind;
        box = computeModelSize(powerUpModels[kind]);
        powerUps[powerUpCount].size = box.size;
        if (levelKind != 1) {
            y = box.size * 2 + groundHeight(at->z, at->x);
            if (y > at->y)
                powerUps[powerUpCount].at.y = y;
        }
        powerUpCount++;
    }
}

void giveWeapon(int kind)
{
    POWERUP powerUp;

    switch (kind) {
    case 1:
        powerUp.kind = 1;
        takePowerUp(&powerUp);
        break;
    case 2:
        powerUp.kind = 2;
        takePowerUp(&powerUp);
        break;
    case 3:
        powerUp.kind = 0;
        takePowerUp(&powerUp);
        break;
    case 4:
        powerUp.kind = 3;
        takePowerUp(&powerUp);
        break;
    case 5:
        powerUp.kind = 4;
        takePowerUp(&powerUp);
        break;
    case 6:
        powerUp.kind = 5;
        takePowerUp(&powerUp);
        break;
    case 7:
        powerUp.kind = 9;
        takePowerUp(&powerUp);
        break;
    case 8:
        powerUp.kind = 10;
        takePowerUp(&powerUp);
        break;
    case 9:
        powerUp.kind = 7;
        takePowerUp(&powerUp);
        break;
    case 10:
        powerUp.kind = 8;
        takePowerUp(&powerUp);
        break;
    }
}
