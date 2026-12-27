#include "game.h"

/* declared by address */
extern int cockpitMode, lookPitch, lookHeading, joystickButtons;
extern unsigned char keys[128];
void drawNavCode(void);

void closeCockpit(void)
{
}

/* The view turns while the keys or the stick's hat ask for it, and comes back */
void lookAround(void)
{
    int hat;

    if (cockpitMode == 2)
        return;
    drawNavCode();
    hat = (char)(joystickActive > 3);
    if (joystickButtons == 15 && hat || keys[74])
        if (lookPitch >= 0) {
            lookPitch += fixMul(0x8000, frameTime);
            if (lookPitch > 0x4000)
                lookPitch = 0x4000;
        }
    if (joystickButtons == 7 && hat || keys[78])
        if (lookPitch <= 0) {
            lookPitch -= fixMul(0x8000, frameTime);
            if (lookPitch < -0x4000)
                lookPitch = -0x4000;
        }
    if (joystickButtons == 11 && hat || keys[83])
        if (lookHeading >= 0) {
            lookHeading += fixMul(0x8000, frameTime);
            if (lookHeading > 0x4000)
                lookHeading = 0x4000;
        }
    if (joystickButtons == 3 && hat || keys[82])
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
