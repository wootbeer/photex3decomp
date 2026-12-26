/* The mouse only works the menu; nothing is left of flying with it */
#include "game.h"

int mouseQueueEnd = 0, mouseQueueStart = 0, mouseEventX = 0, mouseEventY = 0, mouseEventButtons = 0, mouseEventMoveX = 0,
    mouseEventMoveY = 0;
int mouseLimitX, mouseLimitY;

/* The last 32 presses; nothing uses them */
typedef struct { int x, y, buttons, moveX, moveY; } MOUSEEVENT;
MOUSEEVENT mouseQueue[32];

void initMouse(void)
{
}

void killMouse(void)
{
}

void readMouse(void)
{
}

void displayMouse(void)
{
}

void clearMouseButtons(void)
{
}

void setMousePosition(int x, int y)
{
}

VEC mouseMickeys(void)
{
}
