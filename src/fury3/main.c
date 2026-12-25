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
extern int windowsFlag, graphicsStarted, svgaFlag, bigMemory, freeMemory;
void allocGround();
void init3D();
void initMouse();
void initSinTables();
void initSound();
void loadCockpit();
void loadJumpPoint();
void loadNavTarget();
void loadShipModel();
void loadTunnelModels();
void loadWeaponModels();
void nullMatrix();
void readVoxIni();
int startTimer();
int stopTimer();
void initGraphics();
void freeFont();
void freeTextures();
void initStars();
void freeStars();
void freeWeaponModels();
void initObjects();
int findVideoMode();
void freeSoundDriver();
int findNotebookStick();
int freeNotebookStick();
void initEnemies();
void freeEnemyModels();
void resetSounds();
void freeSounds();
void freeSfx();
void freeNavTarget();
void freeMouse();
void showTitlePicture();
void showIntro();
void freeCockpit();
void runMenus();
void freeTunnelModels();
void freeGround();
void freeJumpPoint();
void loadPowerUpModels();
void freePowerUpModels();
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
extern int freeMemory, svgaFlag, bigMemory, gamePIXX, gamePIXY, graphicsStarted;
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
    initSinTables();
    initObjects();
    initGraphics();
    init3D();
    initNet();
    loadWeaponModels();
    initSound();
    initEnemies();
    resetSounds();
    loadNavTarget();
    initMouse();
    allocGround();
    graphicsStarted = 1;
    findVideoMode();
    findJoystickCalls();
    setPalette();
    startTimer();
    initStars();
    loadCockpitModels();
    loadTunnelModels();
    loadJumpPoint();
    loadShipModel();
    loadPowerUpModels();
    initStates();
    loadCockpit();
    beginBusy();
    showIntro();
    endBusy();
    beginBusy();
    showTitlePicture("title.raw", 0x60000);
    endBusy();
    sprintf(missionFile, "cyberdem.vox");
    playMenu();
    endProgram();
}

void endProgram(void)
{
    nullMatrix();
    stopTimer();
    quitWindow();
    freeNotebookStick();
    freeFont();
    freeObjects();
    freeStars();
    freeWeaponModels();
    freeTextures();
    freeMod();
    freeSoundDriver();
    freeSounds();
    callFreeEnemyModels();
    freeCockpitModels();
    freeNavTarget();
    freeMouse();
    freeNet();
    freeTunnelModels();
    freeGround();
    freeJumpPoint();
    freePowerUpModels();
    freeModels();
    freeStates();
    freeCockpit();
    writeIni();
    unmountPods();
    remove("data\\enemy.sav");
    remove("data\\enemy2.sav");
}
