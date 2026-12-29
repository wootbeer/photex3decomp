#include "game.h"

/* declared by address */
extern int weaponButton, throttleUpButton, fireButton, throttleDownButton, joystickY, joystickX, joystickButtons,
    joystickThrottle;
void drawText();
int waitIdle();
void drawBrightText();
int readJoystick();
int readJoystickBits();
#pragma aux (clobbers) readJoystick;
#pragma aux (clobbers) readJoystickBits;
void playSFX();
int textWidth();
void waitNoKey();
void writeVoxIni();

#pragma function(strlen, memcpy);

extern char keys[128];

extern void *frameBuffer;
void *loadMenuPicture(void);

int joystickActionCount = 4;
char *joystickActionNames[] = { "FIRE", "AFTERBURNER", "THROT UP", "THROT DOWN" };
int *joystickActionButtons[] = { &buttonFire, &buttonWeapon, &buttonThrottleUp, &buttonThrottleDown };
char *joystickButtonNames[] = { "x", "Button 1", "Button 2", "x", "Button 3", "x", "x", "x", "Button 4" };

void centerText(char *s, int y)
{
    int x = (screenWidth - textWidth(s)) / 2;

    drawText(s, x, y);
}

void showJoystickValues(void)
{
    char s[80];
    int i, letter, x;

    sprintf(s, "%4d,%4d,%4d,%4x", joystickX, joystickY, joystickThrottle, joystickButtons);
    for (i = 0; i < (int)strlen(s); i++) {
        letter = s[i];
        if (letter == ' ')
            s[i] = '0';
    }
    x = (screenWidth - textWidth(s)) / 2;
    drawText(s, x, 128);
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
        if (xStickMin > joystickX)
            xStickMin = joystickX;
        if (xStickMax < joystickX)
            xStickMax = joystickX;
        if (yStickMin > joystickY)
            yStickMin = joystickY;
        if (yStickMax < joystickY)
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
    writeVoxIni();
    if (picture)
        free(picture);
}

/* What the joystick's buttons do */
void readJoystickButtons(void)
{
    if (joystickActive)
        readJoystickBits();
    if (joystickActive < 4) {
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
    } else {
        if (!joystickButtons) {
            throttleUpButton = 0;
            throttleDownButton = 0;
            fireButton = 0;
            weaponButton = 0;
        }
        if (joystickButtons == buttonFire && !fireButton)
            fireButton = 1;
        if (joystickButtons == buttonThrottleUp && !throttleUpButton)
            throttleUpButton = 1;
        if (joystickButtons == buttonWeapon && !weaponButton)
            weaponButton = 1;
        if (joystickButtons == buttonThrottleDown && !throttleDownButton)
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

void customizeButtons(void)
{
    int i, x, y, key, chosen, button, column;
    void *picture;
    char s[80], *title = "Select button to modify";       /* never shown */
    int x2;

    chosen = 0;
    if (joystickActive < 3)
        joystickActionCount = 4;
    else
        joystickActionCount = 2;
    picture = loadMenuPicture();
    waitNoKey();
    for (;;) {
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        column = screenWidth / 8;
        x = column - 8;
        x2 = column + 40;
        sprintf(s, "Use UP and DOWN to select.  ENTER to change");
        drawText(s, x, 56);
        for (y = 72, i = 0; i < joystickActionCount; i++) {
            sprintf(s, "%s : %s", joystickActionNames[i], joystickButtonNames[*joystickActionButtons[i]]);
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
            chosen++;
            if (chosen >= joystickActionCount)
                chosen = 0;
        }
        if (keys[72]) {
            keys[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = joystickActionCount - 1;
        }
        if (key == 27)
            break;
        if (key == 13) {
            sprintf(s, "Press %s button, or ESC to cancel", joystickActionNames[chosen]);
            y += 8;
            drawText(s, x, y);
            flipFrame();
            waitNoKey();
            button = waitButtonPress();
            if (button != -1)
                *joystickActionButtons[chosen] = button;
            waitNoKey();
        }
    }
    waitNoKey();
    if (picture)
        free(picture);
    writeVoxIni();
}
