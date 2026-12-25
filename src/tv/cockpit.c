#include "game.h"

/* declared by address */
extern int goalCount, currentGoal, spanCount, statusTime, playerCount, penColor, currentWeapon;
void loadPalette();
void drawLine();
void drawBrightText();
void loadLightTable();
void askClear();
void copyCockpit();
int textWidth();
void freeCockpit();

extern struct { int start, end; } cockpitSpans[];
extern unsigned char cockpitPicture[], *frameBuffer;

extern char keys[128], goalText[], goalCode[], *weaponNames[], *weaponCodes[];
extern struct { VEC at; int kind, unknown[37]; } goals[];

/* A bar that goes from one colour to another */
void drawBar(int x, int y, int n, int color, int to)
{
    int i, step;
    unsigned char *p;

    if (n) {
        p = rows[y] + x;
        step = (to - color) / n;
        if (y & 1) {
            for (i = 0; i < n; i += 2) {
                *p++ = lightTable[color >> 16];
                color += step;
                *p++ = lightTable[color + 32768 >> 16];
                color += step;
            }
        } else {
            for (i = 0; i < n; i += 2) {
                *p++ = lightTable[color + 32768 >> 16];
                color += step;
                *p++ = lightTable[color >> 16];
                color += step;
            }
        }
    }
}

void fillRectangle(int x1, int y1, int x2, int y2, int color)
{
    int i;
    unsigned char *p;

    if (x1 < 0)
        x1 = 0;
    if (x1 >= screenWidth)
        x1 = screenWidth - 1;
    if (x2 < 0)
        x2 = 0;
    if (x2 >= screenWidth)
        x2 = screenWidth - 1;
    if (y1 < 0)
        y1 = 0;
    if (y1 >= screenHeight)
        y1 = screenHeight - 1;
    if (y2 < 0)
        y2 = 0;
    if (y2 >= screenHeight)
        y2 = screenHeight - 1;
    for (i = y1; i <= y2; i++) {
        p = rows[i] + x1;
        memset(p, lightTable[color], x2 - x1 + 1);
    }
}

void drawBox(int x1, int y1, int x2, int y2, int color, int border)
{
    fillRectangle(x1, y1, x2, y2, color);
    penColor = border;
    drawLine(x1, y1 - 1, x2, y1 - 1);
    drawLine(x1, y2 + 1, x2, y2 + 1);
    drawLine(x1 - 1, y1 - 1, x1 - 1, y2 + 1);
    drawLine(x2 + 1, y1 - 1, x2 + 1, y2 + 1);
}

/* The cockpit is drawn as spans, which leave out what is seen through it */
void loadCockpit(void)
{
    int i, from, to, n;
    FILE *f = openFile("art", "statbar.raw", "rb");

    if (!f)
        fatalError("Statbar missing");
    fread(cockpitPicture, 320, 64, f);
    n = 20480;
    fclose(f);
    i = 0;
    do {
        from = i;
        while (cockpitPicture[i] != 0 && i < 20480)
            i++;
        to = i;
        while (cockpitPicture[i] == 0 && i < 20480)
            i++;
        cockpitSpans[spanCount].start = from;
        cockpitSpans[spanCount].end = to;
        spanCount++;
        if (spanCount >= 200)
            fatalError("Too many spans!");
    } while (i < 20480);
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    for (i = 0; i < n; i++)
        cockpitPicture[i] = lightTable[cockpitPicture[i]];
    freeCockpit();
}

void freeCockpit(void)
{
}

void copyCockpit(void)
{
    int i, start, n;

    for (i = 0; i < spanCount; i++) {
        start = cockpitSpans[i].start;
        n = cockpitSpans[i].end - start;
        if (n)
            memcpy(frameBuffer + start, cockpitPicture + start, n);
    }
}

void copyCockpitDouble(void)
{
    int i, n;
    unsigned char *from;
    unsigned short *to, c;

    for (i = 0; i < spanCount; i++) {
        n = cockpitSpans[i].end - cockpitSpans[i].start;
        if (n) {
            from = cockpitPicture + cockpitSpans[i].start;
            to = (unsigned short *)(frameBuffer + cockpitSpans[i].start * 2);
            while (n > 0) {
                c = *from++;
                *to++ = c + (c << 8);
                n--;
            }
        }
    }
}

/* A text in the middle, with places for a screen of 320 by 200 */
void drawTextCentered(char *s, int x, int y, int width)
{
    if (screenWidth != 320) {
        x *= 2;
        width *= 2;
    }
    x += (width - textWidth(s)) / 2;
    drawBrightText(s, x, y);
}

/* The window of the Backspace key: the weapon and what to do. 5 seconds */
void showStatus(void)
{
    char s[80], *t;
    int x, y, x2, y2, n;

    if (playerCount <= 1) {
        if (keys[14]) {
            keys[14] = 0;
            if (statusTime)
                statusTime = 0;
            else
                statusTime = 5 << 16;
        }
        if (statusTime) {
            statusTime -= frameTime;
            if (statusTime < 0) {
                statusTime = 0;
                askClear();
            } else {
                x = 16;
                y = screenHeight - 32;
                x2 = screenWidth - x;
                y2 = screenHeight - 8;
                drawBox(x, y, x2, y2, 8, 16);
                sprintf(s, "Weapon : %s (%s)", weaponNames[currentWeapon], weaponCodes[currentWeapon]);
                drawBrightText(s, x + 8, y);
                sprintf(s, "Current objective : %s (%s)", goalText, goalCode);
                drawBrightText(s, x + 8, y + 8);
                n = currentGoal + 1;
                t = "";
                if (n >= goalCount)
                    t = "New mission";
                else
                    switch (goals[n].kind) {
                    case 0:
                        t = "Destroy target(s)";
                        break;
                    case 1:
                        t = "Enter tunnel";
                        break;
                    case 2:
                        t = "Fly to checkpoint";
                        break;
                    case 3:
                        t = "Jump zone";
                        break;
                    case 4:
                        t = "Exit tunnel";
                        break;
                    case 5:
                        t = "Mission goal";
                        break;
                    }
                sprintf(s, "Next objective : %s", t);
                drawBrightText(s, x + 8, y + 16);
            }
        }
    }
}
