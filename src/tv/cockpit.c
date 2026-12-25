#include "game.h"
char goalCode[80];
unsigned char cockpitPicture[20480];
struct { int start, end; } cockpitSpans[200];
/* declared by address */
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int goalCount, currentGoal, playerCount, penColor, currentWeapon;
void loadPalette();
void drawLine();
void drawBrightText();
void loadLightTable();
void askClear();
void copyCockpit();
int textWidth();
void freeCockpit();
extern unsigned char *frameBuffer;
extern char keys[128], goalText[], *weaponNames[], *weaponCodes[];
extern struct { VEC at; int kind, unknown[20], target, unknown2[16]; } goals[];
extern struct { VEC at; int turnAndType[4], health, showComplex, startHealth, restOfEnemy[35]; } *enemies;
extern struct { int ammo, guns; } weapons[24];
extern int cockpitMode, goalDistance, inTunnel, ceilingFlag, shield, throttle, lowestThrottle, viewLeft, viewRight,
    viewBottom, invincibleTime, invisibleTime;
int squareNumber();
void copyCockpitDouble(void);

int spanCount = 0, statusTime = 0;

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

void drawCockpitPicture(void)
{
    if (screenWidth == 320)
        copyCockpit();
    else
        copyCockpitDouble();
}

void copyCockpitDouble(void)
{
    int i;
    unsigned char *from;
    unsigned char c;
    int start;
    unsigned short *to;
    int n;

    for (i = 0; i < spanCount; i++) {
        start = cockpitSpans[i].start;
        n = cockpitSpans[i].end - start;
        if (n) {
            from = cockpitPicture;
            from += start;
            to = (unsigned short *)(frameBuffer + start * 2);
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

/* What the cockpit shows: the goal, the place, the weapon, the shield and the speed; the health of the boss;

   the seconds that something found lasts */
void drawNavCode(void)
{
    int z, n, x, i1, y;
    char s[80];

    if (!cockpitMode) {
        drawCockpitPicture();
        switch (goals[currentGoal].kind) {
        case 0:
            strcpy(goalCode, "TGT");
            break;
        case 1:
            strcpy(goalCode, "TUN");
            break;
        case 2:
            strcpy(goalCode, "CHK");
            break;
        case 3:
            strcpy(goalCode, "DUN");
            break;
        case 4:
            strcpy(goalCode, "XIT");
            break;
        case 5:
            strcpy(goalCode, "BOS");
            break;
        case 6:
            strcpy(goalCode, "STR");
            break;
        }
        drawTextCentered(goalCode, 41, 27, 23);
        sprintf(s, "%d", goalDistance);
        drawTextCentered(s, 41, 16, 30);
        x = squareNumber(ship.x);
        z = squareNumber(ship.z);
        if (1 != inTunnel && !ceilingFlag)
            sprintf(s, "%3d,%3d", x, z);
        else
            sprintf(s, "??,??");
        drawTextCentered(s, 41, 5, 51);
        drawTextCentered(weaponCodes[currentWeapon], 137, 5, 32);
        if (weapons[currentWeapon].ammo != -1)
            sprintf(s, "%d", weapons[currentWeapon].ammo);
        else
            sprintf(s, "inf");
        drawTextCentered(s, 115, 16, 32);
        {
            int y, to, middle, length, from, i, x;

            length = fixMul(73, shield);
            x = 175;
            from = 0xb40000;
            to = shield * 11 + from;
            if (screenWidth != 320) {
                x = 350;
                length *= 2;
            }
            middle = from + (to - from) * 3 / 4;
            for (i = 0, y = 3; i < 3; i++, y++)
                if (!i)
                    drawBar(x, y, length, from, middle);
                else
                    drawBar(x, y, length, from, to);
        }
        n = mulDiv(throttle - lowestThrottle, 0x4000, 65536 - lowestThrottle) * 4;
        if (n < 0)
            n = 0;
        if (n > 65000)
            n = 65535;
        {
            int from, to, x, length, middle, i, y;

            length = fixMul(73, n);
            from = 0x680000;
            to = 23 * n + from;
            x = 175;
            if (screenWidth != 320) {
                length *= 2;
                x = 350;
            }
            middle = from + (to - from) * 3 / 4;
            for (i = 0, y = 12; i < 3; i++, y++)
                if (!i)
                    drawBar(x, y, length, from, middle);
                else
                    drawBar(x, y, length, from, to);
        }
    }
    if (goals[currentGoal].kind == 5) {
        int x, to, y, n, width, length, i, from;

        i = goals[currentGoal].target;
        n = mulDiv(enemies[i].health, 65536, enemies[i].startHealth);
        x = viewLeft;
        y = viewBottom - 12;
        width = textWidth("Boss");
        x += 4;
        fillRectangle(x - 1, y, x + width, 8 + y, 8);
        width += 2;
        drawBrightText("Boss", x, y);
        x += width;
        from = 0x680000;
        to = 23 * n + from;
        length = fixMul(viewRight - x - 4, n);
        if (length + x > viewRight - 4)
            length = viewRight - 4 - x;
        for (i1 = 0; i1 < 7; i1++)
            drawBar(x, y + i1, length, from, to);
    }
    n = 0;
    if (invincibleTime > 0)
        n = invincibleTime / 65536;
    if (invisibleTime > 0)
        n = invisibleTime / 65536;
    if (n) {
        int x, y, right;

        sprintf(s, "%d", n);
        n = textWidth(s);
        x = viewRight - n - 2;
        right = x + n;
        y = viewBottom - 10;
        drawBox(x, y, right, viewBottom - 2, 8, 16);
        drawBrightText(s, x, y);
    }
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
