#include "game.h"
void drawText(char *s, int left, int y);

/* declared by address */
extern int weaponButton, throttleUpButton, fireButton, throttleDownButton, joystickY, joystickX, joystickButtons,
    joystickThrottle, windowsVersion;
int waitIdle();
int readJoystick();
void playSound();
int textWidth();
void waitNoKey();

extern char keys[128];

extern void *frameBuffer;
void *loadMenuPicture(void);

void drawCentered(char *s, int y)
{
    int x = (screenWidth - textWidth(s)) / 2;

    drawText(s, x, y);
}

void showJoystickValues(void)
{
    char s[80];
    int i;

    sprintf(s, "%4d,%4d,%4d,%4x", joystickX, joystickY, joystickThrottle, joystickButtons);
    for (i = 0; i < strlen(s); i++)
        if (s[i] == ' ')
            s[i] = '0';
    drawCentered(s, 128);
    flipFrame();
}

void writeIni();

void calibrateJoystick(void)
{
    void *p;
    int y;

    p = loadMenuPicture();
    if (p)
        memcpy(frameBuffer, p, 64000);
    else
        clearFrame();
    waitNoKey();
    drawCentered("Joystick/Gamepad Calibration", 40);
    y = 56;
    drawCentered("Center joystick, press a button", y);
    flipFrame();
    for (;;) {
        clearKeyBuffer();
        readJoystick();
        showJoystickValues();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
        if (joystickButtons)
            break;
    }
    xcenter = joystickX;
    ycenter = joystickY;
    playSound("laser.wav");
    while (joystickButtons) {
        clearKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    y += 16;
    drawCentered("Move joystick to all extremeties.", y);
    y += 8;
    drawCentered("Press button when done", y);
    y += 16;
    flipFrame();
    xStickMin = 0x7fffffff;
    xStickMax = 0x80000000;
    yStickMin = 0x7fffffff;
    yStickMax = 0x80000000;
    for (;;) {
        clearKeyBuffer();
        readJoystick();
        showJoystickValues();
        if (joystickX < xStickMin)
            xStickMin = joystickX;
        if (joystickX > xStickMax)
            xStickMax = joystickX;
        if (joystickY < yStickMin)
            yStickMin = joystickY;
        if (joystickY > yStickMax)
            yStickMax = joystickY;
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
        if (joystickButtons)
            break;
    }
    playSound("laser.wav");
    while (joystickButtons) {
        clearKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    if (joystickActive >= 3) {
        drawCentered("Set throttle to min, press button", y);
        y += 16;
        flipFrame();
        for (;;) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
            if (joystickButtons)
                break;
        }
        throttleMin = joystickThrottle, windowsVersion;
        playSound("laser.wav");
        while (joystickButtons) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        drawCentered("Set throttle to max, press button", y);
        flipFrame();
        for (;;) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
            if (joystickButtons)
                break;
        }
        throttleMax = joystickThrottle, windowsVersion;
        playSound("laser.wav");
        while (joystickButtons) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
    }
    clearKeyBuffer();
    writeIni();
    if (p)
        free(p);
}

/* What the joystick's buttons do. Before Windows 95 a joystick with more than two axes tells one button at a time */
void readJoystickButtons(void)
{
    if (joystickActive >= 3 && windowsVersion < 0x400) {
        if (!joystickButtons) {
            fireButton = 0;
            throttleUpButton = 0;
            weaponButton = 0;
            throttleDownButton = 0;
        }
        if (joystickButtons == buttonFire && !fireButton)
            fireButton = 1;
        if (joystickButtons == buttonThrottleUp && !throttleUpButton)
            throttleUpButton = 1;
        if (joystickButtons == buttonWeapon && !weaponButton)
            weaponButton = 1;
        if (joystickButtons == buttonThrottleDown && !throttleDownButton)
            throttleDownButton = 1;
    } else {
        if (!(joystickButtons & buttonFire))
            fireButton = 0;
        if (!(joystickButtons & buttonThrottleUp))
            throttleUpButton = 0;
        if (!(joystickButtons & buttonWeapon))
            weaponButton = 0;
        if (!(joystickButtons & buttonThrottleDown))
            throttleDownButton = 0;
        if (joystickButtons & buttonFire && !fireButton)
            fireButton = 1;
        if (joystickButtons & buttonThrottleUp && !throttleUpButton)
            throttleUpButton = 1;
        if (joystickButtons & buttonWeapon && !weaponButton)
            weaponButton = 1;
        if (joystickButtons & buttonThrottleDown && !throttleDownButton)
            throttleDownButton = 1;
    }
}

/* Waits for a button of the joystick, or -1 for ESC */
int waitJoystickButton(void)
{
    readJoystick();
    while (joystickButtons) {
        readJoystick();
        waitIdle();
    }
    joystickButtons = 0;
    waitNoKey();
    while (!joystickButtons) {
        readJoystick();
        waitIdle();
        if (keys[1])
            return -1;
        switch ((unsigned)joystickButtons) {
        case 0:
        case 1:
        case 2:
        case 4:
        case 8:
            break;
        default:
            joystickButtons = 0;
        }
    }
    return joystickButtons;
}
