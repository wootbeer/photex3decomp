#include "game.h"

extern int airShadowFlag, aspectRatio, autoLevel, briefingFlag, buttonFire, buttonThrottleDown, buttonThrottleUp, buttonWeapon, downKey,
    fireKey, flipVideo, gameX1, gameX2, gameY1, gameY2, joystickActive, leftKey, localBusVideo,
    mouseFlip, mouseLeftButton, mouseMotion, mouseRightButton, musicVolume, notebookStickFlag, partsFlag, perspectiveFlag, rightKey,
    rollLeftKey, rollRightKey, showDemoFlag, soundVolume, textureResolution, throtDown, throtUp, throttleMax, throttleMin,
    upKey, weaponKey, xStickMax, xStickMin, xcenter, yStickMax, yStickMin, ycenter;
extern char D_691e4[];

void writeVoxIni(void);

/* The settings */
void readVoxIni(void)
{
    char s[80];
    FILE *f;

    f = fopen("cdrom.ini", "rt");
    if (f) {
        fscanf(f, "%s\n", D_691e4);
        fclose(f);
    }
    f = fopen("vox.ini", "rt");
    if (!f) {
        writeVoxIni();
        return;
    }
    fgets(s, 80, f);
    fscanf(f, "%d\n", &musicFlag);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &soundFlag);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &mixSpeed);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &skyTextureFlag);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d,%d\n", &joystickActive, &xcenter, &ycenter, &throttleMin, &throttleMax);
    fgets(s, 80, f);
    fscanf(f, "%d,%d\n", &perspectiveFlag, &airShadowFlag);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d,%d,%d\n", &gamePIXX, &gamePIXY, &gameX1, &gameY1, &gameX2, &gameY2);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &localBusVideo);
    fgets(s, 80, f);
    fscanf(f, "%d,%d\n", &aspectRatio, &flipVideo);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &textureResolution);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d\n", &difficulty, &briefingFlag, &cinemaFlag, &showDemoFlag);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d\n", &xStickMin, &yStickMin, &xStickMax, &yStickMax);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &notebookStickFlag);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d\n", &stereoFlag, &musicVolume, &soundVolume);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", &weaponKey, &fireKey, &leftKey, &rightKey, &upKey, &downKey, &throtUp, &throtDown);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d\n", &buttonFire, &buttonWeapon, &buttonThrottleUp, &buttonThrottleDown);
    fgets(s, 80, f);
    fscanf(f, "%d\n", &boomZoom);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d,%d,%d\n", &autoLevel, &mouseControl, &rollLeftKey, &rollRightKey, &partsFlag, &mouseFlip);
    fgets(s, 80, f);
    fscanf(f, "%d,%d,%d,%d,%d\n", &mouseSenseX, &mouseSenseY, &mouseMotion, &mouseLeftButton, &mouseRightButton);
    fclose(f);
}

void writeVoxIni(void)
{
    FILE *f;

    f = fopen("vox.ini", "wt");
    if (!f)
        fatalError("Unable to open vox.ini");
    fprintf(f, "musicFlag\n");
    fprintf(f, "%d\n", musicFlag);
    fprintf(f, "soundFlag\n");
    fprintf(f, "%d\n", soundFlag);
    fprintf(f, "mixSpeed\n");
    fprintf(f, "%d\n", mixSpeed);
    fprintf(f, "skyTextureFlag\n");
    fprintf(f, "%d\n", skyTextureFlag);
    fprintf(f, "joystickActive,xcenter,ycenter,throttleMin,throttleMax\n");
    fprintf(f, "%d,%d,%d,%d,%d\n", joystickActive, xcenter, ycenter, throttleMin, throttleMax);
    fprintf(f, "perspectiveFlag,airShadowFlag\n");
    fprintf(f, "%d,%d\n", perspectiveFlag, airShadowFlag);
    fprintf(f, "gamePIXX,gamePIXY,gameX1,gameY1,gameX2,gameY2\n");
    fprintf(f, "%d,%d,%d,%d,%d,%d\n", gamePIXX, gamePIXY, gameX1, gameY1, gameX2, gameY2);
    fprintf(f, "localBusVideo\n");
    fprintf(f, "%d\n", localBusVideo);
    fprintf(f, "aspectRatio,flipVideo\n");
    fprintf(f, "%d,%d\n", aspectRatio, flipVideo);
    fprintf(f, "textureResolution\n");
    fprintf(f, "%d\n", textureResolution);
    fprintf(f, "difficulty,briefingFlag,cinemaFlag,showDemoFlag\n");
    fprintf(f, "%d,%d,%d,%d\n", difficulty, briefingFlag, cinemaFlag, showDemoFlag);
    fprintf(f, "xStickMin,yStickMin,xStickMax,yStickMax\n");
    fprintf(f, "%d,%d,%d,%d\n", xStickMin, yStickMin, xStickMax, yStickMax);
    fprintf(f, "notebookStickFlag\n");
    fprintf(f, "%d\n", notebookStickFlag);
    fprintf(f, "stereoFlag,musicVolume,soundVolume\n");
    fprintf(f, "%d,%d,%d\n", stereoFlag, musicVolume, soundVolume);
    fprintf(f, "weaponKey,fireKey,leftKey,rightKey,upKey,downKey,throtUp,throtDown\n");
    fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", weaponKey, fireKey, leftKey, rightKey, upKey, downKey, throtUp, throtDown);
    fprintf(f, "buttonFire,buttonWeapon,buttonThrottleUp,buttonThrottleDown\n");
    fprintf(f, "%d,%d,%d,%d\n", buttonFire, buttonWeapon, buttonThrottleUp, buttonThrottleDown);
    fprintf(f, "boomZoom\n");
    fprintf(f, "%d\n", boomZoom);
    fprintf(f, "autoLevel,mouseControl,rollLeftKey,rollRightKey,partsFlag,mouseFlip\n");
    fprintf(f, "%d,%d,%d,%d,%d,%d\n", autoLevel, mouseControl, rollLeftKey, rollRightKey, partsFlag, mouseFlip);
    fprintf(f, "mouseSenseX,mouseSenseY,mouseMotion,mouseLeftButton,mouseRightButton\n");
    fprintf(f, "%d,%d,%d,%d,%d\n", mouseSenseX, mouseSenseY, mouseMotion, mouseLeftButton, mouseRightButton);
    fclose(f);
}
