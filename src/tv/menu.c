#include "game.h"

/* In assembler too, and it changes ebx as those in matrix.h do. sound.c did not know that: its songMenu keeps nothing else in ebx
   and only comes out right without this line */
#pragma aux (clobbers) initKeyBuffer;
int unusedMenu[11];
/* declared by address */
extern VOICE voices[12];
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int mouseFound, attractMode, quitFlag, netFlag, gameRunning, musicStarted, svgaFlag, bigMemory, modVoices,
    demoRecording, demoPlaying, playerNumber, maxMonoSpeed, maxStereoSpeed, songLength, instrumentsUsed;
void initTexture();
int menuChoice;
char *menuTitle;
void benchmark();
void drawText();
void getString();
void killTexture();
int playLevel();
void loadDemo();
void loadMod();
void loadSky();
void screenShot();
void showScores();
void showPicture();
void soundDebugMenu();
void testSamples();
int getTime();
int waitIdle();
void drawBigText();
int bigTextWidth();
void setWindowSize();
void drawBrightText();
void drawClearText();
void startMusic();
void stopMusic();
void setMixSpeed();
char *menuBackground;
int menuItemCount;
void restartSound();
void playSFX();
void setMouseSense();
void emptyTool();
void showCredits();
void drawScope();
void initLevels();
void endOfLines();
void filmMenu();
int textWidth();
void waitNoKey();
void writeVoxIni();
void loadMenuBackground();
void watchSoundWave();

extern char keys[128];
extern char *frameBuffer;

extern unsigned char mixedColors[];

extern struct { char name[20]; int length, finetune, volume, loop, loopLength; } instruments[];
extern void *modSamples[];
char *loadMenuPicture(void);

typedef void (*FUNCTION)(void);
extern char demoLevel[], modName[];
int menuPage;
#include "level.h"
extern LEVEL currentLevel;
void showInstructions(void), showScoresAndCredits(void), showOrderInfo(void), joystickCalibrate(void), customizeKeyboard(void);
void customizeButtons(void), joinNetGame(void), playDogfight(void), playTeamDogfight(void), newGame(void), restoreGame(void);
void resumeGame(void);

int menuIdleLimit = 0x1e0000;
char *keyActionNames[10] = {
    "UP", "DOWN", "LEFT", "RIGHT", "FIRE", "AFTERBURNER", "THROTTLE UP", "THROTTLE DOWN", "ROLL LEFT", "ROLL RIGHT"
};
char *menuItems[15];
int *keyActions[10] = {
    &upKey, &downKey, &leftKey, &rightKey, &fireKey, &weaponKey, &throttleUpKey, &throttleDownKey, &rollLeftKey, &rollRightKey
};
char *keyNames[86] = {
    "hose", "ESC", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "BACKSPACE", "TAB", "Q", "W", "E", "R", "T",
    "Y", "U", "I", "O", "P", "[", "]", "ENTER", "LCTRL", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "`",
    "LSHIFT", "hose", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "RSHIFT", "*", "LALT", "SPACE", "CAPSLOCK", "F1",
    "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "NUMLOCK", "SCROLLLOCK", "HOME", "UP", "PGUP", "-", "LEFT",
    "CENTER", "RIGHT", "+", "END", "DOWN", "PGDN", "INSERT", "DEL", "F11", "F12"
};
char *mouseActionNames[6] = { "Fire", "Burn", "Throt Up", "Throt Dn", "Roll L", "Roll R" };
int demoNumber = 0;

int waitScanCode(void)
{
    int i, key = -1;

    waitNoKey();
    do {
        for (i = 0; i < 128; i++)
            if (keys[i]) {
                key = i;
                break;
            }
        waitIdle();
    } while (key == -1);
    return key;
}

void customizeKeyboard(void)
{
    int chosen, x, y, key, x2, i;
    char s[80], *picture, *title = "Select key to modify";        /* never shown */

    chosen = 0;
    picture = loadMenuPicture();
    waitNoKey();
    for (;;) {
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        x = screenWidth / 8 - 8;
        x2 = screenWidth / 8 + 40;
        sprintf(s, "Use UP and DOWN to select.  ENTER to change");
        drawText(s, x, 28);
        y = 44;
        for (i = 0; i < 10; i++) {
            sprintf(s, "%s : %s", keyActionNames[i], keyNames[*keyActions[i]]);
            if (i == chosen)
                drawBrightText(s, x2, y);
            else
                drawText(s, x2, y);
            y += 8;
        }
        flipFrame();
        key = keyPressed();
        if (key)
            key = toupper(getKey() & 255);
        if (keys[80]) {
            keys[80] = 0;
            if (++chosen >= 10)
                chosen = 0;
        }
        if (keys[72]) {
            keys[72] = 0;
            if (--chosen < 0)
                chosen = 9;
        }
        if (key == 27)
            break;
        if (key == 13) {
            sprintf(s, "Press %s key, or ESC to cancel", keyActionNames[chosen]);
            drawText(s, x, y + 8);
            flipFrame();
            waitNoKey();
            key = waitScanCode();
            if (key != 1)
                *keyActions[chosen] = key;
            waitNoKey();
        }
    }
    waitNoKey();
    if (picture)
        free(picture);
    writeVoxIni();
}

/* A box with a frame, which makes darker or lighter what is under it */
void drawShadedBox(int x, int y, int width, int height, int light, int color)
{
    unsigned char *pixel;
    int i, j, shade;

    for (j = 0; j <= height; j++) {
        pixel = rows[y + j] + x;
        for (i = 0; i <= width; i++) {
            *pixel = mixedColors[(light << 8) + *pixel];
            pixel++;
        }
    }
    if (menuTitle) {
        for (i = 0; i < 25; i++)
            memset(rows[y + i] + x, 100, width + 1);
        shade = lightTable[color];
        i = y + 25;
        pixel = rows[i] + x;
        memset(pixel, shade, width + 1);
    }
    shade = lightTable[color];
    memset(rows[y - 1] + x - 1, shade, width + 2);
    pixel = rows[y + height + 1];
    memset(pixel + x - 1, shade, width + 2);
    for (j = -1; j <= height + 1; j++) {
        pixel = rows[y + j];
        pixel[x - 1] = shade;
        pixel[x + width + 1] = shade;
    }
}

/* The items and the title of a menu in a box. The keys only move the choice. */
void drawMenu(void)
{
    int width, itemWidth, x, light, y;
    char s[80];
    int n, height, i, row, j;

    if (keyPressed())
        menuIdleLimit = 0x1e0000;
    if (menuIdleLimit != 0x1e0000)
        return;
    if (menuTitle)
        n = menuItemCount + 1;
    else
        n = menuItemCount;
    width = 0x80000000;
    for (i = 0; i < menuItemCount; i++) {
        itemWidth = bigTextWidth(menuItems[i]);
        if (itemWidth > width)
            width = itemWidth;
    }
    if (menuTitle) {
        itemWidth = bigTextWidth(menuTitle);
        if (itemWidth > width)
            width = itemWidth;
    }
    height = n * 23;
    x = (screenWidth - width) / 2;
    y = (screenHeight - height) / 2;
    drawShadedBox(x - 2, y - 6, width + 4, height + 6, 8, 16);
    row = y;
    if (menuTitle) {
        x = (screenWidth - bigTextWidth(menuTitle)) / 2;
        row = y - 4;
        drawBigText(menuTitle, x, row, 3);
        row += 27;
    }
    for (j = 0; j < menuItemCount; j++) {
        if (j == menuChoice)
            light = 3;
        else
            light = 4;
        x = (screenWidth - bigTextWidth(menuItems[j])) / 2;
        drawBigText(menuItems[j], x, row, light);
        row += 23;
    }
    if (keys[72]) {
        keys[72] = 0;
        menuChoice--;
        if (menuChoice < 0)
            menuChoice = menuItemCount - 1;
    }
    if (keys[80]) {
        keys[80] = 0;
        menuChoice++;
        if (menuChoice >= menuItemCount)
            menuChoice = 0;
    }
    sprintf(s, "Terminal Velocity (c) 1995 Terminal Reality, Inc.");
    drawClearText(s, (screenWidth - textWidth(s)) / 2, screenHeight - 10);
    if (keys[62]) {
        keys[62] = 0;
        screenShot();
    }
}

void showScoresAndCredits(void)
{
    showScores();
    showCredits();
}

/* Each page draws itself and returns what the player chose to do, if it isn't another page */
FUNCTION mainMenu(void)
{
    FUNCTION next;

    next = 0;
    menuTitle = "Main Menu";
    menuItemCount = 6;
    menuItems[0] = "Play Game";
    menuItems[1] = "Options";
    menuItems[2] = "Instructions";
    menuItems[3] = "Scores/Credits";
    menuItems[4] = "Ordering Info";
    menuItems[5] = "Quit";
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            menuPage = 7;
            if (gameRunning)
                menuChoice = 2;
            else
                menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 1:
            menuPage = 2;
            menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 2:
            next = showInstructions;
            menuPage = 1;
            menuChoice = 2;
            break;
        case 3:
            next = showScoresAndCredits;
            menuPage = 1;
            menuChoice = 3;
            loadMenuBackground("title.raw");
            break;
        case 4:
            next = showOrderInfo;
            menuPage = 1;
            menuChoice = 4;
            break;
        case 5:
            menuPage = 6;
            menuChoice = 0;
            break;
        }
    }
    if (keys[1]) {
        menuPage = 6;
        menuChoice = 0;
    }
    return next;
}

/* Options */
FUNCTION optionsMenu(void)
{
    char soundLine[40], graphicsLine[40], controlLine[40], briefingLine[40], cinemaLine[40], demoLine[40];
    FUNCTION next;

    next = 0;
    menuTitle = "Options Menu";
    sprintf(soundLine, "Sound Options");
    sprintf(graphicsLine, "Graphics Options");
    sprintf(controlLine, "Control Options");
    if (briefingFlag)
        sprintf(briefingLine, "Level Briefings: On");
    else
        sprintf(briefingLine, "Level Briefings: Off");
    if (cinemaFlag)
        sprintf(cinemaLine, "Cinemas: On");
    else
        sprintf(cinemaLine, "Cinemas: Off");
    if (showDemoFlag)
        sprintf(demoLine, "Demos: On");
    else
        sprintf(demoLine, "Demos: Off");
    menuItems[0] = soundLine;
    menuItems[1] = graphicsLine;
    menuItems[2] = controlLine;
    menuItems[3] = briefingLine;
    menuItems[4] = cinemaLine;
    menuItems[5] = demoLine;
    menuItemCount = 6;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            menuPage = 3;
            menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 1:
            menuPage = 4;
            menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 2:
            menuPage = 5;
            menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 3:
            briefingFlag = 1 - briefingFlag;
            break;
        case 4:
            cinemaFlag = 1 - cinemaFlag;
            break;
        case 5:
            showDemoFlag = 1 - showDemoFlag;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 1;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

/* Not a higher frequency than the sound card can do */
void limitMixSpeed(void)
{
    if (stereoFlag) {
        if (mixSpeed > maxStereoSpeed)
            mixSpeed = 8287;
    } else if (mixSpeed > maxMonoSpeed)
        mixSpeed = 8287;
}

/* Sound */
FUNCTION soundOptionsMenu(void)
{
    char soundLine[40], musicLine[40], mixSpeedLine[40], stereoLine[40], soundVolumeLine[40], musicVolumeLine[40];
    FUNCTION next;

    next = 0;
    menuTitle = "Sound Options";
    if (soundFlag)
        sprintf(soundLine, "Sound F/X: On");
    else
        sprintf(soundLine, "Sound F/X: Off");
    if (musicFlag)
        sprintf(musicLine, "Music : On");
    else
        sprintf(musicLine, "Music : Off");
    sprintf(mixSpeedLine, "Music Freq : %d", mixSpeed);
    switch ((unsigned)stereoFlag) {
    case 0:
        sprintf(stereoLine, "Playback : Mono");
        break;
    case 1:
        sprintf(stereoLine, "Playback : Stereo");
        break;
    case 2:
        sprintf(stereoLine, "Playback : Surround");
        break;
    }
    sprintf(soundVolumeLine, "Sound Volume : %d%%", fixMul(soundVolume, 100));
    sprintf(musicVolumeLine, "Music Volume : %d%%", fixMul(musicVolume, 100));
    menuItems[0] = soundLine;
    menuItems[1] = musicLine;
    menuItems[2] = mixSpeedLine;
    menuItems[3] = stereoLine;
    menuItems[4] = soundVolumeLine;
    menuItems[5] = musicVolumeLine;
    menuItemCount = 6;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            soundFlag = 1 - soundFlag;
            if (musicFlag || soundFlag)
                startMusic();
            break;
        case 1:
            musicFlag = 1 - musicFlag;
            if (!musicFlag && !soundFlag)
                stopMusic();
            else
                startMusic();
            break;
        case 2:
            switch ((unsigned)mixSpeed) {
            case 11025:
                mixSpeed = 16537;
                break;
            case 16537:
                mixSpeed = 22050;
                break;
            case 22050:
                mixSpeed = 44100;
                break;
            case 44100:
                mixSpeed = 8287;
                break;
            default:
                mixSpeed = 11025;
            }
            limitMixSpeed();
            stopMusic();
            setMixSpeed(mixSpeed);
            startMusic();
            break;
        case 3:
            stereoFlag++;
            if (stereoFlag > 2)
                stereoFlag = 0;
            stopMusic();
            limitMixSpeed();
            restartSound();
            startMusic();
            break;
        case 4:
            soundVolume += 0x4000;
            if (soundVolume > 0x10000)
                soundVolume = 0x4000;
            playSFX("laser.wav");
            break;
        case 5:
            musicVolume += 0x4000;
            if (musicVolume > 0x10000)
                musicVolume = 0x4000;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 2;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

void showNoSvgaMemory(void)
{
    clearFrame();
    drawText("There is not enough memory available for", 0, 0);
    drawText("SVGA resolution.  Please consult the", 0, 8);
    drawText("TVHELP.EXE file for more information.", 0, 16);
    drawText("Note:  You need at least 8MB of memory available", 0, 32);
    drawText("and a VESA 1.0 or greater driver for this mode.", 0, 40);
    drawText("Press any key to continue...", 0, 56);
    flipFrame();
    waitNoKey();
    getKey();
    waitNoKey();
}

void showNoTextureMemory(void)
{
    clearFrame();
    drawText("There is not enough memory available", 0, 0);
    drawText("for high resolution texture maps.", 0, 8);
    drawText("Please consult the TVHELP.EXE file", 0, 24);
    drawText("for more information.", 0, 32);
    drawText("NOTE:  You must have at least 12MB available", 0, 48);
    drawText("for high resolution texture maps.", 0, 56);
    drawText("Press any key to continue...", 0, 72);
    flipFrame();
    waitNoKey();
    getKey();
    waitNoKey();
}

/* Graphics */
FUNCTION graphicsOptionsMenu(void)
{
    char skyLine[40], perspectiveLine[40], shadowLine[40], textureLine[40], resolutionLine[40], partsLine[40];
    FUNCTION next;

    next = 0;
    menuTitle = "Graphics Options";
    if (skyTextureFlag)
        sprintf(skyLine, "Sky Texture : On");
    else
        sprintf(skyLine, "Sky Texture : Off");
    if (perspectiveFlag)
        sprintf(perspectiveLine, "Image Quality : Pentium");
    else
        sprintf(perspectiveLine, "Image Quality : 486");
    switch ((unsigned)airShadowFlag) {
    case 0:
        sprintf(shadowLine, "Shadows : Off");
        break;
    case 1:
        sprintf(shadowLine, "Shadows : 486");
        break;
    case 2:
        sprintf(shadowLine, "Shadows : Pentium");
        break;
    }
    if (textureResolution)
        sprintf(textureLine, "Texture : High Detail");
    else
        sprintf(textureLine, "Texture : Low Detail");
    if (gamePIXX == 320)
        sprintf(resolutionLine, "Resolution: VGA");
    else {
        sprintf(resolutionLine, "Res: SVGA (Pentium)");
        gamePIXX = 640;
        gamePIXY = 240;
    }
    switch ((unsigned)partsFlag) {
    case 0:
        sprintf(partsLine, "Debris : Off");
        break;
    case 1:
        sprintf(partsLine, "Debris : Normal");
        break;
    case 2:
        sprintf(partsLine, "Debris : Overkill");
        break;
    }
    menuItems[0] = skyLine;
    menuItems[1] = perspectiveLine;
    menuItems[2] = shadowLine;
    menuItems[3] = textureLine;
    menuItems[4] = resolutionLine;
    menuItems[5] = partsLine;
    menuItemCount = 6;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            skyTextureFlag = 1 - skyTextureFlag;
            break;
        case 1:
            perspectiveFlag = 1 - perspectiveFlag;
            break;
        case 2:
            airShadowFlag++;
            if (airShadowFlag > 2)
                airShadowFlag = 0;
            break;
        case 3:
            if (bigMemory) {
                textureResolution = 1 - textureResolution;
                killTexture();
                initTexture();
                if (gameRunning)
                    loadSky(currentLevel.files[4], currentLevel.files[5]);
            } else {
                textureResolution = 0;
                showNoTextureMemory();
            }
            break;
        case 4:
            if (svgaFlag) {
                if (gamePIXX == 320) {
                    gamePIXX = 640;
                    gamePIXY = 240;
                } else {
                    gamePIXX = 320;
                    gamePIXY = 200;
                }
            } else {
                gamePIXX = 320;
                gamePIXY = 200;
                showNoSvgaMemory();
            }
            break;
        case 5:
            partsFlag++;
            if (partsFlag > 2)
                partsFlag = 0;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 2;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

/* Controls */
FUNCTION controlOptionsMenu(void)
{
    char controlLine[40], calibrateLine[40], keyboardLine[40], joystickLine[40], mouseLine[40], autoLevelLine[40];
    FUNCTION next;

    next = 0;
    menuTitle = "Control Options";
    if (mouseControl)
        sprintf(controlLine, "Control : Mouse");
    else
        switch (joystickActive) {
        case 0:
            sprintf(controlLine, "Control : Keyboard");
            break;
        case 1:
            sprintf(controlLine, "Control : Gamepad");
            break;
        case 2:
            sprintf(controlLine, "Control : Joystick");
            break;
        case 3:
            sprintf(controlLine, "Control : Joy/Throt");
            break;
        case 4:
            sprintf(controlLine, "Control : CH Flight Pro");
            break;
        }
    sprintf(calibrateLine, "Calibrate");
    sprintf(keyboardLine, "Customize Keyboard");
    sprintf(joystickLine, "Customize Joystick");
    sprintf(mouseLine, "Customize Mouse");
    if (autoLevel)
        sprintf(autoLevelLine, "Auto Leveling : On");
    else
        sprintf(autoLevelLine, "Auto Leveling : Off");
    menuItems[0] = controlLine;
    menuItems[1] = calibrateLine;
    menuItems[2] = keyboardLine;
    menuItems[3] = joystickLine;
    menuItems[4] = mouseLine;
    menuItems[5] = autoLevelLine;
    menuItemCount = 6;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            if (joystickActive == 0 && mouseControl == 0 && mouseFound)
                mouseControl = 1;
            else {
                mouseControl = 0;
                joystickActive++;
            }
            if (joystickActive > 4)
                joystickActive = 0;
            break;
        case 1:
            if (joystickActive)
                next = joystickCalibrate;
            break;
        case 2:
            next = customizeKeyboard;
            break;
        case 3:
            next = customizeButtons;
            break;
        case 4:
            menuPage = 8;
            menuChoice = 0;
            break;
        case 5:
            autoLevel = 1 - autoLevel;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 2;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

/* Quit? */
FUNCTION quitMenu(void)
{
    char noLine[40], yesLine[40];
    FUNCTION next;

    next = 0;
    sprintf(noLine, "No");
    sprintf(yesLine, "Yes");
    menuTitle = "Quit Game";
    menuItemCount = 2;
    menuItems[0] = noLine;
    menuItems[1] = yesLine;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch ((unsigned)menuChoice) {
        case 0:
            menuPage = 1;
            menuChoice = 0;
            loadMenuBackground("title.raw");
            break;
        case 1:
            menuPage = -1;
            menuChoice = 0;
            break;
        }
    }
    return next;
}

/* Play */
FUNCTION playMenu(void)
{
    char firstLine[40], secondLine[40], thirdLine[40];
    FUNCTION next;

    next = 0;
    if (netFlag && playerNumber) {
        menuPage = 1;
        menuChoice = 0;
        return joinNetGame;
    }
    menuTitle = "Play Game";
    if (!netFlag) {
        menuItemCount = (gameRunning != 0) + 2;
        sprintf(firstLine, "New Game");
        sprintf(secondLine, "Restore Game");
        sprintf(thirdLine, "Resume Game");
        menuItems[0] = firstLine;
        menuItems[1] = secondLine;
        menuItems[2] = thirdLine;
    } else {
        menuItemCount = 2;
        if (menuChoice < 0 || menuChoice >= 2)
            menuChoice = 0;
        sprintf(firstLine, "Dogfight");
        sprintf(secondLine, "Team Dogfight");
        menuItems[0] = firstLine;
        menuItems[1] = secondLine;
    }
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch ((unsigned)menuChoice) {
        case 0:
            if (netFlag)
                next = playDogfight;
            else
                next = newGame;
            menuPage = 1;
            menuChoice = 0;
            break;
        case 1:
            if (netFlag)
                next = playTeamDogfight;
            else
                next = restoreGame;
            menuPage = 1;
            menuChoice = 0;
            break;
        case 2:
            if (!netFlag)
                next = resumeGame;
            menuPage = 1;
            menuChoice = 0;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 1;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

/* Mouse */
FUNCTION mouseOptionsMenu(void)
{
    char flipLine[40], senseXLine[40], senseYLine[40], motionLine[40], leftButtonLine[40], rightButtonLine[40];
    FUNCTION next;

    next = 0;
    menuTitle = "Mouse Options";
    if (mouseFlip)
        sprintf(flipLine, "Y-Axis : Flipped");
    else
        sprintf(flipLine, "Y-Axis : Normal");
    sprintf(senseXLine, "Mouse X sens : %d", mouseSenseX);
    sprintf(senseYLine, "Mouse Y sens : %d", mouseSenseY);
    if (mouseMotion)
        sprintf(motionLine, "Motion : Relative");
    else
        sprintf(motionLine, "Motion : Absolute");
    sprintf(leftButtonLine, "L button : %s", mouseActionNames[mouseLeftButton]);
    sprintf(rightButtonLine, "R button : %s", mouseActionNames[mouseRightButton]);
    menuItems[0] = flipLine;
    menuItems[1] = senseXLine;
    menuItems[2] = senseYLine;
    menuItems[3] = motionLine;
    menuItems[4] = leftButtonLine;
    menuItems[5] = rightButtonLine;
    menuItemCount = 6;
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch (menuChoice) {
        case 0:
            mouseFlip = 1 - mouseFlip;
            break;
        case 1:
            mouseSenseX++;
            if (mouseSenseX > 64)
                mouseSenseX = 1;
            setMouseSense();
            break;
        case 2:
            mouseSenseY++;
            if (mouseSenseY > 64)
                mouseSenseY = 1;
            setMouseSense();
            break;
        case 3:
            mouseMotion = 1 - mouseMotion;
            break;
        case 4:
            mouseLeftButton++;
            if (mouseLeftButton >= 6)
                mouseLeftButton = 0;
            break;
        case 5:
            mouseRightButton++;
            if (mouseRightButton >= 6)
                mouseRightButton = 0;
            break;
        }
    }
    if (keys[1]) {
        keys[1] = 0;
        menuPage = 5;
        menuChoice = 0;
        loadMenuBackground("title.raw");
    }
    return next;
}

FUNCTION runMenuPage(void)
{
    switch (menuPage) {
    case 1:
        return mainMenu();
    case 2:
        return optionsMenu();
    case 3:
        return soundOptionsMenu();
    case 4:
        return graphicsOptionsMenu();
    case 5:
        return controlOptionsMenu();
    case 6:
        return quitMenu();
    case 7:
        return playMenu();
    case 8:
        return mouseOptionsMenu();
    }
    error("Bad menu!");
    return 0;
}

void loadMenuBackground(char *name)
{
    if (!menuBackground) {
        menuBackground = malloc(screenWidth * screenHeight);
        if (!menuBackground)
            return;
    }
    showPicture(name);
    memcpy(menuBackground, frameBuffer, 64000);
}

/* The menus, until the player quits; and what the programmers had on the keys with Ctrl */
void runMenus(void)
{
    char s[80], name[40];
    int page, chosen, time, now, idle, music, sound;
    FUNCTION f;

    loadMenuBackground("title.raw");
    menuChoice = 0;
    menuPage = 1;
    loadMod("sex.mod");
    startMusic();
    setWindowSize(0, 0, screenWidth, screenHeight);
    idle = 0;
    time = getTime();
    while (menuPage > 0) {
        page = menuPage;
        chosen = menuChoice;
        if (keyPressed())
            idle = 0;
        initKeyBuffer();
        clearFrame();
        if (menuBackground)
            memcpy(frameBuffer, menuBackground, screenWidth * screenHeight);
        else
            clearFrame();
        f = runMenuPage();
        if (page != menuPage || chosen != menuChoice) {
            menuIdleLimit = 0x1e0000;
            idle = 0;
        }
        now = getTime();
        frameTime = (now - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = now;
        if (!netFlag)
            idle += frameTime;
        flipFrame();
        if (quitFlag)
            return;
        if (keys[59])
            f = showInstructions;
        if (f) {
            if (menuBackground)
                free(menuBackground);
            menuBackground = 0;
            f();
            if (quitFlag)
                break;
back:
            waitNoKey();
again:
            loadMenuBackground("title.raw");
            if (strcmp(modName, "sex.mod")) {
                loadMod("sex.mod");
                startMusic();
            } else if (!musicStarted)
                startMusic();
            time = getTime();
            idle = 0;
        }
        if (idle > menuIdleLimit && showDemoFlag) {
            demoNumber++;
            if (demoNumber > 3)
                demoNumber = 1;
            sprintf(name, "demo%d.dmo", demoNumber);
            if (menuBackground)
                free(menuBackground);
            menuBackground = 0;
            stopMusic();
            loadDemo(name);
            attractMode = 1;
            demoRecording = 0;
            demoPlaying = 1;
            playLevel(demoLevel);
            waitNoKey();
            attractMode = 0;
            menuIdleLimit = 0xf0000;
            goto again;
        }
        if (keys[29] && keys[32]) {
            keys[32] = 0;
            stopMusic();
            emptyTool();
        }
        if (keys[29] && keys[19]) {
            keys[19] = 0;
            demoRecording = 1;
            demoPlaying = 0;
            if (menuBackground)
                free(menuBackground);
            menuBackground = 0;
            stopMusic();
            getString(demoLevel, 20, 0, 0, "Record which level : ");
            attractMode = 0;
            playLevel(demoLevel);
            goto back;
        }
        if (keys[29] && keys[25]) {
            keys[25] = 0;
            if (menuBackground)
                free(menuBackground);
            menuBackground = 0;
            stopMusic();
            getString(demoLevel, 20, 0, 0, "Play which demo : ");
            loadDemo(demoLevel);
            attractMode = 1;
            demoRecording = 0;
            demoPlaying = 1;
            playLevel(demoLevel);
            waitNoKey();
            attractMode = 0;
            goto again;
        }
        if (keys[29] && keys[38]) {
            music = musicFlag;
            sound = soundFlag;
            musicFlag = 0;
            soundFlag = 0;
            keys[38] = 0;
            stopMusic();
            initLevels();
            musicFlag = music;
            soundFlag = sound;
        }
        if (keys[29] && keys[50]) {
            keys[50] = 0;
            stopMusic();
            clearFrame();
            getString(s, 79, 0, 0, "Mod file to play : ");
            loadMod(s);
            startMusic();
            watchSoundWave();
            setPalette();
        }
        if (keys[29] && keys[31]) {
            keys[31] = 0;
            stopMusic();
            soundDebugMenu();
        }
        if (keys[29] && keys[33]) {
            keys[33] = 0;
            stopMusic();
            endOfLines();
        }
        if (keys[29] && keys[48]) {
            keys[48] = 0;
            stopMusic();
            filmMenu();
        }
        if (keys[44])
            benchmark();
    }
    if (menuBackground)
        free(menuBackground);
    menuBackground = 0;
    stopMusic();
}

/* A list of the samples of the music, to hear them */
void testSamples(void)
{
    char s[80], *letters;
    int n, y, i, key, x;

    letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
    clearFrame();
    drawText("Press letter/number for sample", 0, 0);
    x = 0;
    y = 16;
    for (i = 0; i < instrumentsUsed; i++) {
        sprintf(s, "%c : %s", letters[i], instruments[i].name);
        drawText(s, x, y);
        y += 8;
        if (y >= screenHeight - 8) {
            y = 16;
            x = screenWidth / 2;
        }
    }
    flipFrame();
    do {
        n = -1;
        key = toupper(getKey() & 255);
        for (i = 0; i < instrumentsUsed; i++)
            if (key == letters[i]) {
                n = i;
                break;
            }
        waitNoKey();
        if (n != -1) {
            stopMusic();
            songLength = 0;
            voices[4].at = 0;
            voices[4].loop = 0;
            voices[4].control[0] = 0;
            musicFlag = 1;
            soundFlag = 1;
            modVoices = 8;
            voices[4].used = modSamples[n];
            voices[4].rate = 428;
            voices[4].volume = 63;
            voices[4].size = instruments[n].length;
            do {
                initKeyBuffer();
                n = 0;                      /* n: a key is down */
                for (i = 0; i < 128; i++)
                    if (keys[i])
                        n = 1;
            } while (!n);
            stopMusic();
        }
    } while (key != 27);
    waitNoKey();
}

void soundDebugMenu(void)
{
    char s[80];
    int music = musicFlag, sound = soundFlag;

    waitNoKey();
    clearFrame();
    do {
        clearFrame();
        drawText("Module/Sound debug menu", 0, 0);
        drawText("1. Load Module", 0, 16);
        drawText("2. Sample testing", 0, 24);
        flipFrame();
        switch (getKey() & 255) {
        case '1':
            clearFrame();
            getString(s, 40, 0, 0, "Mod file : ");
            loadMod(s);
            startMusic();
            break;
        case '2':
            testSamples();
            break;
        }
    } while (!keys[1]);
    waitNoKey();
    musicFlag = music;
    soundFlag = sound;
}

void watchSoundWave(void)
{
    int key;

    do {
        clearFrame();
        drawScope();
        flipFrame();
        if (keyPressed())
            key = getKey() & 255;
        else
            key = 0;
    } while (key != 27);
    waitNoKey();
}
