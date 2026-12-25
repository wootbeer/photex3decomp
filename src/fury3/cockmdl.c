#include "game.h"

/* declared by address */
extern int shield, throttle, goalDistance, chaseView, cockpitMode, shipPitch, shipBank, shipHeading, windowsVersion, joystickButtons,
    hatUp, hatDown, hatLeft, hatRight;
extern char weaponText[], goalText[];
extern unsigned char keys[128];
void freeModel();
void drawBrightText();
int setModelPlace();
void pushTurnedMatrix();
void popMatrix();
void drawModel();
void drawNavTarget();
void drawNavCode();

typedef struct { int command; VEC at; } PLACE;

int *cockpitModel, *simpleCockpitModel;
int lookPitch, lookHeading;

void loadCockpitModels(void)
{
    cockpitModel = loadModel("cockmdl.bin");
    simpleCockpitModel = loadModel("cocksimp.bin");
}

void freeCockpitModels(void)
{
    freeModel(cockpitModel);
    cockpitModel = 0;
}

void showCockpitText(int x, int y)
{
    char s[40];

    mulDiv(shield, 100, 65535);
    mulDiv(throttle, 100, 65535);
    sprintf(s, "Distance : %d  Weapon: %s", goalDistance, weaponText);
    drawBrightText(s, x, y);
    y += 8;
    sprintf(s, "Objective: %s", goalText);
    drawBrightText(s, x, y);
}

/* The cockpit, which is a model here. The view turns while the keys or the stick's hat ask for it, and comes back */
void lookAround(void)
{
    PLACE at;
    int hat;

    if (!chaseView && cockpitMode == 1) {
        at.at.x = ship.x;
        at.at.y = ship.y;
        at.at.z = ship.z;
        setModelPlace(&at);
        pushTurnedMatrix(shipPitch, shipBank, shipHeading, 0, 0, 0);
        pushTurnedMatrix(2048, 0, 0, 0, 0, 512);
        if (lookPitch || lookHeading)
            drawModel(cockpitModel);
        else
            drawModel(simpleCockpitModel);
        drawNavTarget();
        popMatrix();
        popMatrix();
    }
    if (cockpitMode != 2)
        drawNavCode();
    if (chaseView) {
        lookHeading = 0;
        lookPitch = 0;
        return;
    }
    hat = joystickActive >= 3;
    if (windowsVersion >= 0x400)
        hat = 0;
    if (joystickButtons == 15 && hat || keys[74] || hatUp)
        if (lookPitch >= 0) {
            lookPitch += fixMul(0x8000, frameTime);
            if (lookPitch > 0x4000)
                lookPitch = 0x4000;
        }
    if (joystickButtons == 7 && hat || keys[78] || hatDown)
        if (lookPitch <= 0) {
            lookPitch -= fixMul(0x8000, frameTime);
            if (lookPitch < -0x4000)
                lookPitch = -0x4000;
        }
    if (joystickButtons == 11 && hat || keys[83] || hatRight)
        if (lookHeading >= 0) {
            lookHeading += fixMul(0x8000, frameTime);
            if (lookHeading > 0x4000)
                lookHeading = 0x4000;
        }
    if (joystickButtons == 3 && hat || keys[82] || hatLeft)
        if (lookHeading <= 0) {
            lookHeading -= fixMul(0x8000, frameTime);
            if (lookHeading < -0x4000)
                lookHeading = -0x4000;
        }
    if (lookPitch > 0) {
        lookPitch -= fixMul(0x4000, frameTime);
        if (lookPitch < 0)
            lookPitch = 0;
    }
    if (lookPitch < 0) {
        lookPitch += fixMul(0x4000, frameTime);
        if (lookPitch > 0)
            lookPitch = 0;
    }
    if (lookHeading > 0) {
        lookHeading -= fixMul(0x4000, frameTime);
        if (lookHeading < 0)
            lookHeading = 0;
    }
    if (lookHeading < 0) {
        lookHeading += fixMul(0x4000, frameTime);
        if (lookHeading > 0)
            lookHeading = 0;
    }
}
