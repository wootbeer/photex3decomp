#include <windows.h>
#include <mmsystem.h>
#include "game.h"
/* What Windows 95 has and the header of Windows NT 3.5 does not yet */
#define JOY_X 0x01
#define JOY_Y 0x02
#define JOY_Z 0x04
#define JOY_POV 0x40
#define JOY_BUTTONS 0x80
#define JOY_CENTERED 0x400
#define HAS_Z 1
#define HAS_POV 0x10

typedef struct { DWORD size, flags, x, y, z, r, u, v, buttons, button, pov, reserved1, reserved2; } JOYEX;

void readJoystickPort();
void readPortButtons();

int hasHat = 0, usePort = 0;
MMRESULT (WINAPI *joyGetPosition)(UINT, JOYEX *) = 0;
HMODULE winmm = 0;
static int joystickFlags;

int hatUp, hatLeft, hatRight, hatDown;

/* Asks Windows what joystick there is, and how far its axes go */
void findJoystickCalls(void)
{
    JOYCAPS caps;
    int error, right, up, left, down, max, min;

    if (windowsVersion == 0x350)
        joystickActive = 0;
    else if (windowsVersion == 0x300)
        usePort = 1;
    else {
        winmm = GetModuleHandle("winmm.dll");
        if (winmm)
            joyGetPosition = (void *)GetProcAddress(winmm, "joyGetPosEx");
    }
    memset(&caps, 0, sizeof caps);
    error = joyGetDevCaps(0, &caps, sizeof caps);
    joystickFlags = JOY_X | JOY_Y | JOY_BUTTONS | JOY_CENTERED;
    if (caps.wCaps & HAS_Z)
        joystickFlags |= JOY_Z;
    if (caps.wCaps & HAS_POV) {
        hasHat = 1;
        joystickFlags |= JOY_POV;
    }
    if (error) {
        usePort = 1;
        return;
    }
    left = caps.wXmin;
    right = caps.wXmax;
    up = caps.wYmin;
    down = caps.wYmax;
    max = caps.wZmax;
    min = caps.wZmin;
    throttleMin = max;
    throttleMax = min;
    if (min == max && joystickActive == 3)
        joystickActive = 2;
    if (left == right || down == up)
        joystickActive = 0;
    xStickMax = right;
    yStickMin = up;
    yStickMax = down;
    xStickMin = left;
    xcenter = (right + left) / 2;
    ycenter = (up + down) / 2;
    joystickDead = (xcenter + ycenter) / 4;
}

void killStick(void)
{
}

void readJoystick(void)
{
    JOYEX now;
    JOYINFO position;
    int i, x, y, throttle;

    if (windowsVersion == 0x350 || !joystickActive)
        return;
    if (usePort) {
        x = y = throttle = 0;
        for (i = 0; i < 8; i++) {
            readJoystickPort();
            x += joystickX;
            y += joystickY;
            throttle += joystickThrottle;
        }
        joystickX = x / 8;
        joystickY = y / 8;
        joystickThrottle = throttle / 8;
        return;
    }
    if (joyGetPosition) {
        now.size = sizeof now;
        now.flags = joystickFlags;
        joyGetPosition(0, &now);
        joystickButtons = now.buttons;
        joystickX = now.x;
        joystickY = now.y;
        joystickThrottle = now.z;
        if (hasHat)
            switch (now.pov) {
            case 0:
                hatUp = 1;
                break;
            case 9000:
                hatRight = 1;
                break;
            case 18000:
                hatDown = 1;
                break;
            case 27000:
                hatLeft = 1;
                break;
            default:
                hatRight = hatLeft = hatDown = hatUp = 0;
            }
        return;
    }
    joyGetPos(0, &position);
    joystickButtons = position.wButtons;
    joystickX = position.wXpos;
    joystickY = position.wYpos;
    joystickThrottle = position.wZpos;
}

void readJoystickBits(void)
{
    if (windowsVersion != 0x350) {
        if (usePort)
            readPortButtons();
        else
            readJoystick();
    }
}
