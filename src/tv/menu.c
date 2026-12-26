#include "game.h"

/* In assembler too, and it changes ebx as those in matrix.h do. sound.c did not know that: its songMenu keeps nothing else in ebx
   and only comes out right without this line */
#pragma aux (clobbers) clearKeyBuffer;
int unusedMenu[11];
/* declared by address */
extern VOICE voices[12];
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int mouseFound, attractMode, quitFlag, netFlag, gameRunning, musicStarted, svgaFlag, bigMemory, modVoices,
    demoRecording, demoPlaying, playerNumber, maxMonoSpeed, maxStereoSpeed, songLength, instrumentsUsed;
void allocTextureCache();
int menuChoice;
char *menuTitle;
void benchmark();
void drawText();
void editLine();
void freeTextureCache();
int playLevel();
void loadDemo();
void loadMod();
void loadSky();
void screenShot();
void showScores();
void showPicture();
void soundDebugMenu();
void testSamples();
int readTimer();
int waitIdle();
void drawBigText();
int bigTextWidth();
void setWindow();
void drawBrightText();
void drawClearText();
void startMusic();
void stopMusic();
void setMixSpeed();
char *menuBackground;
int menuItemCount;
void restartSound();
void playSound();
void setMouseSense();
void emptyTool();
void showCredits();
void drawSoundWave();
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

extern struct { char name[20]; int size, unknown[4]; } instruments[];
extern void *modSamples[];
char *loadMenuPicture(void);

typedef void (*FUNCTION)(void);
extern char demoLevel[], modName[];
int menuPage;
#include "level.h"
extern LEVEL currentLevel;
void showInstructions(void), showScoresAndCredits(void), showOrderInfo(void), calibrateJoystick(void), customizeKeyboard(void);
void customizeButtons(void), joinNetGame(void), playDogfight(void), playTeamDogfight(void), newGame(void), askRestoreGame(void);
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
        key = keyWaiting();
        if (key)
            key = toupper(readKey() & 255);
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
void drawShadedBox(int x, int y, int w, int h, int light, int color)
{
    unsigned char *p;
    int i, j, c;

    for (j = 0; j <= h; j++) {
        p = rows[y + j] + x;
        for (i = 0; i <= w; i++) {
            *p = mixedColors[(light << 8) + *p];
            p++;
        }
    }
    if (menuTitle) {
        for (i = 0; i < 25; i++)
            memset(rows[y + i] + x, 100, w + 1);
        c = lightTable[color];
        i = y + 25;
        p = rows[i] + x;
        memset(p, c, w + 1);
    }
    c = lightTable[color];
    memset(rows[y - 1] + x - 1, c, w + 2);
    p = rows[y + h + 1];
    memset(p + x - 1, c, w + 2);
    for (j = -1; j <= h + 1; j++) {
        p = rows[y + j];
        p[x - 1] = c;
        p[x + w + 1] = c;
    }
}

/* The items and the title of a menu in a box. The keys only move the choice. */
void drawMenu(void)
{
    int w, t, x, light, y;
    char s[80];
    int n, h, i, row, j;

    if (keyWaiting())
        menuIdleLimit = 0x1e0000;
    if (menuIdleLimit != 0x1e0000)
        return;
    if (menuTitle)
        n = menuItemCount + 1;
    else
        n = menuItemCount;
    w = 0x80000000;
    for (i = 0; i < menuItemCount; i++) {
        t = bigTextWidth(menuItems[i]);
        if (t > w)
            w = t;
    }
    if (menuTitle) {
        t = bigTextWidth(menuTitle);
        if (t > w)
            w = t;
    }
    h = n * 23;
    x = (screenWidth - w) / 2;
    y = (screenHeight - h) / 2;
    drawShadedBox(x - 2, y - 6, w + 4, h + 6, 8, 16);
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
    FUNCTION f;

    f = 0;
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
            f = showInstructions;
            menuPage = 1;
            menuChoice = 2;
            break;
        case 3:
            f = showScoresAndCredits;
            menuPage = 1;
            menuChoice = 3;
            loadMenuBackground("title.raw");
            break;
        case 4:
            f = showOrderInfo;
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
    return f;
}

/* Options */
FUNCTION optionsMenu(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    menuTitle = "Options Menu";
    sprintf(a, "Sound Options");
    sprintf(b, "Graphics Options");
    sprintf(c, "Control Options");
    if (briefingFlag)
        sprintf(d, "Level Briefings: On");
    else
        sprintf(d, "Level Briefings: Off");
    if (cinemaFlag)
        sprintf(e, "Cinemas: On");
    else
        sprintf(e, "Cinemas: Off");
    if (showDemoFlag)
        sprintf(g, "Demos: On");
    else
        sprintf(g, "Demos: Off");
    menuItems[0] = a;
    menuItems[1] = b;
    menuItems[2] = c;
    menuItems[3] = d;
    menuItems[4] = e;
    menuItems[5] = g;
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
    return f;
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
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    menuTitle = "Sound Options";
    if (soundFlag)
        sprintf(a, "Sound F/X: On");
    else
        sprintf(a, "Sound F/X: Off");
    if (musicFlag)
        sprintf(b, "Music : On");
    else
        sprintf(b, "Music : Off");
    sprintf(c, "Music Freq : %d", mixSpeed);
    switch ((unsigned)stereoFlag) {
    case 0:
        sprintf(d, "Playback : Mono");
        break;
    case 1:
        sprintf(d, "Playback : Stereo");
        break;
    case 2:
        sprintf(d, "Playback : Surround");
        break;
    }
    sprintf(e, "Sound Volume : %d%%", fixMul(soundVolume, 100));
    sprintf(g, "Music Volume : %d%%", fixMul(musicVolume, 100));
    menuItems[0] = a;
    menuItems[1] = b;
    menuItems[2] = c;
    menuItems[3] = d;
    menuItems[4] = e;
    menuItems[5] = g;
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
            playSound("laser.wav");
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
    return f;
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
    readKey();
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
    readKey();
    waitNoKey();
}

/* Graphics */
FUNCTION graphicsOptionsMenu(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    menuTitle = "Graphics Options";
    if (skyTextureFlag)
        sprintf(a, "Sky Texture : On");
    else
        sprintf(a, "Sky Texture : Off");
    if (perspectiveFlag)
        sprintf(b, "Image Quality : Pentium");
    else
        sprintf(b, "Image Quality : 486");
    switch ((unsigned)airShadowFlag) {
    case 0:
        sprintf(c, "Shadows : Off");
        break;
    case 1:
        sprintf(c, "Shadows : 486");
        break;
    case 2:
        sprintf(c, "Shadows : Pentium");
        break;
    }
    if (textureResolution)
        sprintf(d, "Texture : High Detail");
    else
        sprintf(d, "Texture : Low Detail");
    if (gamePIXX == 320)
        sprintf(e, "Resolution: VGA");
    else {
        sprintf(e, "Res: SVGA (Pentium)");
        gamePIXX = 640;
        gamePIXY = 240;
    }
    switch ((unsigned)partsFlag) {
    case 0:
        sprintf(g, "Debris : Off");
        break;
    case 1:
        sprintf(g, "Debris : Normal");
        break;
    case 2:
        sprintf(g, "Debris : Overkill");
        break;
    }
    menuItems[0] = a;
    menuItems[1] = b;
    menuItems[2] = c;
    menuItems[3] = d;
    menuItems[4] = e;
    menuItems[5] = g;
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
                freeTextureCache();
                allocTextureCache();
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
    return f;
}

/* Controls */
FUNCTION controlOptionsMenu(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    menuTitle = "Control Options";
    if (mouseControl)
        sprintf(a, "Control : Mouse");
    else
        switch (joystickActive) {
        case 0:
            sprintf(a, "Control : Keyboard");
            break;
        case 1:
            sprintf(a, "Control : Gamepad");
            break;
        case 2:
            sprintf(a, "Control : Joystick");
            break;
        case 3:
            sprintf(a, "Control : Joy/Throt");
            break;
        case 4:
            sprintf(a, "Control : CH Flight Pro");
            break;
        }
    sprintf(b, "Calibrate");
    sprintf(c, "Customize Keyboard");
    sprintf(d, "Customize Joystick");
    sprintf(e, "Customize Mouse");
    if (autoLevel)
        sprintf(g, "Auto Leveling : On");
    else
        sprintf(g, "Auto Leveling : Off");
    menuItems[0] = a;
    menuItems[1] = b;
    menuItems[2] = c;
    menuItems[3] = d;
    menuItems[4] = e;
    menuItems[5] = g;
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
                f = calibrateJoystick;
            break;
        case 2:
            f = customizeKeyboard;
            break;
        case 3:
            f = customizeButtons;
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
    return f;
}

/* Quit? */
FUNCTION quitMenu(void)
{
    char a[40], b[40];
    FUNCTION f;

    f = 0;
    sprintf(a, "No");
    sprintf(b, "Yes");
    menuTitle = "Quit Game";
    menuItemCount = 2;
    menuItems[0] = a;
    menuItems[1] = b;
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
    return f;
}

/* Play */
FUNCTION playMenu(void)
{
    char a[40], b[40], c[40];
    FUNCTION f;

    f = 0;
    if (netFlag && playerNumber) {
        menuPage = 1;
        menuChoice = 0;
        return joinNetGame;
    }
    menuTitle = "Play Game";
    if (!netFlag) {
        menuItemCount = (gameRunning != 0) + 2;
        sprintf(a, "New Game");
        sprintf(b, "Restore Game");
        sprintf(c, "Resume Game");
        menuItems[0] = a;
        menuItems[1] = b;
        menuItems[2] = c;
    } else {
        menuItemCount = 2;
        if (menuChoice < 0 || menuChoice >= 2)
            menuChoice = 0;
        sprintf(a, "Dogfight");
        sprintf(b, "Team Dogfight");
        menuItems[0] = a;
        menuItems[1] = b;
    }
    drawMenu();
    if (keys[28]) {
        keys[28] = 0;
        keys[57] = 0;
        switch ((unsigned)menuChoice) {
        case 0:
            if (netFlag)
                f = playDogfight;
            else
                f = newGame;
            menuPage = 1;
            menuChoice = 0;
            break;
        case 1:
            if (netFlag)
                f = playTeamDogfight;
            else
                f = askRestoreGame;
            menuPage = 1;
            menuChoice = 0;
            break;
        case 2:
            if (!netFlag)
                f = resumeGame;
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
    return f;
}

/* Mouse */
FUNCTION mouseOptionsMenu(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    menuTitle = "Mouse Options";
    if (mouseFlip)
        sprintf(a, "Y-Axis : Flipped");
    else
        sprintf(a, "Y-Axis : Normal");
    sprintf(b, "Mouse X sens : %d", mouseSenseX);
    sprintf(c, "Mouse Y sens : %d", mouseSenseY);
    if (mouseMotion)
        sprintf(d, "Motion : Relative");
    else
        sprintf(d, "Motion : Absolute");
    sprintf(e, "L button : %s", mouseActionNames[mouseLeftButton]);
    sprintf(g, "R button : %s", mouseActionNames[mouseRightButton]);
    menuItems[0] = a;
    menuItems[1] = b;
    menuItems[2] = c;
    menuItems[3] = d;
    menuItems[4] = e;
    menuItems[5] = g;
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
    return f;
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
    fatalError("Bad menu!");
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
    setWindow(0, 0, screenWidth, screenHeight);
    idle = 0;
    time = readTimer();
    while (menuPage > 0) {
        page = menuPage;
        chosen = menuChoice;
        if (keyWaiting())
            idle = 0;
        clearKeyBuffer();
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
        now = readTimer();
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
            time = readTimer();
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
            editLine(demoLevel, 20, 0, 0, "Record which level : ");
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
            editLine(demoLevel, 20, 0, 0, "Play which demo : ");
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
            editLine(s, 79, 0, 0, "Mod file to play : ");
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
        key = toupper(readKey() & 255);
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
            voices[4].size = instruments[n].size;
            do {
                clearKeyBuffer();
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
        switch (readKey() & 255) {
        case '1':
            clearFrame();
            editLine(s, 40, 0, 0, "Mod file : ");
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
        drawSoundWave();
        flipFrame();
        if (keyWaiting())
            key = readKey() & 255;
        else
            key = 0;
    } while (key != 27);
    waitNoKey();
}
