#include "game.h"

/* declared by address */
extern int inTunnel, lightZ, lightY, lightX, shieldTime, loadingSteps;
void loadEnemies();
void loadMod();
void loadNav();
void loadPalette();
void loadSky();
void readGround(char *heights, char *squares, char *name);
void readPowerUps();
void readTextureAnim();
void readTunnel();
void readTunnelList();
void resetControls();
void loadLevelMixTable();
void loadFogTable();
void loadLightTable();
void loadColorMap();
void setAmbientLight();
void resetObjects();
void resetSounds();
void freeSounds();
void moveShipToTunnelStart();
void readQuakes();
void resetLargeTextures();
void drawBar();
void showLoadingLevel();
void finishLoadingBar();
void endBusy();
void loadLevelFiles();

typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;
extern LEVEL currentLevel;

void initLevels(void)
{
}

void readLevel();

void readLevel(char *name, LEVEL *l)
{
    int c;
    FILE *f;
    char s[80];

    f = openFile("levels", name, "rt");
    if (!f)
        fatalError("Unable to read level");
    fscanf(f, "%d\n", &l->kind);
    fscanf(f, "%s\n", l->briefingFile);
    fscanf(f, "%s\n", l->files[0]);
    fscanf(f, "%s\n", l->files[1]);
    fscanf(f, "%s\n", l->files[2]);
    fscanf(f, "%s\n", l->files[3]);
    fscanf(f, "%s\n", l->files[11]);
    fscanf(f, "%s\n", l->files[12]);
    fscanf(f, "%s\n", l->files[13]);
    fscanf(f, "%s\n", l->files[14]);
    fscanf(f, "%s\n", l->files[4]);
    fscanf(f, "%s\n", l->files[5]);
    fscanf(f, "%s\n", l->files[6]);
    fscanf(f, "%s\n", l->files[7]);
    fscanf(f, "%s\n", l->files[8]);
    fscanf(f, "%s\n", l->files[9]);
    fscanf(f, "%s\n", l->files[10]);
    fscanf(f, "%d,%d,%d\n", &l->lightVector.x, &l->lightVector.y, &l->lightVector.z);
    fscanf(f, "%d\n", &l->ambientLight);
    fscanf(f, "%d,%d,%d\n", &l->bossLightVector.x, &l->bossLightVector.y, &l->bossLightVector.z);
    fscanf(f, "%d\n", &l->bossAmbientLight);
    fscanf(f, "%d\n", &l->fogColor);
    c = getc(f);
    ungetc(c, f);
    if (c == ';') {
        fgets(s, 79, f);
        fscanf(f, "%s\n", l->missionFilm);
        fscanf(f, "%s\n", l->endFilm);
        fscanf(f, "%s\n", l->storyFilm);
        fscanf(f, "%s\n", l->storyText);
        fscanf(f, "%s\n", l->endStoryText);
    } else {
        sprintf(l->missionFilm, "null");
        sprintf(l->endFilm, "null");
        sprintf(l->storyFilm, "null");
        sprintf(l->storyText, "null");
        sprintf(l->endStoryText, "null");
    }
    fclose(f);
}

void beginBusy();

void loadLevel(char *name)
{
    beginBusy();
    readLevel(name, &currentLevel);
    resetControls();
    resetObjects();
    loadLevelFiles();
    endBusy();
}

/* The bar on the picture shown while a level is loaded */
void startLoadingBar(void)
{
    loadingSteps = 0;
}

void showLoadingBar(void)
{
    int length, music, y;

    loadingSteps++;
    music = musicFlag;
    musicFlag = 0;
    showLoadingLevel();
    length = (loadingSteps << 8) / 14;
    for (y = 170; y < 180; y++)
        drawBar(32, y, length, 0x670000, length * 24 / 256 + 103 << 16);
    flipFrame();
    musicFlag = music;
}

void finishLoadingBar(void)
{
}

/* Loads what the level names */
void loadLevelFiles(void)
{
    freeSounds();
    resetSounds();
    resetLargeTextures();
    lightX = currentLevel.lightVector.x;
    lightY = currentLevel.lightVector.y;
    lightZ = currentLevel.lightVector.z;
    inTunnel = currentLevel.kind;
    startLoadingBar();
    loadPalette(currentLevel.files[2]);
    showLoadingBar();
    loadColorMap(currentLevel.files[2]);
    if (inTunnel == 1) {
        showLoadingBar();
        readTunnel(currentLevel.files[0], currentLevel.files[3], 0);
        showLoadingBar();
        moveShipToTunnelStart();
    }
    if (inTunnel == 4) {
        showLoadingBar();
        loadSky(currentLevel.files[4], currentLevel.files[5]);
        showLoadingBar();
        readGround(currentLevel.files[0], currentLevel.files[1], currentLevel.files[3]);
        showLoadingBar();
        setPalette();
        showLoadingBar();
        readQuakes(currentLevel.files[11]);
    }
    setPalette();
    showLoadingBar();
    loadLevelMixTable(currentLevel.files[2]);
    beginBusy();
    showLoadingBar();
    loadEnemies(currentLevel.files[6]);
    beginBusy();
    showLoadingBar();
    loadMod(currentLevel.files[8]);
    showLoadingBar();
    readPowerUps(currentLevel.files[12]);
    setAmbientLight(currentLevel.ambientLight);
    showLoadingBar();
    readTextureAnim(currentLevel.files[13]);
    if (inTunnel != 1) {
        showLoadingBar();
        loadNav(currentLevel.files[7]);
        showLoadingBar();
        readTunnelList(currentLevel.files[14]);
    }
    showLoadingBar();
    loadFogTable(currentLevel.files[9]);
    showLoadingBar();
    loadLightTable(currentLevel.files[10]);
    shieldTime = 65536;
    finishLoadingBar();
}

void writeLevel(char *name, LEVEL *l)
{
    FILE *f;

    f = openFile("levels", name, "wt");
    if (!f)
        fatalError("Unable to write level");
    fprintf(f, "%d\n", l->kind);
    fprintf(f, "%s\n", l->briefingFile);
    fprintf(f, "%s\n", l->files[0]);
    fprintf(f, "%s\n", l->files[1]);
    fprintf(f, "%s\n", l->files[2]);
    fprintf(f, "%s\n", l->files[3]);
    fprintf(f, "%s\n", l->files[11]);
    fprintf(f, "%s\n", l->files[12]);
    fprintf(f, "%s\n", l->files[13]);
    fprintf(f, "%s\n", l->files[14]);
    fprintf(f, "%s\n", l->files[4]);
    fprintf(f, "%s\n", l->files[5]);
    fprintf(f, "%s\n", l->files[6]);
    fprintf(f, "%s\n", l->files[7]);
    fprintf(f, "%s\n", l->files[8]);
    fprintf(f, "%s\n", l->files[9]);
    fprintf(f, "%s\n", l->files[10]);
    fprintf(f, "%d,%d,%d\n", l->lightVector.x, l->lightVector.y, l->lightVector.z);
    fprintf(f, "%d\n", l->ambientLight);
    fprintf(f, "%d,%d,%d\n", l->bossLightVector.x, l->bossLightVector.y, l->bossLightVector.z);
    fprintf(f, "%d\n", l->bossAmbientLight);
    fprintf(f, "%d\n", l->fogColor);
    fprintf(f, ";New story stuff\n");
    fprintf(f, "%s\n", l->missionFilm);
    fprintf(f, "%s\n", l->endFilm);
    fprintf(f, "%s\n", l->storyFilm);
    fprintf(f, "%s\n", l->storyText);
    fprintf(f, "%s\n", l->endStoryText);
    fclose(f);
}

void saveLevel(char *name)
{
    writeLevel(name, &currentLevel);
}
