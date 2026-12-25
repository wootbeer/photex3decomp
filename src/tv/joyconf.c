/* wcc386 /4s /oe=20 /onatx /fpi87 /fp3 */
#include "game.h"

/* declared by address */
extern int D_684c8, D_7cf38, D_7cf3c, D_7cf40, D_7cf44, D_7cf60, D_7cf68, D_7cf70, D_7cf74;
int drawText();
int sub_137d2();
int sub_14c90();
int sub_22af0();
int sub_22b7d();
int sub_29730();
int textWidth();
int waitKey();
int writeVoxIni();

#pragma function(strlen, memcpy);

extern char D_7ce44[128], *D_684cc[], *D_684ec[];
extern int *D_684dc[];
extern void *D_7cfd0;
void *sub_2db10(void);

void drawCentered(char *s, int y)
{
    int x = (D_64da0 - textWidth(s)) / 2;

    drawText(s, x, y);
}

void showJoystickValues(void)
{
    char s[80];
    int i, c, x;

    sprintf(s, "%4d,%4d,%4d,%4x", D_7cf68, D_7cf60, D_7cf74, D_7cf70);
    for (i = 0; i < (int)strlen(s); i++) {
        c = s[i];
        if (c == ' ')
            s[i] = '0';
    }
    x = (D_64da0 - textWidth(s)) / 2;
    drawText(s, x, 128);
    flipFrame();
}

void calibrateJoystick(void)
{
    void *p;
    int y;

    p = sub_2db10();
    if (p)
        memcpy(D_7cfd0, p, 64000);
    else
        clearFrame();
    waitKey();
    drawCentered("Joystick/Gamepad Calibration", 40);
    y = 56;
    drawCentered("Center joystick, press a button", y);
    flipFrame();
    for (;;) {
        sub_13792();
        sub_22af0();
        showJoystickValues();
        if (D_7ce44[1]) {
            joystickActive = 0;
            return;
        }
        if (D_7cf70)
            break;
    }
    xcenter = D_7cf68;
    ycenter = D_7cf60;
    sub_29730("laser.wav");
    while (D_7cf70) {
        sub_13792();
        showJoystickValues();
        sub_22af0();
        if (D_7ce44[1]) {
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
        sub_13792();
        sub_22af0();
        showJoystickValues();
        if (xStickMin > D_7cf68)
            xStickMin = D_7cf68;
        if (xStickMax < D_7cf68)
            xStickMax = D_7cf68;
        if (yStickMin > D_7cf60)
            yStickMin = D_7cf60;
        if (yStickMax < D_7cf60)
            yStickMax = D_7cf60;
        if (D_7ce44[1]) {
            joystickActive = 0;
            return;
        }
        if (D_7cf70)
            break;
    }
    sub_29730("laser.wav");
    while (D_7cf70) {
        sub_13792();
        showJoystickValues();
        sub_22af0();
        if (D_7ce44[1]) {
            joystickActive = 0;
            return;
        }
    }
    if (joystickActive >= 3) {
        drawCentered("Set throttle to min, press button", y);
        y += 16;
        flipFrame();
        for (;;) {
            sub_13792();
            sub_22af0();
            showJoystickValues();
            if (D_7ce44[1]) {
                joystickActive = 0;
                return;
            }
            if (D_7cf70)
                break;
        }
        throttleMin = D_7cf74;
        sub_29730("laser.wav");
        while (D_7cf70) {
            sub_13792();
            sub_22af0();
            showJoystickValues();
            if (D_7ce44[1]) {
                joystickActive = 0;
                return;
            }
        }
        drawCentered("Set throttle to max, press button", y);
        flipFrame();
        for (;;) {
            sub_13792();
            sub_22af0();
            showJoystickValues();
            if (D_7ce44[1]) {
                joystickActive = 0;
                return;
            }
            if (D_7cf70)
                break;
        }
        throttleMax = D_7cf74;
        sub_29730("laser.wav");
        while (D_7cf70) {
            sub_13792();
            sub_22af0();
            showJoystickValues();
            if (D_7ce44[1]) {
                joystickActive = 0;
                return;
            }
        }
    }
    sub_13792();
    writeVoxIni();
    if (p)
        free(p);
}

/* What the joystick's buttons do */
void sub_339a0(void)
{
    if (joystickActive)
        sub_22b7d();
    if (joystickActive < 4) {
        if (!(D_7cf70 & buttonFire))
            D_7cf40 = 0;
        if (!(D_7cf70 & buttonThrottleUp))
            D_7cf3c = 0;
        if (!(D_7cf70 & buttonWeapon))
            D_7cf38 = 0;
        if (!(D_7cf70 & buttonThrottleDown))
            D_7cf44 = 0;
        if (D_7cf70 & buttonFire && !D_7cf40)
            D_7cf40 = 1;
        if (D_7cf70 & buttonThrottleUp && !D_7cf3c)
            D_7cf3c = 1;
        if (D_7cf70 & buttonWeapon && !D_7cf38)
            D_7cf38 = 1;
        if (D_7cf70 & buttonThrottleDown && !D_7cf44)
            D_7cf44 = 1;
    } else {
        if (!D_7cf70) {
            D_7cf3c = 0;
            D_7cf44 = 0;
            D_7cf40 = 0;
            D_7cf38 = 0;
        }
        if (D_7cf70 == buttonFire && !D_7cf40)
            D_7cf40 = 1;
        if (D_7cf70 == buttonThrottleUp && !D_7cf3c)
            D_7cf3c = 1;
        if (D_7cf70 == buttonWeapon && !D_7cf38)
            D_7cf38 = 1;
        if (D_7cf70 == buttonThrottleDown && !D_7cf44)
            D_7cf44 = 1;
    }
}

/* Waits for a button of the joystick, or -1 for ESC */
int sub_33b20(void)
{
    sub_22af0();
    while (D_7cf70) {
        sub_22af0();
        sub_137d2();
    }
    D_7cf70 = 0;
    waitKey();
    while (!D_7cf70) {
        sub_22af0();
        sub_137d2();
        if (D_7ce44[1])
            return -1;
        switch ((unsigned)D_7cf70) {
        case 0:
        case 1:
        case 2:
        case 4:
        case 8:
            break;
        default:
            D_7cf70 = 0;
        }
    }
    return D_7cf70;
}

void customizeButtons(void)
{
    char s[80];
    int i, x, x2, y, key, chosen, button;
    void *picture;

    chosen = 0;
    if (joystickActive < 3)
        D_684c8 = 4;
    else
        D_684c8 = 2;
    picture = sub_2db10();
    waitKey();
    for (;;) {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        i = D_64da0 / 8;
        x = i - 8;
        x2 = i + 40;
        sprintf(s, "Use UP and DOWN to select.  ENTER to change");
        drawText(s, x, 56);
        y = 72;
        for (i = 0; i < D_684c8; i++) {
            sprintf(s, "%s : %s", D_684cc[i], D_684ec[*D_684dc[i]]);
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
            if (chosen >= D_684c8)
                chosen = 0;
        }
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = D_684c8 - 1;
        }
        if (key == 27)
            break;
        if (key == 13) {
            sprintf(s, "Press %s button, or ESC to cancel", D_684cc[chosen]);
            y += 8;
            drawText(s, x, y);
            flipFrame();
            waitKey();
            button = sub_33b20();
            if (button != -1)
                *D_684dc[chosen] = button;
            waitKey();
        }
    }
    waitKey();
    if (picture)
        free(picture);
    writeVoxIni();
}
