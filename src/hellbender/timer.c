#include <windows.h>
#include <mmsystem.h>
#include "game.h"

extern HWND window;

int keysOut = 0, keysIn = 0, lastKey = 0;       /* where the next key is taken from and put into the queue */
int plainTimer = 0;

int scanCode;
int keyQueue[20];

static double timerRate;
static LARGE_INTEGER timerCount, timerFrequency;

void startTimer(void)
{
    if (QueryPerformanceFrequency(&timerFrequency) == TRUE) {
        plainTimer = 1;
        if (timeBeginPeriod(1))
            if (MessageBox(window, "Unable to set timer", programName, MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
                quitFlag = 1;
    } else
        timerRate = timerFrequency.HighPart * 4294967296.0 + timerFrequency.LowPart;
}

void stopTimer(void)
{
    timeEndPeriod(1);
}

/* The time in 65536ths of an 18th of a second, as the PC's timer counts it */
int getTime(void)
{
    if (plainTimer)
        return timeGetTime() * (18 * 65.536);
    QueryPerformanceFrequency(&timerCount);
    return (timerCount.HighPart * 4294967296.0 + timerCount.LowPart) / timerRate * 65536.0;
}

int clearKeyBuffer(void)
{
    if (!typingMessage)
        keysOut = keysIn = lastKey = 0;
    return 0;
}

char getKey(void)
{
    int key;

    key = 0;
    while (keysIn == keysOut && !quitFlag)
        waitIdle();
    if (keysIn != keysOut) {
        key = keyQueue[keysOut];
        keysOut++;
        if (keysOut >= 20)
            keysOut = 0;
    }
    return key;
}

int keyWaiting(void)
{
    if (keysIn == keysOut)
        waitIdle();
    return keysIn != keysOut;
}

unsigned char getKeyScan(void)
{
    return scanCode;
}

/* A key that was typed. If the queue is full the oldest one is lost */
void setPressedKey(int key)
{
    keyQueue[keysIn] = key;
    keysIn++;
    if (keysIn >= 20)
        keysIn = 0;
    if (keysIn == keysOut) {
        keysOut++;
        if (keysOut >= 20)
            keysOut = 0;
    }
}

void setScanCode(int code)
{
    scanCode = code;
}
