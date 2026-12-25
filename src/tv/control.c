#include "game.h"

/* declared by address */
extern int throttle, deadTime, speedRight, speedUp, speedForward, turnPitch, turnBank, turnHeading, rollRightHeld, leftHeld, rollLeftHeld, rightHeld,
    upHeld, downHeld;
void moveMouse();

void resetControls(void)
{
    speedRight = 0;
    speedUp = 0;
    speedForward = 0;
    turnPitch = 0;
    turnBank = 0;
    turnHeading = 0;
    deadTime = 0;
    upHeld = 0;
    downHeld = 0;
    leftHeld = 0;
    rightHeld = 0;
    rollLeftHeld = 0;
    rollRightHeld = 0;
    throttle = 32768;
    if (mouseControl)
        moveMouse(screenWidth / 2, screenHeight / 2);
}
