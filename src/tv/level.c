#include "game.h"
#include "double.h"
/* declared by address */
extern int levelKind, lightZ, lightY, lightX, shieldTime;
void loadEnemy();
void loadMod();
void loadNav();
void loadPalette();
void loadSky();
void loadGround();
void readLevel();
void loadPowerUp();
void readTextureAnim();
void readTunnel();
void loadTunnelList();
void resetControls();
void loadLevelMixTable();
void loadFogTable();
void loadLightTable();
void loadQuickColorMap();
void setAmbientLight();
void resetObject();
void initSFX();
void killSFX();
void moveShipToTunnelStart();
void processEarthQuake();
void loadLevelFiles();

#include "level.h"
LEVEL currentLevel;

void readLevel(char *name, LEVEL *l)
{
    int c;
    FILE *f;
    char s[80];

    f = openFile("levels", name, "rt");
    if (!f)
        error("Unable to read level");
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
        fscanf(f, "%s\n", l->story[0]);
        fscanf(f, "%s\n", l->story[1]);
        fscanf(f, "%s\n", l->story[2]);
        fscanf(f, "%s\n", l->story[3]);
        fscanf(f, "%s\n", l->story[4]);
    } else {
        sprintf(l->story[0], "null");
        sprintf(l->story[1], "null");
        sprintf(l->story[2], "null");
        sprintf(l->story[3], "null");
        sprintf(l->story[4], "null");
    }
    fclose(f);
}

void loadLevel(char *name)
{
    readLevel(name, &currentLevel);
    resetControls();
    resetObject();
    loadLevelFiles();
}

/* Loads what the level names */
void loadLevelFiles(void)
{
    killSFX();
    initSFX();
    lightX = currentLevel.lightVector.x;
    lightY = currentLevel.lightVector.y;
    lightZ = currentLevel.lightVector.z;
    levelKind = currentLevel.kind;
    loadPalette(currentLevel.files[2]);
    loadQuickColorMap(currentLevel.files[2]);
    if (levelKind == 1) {
        readTunnel(currentLevel.files[0], currentLevel.files[3], 0);
        moveShipToTunnelStart();
    }
    if (levelKind == 4) {
        loadSky(currentLevel.files[4], currentLevel.files[5]);
        loadGround(currentLevel.files[0], currentLevel.files[1], currentLevel.files[3]);
        setPalette();
        processEarthQuake(currentLevel.files[11]);
    }
    setPalette();
    loadLevelMixTable(currentLevel.files[2]);
    loadEnemy(currentLevel.files[6]);
    loadMod(currentLevel.files[8]);
    loadPowerUp(currentLevel.files[12]);
    setAmbientLight(currentLevel.ambientLight);
    readTextureAnim(currentLevel.files[13]);
    if (levelKind != 1) {
        loadNav(currentLevel.files[7]);
        loadTunnelList(currentLevel.files[14]);
    }
    loadFogTable(currentLevel.files[9]);
    loadLightTable(currentLevel.files[10]);
    shieldTime = 65536;
}

void writeLevel(char *name, LEVEL *l)
{
    FILE *f;

    f = openFile("levels", name, "wt");
    if (!f)
        error("Unable to write level");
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
    fprintf(f, "%s\n", l->story[0]);
    fprintf(f, "%s\n", l->story[1]);
    fprintf(f, "%s\n", l->story[2]);
    fprintf(f, "%s\n", l->story[3]);
    fprintf(f, "%s\n", l->story[4]);
    fclose(f);
}

void saveLevel(char *name)
{
    writeLevel(name, &currentLevel);
}
