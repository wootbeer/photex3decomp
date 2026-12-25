#include "game.h"

/* declared by address */
extern int D_64d0c, D_64d90, D_64d94, D_64e0c, D_64e14, D_64e1c, D_64e6c, D_64e70, D_67bb0, D_68300, D_684c4, D_68574,
    D_68578, D_68a7c, D_7cec4, D_7ced0, D_bd2d0, D_bd2d8;
void allocTextureCache();
int benchmark();
void drawText();
void editLine();
void freeTextureCache();
int gameKeys();
void loadDemo();
int loadMod();
void loadSky();
void screenShot();
void showScores();
void showTitle();
void soundDebugMenu();
int sub_1371a();
int sub_137d2();
void sub_13cb0();
int sub_13d00();
void sub_14910();
void sub_14c90();
void sub_14d40();
void sub_20100();
void sub_22790();
void sub_227f0();
void sub_22840();
void sub_29730();
void sub_2aaa0();
void sub_2af00();
void sub_2b4c0();
void sub_2c860();
void sub_32d10();
int sub_49870();
void sub_4c450();
int textWidth();
void waitKey();
void writeVoxIni();
void sub_31d10();
void sub_32540();

extern char D_7ce44[128];
extern char *D_7cfd0, *D_e3504;

extern unsigned char D_82974[];

extern char *D_68304[10], *D_68354[128];
extern int *D_6832c[10];
extern struct { char name[20]; int size, unknown[4]; } D_bc9e4[];
extern void *D_bd2e0[];
char *sub_2db10(void);

typedef void (*FUNCTION)(void);
extern char *D_e34c4[6], *D_e3510, *D_684ac[6], D_109994[], D_bd2bc[], D_e3610[], D_e3638[];
extern int D_e3500, D_e3508, D_e350c;
void showInstructions(void), sub_30950(void), showOrderInfo(void), calibrateJoystick(void), customizeKeyboard(void);
void customizeButtons(void), sub_4f7d0(void), sub_4f6c0(void), sub_4f780(void), newLevel(void), deleteSave(void);
void sub_2ed30(void);

int sub_30360(void)
{
    int i, key = -1;

    waitKey();
    do {
        for (i = 0; i < 128; i++)
            if (D_7ce44[i]) {
                key = i;
                break;
            }
        sub_137d2();
    } while (key == -1);
    return key;
}

void customizeKeyboard(void)
{
    char s[80];
    char *picture;
    int i, x, x2, y, key, chosen;

    chosen = 0;
    picture = sub_2db10();
    waitKey();
    for (;;) {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        x = D_64da0 / 8 - 8;
        x2 = D_64da0 / 8 + 40;
        sprintf(s, "Use UP and DOWN to select.  ENTER to change");
        drawText(s, x, 28);
        y = 44;
        for (i = 0; i < 10; i++) {
            sprintf(s, "%s : %s", D_68304[i], D_68354[*D_6832c[i]]);
            if (i == chosen)
                sub_14c90(s, x2, y);
            else
                drawText(s, x2, y);
            y += 8;
        }
        flipFrame();
        key = sub_137c1();
        if (key)
            key = toupper(sub_137ab() & 255);
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= 10)
                chosen = 0;
        }
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = 9;
        }
        if (key == 27)
            break;
        if (key == 13) {
            sprintf(s, "Press %s key, or ESC to cancel", D_68304[chosen]);
            y += 8;
            drawText(s, x, y);
            flipFrame();
            waitKey();
            key = sub_30360();
            if (key != 1)
                *D_6832c[chosen] = key;
            waitKey();
        }
    }
    waitKey();
    if (picture)
        free(picture);
    writeVoxIni();
}

/* A box with a frame, which makes darker or lighter what is under it */
void sub_30590(int x, int y, int w, int h, int light, int color)
{
    int i, j, c;
    unsigned char *p;

    for (j = 0; j <= h; j++) {
        p = rows[y + j] + x;
        for (i = 0; i <= w; i++) {
            *p = D_82974[(light << 8) + *p];
            p++;
        }
    }
    if (D_e3510) {
        for (i = 0; i < 25; i++)
            memset(rows[y + i] + x, 100, w + 1);
        memset(rows[y + 25] + x, D_93574[color], w + 1);
    }
    c = D_93574[color];
    memset(rows[y - 1] + x - 1, c, w + 2);
    memset(rows[y + h + 1] + x - 1, c, w + 2);
    for (j = y - 1; j <= y + h + 1; j++) {
        p = rows[j] + x;
        p[-1] = c;
        p[w + 1] = c;
    }
}

/* The items and the title of a menu in a box. The keys only move the choice. */
void mainMenu(void)
{
    int j;
    int n;
    int i;
    int h;
    int y;
    int x;
    int t;
    int row;
    char s[80];
    int w;
    int light;

    if (sub_137c1())
        D_68300 = 0x1e0000;
    if (D_68300 != 0x1e0000)
        return;
    if (D_e3510)
        n = D_e3508 + 1;
    else
        n = D_e3508;
    w = 0x80000000;
    for (i = 0; i < D_e3508; i++) {
        t = sub_13d00(D_e34c4[i]);
        if (t > w)
            w = t;
    }
    if (D_e3510) {
        t = sub_13d00(D_e3510);
        if (t > w)
            w = t;
    }
    x = (D_64da0 - w) / 2;
    h = n * 23;
    y = (D_64da4 - h) / 2;
    sub_30590(x - 2, y - 6, w + 4, h + 6, 8, 16);
    row = y;
    if (D_e3510) {
        x = (D_64da0 - sub_13d00(D_e3510)) / 2;
        row = y - 4;
        sub_13cb0(D_e3510, x, row, 3);
        row += 27;
    }
    for (j = 0; j < D_e3508; j++) {
        if (j == D_e350c)
            light = 3;
        else
            light = 4;
        x = (D_64da0 - sub_13d00(D_e34c4[j])) / 2;
        sub_13cb0(D_e34c4[j], x, row, light);
        row += 23;
    }
    if (D_7ce44[72]) {
        D_7ce44[72] = 0;
        D_e350c--;
        if (D_e350c < 0)
            D_e350c = D_e3508 - 1;
    }
    if (D_7ce44[80]) {
        D_7ce44[80] = 0;
        D_e350c++;
        if (D_e350c >= D_e3508)
            D_e350c = 0;
    }
    sprintf(s, "Terminal Velocity (c) 1995 Terminal Reality, Inc.");
    sub_14d40(s, (D_64da0 - textWidth(s)) / 2, D_64da4 - 10);
    if (D_7ce44[62]) {
        D_7ce44[62] = 0;
        screenShot();
    }
}

void sub_30950(void)
{
    showScores();
    sub_2b4c0();
}

/* Each page draws itself and returns what the player chose to do, if it isn't another page */
FUNCTION sub_30980(void)
{
    FUNCTION f;

    f = 0;
    D_e3510 = "Main Menu";
    D_e3508 = 6;
    D_e34c4[0] = "Play Game";
    D_e34c4[1] = "Options";
    D_e34c4[2] = "Instructions";
    D_e34c4[3] = "Scores/Credits";
    D_e34c4[4] = "Ordering Info";
    D_e34c4[5] = "Quit";
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
        case 0:
            D_e3500 = 7;
            if (D_64e14)
                D_e350c = 2;
            else
                D_e350c = 0;
            sub_31d10("title.raw");
            break;
        case 1:
            D_e3500 = 2;
            D_e350c = 0;
            sub_31d10("title.raw");
            break;
        case 2:
            f = showInstructions;
            D_e3500 = 1;
            D_e350c = 2;
            break;
        case 3:
            f = sub_30950;
            D_e3500 = 1;
            D_e350c = 3;
            sub_31d10("title.raw");
            break;
        case 4:
            f = showOrderInfo;
            D_e3500 = 1;
            D_e350c = 4;
            break;
        case 5:
            D_e3500 = 6;
            D_e350c = 0;
            break;
        }
    }
    if (D_7ce44[1]) {
        D_e3500 = 6;
        D_e350c = 0;
    }
    return f;
}

/* Options */
FUNCTION sub_30b20(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    D_e3510 = "Options Menu";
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
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    D_e34c4[2] = c;
    D_e34c4[3] = d;
    D_e34c4[4] = e;
    D_e34c4[5] = g;
    D_e3508 = 6;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
        case 0:
            D_e3500 = 3;
            D_e350c = 0;
            sub_31d10("title.raw");
            break;
        case 1:
            D_e3500 = 4;
            D_e350c = 0;
            sub_31d10("title.raw");
            break;
        case 2:
            D_e3500 = 5;
            D_e350c = 0;
            sub_31d10("title.raw");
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
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 1;
        D_e350c = 0;
        sub_31d10("title.raw");
    }
    return f;
}

/* Not a higher frequency than the sound card can do */
void sub_30d40(void)
{
    if (stereoFlag) {
        if (mixSpeed > D_7ced0)
            mixSpeed = 8287;
    } else if (mixSpeed > D_7cec4)
        mixSpeed = 8287;
}

/* Sound */
FUNCTION sub_30d90(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    D_e3510 = "Sound Options";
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
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    D_e34c4[2] = c;
    D_e34c4[3] = d;
    D_e34c4[4] = e;
    D_e34c4[5] = g;
    D_e3508 = 6;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
        case 0:
            soundFlag = 1 - soundFlag;
            if (musicFlag || soundFlag)
                sub_20100();
            break;
        case 1:
            musicFlag = 1 - musicFlag;
            if (musicFlag || soundFlag)
                sub_20100();
            else
                sub_22790();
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
            sub_30d40();
            sub_22790();
            sub_227f0(mixSpeed);
            sub_20100();
            break;
        case 3:
            stereoFlag++;
            if (stereoFlag > 2)
                stereoFlag = 0;
            sub_22790();
            sub_30d40();
            sub_22840();
            sub_20100();
            break;
        case 4:
            soundVolume += 0x4000;
            if (soundVolume > 0x10000)
                soundVolume = 0x4000;
            sub_29730("laser.wav");
            break;
        case 5:
            musicVolume += 0x4000;
            if (musicVolume > 0x10000)
                musicVolume = 0x4000;
            break;
        }
    }
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 2;
        D_e350c = 0;
        sub_31d10("title.raw");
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
    waitKey();
    sub_137ab();
    waitKey();
}

void sub_31190(void)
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
    waitKey();
    sub_137ab();
    waitKey();
}

/* Graphics */
FUNCTION sub_31240(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    D_e3510 = "Graphics Options";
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
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    D_e34c4[2] = c;
    D_e34c4[3] = d;
    D_e34c4[4] = e;
    D_e34c4[5] = g;
    D_e3508 = 6;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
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
            if (D_64e70) {
                textureResolution = 1 - textureResolution;
                freeTextureCache();
                allocTextureCache();
                if (D_64e14)
                    loadSky(D_e3610, D_e3638);
            } else {
                textureResolution = 0;
                sub_31190();
            }
            break;
        case 4:
            if (D_64e6c) {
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
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 2;
        D_e350c = 0;
        sub_31d10("title.raw");
    }
    return f;
}

/* Controls */
FUNCTION sub_31590(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    D_e3510 = "Control Options";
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
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    D_e34c4[2] = c;
    D_e34c4[3] = d;
    D_e34c4[4] = e;
    D_e34c4[5] = g;
    D_e3508 = 6;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
        case 0:
            if (joystickActive == 0 && mouseControl == 0 && D_64d0c)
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
            D_e3500 = 8;
            D_e350c = 0;
            break;
        case 5:
            autoLevel = 1 - autoLevel;
            break;
        }
    }
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 2;
        D_e350c = 0;
        sub_31d10("title.raw");
    }
    return f;
}

/* Quit? */
FUNCTION sub_317c0(void)
{
    char a[40], b[40];
    FUNCTION f;

    f = 0;
    sprintf(a, "No");
    sprintf(b, "Yes");
    D_e3510 = "Quit Game";
    D_e3508 = 2;
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch ((unsigned)D_e350c) {
        case 0:
            D_e3500 = 1;
            D_e350c = 0;
            sub_31d10("title.raw");
            break;
        case 1:
            D_e3500 = -1;
            D_e350c = 0;
            break;
        }
    }
    return f;
}

/* Play */
FUNCTION sub_31880(void)
{
    char a[40], b[40], c[40];
    FUNCTION f;

    f = 0;
    if (D_64e0c && D_68a7c) {
        D_e3500 = 1;
        D_e350c = 0;
        return sub_4f7d0;
    }
    D_e3510 = "Play Game";
    if (!D_64e0c) {
        D_e3508 = (D_64e14 != 0) + 2;
        sprintf(a, "New Game");
        sprintf(b, "Restore Game");
        sprintf(c, "Resume Game");
        D_e34c4[0] = a;
        D_e34c4[1] = b;
        D_e34c4[2] = c;
    } else {
        D_e3508 = 2;
        if (D_e350c < 0 || D_e350c >= 2)
            D_e350c = 0;
        sprintf(a, "Dogfight");
        sprintf(b, "Team Dogfight");
        D_e34c4[0] = a;
        D_e34c4[1] = b;
    }
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch ((unsigned)D_e350c) {
        case 0:
            if (D_64e0c)
                f = sub_4f6c0;
            else
                f = newLevel;
            D_e3500 = 1;
            D_e350c = 0;
            break;
        case 1:
            if (D_64e0c)
                f = sub_4f780;
            else
                f = deleteSave;
            D_e3500 = 1;
            D_e350c = 0;
            break;
        case 2:
            if (!D_64e0c)
                f = sub_2ed30;
            D_e3500 = 1;
            D_e350c = 0;
            break;
        }
    }
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 1;
        D_e350c = 0;
        sub_31d10("title.raw");
    }
    return f;
}

/* Mouse */
FUNCTION sub_31a80(void)
{
    char a[40], b[40], c[40], d[40], e[40], g[40];
    FUNCTION f;

    f = 0;
    D_e3510 = "Mouse Options";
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
    sprintf(e, "L button : %s", D_684ac[mouseLeftButton]);
    sprintf(g, "R button : %s", D_684ac[mouseRightButton]);
    D_e34c4[0] = a;
    D_e34c4[1] = b;
    D_e34c4[2] = c;
    D_e34c4[3] = d;
    D_e34c4[4] = e;
    D_e34c4[5] = g;
    D_e3508 = 6;
    mainMenu();
    if (D_7ce44[28]) {
        D_7ce44[28] = 0;
        D_7ce44[57] = 0;
        switch (D_e350c) {
        case 0:
            mouseFlip = 1 - mouseFlip;
            break;
        case 1:
            mouseSenseX++;
            if (mouseSenseX > 64)
                mouseSenseX = 1;
            sub_2aaa0();
            break;
        case 2:
            mouseSenseY++;
            if (mouseSenseY > 64)
                mouseSenseY = 1;
            sub_2aaa0();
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
    if (D_7ce44[1]) {
        D_7ce44[1] = 0;
        D_e3500 = 5;
        D_e350c = 0;
        sub_31d10("title.raw");
    }
    return f;
}

FUNCTION sub_31ce0(void)
{
    switch (D_e3500) {
    case 1:
        return sub_30980();
    case 2:
        return sub_30b20();
    case 3:
        return sub_30d90();
    case 4:
        return sub_31240();
    case 5:
        return sub_31590();
    case 6:
        return sub_317c0();
    case 7:
        return sub_31880();
    case 8:
        return sub_31a80();
    }
    fatalError("Bad menu!");
    return 0;
}

void sub_31d10(char *name)
{
    if (!D_e3504) {
        D_e3504 = malloc(D_64da0 * D_64da4);
        if (!D_e3504)
            return;
    }
    showTitle(name);
    memcpy(D_e3504, D_7cfd0, 64000);
}

/* The menus, until the player quits; and what the programmers had on the keys with Ctrl */
void sub_31d70(void)
{
    char s[80], name[40];
    int page, chosen, time, now, idle, music, sound;
    FUNCTION f;

    sub_31d10("title.raw");
    D_e3500 = 1;
    D_e350c = 0;
    loadMod("sex.mod");
    sub_20100();
    sub_14910(0, 0, D_64da0, D_64da4);
    idle = 0;
    time = sub_1371a();
    while (D_e3500 > 0) {
        page = D_e3500;
        chosen = D_e350c;
        if (sub_137c1())
            idle = 0;
        sub_13792();
        clearFrame();
        if (D_e3504)
            memcpy(D_7cfd0, D_e3504, D_64da0 * D_64da4);
        else
            clearFrame();
        f = sub_31ce0();
        if (D_e3500 != page || D_e350c != chosen) {
            D_68300 = 0x1e0000;
            idle = 0;
        }
        now = sub_1371a();
        frameTime = (now - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = now;
        if (!D_64e0c)
            idle += frameTime;
        flipFrame();
        if (D_64d94)
            return;
        if (D_7ce44[59])
            f = showInstructions;
        if (f) {
            if (D_e3504)
                free(D_e3504);
            D_e3504 = 0;
            f();
            if (D_64d94)
                break;
back:
            waitKey();
again:
            sub_31d10("title.raw");
            if (strcmp(D_bd2bc, "sex.mod")) {
                loadMod("sex.mod");
                sub_20100();
            } else if (!D_64e1c)
                sub_20100();
            time = sub_1371a();
            idle = 0;
        }
        if (idle > D_68300 && showDemoFlag) {
            D_684c4++;
            if (D_684c4 > 3)
                D_684c4 = 1;
            sprintf(name, "demo%d.dmo", D_684c4);
            if (D_e3504)
                free(D_e3504);
            D_e3504 = 0;
            sub_22790();
            loadDemo(name);
            D_68574 = 0;
            D_64d90 = 1;
            D_68578 = 1;
            gameKeys(D_109994);
            waitKey();
            D_64d90 = 0;
            D_68300 = 0xf0000;
            goto again;
        }
        if (D_7ce44[29] && D_7ce44[32]) {
            D_7ce44[32] = 0;
            sub_22790();
            sub_2af00();
        }
        if (D_7ce44[29] && D_7ce44[19]) {
            D_7ce44[19] = 0;
            D_68574 = 1;
            D_68578 = 0;
            if (D_e3504)
                free(D_e3504);
            D_e3504 = 0;
            sub_22790();
            editLine(D_109994, 20, 0, 0, "Record which level : ");
            D_64d90 = 0;
            gameKeys(D_109994);
            goto back;
        }
        if (D_7ce44[29] && D_7ce44[25]) {
            D_7ce44[25] = 0;
            if (D_e3504)
                free(D_e3504);
            D_e3504 = 0;
            sub_22790();
            editLine(D_109994, 20, 0, 0, "Play which demo : ");
            loadDemo(D_109994);
            D_64d90 = 1;
            D_68574 = 0;
            D_68578 = 1;
            gameKeys(D_109994);
            waitKey();
            D_64d90 = 0;
            goto again;
        }
        if (D_7ce44[29] && D_7ce44[38]) {
            D_7ce44[38] = 0;
            music = musicFlag;
            sound = soundFlag;
            musicFlag = 0;
            soundFlag = 0;
            sub_22790();
            sub_32d10();
            musicFlag = music;
            soundFlag = sound;
        }
        if (D_7ce44[29] && D_7ce44[50]) {
            D_7ce44[50] = 0;
            sub_22790();
            clearFrame();
            editLine(s, 79, 0, 0, "Mod file to play : ");
            loadMod(s);
            sub_20100();
            sub_32540();
            setPalette();
        }
        if (D_7ce44[29] && D_7ce44[31]) {
            D_7ce44[31] = 0;
            sub_22790();
            soundDebugMenu();
        }
        if (D_7ce44[29] && D_7ce44[33]) {
            D_7ce44[33] = 0;
            sub_22790();
            sub_49870();
        }
        if (D_7ce44[29] && D_7ce44[48]) {
            D_7ce44[48] = 0;
            sub_22790();
            sub_4c450();
        }
        if (D_7ce44[44])
            benchmark();
    }
    if (D_e3504)
        free(D_e3504);
    D_e3504 = 0;
    sub_22790();
}

/* A list of the samples of the music, to hear them */
void testSamples(void)
{
    char s[80];
    char *letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
    int x, i, y, key, n, any;

    clearFrame();
    drawText("Press letter/number for sample", 0, 0);
    x = 0;
    y = 16;
    for (i = 0; i < D_bd2d8; i++) {
        sprintf(s, "%c : %s", letters[i], D_bc9e4[i].name);
        drawText(s, x, y);
        y += 8;
        if (y >= D_64da4 - 8) {
            y = 16;
            x = D_64da0 / 2;
        }
    }
    flipFrame();
    do {
        n = -1;
        key = toupper(sub_137ab() & 255);
        for (i = 0; i < D_bd2d8; i++)
            if (key == letters[i]) {
                n = i;
                break;
            }
        waitKey();
        if (n != -1) {
            sub_22790();
            D_bd2d0 = 0;
            D_b46e4[4].used = D_bd2e0[n];
            D_b46e4[4].at = 0;
            D_b46e4[4].loop = 0;
            D_b46e4[4].unknown20[0] = 0;
            musicFlag = 1;
            soundFlag = 1;
            D_67bb0 = 8;
            D_b46e4[4].rate = 428;
            D_b46e4[4].volume = 63;
            D_b46e4[4].size = D_bc9e4[n].size;
            do {
                sub_13792();
                any = 0;
                for (i = 0; i < 128; i++)
                    if (D_7ce44[i])
                        any = 1;
            } while (!any);
            sub_22790();
        }
    } while (key != 27);
    waitKey();
}

void sub_32540(void)
{
    int key;

    do {
        clearFrame();
        sub_2c860();
        flipFrame();
        if (sub_137c1())
            key = sub_137ab() & 255;
        else
            key = 0;
    } while (key != 27);
    waitKey();
}
