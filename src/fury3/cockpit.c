#include "game.h"

char cockpitPicture[20480];
struct { int start, end; } cockpitSpans[200];
extern char *weaponCodes[];
char goalCode[80];

int spanCount = 0, statusTime = 0;

/* A bar that goes from one colour to another */
void drawBar(int x, int y, int length, int color, int to)
{
    int i, step;
    unsigned char *pixel;

    if (length) {
        pixel = rows[y] + x;
        step = (to - color) / length;
        if (y & 1) {
            for (i = 0; i < length; i += 2) {
                *pixel++ = lightTable[color >> 16];
                color += step;
                *pixel++ = lightTable[color + 32768 >> 16];
                color += step;
            }
        } else {
            for (i = 0; i < length; i += 2) {
                *pixel++ = lightTable[color + 32768 >> 16];
                color += step;
                *pixel++ = lightTable[color >> 16];
                color += step;
            }
        }
    }
}

/* The same upright, from the top down */
void drawBarUpright(int x, int y, int length, int color, int to)
{
    int i, step;
    unsigned char *pixel;

    if (length) {
        pixel = rows[y] + x;
        step = (to - color) / length;
        if (x & 1) {
            for (i = 0; i < length; i += 2) {
                *pixel = lightTable[color >> 16];
                pixel += screenWidth;
                color += step;
                *pixel = lightTable[color + 32768 >> 16];
                pixel += screenWidth;
                color += step;
            }
        } else {
            for (i = 0; i < length; i += 2) {
                *pixel = lightTable[color + 32768 >> 16];
                pixel += screenWidth;
                color += step;
                *pixel = lightTable[color >> 16];
                pixel += screenWidth;
                color += step;
            }
        }
    }
}

void solidBox(int x1, int y1, int x2, int y2, int color)
{
    int i;
    unsigned char *pixel;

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
        pixel = rows[i] + x1;
        memset(pixel, lightTable[color], x2 - x1 + 1);
    }
}

void drawBox(int x1, int y1, int x2, int y2, int color, int border)
{
    solidBox(x1, y1, x2, y2, color);
    penColor = border;
    drawLine(x1, y1 - 1, x2, y1 - 1);
    drawLine(x1, y2 + 1, x2, y2 + 1);
    drawLine(x1 - 1, y1 - 1, x1 - 1, y2 + 1);
    drawLine(x2 + 1, y1 - 1, x2 + 1, y2 + 1);
}

/* The cockpit is drawn as spans, which leave out what is seen through it */
void loadCockpit(void)
{
    int i, n;
    FILE *f = openFile("art", "statbar.raw", "rb");

    if (!f)
        error("Statbar missing");
    fread(cockpitPicture, 320, 64, f);
    n = 20480;
    fclose(f);
    i = 0;
    do {
        int from, to;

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
            error("Too many spans!");
    } while (i < 20480);
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    for (i = 0; i < n; i++)
        cockpitPicture[i] = lightTable[(unsigned char)cockpitPicture[i]];
}

void freeCockpit(void)
{
}

void copyCockpit(void)
{
    int i;

    for (i = 0; i < spanCount; i++) {
        int start, n;

        start = cockpitSpans[i].start;
        n = cockpitSpans[i].end - start;
        if (n)
            memcpy(frameBuffer + start, cockpitPicture + start, n);
    }
}

void copyCockpitDouble(void)
{
    char *from;
    int i, start;
    short *to;
    int n;

    for (i = 0; spanCount > i; i++) {
        start = cockpitSpans[i].start;
        n = cockpitSpans[i].end - start;
        if (n) {
            from = cockpitPicture + start;
            to = (short *)(frameBuffer + start * 2);
            while (n > 0) {
                short c;

                c = *from++;
                *to++ = c + (c << 8);
                n--;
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

/* A text in the middle, with places for a screen of 320 by 200 */
void centerTextBox(char *s, int x, int y, int width)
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
    char s[80];
    int n, x, y, i;

    if (cockpitMode != 2) {
        int x, z;

        copyCockpitScaled();
        switch (goals[currentGoal].kind) {
        case GOAL_TARGET:
            strcpy(goalCode, "Destroy Target");
            break;
        case GOAL_TUNNEL:
            strcpy(goalCode, "Enter Tunnel");
            break;
        case GOAL_CHECKPOINT:
            strcpy(goalCode, "Checkpoint");
            break;
        case GOAL_JUMP_ZONE:
            strcpy(goalCode, "Fly to Jump Zone");
            break;
        case GOAL_EXIT:
            strcpy(goalCode, "Exit Tunnel");
            break;
        case GOAL_BOSS:
            strcpy(goalCode, "Mission Goal");
            break;
        case GOAL_START:
            strcpy(goalCode, "Start");
            break;
        }
        centerTextBox(goalCode, 82, 2, 111);
        sprintf(s, "%d", goalDistance);
        centerTextBox(s, 223, 2, 39);
        x = computeGridX(ship.at.x);
        z = computeGridX(ship.at.z);
        if (levelKind != 1 && !ceilingFlag)
            sprintf(s, "%3d,%3d", x, z);
        else
            sprintf(s, "??,??");
        centerTextBox(s, 217, 12, 45);
        centerTextBox(weaponCodes[currentWeapon], 85, 12, 40);
        if (weapons[currentWeapon].ammo != -1)
            sprintf(s, "%d", weapons[currentWeapon].ammo);
        else
            sprintf(s, "INF");
        centerTextBox(s, 158, 12, 30);
        x = 17;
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
            from = 0x680000;
            y = 36 - length;
            to = 23 * n + from;
            for (i = 0; i < 7; i++, x++)
                drawBarUpright(x, y, length, from, to);
        }
    }
    if (goals[currentGoal].kind == GOAL_BOSS) {
        int width, length, from, to;

        i = goals[currentGoal].goal.count;
        n = mulDiv(enemies[i].health, 65536, enemies[i].startHealth);
        x = viewLeft + 4;
        y = viewBottom - 12;
        width = textWidth("Guardian");
        solidBox(x - 1, y, x + width, y + 8, 8);
        drawBrightText("Guardian", x, y);
        from = 0x680000;
        x += width + 2;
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
        y = viewBottom - 10;
        n = x + n;
        i = y + 8;
        drawBox(x, y, n, i, 8, 16);
        drawBrightText(s, x, y);
    }
    n = 0;
    if (invisibleTime > 0)
        n = invisibleTime / 65536;
    if (n) {
        sprintf(s, "%d", n);
        n = textWidth(s);
        x = viewRight - n - 2;
        y = viewBottom - 26;
        n = x + n;
        i = y + 8;
        drawBox(x, y, n, i, 8, 16);
        drawBrightText(s, x, y);
    }
}

/* The window of the Backspace key: the weapon and what to do. 5 seconds */
void showStatus(void)
{
    char s[80], *text;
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
                text = "";
                n = currentGoal + 1;
                if (n >= goalCount) {
                    if (levelNumber < levelCount - 1)
                        text = "New Mission";
                    else
                        text = "Return Home";
                } else
                    switch (goals[n].kind) {
                    case GOAL_TARGET:
                        text = "Destroy Target(s)";
                        break;
                    case GOAL_TUNNEL:
                        text = "Enter Tunnel";
                        break;
                    case GOAL_CHECKPOINT:
                        text = "Fly to Checkpoint";
                        break;
                    case GOAL_JUMP_ZONE:
                        text = "Fly to Jump Zone";
                        break;
                    case GOAL_EXIT:
                        text = "Exit Tunnel";
                        break;
                    case GOAL_BOSS:
                        text = "Mission Goal";
                        break;
                    }
                sprintf(s, "Next Objective: %s", text);
                drawBrightText(s, 24, y + 16);
            }
        }
    }
}
