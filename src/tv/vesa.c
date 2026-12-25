#include "game.h"

/* declared by address */
extern int D_64d3c, D_64d54, D_64d5c, D_7cf70;
extern unsigned char D_7ce44[128];
void drawNavCode(void);

void sub_29b50(void)
{
}

/* The view turns while the keys or the stick's hat ask for it, and comes back */
void pickPlace(void)
{
    int hat;

    if (D_64d3c == 2)
        return;
    drawNavCode();
    hat = (char)(joystickActive > 3);
    if (D_7cf70 == 15 && hat || D_7ce44[74])
        if (D_64d54 >= 0) {
            D_64d54 += fixMul(0x8000, frameTime);
            if (D_64d54 > 0x4000)
                D_64d54 = 0x4000;
        }
    if (D_7cf70 == 7 && hat || D_7ce44[78])
        if (D_64d54 <= 0) {
            D_64d54 -= fixMul(0x8000, frameTime);
            if (D_64d54 < -0x4000)
                D_64d54 = -0x4000;
        }
    if (D_7cf70 == 11 && hat || D_7ce44[83])
        if (D_64d5c >= 0) {
            D_64d5c += fixMul(0x8000, frameTime);
            if (D_64d5c > 0x4000)
                D_64d5c = 0x4000;
        }
    if (D_7cf70 == 3 && hat || D_7ce44[82])
        if (D_64d5c <= 0) {
            D_64d5c -= fixMul(0x8000, frameTime);
            if (D_64d5c < -0x4000)
                D_64d5c = -0x4000;
        }
    if (D_64d54 > 0) {
        D_64d54 -= fixMul(0x4000, frameTime);
        if (D_64d54 < 0)
            D_64d54 = 0;
    }
    if (D_64d54 < 0) {
        D_64d54 += fixMul(0x4000, frameTime);
        if (D_64d54 > 0)
            D_64d54 = 0;
    }
    if (D_64d5c > 0) {
        D_64d5c -= fixMul(0x4000, frameTime);
        if (D_64d5c < 0)
            D_64d5c = 0;
    }
    if (D_64d5c < 0) {
        D_64d5c += fixMul(0x4000, frameTime);
        if (D_64d5c > 0)
            D_64d5c = 0;
    }
}
