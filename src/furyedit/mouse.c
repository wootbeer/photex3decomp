/* The mouse of the editor: the clicks that AppWndProc puts in a queue. The rest is as empty as in Fury3 */
#include "game.h"

int mouseQueueEnd = 0, mouseQueueStart = 0, mouseEventX = 0, mouseEventY = 0, mouseEventButtons = 0, mouseEventMoveX = 0,
    mouseEventMoveY = 0;
int mouseLimitX, mouseLimitY;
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
    mouseQueueEnd = mouseQueueStart = 0;
}

void setMousePosition(int x, int y)
{
}

VEC mouseMickeys(void)
{
}
