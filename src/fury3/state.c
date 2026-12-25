#include "game.h"

/* declared by address */
extern int currentGoal, powerUpCount, stateCount, viewDistance, viewPitch, viewBank, viewHeading, chaseView, throttle,
    cockpitMode, inTunnel, deadTime, ceilingFlag, invincibleCheat, shipBlink, airKills, totalGreen, totalAir, totalGround, greenKills, groundKills,
    shield, shipFalling, currentWeapon, enemyCount, levelNumber,
    invisibleTime, invincibleTime;
void loadMod();
void setShipMatrix();

typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;
extern LEVEL currentLevel;

/* What a saved game holds: every variable that has to be in it is registered here */
extern struct { void *data; int size; } states[64];
/* Their types are in the files they belong to */
extern char enemyList[90000], shots[23552], explosions[512], missiles[832], bombs[3584], weapons[184], puffs[160], parts[2048],
    previousMusic[20], tunnelsFound[40], powerUps[2400];

void registerState(void *data, int size)
{
    states[stateCount].data = data;
    states[stateCount].size = size;
    stateCount++;
    if (64 <= stateCount)
        fatalError("Need more states!");
}

/* Everything that a saved game keeps */
void initStates(void)
{
    stateCount = 0;
    registerState(enemyList, sizeof enemyList);
    registerState(shots, sizeof shots);
    registerState(explosions, sizeof explosions);
    registerState(missiles, sizeof missiles);
    registerState(bombs, sizeof bombs);
    registerState(weapons, sizeof weapons);
    registerState(puffs, sizeof puffs);
    registerState(parts, sizeof parts);
    registerState(powerUps, sizeof powerUps);
    registerState(&ship, 64);
    registerState(&chaseView, 4);
    registerState(&currentWeapon, 4);
    registerState(&shield, 4);
    registerState(&currentGoal, 4);
    registerState(&viewPitch, 4);
    registerState(&viewBank, 4);
    registerState(&viewHeading, 4);
    registerState(&viewDistance, 4);
    registerState(&throttle, 4);
    registerState(&difficulty, 4);
    registerState(&enemyCount, 4);
    registerState(&powerUpCount, 4);
    registerState(&shipBlink, 4);
    registerState(&shipFalling, 4);
    registerState(&deadTime, 4);
    registerState(&ceilingFlag, 4);
    registerState(&currentLevel, sizeof currentLevel);
    registerState(previousMusic, sizeof previousMusic);
    registerState(&inTunnel, 4);
    registerState(&totalAir, 4);
    registerState(&totalGround, 4);
    registerState(&totalGreen, 4);
    registerState(&airKills, 4);
    registerState(&groundKills, 4);
    registerState(&greenKills, 4);
    registerState(tunnelsFound, sizeof tunnelsFound);
    registerState(&invincibleCheat, 4);
    registerState(&cockpitMode, 4);
    registerState(&levelNumber, 4);
    registerState(&invisibleTime, 4);
    registerState(&invincibleTime, 4);
}

void freeStates(void)
{
}

int writeStates(FILE *f)
{
    int i, n;

    for (i = 0; i < stateCount; i++) {
        n = fwrite(states[i].data, 1, states[i].size, f);
        if (n != states[i].size)
            return 0;
    }
    return 1;
}

void readStates(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fread(states[i].data, 1, states[i].size, f);
    setShipMatrix();
    loadMod(currentLevel.files[8]);
}
