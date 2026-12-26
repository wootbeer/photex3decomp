#include <windows.h>
#include "game.h"

int timerStarted = 0;

/* What the memory check of Terminal Velocity found; Windows has always enough */
int freeMemorySize(void)
{
    return 6 * 1024 * 1024;
}

void fatalError(char *format, ...)
{
    if (timerStarted)
        waitNoKey();
    textMode(format);
    freeSoundDriver();
    if (videoStarted)
        quitWindow();
    if (timerStarted)
        stopTimer();
    ExitProcess(1);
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
    freeMemory = 0x600000;
    svgaFlag = 1;
    printf("SVGA enabled!\n");
    bigMemory = 0;
    initModels();
    mountPods();
    initMatrix();
    initObjects();
    initSound();
    initGraphics();
    init3D();
    initLight();
    loadShipModels();
    initWeapons();
    initEnemies();
    resetSfx();
    initCompass();
    initMouse();
    resetFog();
    sub_49cd30();
    sub_49c7f0();
    sub_49d1e0();
    initQuakes();
    videoStarted = 1;
    initVideo();
    findJoystickCalls();
    setPalette();
    startTimer();
    timerStarted = 1;
    initStars();
    initCockpit();
    initTunnels();
    initNav();
    initShip();
    initPowerUps();
    initStates();
    loadCockpit();
    beginBusy();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    loadColorMap("vga.act");
    makeMixTable("vga.act");
    setPalette();
    showIntro();
    endBusy();
    sprintf(missionFile, "cyberdem.vox");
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
    freeLight();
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
    freeModels();
    freeStates();
    freeCockpit();
    freeShipModel();
    unmountPods();
    remove("data\\enemy.sav");
    remove("data\\enemy2.sav");
}
