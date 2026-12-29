#include "game.h"
#include <string.h>

/* What the cockpit shows: texts, bars and the labels that tell what they are. Places are for a screen of 640 by 480 */

typedef struct { int x, y, width, height; } PLACE;

int findMissileAt();

extern int weaponBefore, cockpitLabels;
void drawShipStatus(void), warnMissileLock(void), stopMissileLockSound(void);

char goalCode[80];

/* goal, ammunition, distance, unused, weapon, unused; the bars: speed, shield, afterburner, and the energy of the weapons, the ship and the shields */
PLACE statusPlaces[12] = {
    {312, 3, 80, 17}, {140, 36, 110, 17}, {312, 24, 80, 17}, {514, 96, 88, 17}, {140, 13, 110, 17}, {310, 7, 70, 17},
    {50, 373, 14, 50}, {21, 373, 14, 50}, {79, 373, 14, 50}, {547, 373, 14, 50}, {576, 373, 14, 50}, {605, 373, 14, 50}
};
/* What is called unused has its place in the program, but nothing uses it */
int missileLockSoundOn = 0, missileLockChannel = -1, unusedLock1 = 0, unusedLock2 = 0;
PLACE labelPlaces[13] = {
    {23, 250, 200, 17}, {51, 290, 200, 17}, {81, 330, 200, 17}, {562, 330, 200, 17}, {590, 290, 200, 17},
    {621, 250, 200, 17}, {380, 135, 200, 17}, {200, 77, 200, 17}, {200, 77, 200, 17}, {20, 85, 200, 17}, {20, 85, 200, 17}
};
int labelShown = 0, labelTime = 0;

__inline int across(int x) { return x * screenWidth / 640; }
__inline int down(int y) { return y * screenHeight / 480; }

/* A bar that goes from one colour to another */
void drawBar(int x, int y, int length, int color, int to)
{
    int i, step;

    if (length) {
        step = (to - color) / length;
        if (colorBits == 8) {
            unsigned char *p = rows[y] + x;

            if (y & 1) {
                for (i = 0; i < length; i += 2) {
                    *p++ = lightTable[color >> 16];
                    color += step;
                    *p++ = lightTable[color + 32768 >> 16];
                    color += step;
                }
            } else {
                for (i = 0; i < length; i += 2) {
                    *p++ = lightTable[color + 32768 >> 16];
                    color += step;
                    *p++ = lightTable[color >> 16];
                    color += step;
                }
            }
        } else {
            unsigned short *p = (unsigned short *)rows[y] + x;

            if (y & 1) {
                for (i = 0; i < length; i += 2) {
                    *p++ = wideColors[color >> 16];
                    color += step;
                    *p++ = wideColors[color + 32768 >> 16];
                    color += step;
                }
            } else {
                for (i = 0; i < length; i += 2) {
                    *p++ = wideColors[color + 32768 >> 16];
                    color += step;
                    *p++ = wideColors[color >> 16];
                    color += step;
                }
            }
        }
    }
}

/* The same upright, from the top down */
void drawBarUpright(int x, int y, int length, int color, int to)
{
    int i, step, width;

    if (length) {
        step = (to - color) / length;
        width = rows[1] - rows[0];
        if (colorBits == 8) {
            unsigned char *p = rows[y] + x;

            if (x & 1) {
                for (i = 0; i < length; i += 2) {
                    *p = lightTable[color >> 16];
                    p += width;
                    color += step;
                    *p = lightTable[color + 32768 >> 16];
                    p += width;
                    color += step;
                }
                if (!(length & 1))
                    *p = lightTable[color >> 16];
            } else {
                for (i = 0; i < length; i += 2) {
                    *p = lightTable[color + 32768 >> 16];
                    p += width;
                    color += step;
                    *p = lightTable[color >> 16];
                    p += width;
                    color += step;
                }
                if (!(length & 1))
                    *p = lightTable[color + 32768 >> 16];
            }
        } else {
            unsigned short *p;

            width = (unsigned)width >> 1;
            p = (unsigned short *)rows[y] + x;
            if (x & 1) {
                for (i = 0; i < length; i += 2) {
                    *p = wideColors[color >> 16];
                    p += width;
                    color += step;
                    *p = wideColors[color + 32768 >> 16];
                    p += width;
                    color += step;
                }
                if (!(length & 1))
                    *p = wideColors[color >> 16];
            } else {
                for (i = 0; i < length; i += 2) {
                    *p = wideColors[color + 32768 >> 16];
                    p += width;
                    color += step;
                    *p = wideColors[color >> 16];
                    p += width;
                    color += step;
                }
                if (!(length & 1))
                    *p = wideColors[color + 32768 >> 16];
            }
        }
    }
}

void solidBox(int x1, int y1, int x2, int y2, int color)
{
    int i;
    unsigned char *pixel;
    unsigned short *w, c, n;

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
    if (colorBits == 8) {
        for (i = y1; i <= y2; i++) {
            pixel = rows[i] + x1;
            memset(pixel, lightTable[color], x2 - x1 + 1);
        }
    } else {
        c = wideColors[color];
        for (i = y1; i <= y2; i++) {
            w = (unsigned short *)rows[i] + x1;
            n = x2 - x1 + 1;
            do
                *w++ = c;
            while (--n);
        }
    }
}

/* A rectangle with a border around it */
void drawBox(int x1, int y1, int x2, int y2, int color, int border)
{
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
    solidBox(x1, y1, x2, y2, color);
    penColor = border;
    drawLine(x1, y1 - 1, x2, y1 - 1);
    drawLine(x1, y2 + 1, x2, y2 + 1);
    drawLine(x1 - 1, y1 - 1, x1 - 1, y2 + 1);
    drawLine(x2 + 1, y1 - 1, x2 + 1, y2 + 1);
}

/* Only the border */
void drawOutline(int x1, int y1, int x2, int y2, int color)
{
    penColor = color;
    drawLine(x1, y1 - 1, x2, y1 - 1);
    drawLine(x1, y2 + 1, x2, y2 + 1);
    drawLine(x1 - 1, y1 - 1, x1 - 1, y2 + 1);
    drawLine(x2 + 1, y1 - 1, x2 + 1, y2 + 1);
}

void loadCockpit(void)
{
}

void freeCockpit(void)
{
}

void copyCockpit(void)
{
}

void copyCockpitDouble(void)
{
}

void copyCockpitScaled(void)
{
}

/* A text in the middle of its place */
void drawStatusText(char *text, int place)
{
    int x, y, width, height;

    x = across(statusPlaces[place].x);
    y = down(statusPlaces[place].y) + 1;
    width = across(statusPlaces[place].width);
    height = down(statusPlaces[place].height);
    solidBox(x, y, x + width, y + height, 0);
    place = textWidth(text);
    x += (width - place) / 2;
    y += (height - 7) / 2;
    drawTextInside(text, x, y, x + width, y + height, 47);
}

/* An upright bar for a value up to 65535, its colours: the last ones are for the full bar */
void drawStatusBar(int value, int place, int color, int colors)
{
    int x, y, i, height, from, to, width, top, bottom;

    x = across(statusPlaces[place].x);
    y = down(statusPlaces[place].y);
    width = across(statusPlaces[place].width);
    height = down(statusPlaces[place].height);
    if (value < 0)
        value = 0;
    if (value > 65535)
        value = 65535;
    bottom = y + height;
    top = bottom - fixMul(height, value);
    from = color + colors << 16;
    to = from - fixMul(colors << 16, value);
    solidBox(x, y, x + width - 1, top, 1);
    for (i = 0; i < width; i++)
        drawBarUpright(x + i, top, bottom - top, from, to);
}

/* The goal, its distance and the bars; the health of the goal's enemy; the seconds that the player is still invincible */
void drawNavCode(void)
{
    int x, i, y, n, seconds;
    char s[256];

    switch (goals[currentGoal].kind) {
    case GOAL_TARGET:
    case GOAL_DUEL:
        strcpy(goalCode, "TGT");
        break;
    case GOAL_TUNNEL:
        strcpy(goalCode, "TUN");
        break;
    case GOAL_CHECKPOINT:
        strcpy(goalCode, "CHK");
        break;
    case GOAL_JUMP_ZONE:
        strcpy(goalCode, "JMP");
        break;
    case GOAL_EXIT:
        strcpy(goalCode, "EXT");
        break;
    case GOAL_BOSS:
        strcpy(goalCode, "GRD");
        break;
    case GOAL_START:
        strcpy(goalCode, "STR");
        break;
    case GOAL_ESCORT:
        strcpy(goalCode, "EST");
        break;
    case GOAL_MESSAGE_POD:
        strcpy(goalCode, "MSG");
        break;
    case GOAL_DROP_BEACON:
        strcpy(goalCode, "RES");
        break;
    case GOAL_PLAYER:
        strcpy(goalCode, "PLY");
        break;
    case GOAL_BEACON:
        strcpy(goalCode, "BCN");
        break;
    }
    sprintf(s, "Obj: %s", goalCode);
    drawStatusText(s, 0);
    sprintf(s, "Dist:%4d", goalDistance);
    drawStatusText(s, 2);
    drawStatusBar(throttle, 6, 97, 14);
    drawStatusBar(shield, 7, 129, 14);
    drawStatusBar(weapons[22].ammo, 8, 33, 30);
    drawStatusBar(weaponEnergy, 9, 145, 10);
    drawStatusBar(shipEnergy, 10, 161, 14);
    drawStatusBar(shieldEnergy, 11, 177, 14);
    if (goals[currentGoal].kind == GOAL_BOSS) {
        int width, length, from, to;

        i = goals[currentGoal].goal.count;
        n = mulDiv(enemies[i].health, 65536, enemies[i].startHealth);
        strcpy(s, enemyTypes[enemies[i].type].description);
        x = viewLeft + 4;
        y = viewBottom - 11;
        width = textWidth(s);
        solidBox(x - 1, y, x + width, y + 7, 8);
        drawBrightText(s, x, y);
        x += width + 2;
        from = 0x210000;
        to = 29 * n + from;
        length = fixMul(viewRight - x - 4, n);
        if (x + length > viewRight - 4)
            length = viewRight - x - 4;
        for (i = 0; i < 6; i++)
            drawBar(x, y + i, length, from, to);
    }
    seconds = 0;
    if (invincibleTime > 0)
        seconds = invincibleTime / 65536;
    if (seconds) {
        int width, right, bottom;

        sprintf(s, "%d", seconds);
        width = textWidth(s);
        x = viewRight - width - 2;
        y = viewBottom - 9;
        right = x + width;
        bottom = y + 7;
        drawBox(x, y, right, bottom, 8, 16);
        drawBrightText(s, x, y);
    }
    drawShipStatus();
    warnMissileLock();
}

/* The weapon and its shots, unless there are messages in their place. For the afterburner: the weapon before it */
void drawWeaponStatus(void)
{
    char s[80];
    int n;

    n = currentWeapon;
    if (n == 22)
        n = weaponBefore;
    if (!messagesShown) {
        sprintf(s, "Weapon: %s", weaponTypes[n].code);
        drawStatusText(s, 4);
        if (weapons[n].ammo != -1)
            sprintf(s, "Ammo: %d", weapons[n].ammo);
        else
            sprintf(s, "Ammo: inf");
        drawStatusText(s, 1);
    }
}

/* A sound as long as a missile is after the player */
void warnMissileLock(void)
{
    int distance;

    if (findMissileAt(playerNumber, &distance)) {
        if (!missileLockSoundOn) {
            missileLockSoundOn = 1;
            missileLockChannel = playSFXRepeat("m-lock7.wav", -1, -1, -1, 32768, 0, 6640);
            displayMessage("Enemy Missile Lock", 0x20000);
        }
    } else
        stopMissileLockSound();
}

void stopMissileLockSound(void)
{
    if (missileLockSoundOn) {
        int i = findVoice(0, missileLockChannel);

        if (i >= 0) {
            sfxVoices[i].used = 0;
            sfxVoices[i].channel = 0;
            sfxVoices[i].playing = 0;
        }
        missileLockSoundOn = 0;
    }
}

void emptyStatus(void)
{
}

/* A label, its place is that of its left side */
void drawLabel(char *text, int place)
{
    int x, y, width, height;

    x = screenWidth * labelPlaces[place].x / 640;
    y = screenHeight * labelPlaces[place].y / 480 + 1;
    width = textWidth(text) + 4;
    height = screenHeight * labelPlaces[place].height / 480;
    solidBox(x, y, x + width, y + height, 0);
    drawBox(x, y, x + width, y + height, 0, 151);
    x += 2;
    y += (height - 7) / 2 + 1;
    drawBrightText(text, x, y);
}

/* A label, its place is that of its right side */
void drawLabelLeft(char *text, int place)
{
    int x, y, width, height, length;

    length = textWidth(text);
    x = screenWidth * labelPlaces[place].x / 640;
    y = screenHeight * labelPlaces[place].y / 480 + 1;
    width = length + 4;
    height = screenHeight * labelPlaces[place].height / 480;
    solidBox(x - width, y, x, y + height, 0);
    drawBox(x - width, y, x, y + height, 0, 151);
    x -= length + 2;
    y += (height - 7) / 2 + 1;
    drawBrightText(text, x, y);
}

void drawLabelLine(int x1, int y1, int x2, int y2)
{
    penColor = 151;
    drawLine(across(x1), down(y1), across(x2), down(y2));
}

/* What the bars and the texts are, if the player wants to see that. The labels of the texts take turns, 4 seconds each */
void drawShipStatus(void)
{
    if (cockpitLabels) {
        drawLabelLine(statusPlaces[7].x + 6, labelPlaces[0].y, statusPlaces[7].x + 6, statusPlaces[7].y);
        drawLabel("Hull Integrity", 0);
        drawLabelLine(statusPlaces[6].x + 6, labelPlaces[1].y, statusPlaces[6].x + 6, statusPlaces[6].y - 1);
        drawLabel("Speed", 1);
        drawLabelLine(statusPlaces[8].x + 6, labelPlaces[2].y, statusPlaces[8].x + 6, statusPlaces[8].y - 1);
        drawLabel("Turbo Fuel", 2);
        drawLabelLine(statusPlaces[9].x + 6, labelPlaces[3].y, statusPlaces[9].x + 6, statusPlaces[9].y - 1);
        drawLabelLeft("Weapon Energy", 3);
        drawLabelLine(statusPlaces[10].x + 6, labelPlaces[4].y, statusPlaces[10].x + 6, statusPlaces[10].y - 1);
        drawLabelLeft("Ship Energy", 4);
        drawLabelLine(statusPlaces[11].x + 6, labelPlaces[5].y, statusPlaces[11].x + 6, statusPlaces[11].y - 1);
        drawLabelLeft("Shield Energy", 5);
        switch (labelShown) {
        case 0:
            drawLabelLine(458, 146, 546, 88);
            drawLabel("Objective Direction", 6);
            break;
        case 1:
            drawLabelLine(289, 89, 326, 13);
            drawLabel("Objective Abbreviation", 7);
            break;
        case 2:
            drawLabelLine(289, 89, 326, 35);
            drawLabel("Distance to Objective", 8);
            break;
        case 3:
            drawLabelLine(84, 96, 50, 43);
            if (!messagesShown)
                drawLabel("Weapon Display", 9);
            else
                drawLabel("Message Display", 10);
            break;
        case 4:
            drawLabelLine(84, 96, 160, 22);
            drawLabel("Current Weapon", 9);
            break;
        case 5:
            drawLabelLine(64, 96, 160, 47);
            drawLabel("Shots left", 9);
            break;
        }
        labelTime += frameTime;
        if (labelTime > 0x40000) {
            labelTime = 0;
            labelShown++;
            redrawCockpit();
        }
        if (!messagesShown) {
            if (labelShown > 5)
                labelShown = 0;
        } else if (labelShown > 3)
            labelShown = 0;
    }
}

/* Empty in the program, and nothing calls it; the name is ours */
void endOfStatus(void)
{
}
