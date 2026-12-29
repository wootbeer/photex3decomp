#include "game.h"
int stateCount;
/* declared by address */
extern int currentGoal, powerUpCount, viewDistance, viewPitch, viewBank, viewHeading, chaseView, throttle, cockpitMode,
    levelKind, deadTime, ceilingFlag, invincibleCheat, shipBlink, airKills, totalGreen, totalAir;
struct { void *data; int size; } states[64];
extern int totalGround, greenKills, groundKills, shield, shipFalling, currentWeapon, enemyCount, levelNumber;
void loadMod();
void setShipMatrix();
void saveGameState();

#include "level.h"
extern LEVEL currentLevel;
/* What a saved game holds: every variable that has to be in it is registered here */
/* Their types are in the files they belong to */
extern char enemyList[90000], shots[23552], explosions[512], missiles[832], bombs[3584], weapons[184], puffs[160],
    parts[2048], previousMusic[20], tunnelsFound[40], powerUps[2400];

typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;
extern int levelPlanets[], levelStages[];
extern char pilotName[], callSign[], missionFile[];

void registerState(void *start, int size)
{
    states[stateCount].data = start;
    states[stateCount].size = size;
    stateCount++;
    if (64 <= stateCount)
        error("Need more states!");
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
    registerState(&levelKind, 4);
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
}

void killSaveGame(void)
{
}

void saveGameState(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fwrite(states[i].data, 1, states[i].size, f);
}

void restoreGameState(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fread(states[i].data, 1, states[i].size, f);
    setShipMatrix();
    loadMod(currentLevel.files[8]);
}
