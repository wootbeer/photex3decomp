#include <windows.h>
#include "game.h"

extern char lamps[], courses[];

extern char groundQuakes[], boxQuakes[], smokeTrails[], mines[];

int stateCount;
/* What a saved game holds: every variable that has to be in it is registered here */
struct { void *data; int size; } states[96];

extern HWND window;

/* The same as saveGroundHeights, for a FILE. Nothing calls it */
void writeGroundHeights(FILE *f)
{
    FILE *file;
    int i, j;

    file = f;
    for (i = 0; i < 128; i++) {
        for (j = 0; j < 128; j++)
            if (fwrite(&groundSquares[j][i].height, 1, 2, f) != 2)
                return;
        fflush(f);
    }
    for (i = 0; i < 128; i++) {
        for (j = 0; j < 128; j++)
            if (fwrite(&cavernSquares[j][i].floor, 1, 2, f) != 2)
                return;
        fflush(f);
    }
    for (i = 0; i < 128; i++) {
        for (j = 0; j < 128; j++)
            if (fwrite(&cavernSquares[j][i].ceiling, 1, 2, f) != 2)
                return;
        fflush(f);
    }
}

void readGroundHeights(FILE *f)
{
    FILE *file;
    int j, i;

    file = f;
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            fread(&groundSquares[j][i].height, 1, 2, f);
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            fread(&cavernSquares[j][i].floor, 1, 2, f);
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            fread(&cavernSquares[j][i].ceiling, 1, 2, f);
}

void registerState(void *start, int size)
{
    states[stateCount].data = start;
    states[stateCount].size = size;
    stateCount = stateCount + 1;
    if (stateCount >= 96)
        error("Need more states!");
}

/* Everything that a saved game keeps */
void initSaveGame(void)
{
    stateCount = 0;
    registerState(enemyList, 202000);
    registerState(shots, 26624);
    registerState(explosions, 512);
    registerState(missiles, 1408);
    registerState(bombs, 3584);
    registerState(weapons, 256);
    registerState(puffs, 160);
    registerState(parts, 2048);
    registerState(powerUps, 7200);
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
    registerState(&currentLevel, 1072);
    registerState(previousMusic, 20);
    registerState(&levelKind, 4);
    registerState(&totalAir, 4);
    registerState(&totalGround, 4);
    registerState(&totalGreen, 4);
    registerState(&airKills, 4);
    registerState(&groundKills, 4);
    registerState(&greenKills, 4);
    registerState(tunnelsFound, 40);
    registerState(&invincibleCheat, 4);
    registerState(&cockpitMode, 4);
    registerState(&levelNumber, 4);
    registerState(&invisibleTime, 4);
    registerState(&invincibleTime, 4);
    registerState(lamps, 40000);
    registerState(courses, 36240);
    registerState(smokeTrails, 4800);
    registerState(mines, 4800);
    registerState(bursts, 802000);
    registerState(&weaponEnergy, 4);
    registerState(&shipEnergy, 4);
    registerState(&shieldEnergy, 4);
    registerState(&spareEnergy, 4);
    registerState(&trackedEnemy, 4);
    registerState(&superWeaponPieces, 4);
    registerState(&friendlyKills, 4);
    registerState(cavernMap, 16384);
    registerState(&countdown, 4);
    registerState(&secondsClock, 4);
    registerState(&tenSecondsClock, 4);
    registerState(&headlightOn, 4);
    registerState(&messagesShown, 4);
    registerState(&displayTime, 4);
    registerState(&keptAmbient, 4);
    registerState(&lineTime, 4);
    registerState(&newGameStarted, 4);
    registerState(groundQuakes, 36000);
    registerState(boxQuakes, 46000);
    registerState(&goalCount, 4);
    registerState(goals, 12800);
    registerState(&missileLockSoundOn, 4);
    registerState(&missileLockChannel, 4);
}

void killSaveGame(void)
{
}

/* What the quakes change: the heights of the ground and of the caverns */
void saveGroundHeights(HANDLE f)
{
    int n, i, j;
    HANDLE file;

    file = f;
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            WriteFile(f, &groundSquares[j][i].height, 2, &n, 0);
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            WriteFile(f, &cavernSquares[j][i].floor, 2, &n, 0);
    for (i = 0; i < 128; i++)
        for (j = 0; j < 128; j++)
            WriteFile(f, &cavernSquares[j][i].ceiling, 2, &n, 0);
}

int saveGameState(HANDLE f)
{
    int i, n;

    for (i = 0; i < stateCount; i++) {
        WriteFile(f, states[i].data, states[i].size, &n, 0);
        if (n != states[i].size)
            return 0;
    }
    saveGroundHeights(f);
    waitNoKey();
    return 1;
}

void restoreGameState(FILE *f)
{
    int i, failed, n;

    failed = 0;
    for (i = 0; i < stateCount; i++)
        {
        n = fread(states[i].data, 1, states[i].size, f);
        if (n != states[i].size)
            failed = 2;
    }
    readGroundHeights(f);
    if (failed)
        error("Fatal error: corrupt save game file");
    setShipMatrix();
    if (!redbookFlag || !cdAudioPlaying)
        loadMod(currentLevel.files[8]);
    placeBoxQuakes();
    waitNoKey();
}

int writeSave(char *name, SAVE save)
{
    HANDLE f;
    int n;

    f = CreateFile(name, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (f == INVALID_HANDLE_VALUE) {
        if (fullScreen)
            toggleFullScreenMode();
        MessageBox(window, "Unable to save game.  Filename may not be specified, or disk may be write protected!",
            programName, MB_ICONEXCLAMATION);
        return 0;
    }
    strcpy(save.mission, missionFile);
    save.level = levelNumber;
    strcpy(save.pilot, pilotName);
    strcpy(save.callSign, callSign);
    save.planet = levelPlanets[levelNumber];
    save.stage = levelStages[levelNumber];
    WriteFile(f, &save, sizeof save, &n, 0);
    if (!saveGameState(f)) {
        CloseHandle(f);
        remove(name);
        if (fullScreen)
            toggleFullScreenMode();
        MessageBox(window, "Unable to write file.  Disk may be full.", programName, MB_ICONEXCLAMATION);
        return 0;
    }
    CloseHandle(f);
    return 1;
}
