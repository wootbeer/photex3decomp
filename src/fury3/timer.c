#include <windows.h>
#include <mmsystem.h>
#include "game.h"

int pressedKey = 0;
int scanCode;

void startTimer(void)
{
    timeBeginPeriod(1);
}

void stopTimer(void)
{
    timeEndPeriod(1);
}

/* The time in 65536ths of an 18th of a second, as the PC's timer counts it */
int getTime(void)
{
    return timeGetTime() * (65536 / 1000.0 * 18);
}

int initKeyBuffer(void)
{
    pressedKey = 0;
    return 0;
}

int getKey(void)
{
    int key;

    while (!pressedKey)
        waitIdle();
    key = pressedKey;
    pressedKey = 0;
    return key;
}

int keyPressed(void)
{
    return pressedKey != 0;
}

unsigned char getKeyScan(void)
{
    return scanCode;
}

void bufferKey(int key)
{
    pressedKey = key;
}

void bufferScan(int scan)
{
    scanCode = scan;
}

int readJoystickNow(void)
{
    readJoystickBits();
    return readJoystickButtons();
}
