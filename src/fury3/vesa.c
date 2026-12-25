#include "game.h"

void waitIdle(void);

extern int windowsVersion, viewLeft, viewRight, viewTop, viewBottom;
extern unsigned char *frameBuffer, *rows[], lightTable[];
extern int *depthBuffer, *depthLines[];

/* Before Windows NT 3.5 and 95 only one program runs at a time, so others get their turn here */
void fillWindow(int color)
{
    int y, width;

    if (windowsVersion < 0x350)
        waitIdle();
    width = viewRight - viewLeft + 1;
    color = lightTable[color & 255];
    color = (((((color << 8) + color) << 8) + color) << 8) + color;
    for (y = viewTop; y <= viewBottom; y++)
        memset(rows[y] + viewLeft, color, width);
    if (windowsVersion < 0x350)
        waitIdle();
}

void clearFrame(void)
{
    if (windowsVersion < 0x350)
        waitIdle();
    memset(frameBuffer, lightTable[0], screenHeight * screenWidth);
    if (windowsVersion < 0x350)
        waitIdle();
}

void clearDepthBuffer(void)
{
    if (windowsVersion < 0x350)
        waitIdle();
    memset(depthBuffer, 0, screenHeight * screenWidth * 4);
    if (windowsVersion < 0x350)
        waitIdle();
}

void clearDepthRectangle(int x1, int x2, int y1, int y2)
{
    int y, width;

    width = x2 - x1 + 1;
    if (width < 1 || width > screenWidth)
        fatalError("Bad z span!");
    for (y = y1; y <= y2; y++)
        memset(depthLines[y] + x1, 0, width * 4);
    if (windowsVersion < 0x350)
        waitIdle();
}
