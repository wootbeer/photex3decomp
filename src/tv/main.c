#include "game.h"
#include <malloc.h>

/* declared by address */
extern int windowsFlag, videoStarted, svgaFlag, bigMemory, freeMemory;
void initGround();
void init3d();
void initMouse();
void initMatrix();
void initSound();
void loadCockpit();
void initNav();
void initMap();
void initShip();
void initTunnel();
void initWeapons();
void killMatrix();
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
void initEnemy();
void freeEnemyModels();
void initSFX();
void killSFX();
void freeSfx();
void killMap();
void killMouse();
void showTitle();
void showIntro();
void freeCockpit();
void runMenus();
void killTunnel();
void killGround();
void freeNav();
void initPowerUp();
void killPowerUp();
void initModel();
void initPod();
void killPod();
void initSaveGame();
void killSaveGame();
void initNetGame();
void killNetGame();
void writeVoxIni();
void shutdownGame();
void killMod();

void waitNoKey();
FILE *openPodFile(char *path, char *mode);
void breakpoint(void);
#pragma aux breakpoint = "int 3";
extern char missionFile[];

int checkMemory(void)
{
    int n = 65536;
    void *p;

    printf("Sizing available memory...");
    while ((p = malloc(n)) != 0) {
        free(p);
        n += 65536;
    }
    printf("%d bytes free\n", n);
    return n;
}

void fatalError(char *format, ...)
{
    waitNoKey();
    textMode();
    stopTimer();
    printf("Performing heap check...");
    switch (_heapchk()) {
    case _HEAPOK:
        printf("Heap is ok\n");
        break;
    case _HEAPEMPTY:
        printf("Heap is empty\n");
        break;
    case _HEAPBADBEGIN:
        printf("Heap has bad begin\n");
        break;
    case _HEAPBADNODE:
        printf("Heap has bad node\n");
        break;
    }
    breakpoint();
    printf("ERROR : %s\n", format);
    printf("Press any key to return to caller...\n");
    getKey();
    exit(1);
}

/* In the .POD, or on the disk */
FILE *openFile(char *directory, char *name, char *mode)
{
    char path[80];
    FILE *f;
    int c;

    if (strlen(directory) == 0)
        strcpy(path, name);
    else
        sprintf(path, "%s\\%s", directory, name);
    c = *mode;
    if (c != 'w') {
        f = openPodFile(path, mode);
        if (f)
            return f;
    }
    return fopen(path, mode);
}

int main(int argc, char **argv)
{
    if (getenv("windir"))
        windowsFlag = 1;
    readVoxIni();
    freeMemory = checkMemory();
    if (freeMemory < 1600000) {
        printf("\nNot enough free memory.\n\n");
        printf("You need %d more bytes to run the game.\n\n", 1600000 - freeMemory);
        printf("Please consult the file TVHELP.EXE for additional information on freeing up\n");
        printf("memory or creating a boot disk.\n");
        exit(1);
    }
    if (freeMemory < 2150000) {
        printf("          WARNING, TERMINAL VELOCITY REQUIRES 8 MEGS!\n");
        printf("You do not have enough memory and Terminal Velocity is \"officially\" an\n");
        printf("8 meg game.  It will run under 4 megs, but performance will be less than\n");
        printf("perfect.  You will experience music/sound loss, lost of disk caching and\n");
        printf("occasional drops to DOS.  These problems are all due to low memory and that\n");
        printf("is why Terminal Velocity requires 8 megs to run properly.  You will be\n");
        printf("allowed to preview the game and see if you like it, but we strongly suggest\n");
        printf("you upgrade your computer's memory to 8 megs or higher.  We kept the\n");
        printf("ability to run under 4 megs in this version only to provide backward\n");
        printf("compatability with version 1.0.\n\n");
        printf("Please run TVHELP.EXE for more information\n\n");
        printf("Press any key to continue...\n");
        getKey();
    }
    if (freeMemory > 3000000) {
        svgaFlag = 1;
        printf("SVGA enabled!\n");
    } else {
        printf("Not enough memory for SVGA\n");
        gamePIXX = 320;
        gamePIXY = 200;
    }
    if (freeMemory > 8000000)
        bigMemory = 1;
    initModel();
    initPod();
    initMatrix();
    initObjects();
    initGraphics();
    init3d();
    initNetGame();
    initWeapons();
    initSound();
    initEnemy();
    initSFX();
    initMap();
    initMouse();
    initGround();
    if (argc > 1 && (!strcmp(argv[1], "-pause") || !strcmp(argv[1], "/pause"))) {
        printf("Press any key to continue...\n");
        getKey();
    }
    videoStarted = 1;
    initVideo();
    findNotebookStick();
    setPalette();
    startTimer();
    initStars();
    freeSfx();
    initTunnel();
    initNav();
    initShip();
    initPowerUp();
    initSaveGame();
    loadCockpit();
    showIntro();
    showTitle("title.raw", 0x480000);
    if (argc == 2)
        strcpy(missionFile, argv[1]);
    else
        sprintf(missionFile, "cyberdem.vox");
    runMenus();
    shutdownGame();
}

/* Ends the program */
void shutdownGame(void)
{
    int i;
    FILE *f;

    killMatrix();
    stopTimer();
    textMode();
    freeNotebookStick();
    freeFont();
    initObjects();
    freeStars();
    freeWeapons();
    freeTextures();
    killMod();
    freeSoundDriver();
    killSFX();
    freeEnemyModels();
    freeSfx();
    killMap();
    killMouse();
    killNetGame();
    killTunnel();
    killGround();
    freeNav();
    killPowerUp();
    initModel();
    killSaveGame();
    freeCockpit();
    writeVoxIni();
    f = openFile("startup", "tvreg.bin", "rb");
    if (!f)
        printf("Terminal Velocity (c) 1995 Terminal Reality Inc., All rights reserved.\n");
    else {
        fread((void *)0xb8000, 1, 3680, f);
        fclose(f);
        for (i = 0; i < 22; i++)
            printf("\n");
    }
    killPod();
}
