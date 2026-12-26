#include "game.h"

static int loadingSteps = 0;
void readQuakes();

LEVEL currentLevel;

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
    c = getc(f);
    ungetc(c, f);
    if (c == '!') {
        fgets(s, 79, f);
        fscanf(f, "%d\n", &l->skyHeight);
        fscanf(f, "%s\n", l->courseFile);
        fscanf(f, "%s\n", l->groundLightFile);
        fscanf(f, "%d\n", &l->unknown3C4);
    } else {
        l->skyHeight = 255;
        l->courseFile[0] = 0;
        l->groundLightFile[0] = 0;
        l->unknown3C4 = l->fogColor;
    }
    c = getc(f);
    ungetc(c, f);
    if (c == '@') {
        fgets(s, 79, f);
        fscanf(f, "%d\n", &l->cdTrack);
    } else
        l->cdTrack = 0;
    c = getc(f);
    ungetc(c, f);
    if (c == '=') {
        fgets(s, 79, f);
        fscanf(f, "%s\n", l->startScene);
        fscanf(f, "%s\n", l->deathScene);
    } else {
        sprintf(l->startScene, "null");
        sprintf(l->deathScene, "null");
    }
    c = getc(f);
    ungetc(c, f);
    if (c == '-') {                         /* the weather as it was written at first */
        fgets(s, 79, f);
        fscanf(f, "%d\n", &l->weather);
        fscanf(f, "%d\n", &l->cloudSpeedX);
        fscanf(f, "%d\n", &l->cloudSpeedZ);
        l->lightningLast = 0xf0000;
        l->lightningLeast = 0x1e0000;
    } else if (c == '{') {
        fgets(s, 79, f);
        fscanf(f, "%d\n", &l->weather);
        fscanf(f, "%d,%d\n", &l->cloudSpeedX, &l->cloudSpeedZ);
        fscanf(f, "%d,%d\n", &l->lightningLast, &l->lightningLeast);
    } else {
        l->weather = 0;
        l->cloudSpeedX = 0;
        l->cloudSpeedZ = 0;
        l->lightningLast = 0xf0000;
        l->lightningLeast = 0x1e0000;
    }
    fclose(f);
}

void loadLevel(char *name)
{
    beginBusy();
    readLevel(name, &currentLevel);
    resetControls();
    resetObjects();
    startLightning(currentLevel.lightningLeast, currentLevel.lightningLast);
    loadLevelFiles();
    endBusy();
    markCaverns();
    resetEnemyGroups();
}

/* The bar on the picture shown while a level is loaded */
void startLoadingBar(void)
{
    loadingSteps = 0;
}

void showLoadingBar(void)
{
    int length, music, i, width, height, x, y, color, first;

    width = screenWidth * 570 / 640;
    height = screenHeight * 28 / 480;
    x = screenWidth * 34 / 640;
    y = screenHeight * 416 / 480;
    music = musicFlag;
    musicFlag = 0;
    loadingSteps++;
    loadDataPicture();
    length = loadingSteps * width / 14;
    first = 39;
    color = length * 24 / width + first;
    for (i = 0; i < height; i++)
        drawBar(x, y + i, length, first << 16, color << 16);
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
    resetSfx();
    setLightVector(currentLevel.lightVector.x, currentLevel.lightVector.y, currentLevel.lightVector.z);
    setAmbientLight(currentLevel.ambientLight);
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
        loadSky(currentLevel.files[4], currentLevel.files[5], currentLevel.skyHeight);
        showLoadingBar();
        if (!strlen(currentLevel.groundLightFile))
            readGroundLight(currentLevel.files[13]);
        else
            readGroundLight(currentLevel.groundLightFile);
        readGround(currentLevel.files[0], currentLevel.files[1], currentLevel.files[3]);
        showLoadingBar();
        setPalette();
        showLoadingBar();
        readQuakes(currentLevel.files[11]);
        placeGroundLights();
    }
    setPalette();
    showLoadingBar();
    makeMixTable(currentLevel.files[2]);
    beginBusy();
    showLoadingBar();
    loadEnemies(currentLevel.files[6]);
    readCourse(currentLevel.courseFile);
    beginBusy();
    showLoadingBar();
    if (!redbookFlag || !playCdTrack(currentLevel.cdTrack))
        loadMod(currentLevel.files[8]);
    showLoadingBar();
    readPowerUps(currentLevel.files[12]);
    showLoadingBar();
    readTextureAnim(currentLevel.files[13]);
    if (inTunnel != 1) {
        showLoadingBar();
        loadNav(currentLevel.files[7]);
        showLoadingBar();
        forgetTunnels(currentLevel.files[14]);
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
    fprintf(f, "!New ground additions\n");
    fprintf(f, "%d\n", l->skyHeight);
    fprintf(f, "%s\n", l->courseFile);
    fprintf(f, "%s\n", l->groundLightFile);
    fprintf(f, "%d\n", l->unknown3C4);
    fprintf(f, "@Redbook Audio Track\n");
    fprintf(f, "%d\n", l->cdTrack);
    fprintf(f, "=New Cinematic Info\n");
    fprintf(f, "%s\n", l->startScene);
    fprintf(f, "%s\n", l->deathScene);
    fprintf(f, "{ Weather (none=0,snow=1,2=rain,4=lightning,6=rain+lightning)\n");
    fprintf(f, "%d\n", l->weather);
    fprintf(f, "%d,%d\n", l->cloudSpeedX, l->cloudSpeedZ);
    fprintf(f, "%d,%d\n", l->lightningLast, l->lightningLeast);
    fclose(f);
}

void saveLevel(char *name)
{
    writeLevel(name, &currentLevel);
}
