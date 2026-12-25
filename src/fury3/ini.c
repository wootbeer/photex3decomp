#include <windows.h>
#include <stdio.h>

/* declared by address */
extern int musicFlag, soundFlag, mixSpeed, skyTextureFlag, joystickActive, xcenter, ycenter, throttleMin,
    throttleMax, perspectiveFlag, airShadowFlag, gamePIXX, gamePIXY, gameX1, gameY1, gameX2, gameY2,
    localBusVideo, aspectRatio, flipVideo, textureResolution, difficulty, briefingFlag, cinemaFlag,
    showDemoFlag, xStickMin, yStickMin, xStickMax, yStickMax, notebookStickFlag, stereoFlag, musicVolume,
    soundVolume, weaponKey, fireKey, leftKey, rightKey, upKey, downKey, throttleUpKey, throttleDownKey, buttonFire,
    buttonWeapon, buttonThrottleUp, buttonThrottleDown, boomZoom, autoLevel, rollLeftKey, rollRightKey,
    partsFlag, showQuickHelpFlag, showColorWarningFlag;
extern char cdRomPath[], startupPodName[], gamePodName[];

char *gameSection = "Game", *soundSection = "Sound", *graphicsSection = "Graphics", *controlSection = "Control",
     *helpSection = "Help", *iniFile = ".\\system\\fury3.ini", *cdRomSection = "CD-ROM";

void readIniInt(char *section, char *key, int *value)
{
    *value = GetPrivateProfileInt(section, key, *value, iniFile);
}

void readIni(void)
{
    readIniInt(soundSection, "musicFlag", &musicFlag);
    readIniInt(soundSection, "soundFlag", &soundFlag);
    readIniInt(soundSection, "mixSpeed", &mixSpeed);
    readIniInt(graphicsSection, "skyTextureFlag", &skyTextureFlag);
    readIniInt(controlSection, "joystickActive", &joystickActive);
    readIniInt(controlSection, "xcenter", &xcenter);
    readIniInt(controlSection, "ycenter", &ycenter);
    readIniInt(controlSection, "throttleMin", &throttleMin);
    readIniInt(controlSection, "throttleMax", &throttleMax);
    readIniInt(graphicsSection, "perspectiveFlag", &perspectiveFlag);
    readIniInt(graphicsSection, "airShadowFlag", &airShadowFlag);
    readIniInt(graphicsSection, "gamePIXX", &gamePIXX);
    readIniInt(graphicsSection, "gamePIXY", &gamePIXY);
    readIniInt(graphicsSection, "gameX1", &gameX1);
    readIniInt(graphicsSection, "gameY1", &gameY1);
    readIniInt(graphicsSection, "gameX2", &gameX2);
    readIniInt(graphicsSection, "gameY2", &gameY2);
    readIniInt(graphicsSection, "localBusVideo", &localBusVideo);
    readIniInt(graphicsSection, "aspectRatio", &aspectRatio);
    readIniInt(graphicsSection, "flipVideo", &flipVideo);
    readIniInt(graphicsSection, "textureResolution", &textureResolution);
    readIniInt(gameSection, "difficulty", &difficulty);
    readIniInt(gameSection, "briefingFlag", &briefingFlag);
    readIniInt(gameSection, "cinemaFlag", &cinemaFlag);
    readIniInt(gameSection, "showDemoFlag", &showDemoFlag);
    readIniInt(controlSection, "xStickMin", &xStickMin);
    readIniInt(controlSection, "yStickMin", &yStickMin);
    readIniInt(controlSection, "xStickMax", &xStickMax);
    readIniInt(controlSection, "yStickMax", &yStickMax);
    readIniInt(controlSection, "notebookStickFlag", &notebookStickFlag);
    readIniInt(soundSection, "stereoFlag", &stereoFlag);
    readIniInt(soundSection, "musicVolume", &musicVolume);
    readIniInt(soundSection, "soundVolume", &soundVolume);
    readIniInt(controlSection, "weaponKey", &weaponKey);
    readIniInt(controlSection, "fireKey", &fireKey);
    readIniInt(controlSection, "leftKey", &leftKey);
    readIniInt(controlSection, "rightKey", &rightKey);
    readIniInt(controlSection, "upKey", &upKey);
    readIniInt(controlSection, "downKey", &downKey);
    readIniInt(controlSection, "throttleUpKey", &throttleUpKey);
    readIniInt(controlSection, "throttleDownKey", &throttleDownKey);
    readIniInt(controlSection, "buttonFire", &buttonFire);
    readIniInt(controlSection, "buttonWeapon", &buttonWeapon);
    readIniInt(controlSection, "buttonThrottleUp", &buttonThrottleUp);
    readIniInt(controlSection, "buttonThrottleDown", &buttonThrottleDown);
    readIniInt(gameSection, "boomZoom", &boomZoom);
    readIniInt(controlSection, "autoLevel", &autoLevel);
    readIniInt(controlSection, "rollLeftKey", &rollLeftKey);
    readIniInt(controlSection, "rollRightKey", &rollRightKey);
    readIniInt(gameSection, "partsFlag", &partsFlag);
    readIniInt(helpSection, "showQuickHelpFlag", &showQuickHelpFlag);
    readIniInt(helpSection, "showColorWarningFlag", &showColorWarningFlag);
    GetPrivateProfileString(cdRomSection, "CDROMPath", "", cdRomPath, 255, iniFile);
    GetPrivateProfileString(cdRomSection, "startupPodName", "", startupPodName, 80, iniFile);
    GetPrivateProfileString(cdRomSection, "gamePodName", "", gamePodName, 80, iniFile);
}

void writeIniInt(char *section, char *key, int *value)
{
    char s[256];

    sprintf(s, "%d", *value);
    WritePrivateProfileString(section, key, s, iniFile);
}

void writeIni(void)
{
    writeIniInt(soundSection, "musicFlag", &musicFlag);
    writeIniInt(soundSection, "soundFlag", &soundFlag);
    writeIniInt(soundSection, "mixSpeed", &mixSpeed);
    writeIniInt(graphicsSection, "skyTextureFlag", &skyTextureFlag);
    writeIniInt(controlSection, "joystickActive", &joystickActive);
    writeIniInt(controlSection, "xcenter", &xcenter);
    writeIniInt(controlSection, "ycenter", &ycenter);
    writeIniInt(controlSection, "throttleMin", &throttleMin);
    writeIniInt(controlSection, "throttleMax", &throttleMax);
    writeIniInt(graphicsSection, "perspectiveFlag", &perspectiveFlag);
    writeIniInt(graphicsSection, "airShadowFlag", &airShadowFlag);
    writeIniInt(graphicsSection, "gamePIXX", &gamePIXX);
    writeIniInt(graphicsSection, "gamePIXY", &gamePIXY);
    writeIniInt(graphicsSection, "gameX1", &gameX1);
    writeIniInt(graphicsSection, "gameY1", &gameY1);
    writeIniInt(graphicsSection, "gameX2", &gameX2);
    writeIniInt(graphicsSection, "gameY2", &gameY2);
    writeIniInt(graphicsSection, "localBusVideo", &localBusVideo);
    writeIniInt(graphicsSection, "aspectRatio", &aspectRatio);
    writeIniInt(graphicsSection, "flipVideo", &flipVideo);
    writeIniInt(graphicsSection, "textureResolution", &textureResolution);
    writeIniInt(gameSection, "difficulty", &difficulty);
    writeIniInt(gameSection, "briefingFlag", &briefingFlag);
    writeIniInt(gameSection, "cinemaFlag", &cinemaFlag);
    writeIniInt(gameSection, "showDemoFlag", &showDemoFlag);
    writeIniInt(controlSection, "xStickMin", &xStickMin);
    writeIniInt(controlSection, "yStickMin", &yStickMin);
    writeIniInt(controlSection, "xStickMax", &xStickMax);
    writeIniInt(controlSection, "yStickMax", &yStickMax);
    writeIniInt(controlSection, "notebookStickFlag", &notebookStickFlag);
    writeIniInt(soundSection, "stereoFlag", &stereoFlag);
    writeIniInt(soundSection, "musicVolume", &musicVolume);
    writeIniInt(soundSection, "soundVolume", &soundVolume);
    writeIniInt(controlSection, "weaponKey", &weaponKey);
    writeIniInt(controlSection, "fireKey", &fireKey);
    writeIniInt(controlSection, "leftKey", &leftKey);
    writeIniInt(controlSection, "rightKey", &rightKey);
    writeIniInt(controlSection, "upKey", &upKey);
    writeIniInt(controlSection, "downKey", &downKey);
    writeIniInt(controlSection, "throttleUpKey", &throttleUpKey);
    writeIniInt(controlSection, "throttleDownKey", &throttleDownKey);
    writeIniInt(controlSection, "buttonFire", &buttonFire);
    writeIniInt(controlSection, "buttonWeapon", &buttonWeapon);
    writeIniInt(controlSection, "buttonThrottleUp", &buttonThrottleUp);
    writeIniInt(controlSection, "buttonThrottleDown", &buttonThrottleDown);
    writeIniInt(gameSection, "boomZoom", &boomZoom);
    writeIniInt(controlSection, "autoLevel", &autoLevel);
    writeIniInt(controlSection, "rollLeftKey", &rollLeftKey);
    writeIniInt(controlSection, "rollRightKey", &rollRightKey);
    writeIniInt(gameSection, "partsFlag", &partsFlag);
    writeIniInt(helpSection, "showQuickHelpFlag", &showQuickHelpFlag);
    writeIniInt(helpSection, "showColorWarningFlag", &showColorWarningFlag);
    WritePrivateProfileString(cdRomSection, "CDROMPath", cdRomPath, iniFile);
    WritePrivateProfileString(cdRomSection, "startupPodName", startupPodName, iniFile);
    WritePrivateProfileString(cdRomSection, "gamePodName", gamePodName, iniFile);
}
