#include "game.h"

/* declared by address */
extern int goalCount, currentGoal, spanCount, statusTime, playerCount, penColor, currentWeapon;
void loadPalette();
void drawLine(int x1, int y1, int x2, int y2);
void drawBox(int x1, int y1, int x2, int y2, int color, int border);
void drawBrightText(char *s, int x, int y);
void loadLightTable();
int textWidth();
void freeCockpit(void);
extern char cockpitPicture[], *frameBuffer;

extern struct { int start, end; } cockpitSpans[];

extern char keys[128], goalText[], goalCode[], *weaponNames[], *weaponCodes[];
extern struct { VEC at; int kind, unknown[20], target, unknown2[16]; } goals[];
extern int cockpitMode, goalDistance, inTunnel, ceilingFlag, shield, throttle, lowestThrottle, viewLeft, viewRight, viewBottom,
    invincibleTime, invisibleTime;
extern struct { int ammo, guns; } weapons[23];
extern int levelCount, levelNumber;
int sectorX();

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

/* The same upright, from the top down */
void drawBarUpright(int x, int y, int n, int color, int to)
{
    int i, step;
    unsigned char *p;

    if (n) {
        p = rows[y] + x;
        step = (to - color) / n;
        if (x & 1) {
            for (i = 0; i < n; i += 2) {
                *p = lightTable[color >> 16];
                p += screenWidth;
                color += step;
                *p = lightTable[color + 32768 >> 16];
                p += screenWidth;
                color += step;
            }
        } else {
            for (i = 0; i < n; i += 2) {
                *p = lightTable[color + 32768 >> 16];
                p += screenWidth;
                color += step;
                *p = lightTable[color >> 16];
                p += screenWidth;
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
        cockpitPicture[i] = lightTable[(unsigned char)cockpitPicture[i]];
}

void freeCockpit(void)
{
}

void copyCockpit();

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
    int i;
    char *from;
    short c;
    int start;
    short *to;
    int n;

    for (i = 0; i < spanCount; i++) {
        start = cockpitSpans[i].start;
        n = cockpitSpans[i].end - start;
        if (n) {
            from = cockpitPicture + start;
            to = (short *)(frameBuffer + start * 2);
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

void copyCockpitScaled();

extern struct { VEC at; int turnAndType[4], health, showComplex, startHealth, restOfEnemy[35]; } *enemies;

/* What the cockpit shows: the goal, the place, the weapon, the shield and the speed; the health of the boss;
   the seconds that something found lasts */
void drawNavCode(void)
{
    int z, n, x, y, i;
    char s[80];

    if (cockpitMode != 2) {
        copyCockpitScaled();
        switch (goals[currentGoal].kind) {
        case 0:
            strcpy(goalCode, "Destroy Target");
            break;
        case 1:
            strcpy(goalCode, "Enter Tunnel");
            break;
        case 2:
            strcpy(goalCode, "Checkpoint");
            break;
        case 3:
            strcpy(goalCode, "Fly to Jump Zone");
            break;
        case 4:
            strcpy(goalCode, "Exit Tunnel");
            break;
        case 5:
            strcpy(goalCode, "Mission Goal");
            break;
        case 6:
            strcpy(goalCode, "Start");
            break;
        }
        drawTextCentered(goalCode, 82, 2, 111);
        sprintf(s, "%d", goalDistance);
        drawTextCentered(s, 223, 2, 39);
        x = sectorX(ship.x);
        z = sectorX(ship.z);
        if (inTunnel != 1 && !ceilingFlag)
            sprintf(s, "%3d,%3d", x, z);
        else
            sprintf(s, "??,??");
        drawTextCentered(s, 217, 12, 45);
        drawTextCentered(weaponCodes[currentWeapon], 85, 12, 40);
        if (weapons[currentWeapon].ammo != -1)
            sprintf(s, "%d", weapons[currentWeapon].ammo);
        else
            sprintf(s, "INF");
        x = 17;
        drawTextCentered(s, 158, 12, 30);
        {
            int length, from, to;

            length = fixMul(31, shield);
            y = 36 - length;
            from = 0xb40000;
            to = shield * 11 + from;
            for (i = 0; i < 7; i++, x++)
                drawBarUpright(x, y, length, from, to);
        }
        n = mulDiv(throttle - lowestThrottle, 0x4000, 65536 - lowestThrottle) * 4;
        if (n < 0)
            n = 0;
        if (n > 65000)
            n = 65535;
        {
            int length, from, to;

            x = 27;
            length = fixMul(31, n);
            y = 36 - length;
            from = 0x680000;
            to = 23 * n + from;
            for (i = 0; i < 7; i++, x++)
                drawBarUpright(x, y, length, from, to);
        }
    }
    if (goals[currentGoal].kind == 5) {
        int width, length, from, to;

        i = goals[currentGoal].target;
        n = mulDiv(enemies[i].health, 65536, enemies[i].startHealth);
        x = viewLeft + 4;
        y = viewBottom - 12;
        width = textWidth("Guardian");
        fillRectangle(x - 1, y, x + width, y + 8, 8);
        drawBrightText("Guardian", x, y);
        x += width + 2;
        from = 0x680000;
        to = 23 * n + from;
        length = fixMul(viewRight - x - 4, n);
        if (x + length > viewRight - 4)
            length = viewRight - x - 4;
        for (i = 0; i < 7; i++)
            drawBar(x, y + i, length, from, to);
    }
    n = 0;
    if (invincibleTime > 0)
        n = invincibleTime / 65536;
    if (n) {
        sprintf(s, "%d", n);
        n = textWidth(s);
        x = viewRight - n - 2;
        n += x;
        y = viewBottom - 10;
        drawBox(x, y, n, y + 8, 8, 16);
        drawBrightText(s, x, y);
    }
    n = 0;
    if (invisibleTime > 0)
        n = invisibleTime / 65536;
    if (n) {
        sprintf(s, "%d", n);
        n = textWidth(s);
        x = viewRight - n - 2;
        n += x;
        y = viewBottom - 26;
        drawBox(x, y, n, y + 8, 8, 16);
        drawBrightText(s, x, y);
    }
}

void askClear();

/* The window of the Backspace key: the weapon and what to do. 5 seconds */
void showStatus(void)
{
    char s[80], *t;
    int x, y, n;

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
                x = screenWidth - 16;
                y = screenHeight - 32;
                drawBox(16, y, x, y + 24, 4, 16);
                sprintf(s, "Weapon: %s", weaponNames[currentWeapon], weaponCodes[currentWeapon]);
                drawBrightText(s, 24, y);
                sprintf(s, "Current Objective: %s", goalText, goalCode);
                drawBrightText(s, 24, y + 8);
                n = currentGoal + 1;
                t = "";
                if (n >= goalCount) {
                    t = "New Mission";
                    if (levelNumber >= levelCount - 1)
                        t = "Return Home";
                } else
                    switch (goals[n].kind) {
                    case 0:
                        t = "Destroy Target(s)";
                        break;
                    case 1:
                        t = "Enter Tunnel";
                        break;
                    case 2:
                        t = "Fly to Checkpoint";
                        break;
                    case 3:
                        t = "Fly to Jump Zone";
                        break;
                    case 4:
                        t = "Exit Tunnel";
                        break;
                    case 5:
                        t = "Mission Goal";
                        break;
                    }
                sprintf(s, "Next Objective: %s", t);
                drawBrightText(s, 24, y + 16);
            }
        }
    }
}

void copyCockpitScaled(void)
{
    if (screenWidth == 320)
        copyCockpit();
    else
        copyCockpitDouble();
}
