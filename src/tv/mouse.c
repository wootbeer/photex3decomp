#include "game.h"
#include "double.h"

int mouseMoveX, mouseMoveY, mouseLimitX, mouseLimitY;
/* declared by address */
extern int mouseFound, mouseX, mouseY, mouseButtons, viewBottom, viewTop, viewRight, viewLeft, penColor;
int mouseQueueEnd = 0, mouseQueueStart = 0, mouseEventX = 0, mouseEventY = 0, mouseEventButtons = 0, mouseEventMoveX = 0,
    mouseEventMoveY = 0, mouseCrossColor = 32, mouseCrossStep = 1;
void initMouse();
void drawPixel();

extern unsigned char keys[128];

void setMouse(int x, int y);
#pragma aux setMouse = "mov eax,4" "int 33h" parm [ecx] [edx] modify [eax ebx ecx edx esi edi];

/* The last 32 presses; nothing reads them */
typedef struct { int x, y, buttons, moveX, moveY; } MOUSEEVENT;
MOUSEEVENT mouseQueue[32];

void __loadds __far mouseEvent(int events, int buttons, int x, int y, int moveX, int moveY);
#pragma aux mouseEvent parm [eax] [ebx] [ecx] [edx] [esi] [edi];
void setMouseSense(void);

/* Keeps memory from being swapped out */
int lockMemory(void *memory, unsigned size)
{
    union REGS r;
    unsigned address = (unsigned)memory;

    r.w.bx = address >> 16;
    r.w.si = size >> 16;
    r.w.di = size;
    r.w.ax = 0x600;
    r.w.cx = address;
    int386(0x31, &r, &r);
    return r.x.cflag == 0;
}

void mouseEventEnd(void)
{
}

/* The mouse driver calls this at each movement and press */
void __loadds __far mouseEvent(int events, int buttons, int x, int y, int moveX, int moveY)
{
    buttons &= 0xffff;
    x &= 0xffff;
    y &= 0xffff;
    if (buttons && buttons != mouseButtons) {
        mouseQueue[mouseQueueEnd].x = x / 2;
        mouseQueue[mouseQueueEnd].y = y;
        mouseQueue[mouseQueueEnd].buttons = buttons;
        mouseQueue[mouseQueueEnd].moveX = moveX;
        mouseQueue[mouseQueueEnd].moveY = moveY;
        mouseQueueEnd = (mouseQueueEnd + 1) & 31;
    }
    mouseEventX = x / 2;
    mouseEventY = y;
    mouseEventButtons = buttons;
    mouseEventMoveX = moveX;
    mouseEventMoveY = moveY;
}

void initMouse(void)
{
    struct SREGS s;
    union REGS out;
    union REGS in;
    union REGS out2;
    union REGS in2;

    segread(&s);
    in.w.ax = 0;
    int386(0x33, &in, &out);
    if ((out.x.eax & 0xffff) == 0xffff) {
        mouseFound = 1;
        if (!lockMemory(mouseEvent, (char *)mouseEventEnd - (char *)mouseEvent))
            printf("Unable to lock mouse\n");
        in.w.ax = 7;
        in.w.cx = 0;
        in.w.dx = screenWidth - 1;
        int386(0x33, &in, &out);
        in.w.ax = 8;
        in.w.cx = 0;
        in.w.dx = screenHeight - 1;
        int386(0x33, &in, &out);
        mouseLimitX = screenWidth;
        mouseLimitY = screenHeight;
        in.w.ax = 12;
        in.w.cx = 0xffff;
        in.x.edx = FP_OFF(mouseEvent);
        s.es = FP_SEG(mouseEvent);
        int386x(0x33, &in, &out, &s);
        in2.w.ax = 15;
        in2.w.cx = mouseSenseX;
        in2.w.dx = mouseSenseY;
        int386(0x33, &in2, &out2);
    } else
        mouseControl = 0;
}

void killMouse(void)
{
    union REGS in, out;

    if (mouseFound) {
        in.w.ax = 0;
        int386(0x33, &in, &out);
    }
}

void setMouseSense(void)
{
    union REGS in, out;

    in.w.ax = 15;
    in.w.cx = mouseSenseX;
    in.w.dx = mouseSenseY;
    int386(0x33, &in, &out);
}

void readMouse(void)
{
    mouseButtons = mouseEventButtons;
    mouseMoveX = mouseEventMoveX;
    mouseMoveY = mouseEventMoveY;
    mouseX = mouseEventX;
    mouseY = mouseEventY;
    if (mouseX > screenWidth - 1)
        mouseX = screenWidth - 1;
    if (mouseY > screenHeight - 1)
        mouseY = screenHeight - 1;
}

void drawPixelInWindow(int x, int y)
{
    if (x > viewLeft && y > viewTop && x < viewRight && y < viewBottom)
        drawPixel(x, y);
}

/* Draws the cross, brighter and darker in turn */
void displayMouse(void)
{
    int i, x, y;

    x = mouseX;
    if (screenWidth == 640)
        x *= 2;
    mouseCrossColor += mouseCrossStep;
    if (mouseCrossColor > 63) {
        mouseCrossStep = -1;
        mouseCrossColor--;
    }
    if (mouseCrossColor < 32) {
        mouseCrossStep = 1;
        mouseCrossColor++;
    }
    penColor = mouseCrossColor;
    for (i = -5; i <= 5; i++) {
        y = mouseY + i;
        if (x > viewLeft && y > viewTop && x < viewRight && y < viewBottom)
            drawPixel(x, y);
    }
    for (i = -5; i <= 5; i++) {
        y = mouseY;
        if (x + i > viewLeft && y > viewTop && x + i < viewRight && y < viewBottom)
            drawPixel(x + i, y);
    }
}

void clearMouseButtons(void)
{
    mouseQueueStart = 0;
    mouseQueueEnd = 0;
}

/* Puts the mouse somewhere */
void setMousePosition(int x, int y)
{
    setMouse(x, y);
    mouseEventY = y;
    mouseEventX = x;
    mouseY = y;
    mouseX = x;
}

VEC mouseMickeys(void)
{
    union REGS r;
    VEC moved;

    r.x.eax = 11;
    int386(0x33, &r, &r);
    moved.x = r.x.ecx;
    moved.y = r.x.edx;
    return moved;
}
