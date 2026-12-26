#include "game.h"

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
    drawCentered(s, 112);
    flipFrame();
}

void calibrateJoystick(void)
{
    void *p;
    int done;

    p = loadMenuPicture();
    if (p)
        memcpy(frameBuffer, p, 64000);
    else
        clearFrame();
    waitNoKey();
    drawCentered("Joystick/Gamepad Calibration", 35);
    drawCentered("Center joystick, press a button", 49);
    flipFrame();
    done = 0;
    while (!done) {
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
    done = 0;
    while (joystickButtons && !done) {
        clearKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    drawCentered("Move joystick to all extremeties.", 63);
    drawCentered("Press button when done", 70);
    flipFrame();
    xStickMin = 0x7fffffff;
    xStickMax = 0x80000000;
    yStickMin = 0x7fffffff;
    yStickMax = 0x80000000;
    done = 0;
    while (!done) {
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
    done = 0;
    while (joystickButtons && !done) {
        clearKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    if (joystickActive >= 3) {
        drawCentered("Set throttle to min, press button", 84);
        flipFrame();
        done = 0;
        while (!done) {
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
        throttleMin = joystickThrottle;
        playSound("laser.wav");
        done = 0;
        while (joystickButtons && !done) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        drawCentered("Set throttle to max, press button", 98);
        flipFrame();
        done = 0;
        while (!done) {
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
        throttleMax = joystickThrottle;
        playSound("laser.wav");
        done = 0;
        while (joystickButtons && !done) {
            clearKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        if (rudderActive) {
            drawCentered("Move rudder to extemes, center, then press button", 105);
            flipFrame();
            rudderMin = 0x7fffffff;
            rudderMax = 0x80000000;
            done = 0;
            while (!done) {
                clearKeyBuffer();
                readJoystick();
                showJoystickValues();
                if (keys[1]) {
                    joystickActive = 0;
                    return;
                }
                if (joystickRudder < rudderMin)
                    rudderMin = joystickRudder;
                if (joystickRudder > rudderMax)
                    rudderMax = joystickRudder;
                if (joystickButtons)
                    break;
            }
            rcenter = joystickRudder;
            playSound("laser.wav");
            done = 0;
            while (joystickButtons && !done) {
                clearKeyBuffer();
                readJoystick();
                showJoystickValues();
                if (keys[1]) {
                    joystickActive = 0;
                    return;
                }
            }
        }
    }
    clearKeyBuffer();
    writeIni();
    if (p)
        free(p);
}

int lastButtons;

/* What the joystick's buttons do: each stands for a key */
void readJoystickButtons(void)
{
    int i, now, last;

    now = joystickButtons;
    last = lastButtons;
    for (i = 0; i < 8; i++) {
        if ((now ^ last) & 1)
            keys[*buttonKeys[(&buttonFunction0)[i]]] = now & 1;
        now >>= 1;
        last >>= 1;
    }
    lastButtons = joystickButtons;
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
