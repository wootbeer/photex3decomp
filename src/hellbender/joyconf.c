#include "game.h"

static int lastButtons;

void centerText(char *text, int y)
{
    int x = (screenWidth - textWidth(text)) / 2;

    drawText(text, x, y);
}

void showJoystickValues(void)
{
    char s[80];
    int i;

    sprintf(s, "%4d,%4d,%4d,%4x", joystickX, joystickY, joystickThrottle, joystickButtons);
    for (i = 0; i < strlen(s); i++)
        if (s[i] == ' ')
            s[i] = '0';
    centerText(s, 112);
    flipFrame();
}

void joystickCalibrate(void)
{
    void *picture;
    int done;

    picture = loadMenuPicture();
    if (picture)
        memcpy(frameBuffer, picture, 64000);
    else
        clearFrame();
    waitNoKey();
    centerText("Joystick/Gamepad Calibration", 35);
    centerText("Center joystick, press a button", 49);
    flipFrame();
    done = 0;
    while (!done) {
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
    done = 0;
    while (joystickButtons && !done) {
        initKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    centerText("Move joystick to all extremeties.", 63);
    centerText("Press button when done", 70);
    flipFrame();
    xStickMin = 0x7fffffff;
    xStickMax = 0x80000000;
    yStickMin = 0x7fffffff;
    yStickMax = 0x80000000;
    done = 0;
    while (!done) {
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
    done = 0;
    while (joystickButtons && !done) {
        initKeyBuffer();
        showJoystickValues();
        readJoystick();
        if (keys[1]) {
            joystickActive = 0;
            return;
        }
    }
    if (joystickActive >= 3) {
        centerText("Set throttle to min, press button", 84);
        flipFrame();
        done = 0;
        while (!done) {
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
        done = 0;
        while (joystickButtons && !done) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        centerText("Set throttle to max, press button", 98);
        flipFrame();
        done = 0;
        while (!done) {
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
        done = 0;
        while (joystickButtons && !done) {
            initKeyBuffer();
            readJoystick();
            showJoystickValues();
            if (keys[1]) {
                joystickActive = 0;
                return;
            }
        }
        if (rudderActive) {
            centerText("Move rudder to extemes, center, then press button", 105);
            flipFrame();
            rudderMin = 0x7fffffff;
            rudderMax = 0x80000000;
            done = 0;
            while (!done) {
                initKeyBuffer();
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
            playSFX("laser.wav");
            done = 0;
            while (joystickButtons && !done) {
                initKeyBuffer();
                readJoystick();
                showJoystickValues();
                if (keys[1]) {
                    joystickActive = 0;
                    return;
                }
            }
        }
    }
    initKeyBuffer();
    writeIni();
    if (picture)
        free(picture);
}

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
