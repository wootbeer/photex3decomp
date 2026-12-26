/* As in Fury3, with one more function that asks for a file */
#include <windows.h>
#include "game.h"

extern int windowsFlag, svgaFlag, freeMemory;
void readVoxIni();
int findNotebookStick();
void freeSfx();
void runMenus();
void writeVoxIni();

/* What the memory check of Terminal Velocity found; Windows has always enough */
int freeMemorySize(void)
{
    return 6 * 1024 * 1024;
}

void fatalError(char *format, ...)
{
    waitNoKey();
    textMode(format);
    freeSoundDriver();
    quitWindow();
    stopTimer();
    ExitProcess(1);
}

/* Is there such a file, in a pod or by itself? */
int fileExists(char *directory, char *name)
{
    char s[80];
    int found;
    FILE *f;

    if (!strlen(directory))
        strcpy(s, name);
    else
        sprintf(s, "%s\\%s", directory, name);
    found = podHasFile(s);
    if (!found) {
        f = fopen(s, "rb");
        if (f) {
            found = 1;
            fclose(f);
        }
    }
    return found;
}

/* In the .POD, or on the disk */
FILE *openFile(char *directory, char *name, char *mode)
{
    char path[80];
    FILE *f;

    if (strlen(directory) == 0)
        strcpy(path, name);
    else
        sprintf(path, "%s\\%s", directory, name);
    if (*mode != 'w') {
        f = openPodFile(path, mode);
        if (!f)
            f = fopen(path, mode);
    } else
        f = fopen(path, mode);
    return f;
}

void gameMain(void)
{
    readIni();
    freeMemory = freeMemorySize();
    if (freeMemory < 1600000) {
        printf("Special thanks to:\n");
        exit(1);
    }
    if (freeMemory < 2150000) {
        printf("Bob, Ed, Alex, Jo, Amy, John, Craig, Danan, Jamee, and Tony\n");
        readKey();
    }
    if (freeMemory > 3000000) {
        svgaFlag = 1;
        printf("Great work, Guys!");
    } else {
        printf("We will be back! - The Bion Leader\n");
        gamePIXX = 320;
        gamePIXY = 200;
    }
    if (freeMemory > 8000000)
        bigMemory = 1;
    openModelResponse();
    mountPods();
    initMatrix();
    initObjects();
    initGraphics();
    init3D();
    initNet();
    initWeapons();
    initSound();
    initEnemies();
    resetSfx();
    initCompass();
    initMouse();
    allocGround();
    videoStarted = 1;
    initVideo();
    findJoystickCalls();
    setPalette();
    startTimer();
    initStars();
    loadCockpitModels();
    initTunnels();
    initNav();
    initShip();
    initPowerUps();
    initStates();
    loadCockpit();
    beginBusy();
    showIntro();
    endBusy();
    beginBusy();
    showTitle("fztitle.raw", 0x60000);
    endBusy();
    sprintf(missionFile, "cyberdem.vox");
    playMenu();
    endProgram();
}

void endProgram(void)
{
    freeMatrix();
    stopTimer();
    quitWindow();
    freeNotebookStick();
    freeFont();
    freeObjects();
    freeStars();
    freeWeapons();
    freeTextures();
    freeMod();
    freeSoundDriver();
    freeSounds();
    callFreeEnemyModels();
    freeCockpitModels();
    freeCompass();
    freeMouse();
    freeNet();
    freeTunnels();
    freeGround();
    freeNav();
    freePowerUps();
    closeModelResponse();
    freeStates();
    freeCockpit();
    writeIni();
    unmountPods();
    remove("data\\enemy.sav");
    remove("data\\enemy2.sav");
}

void endOfEndProgram(void)
{
}
