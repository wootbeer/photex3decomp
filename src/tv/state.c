#include "game.h"

/* declared by address */
extern int previousMusic, currentGoal, powerUps, powerUpCount, stateCount, viewDistance, viewPitch, viewBank, viewHeading, chaseView, throttle,
    cockpitMode, inTunnel, deadTime, ceilingFlag, invincibleCheat, shipBlink, airKills, totalGreen, totalAir, totalGround, greenKills, groundKills,
    shield, shipFalling, parts, missiles, bombs, weapons, explosions, shots, currentWeapon, enemyList, enemyCount, levelNumber,
    currentLevel, tunnelsFound;
void loadMod();
void setShipMatrix();
void writeStates();

/* What a saved game holds: every variable that has to be in it is registered here */
extern struct { void *data; int size; } states[64];
extern int puffs;
extern char levelMusic[];

typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
extern int levelPlanets[], levelStages[];
extern char pilotName[], callSign[], missionFile[];

void writeSave(char *name, SAVE s)
{
    FILE *f = fopen(name, "wb");

    strcpy(s.mission, missionFile);
    s.level = levelNumber;
    strcpy(s.pilot, pilotName);
    strcpy(s.name, callSign);
    s.kind = levelPlanets[levelNumber];
    s.next = levelStages[levelNumber];
    fwrite(&s, 1, sizeof s, f);
    writeStates(f);
    fclose(f);
}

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
    registerState(&enemyList, 90000);
    registerState(&shots, 23552);
    registerState(&explosions, 512);
    registerState(&missiles, 832);
    registerState(&bombs, 3584);
    registerState(&weapons, 184);
    registerState(&puffs, 160);
    registerState(&parts, 2048);
    registerState(&powerUps, 2400);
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
    registerState(&currentLevel, 880);
    registerState(&previousMusic, 20);
    registerState(&inTunnel, 4);
    registerState(&totalAir, 4);
    registerState(&totalGround, 4);
    registerState(&totalGreen, 4);
    registerState(&airKills, 4);
    registerState(&groundKills, 4);
    registerState(&greenKills, 4);
    registerState(&tunnelsFound, 40);
    registerState(&invincibleCheat, 4);
    registerState(&cockpitMode, 4);
    registerState(&levelNumber, 4);
}

void freeStates(void)
{
}

void writeStates(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fwrite(states[i].data, 1, states[i].size, f);
}

void readStates(FILE *f)
{
    int i;

    for (i = 0; i < stateCount; i++)
        fread(states[i].data, 1, states[i].size, f);
    setShipMatrix();
    loadMod(levelMusic);
}
