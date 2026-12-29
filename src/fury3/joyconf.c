#include "game.h"

void centerText(char *s, int y)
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
    centerText(s, 128);
    flipFrame();
}

void joystickCalibrate(void)
{
    void *picture;
    int y;

    picture = loadMenuPicture();
    if (picture)
        memcpy(frameBuffer, picture, 64000);
    else
        clearFrame();
    waitNoKey();
    centerText("Joystick/Gamepad Calibration", 40);
    y = 56;
    centerText("Center joystick, press a button", y);
    flipFrame();
    for (;;) {
        initKeyBuffer();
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
    playSFX("laser.wav");
    while (joystickButtons) {
        initKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    y += 16;
    centerText("Move joystick to all extremeties.", y);
    y += 8;
    centerText("Press button when done", y);
    y += 16;
    flipFrame();
    xStickMin = 0x7fffffff;
    xStickMax = 0x80000000;
    yStickMin = 0x7fffffff;
    yStickMax = 0x80000000;
    for (;;) {
        initKeyBuffer();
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
    playSFX("laser.wav");
    while (joystickButtons) {
        initKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    if (joystickActive >= 3) {
        centerText("Set throttle to min, press button", y);
        y += 16;
        flipFrame();
        for (;;) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
            if (joystickButtons)
                break;
        }
        throttleMin = joystickThrottle;
        playSFX("laser.wav");
        while (joystickButtons) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        centerText("Set throttle to max, press button", y);
        flipFrame();
        for (;;) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
            if (joystickButtons)
                break;
        }
        throttleMax = joystickThrottle;
        playSFX("laser.wav");
        while (joystickButtons) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
    }
    initKeyBuffer();
    writeIni();
    if (picture)
        free(picture);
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
int waitButtonPress(void)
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
