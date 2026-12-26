/* Fury3's state.c. In the editor there is one variable more, which nothing uses */
#include "game.h"

int unusedStateFlag = 0;
int stateCount;
/* What a saved game holds: every variable that has to be in it is registered here */
struct { void *data; int size; } states[64];
char unusedState[2496];
extern char enemyList[90000];

void registerState(void *data, int size)
{
    states[stateCount].data = data;
    states[stateCount].size = size;
    stateCount++;
    if (64 <= stateCount)
        fatalError("Need more states!");
}

/* Everything that a saved game keeps */
void initSaveGame(void)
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

void killSaveGame(void)
{
}

int saveGameState(FILE *f)
{
    int i, n;

    for (i = 0; i < stateCount; i++) {
        n = fwrite(states[i].data, 1, states[i].size, f);
        if (n != states[i].size)
            return 0;
    }
    return 1;
}

void restoreGameState(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fread(states[i].data, 1, states[i].size, f);
    setShipMatrix();
    loadMod(currentLevel.files[8]);
}
