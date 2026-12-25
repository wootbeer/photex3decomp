#include <windows.h>
#include "game.h"

/* declared by address */
int stopTimer();
void waitNoKey();
void freeSoundDriver();
void quitWindow();

FILE *openPodFile(char *path, char *mode);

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

/* declared by address */
extern int windowsFlag, videoStarted, svgaFlag, bigMemory, freeMemory;
void allocGround();
void init3D();
void initMouse();
void initMatrix();
void initSound();
void loadCockpit();
void initNav();
void initCompass();
void initShip();
void initTunnels();
void initWeapons();
void freeMatrix();
void readVoxIni();
int startTimer();
int stopTimer();
void initGraphics();
void freeFont();
void freeTextures();
void initStars();
void freeStars();
void freeWeapons();
void initObjects();
int initVideo();
void freeSoundDriver();
int findNotebookStick();
int freeNotebookStick();
void initEnemies();
void freeEnemyModels();
void resetSfx();
void freeSounds();
void freeSfx();
void freeCompass();
void freeMouse();
void showTitle();
void showIntro();
void freeCockpit();
void runMenus();
void freeTunnels();
void freeGround();
void freeNav();
void initPowerUps();
void freePowerUps();
void initModels();
void freeModels();
void mountPods();
void quitWindow();
void freeObjects();
void callFreeEnemyModels();
void freeCockpitModels();
void writeIni();
void unmountPods();
void initStates();
void freeStates();
void initNet();
void freeNet();
void writeVoxIni();
void endProgram();
void freeMod();

void readIni();
int freeMemorySize();
int readKey();
void initNet();
void initSound();
void findJoystickCalls();
void setPalette();
int startTimer();
void loadCockpitModels();
void beginBusy();
void endBusy();
void playMenu();
extern int freeMemory, svgaFlag, bigMemory, gamePIXX, gamePIXY, videoStarted;
extern char missionFile[];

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
    initModels();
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
    showTitle("title.raw", 0x60000);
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
    freeModels();
    freeStates();
    freeCockpit();
    writeIni();
    unmountPods();
    remove("data\\enemy.sav");
    remove("data\\enemy2.sav");
}
