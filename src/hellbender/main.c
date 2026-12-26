#include <windows.h>
#include "game.h"

int timerStarted = 0;

/* What the memory check of Terminal Velocity found; Windows has always enough */
int freeMemorySize(void)
{
    return 6 * 1024 * 1024;
}

/* Empty in the program, and nothing calls it; the name is ours */
void emptyMemory(void)
{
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
    if (freeMemory > 3000000) {
        svgaFlag = 1;
        printf("SVGA enabled!\n");
    } else
        printf("Not enough memory for SVGA\n");
    bigMemory = 0;
    initModel();
    initPod();
    initMatrix();
    initObjects();
    initSound();
    initGraphics();
    init3d();
    initLight();
    loadShipModels();
    initWeapons();
    initEnemy();
    initSFX();
    initMap();
    initMouse();
    resetFog();
    placeRain();
    startSnow();
    initLightning();
    initQuakes();
    videoStarted = 1;
    setVideoMode();
    findJoystickCalls();
    setPalette();
    startTimer();
    timerStarted = 1;
    initStars();
    initCockpit();
    initTunnel();
    initNav();
    initShip();
    initPowerUp();
    initSaveGame();
    loadCockpit();
    waitCursor();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    loadColorMap("vga.act");
    makeMixTable("vga.act");
    setPalette();
    showIntro();
    endBusy();
    sprintf(missionFile, "cyberdem.vox");
}

void shutdownGame(void)
{
    killMatrix();
    stopTimer();
    quitWindow();
    freeNotebookStick();
    freeFont();
    freeObjects();
    freeStars();
    freeWeapons();
    freeTextures();
    freeLight();
    killMod();
    freeSoundDriver();
    killSFX();
    killEnemy();
    freeCockpitModels();
    killMap();
    killMouse();
    killNetGame();
    killTunnel();
    killGround();
    freeNav();
    killPowerUp();
    killModel();
    killSaveGame();
    freeCockpit();
    freeShipModel();
    killPod();
    remove("data\\enemy.sav");
    remove("data\\enemy2.sav");
}
