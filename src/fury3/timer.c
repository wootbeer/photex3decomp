#include <windows.h>
#include <mmsystem.h>

void waitIdle(void);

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
int readTimer(void)
{
    return timeGetTime() * (18 * 65536 / 1000.0);
}

int clearKeyBuffer(void)
{
    pressedKey = 0;
    return 0;
}

int readKey(void)
{
    int key;

    while (!pressedKey)
        waitIdle();
    key = pressedKey;
    pressedKey = 0;
    return key;
}

int keyWaiting(void)
{
    return pressedKey != 0;
}

unsigned char readScanCode(void)
{
    return scanCode;
}

void setPressedKey(int key)
{
    pressedKey = key;
}

void setScanCode(int code)
{
    scanCode = code;
}

int readJoystickNow(void)
{
    readJoystickBits();
    return readJoystickButtons();
}
