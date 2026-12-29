#include <windows.h>
#include <mmsystem.h>
#include "game.h"
/* What Windows 95 has and the header of Windows NT 3.5 does not yet */
#define JOY_X 0x01
#define JOY_Y 0x02
#define JOY_Z 0x04
#define JOY_R 0x08
#define JOY_POV 0x40
#define JOY_BUTTONS 0x80
#define JOY_CENTERED 0x400

typedef struct { DWORD size, flags, x, y, z, r, u, v, buttons, button, pov, reserved1, reserved2; } JOYEX;

/* What Windows 95 tells of a joystick */
typedef struct {
    WORD maker, product;
    char name[32];
    UINT xMin, xMax, yMin, yMax, zMin, zMax, buttonCount, periodMin, periodMax;
    UINT rMin, rMax, uMin, uMax, vMin, vMax, caps, maxAxes, axisCount, maxButtons;
    char registryKey[32], driver[260];
} JOYCAPSEX;

int usePort = 0;
MMRESULT (WINAPI *joyGetPosition)(UINT, JOYEX *) = 0;
HMODULE winmm = 0;
int hatUp, hatLeft, hatRight, hatDown;

/* Windows 95 can tell more of a joystick than Windows NT 3.5 */
void findJoystickCalls(void)
{
    JOYCAPSEX caps;
    int left, right, up, down, rudderLow, rudderHigh, min;

    if (windowsVersion == 0x350)
        joystickActive = 0;
    else if (windowsVersion == 0x300)
        usePort = 1;
    else {
        winmm = GetModuleHandle("winmm.dll");
        if (winmm)
            joyGetPosition = GetProcAddress(winmm, "joyGetPosEx");
    }
    if (joyGetDevCaps(0, (JOYCAPS *)&caps, sizeof caps)) {
        joystickActive = 0;
        return;
    }
    left = caps.xMin;
    right = caps.xMax;
    up = caps.yMin;
    down = caps.yMax;
    min = caps.zMax;
    throttleMax = caps.zMin;
    rudderLow = caps.rMin;
    rudderHigh = caps.rMax;
    if (rudderHigh == rudderLow) {
        rudderActive = 0;
        hasRudder = 0;
    } else
        hasRudder = 1;
    throttleMin = min;
    if (throttleMin == throttleMax && joystickActive == 3)
        joystickActive = 2;
    if (right == left || down == up)
        joystickActive = 0;
    rudderMin = rudderLow;
    rudderMax = rudderHigh;
    xStickMin = left;
    xStickMax = right;
    yStickMin = up;
    yStickMax = down;
    xcenter = (left + right) / 2;
    ycenter = (up + down) / 2;
    rcenter = (rudderLow + rudderHigh) / 2;
    joystickDead = (xcenter + ycenter) / 4;
    rudderDead = rcenter / 2;
    joystickButtonCount = caps.maxButtons;
    if (joystickButtonCount > 8)
        joystickButtonCount = 8;
}

void killStick(void)
{
}

void readJoystick(void)
{
    JOYEX now;
    JOYINFO position;

    if (windowsVersion == 0x350 || !joystickActive)
        return;
    if (joyGetPosition) {
        now.size = sizeof now;
        now.flags = JOY_X | JOY_Y | JOY_Z | JOY_POV | JOY_BUTTONS | JOY_CENTERED;
        if (rudderActive)
            now.flags = JOY_X | JOY_Y | JOY_Z | JOY_R | JOY_POV | JOY_BUTTONS | JOY_CENTERED;
        joyGetPosition(0, &now);
        joystickButtons = now.buttons;
        joystickX = now.x;
        joystickY = now.y;
        joystickThrottle = now.z;
        joystickRudder = now.r;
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
