#include "game.h"
#include "double.h"
int *compassModel;
/* declared by address */
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int tunnelCount, powerUpCount, longRangeRadar, cockpitMode, levelKind, netGame, goalBearing, viewBottom, viewTop,
    viewRight, viewLeft, penColor, cameraHeading, enemyCount;
void drawCompassArrow(int angle);
void freeModel();
void drawPlayerBlips();
void drawRadarBlips();
void drawNavCode(void);
void endOfRadar();
void popMatrix(), drawPixel(), setPlace(), drawModel(), setCameraMatrix(), pushTurnedMatrix(), clearMapWindow();
extern int zoom, lookPitch, lookHeading, joystickButtons;
extern unsigned char keys[128];

typedef struct { VEC at; int pitch, bank, heading, type, health, logicState[17], state, logicTimers[7], active, matrixAndGun[11]; } ENEMY;
extern ENEMY *enemies;
typedef struct { int startOfType[3], logic, restOfType[141]; } ENEMYTYPE;
extern ENEMYTYPE *enemyTypes;
extern struct { char name[48]; VEC at; int restOfTunnel[1472]; } tunnelFiles[10];
extern struct { VEC at; int kind, size, time; } powerUps[];

int radarX = 0, radarY = 0, radarWidth = 10, radarHeight = 10;
int triangleX[3] = { 0, 20, -20 };      /* as in Fury3, where they are the arrow of the compass; not used here */
int triangleY[3] = { 20, -20, -20 };
int powerUpBlipColor = 96, powerUpBlipStep = 1;

/* A small diamond, for a target */
void drawMapBlip(int x, int y, int hollow)
{
    unsigned char *pixel, color = lightTable[penColor & 255], black = lightTable[0];

    if (!hollow)
        rows[y - 2][x] = black;
    pixel = rows[y - 1] + x;
    *--pixel = black;
    if (!hollow)
        pixel[1] = color;
    else
        pixel[1] = black;
    pixel[2] = black;
    pixel = rows[y] + x;
    pixel -= 2;
    pixel[0] = black;
    pixel[1] = color;
    pixel[2] = color;
    pixel[3] = color;
    pixel[4] = black;
    pixel = rows[y + 1];
    pixel += x;
    *--pixel = black;
    if (!hollow)
        pixel[1] = color;
    else
        pixel[1] = black;
    pixel[2] = black;
    if (!hollow)
        rows[y + 2][x] = black;
}

void drawBlip3D(int x, int y, int z, int hollow)
{
    int screenX, screenY;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        screenX = centerX + mulDiv(x, scaleX, z);
        screenY = centerY + mulDiv(y, scaleY, z);
        screenX >>= 16;
        screenY >>= 16;
        if (screenX <= screenWidth - 5 && screenX >= 5 && screenY >= 5 && screenY <= screenHeight - 5)
            drawMapBlip(screenX, screenY, hollow);
    }
}

void initMap(void)
{
    compassModel = loadModel("navtarg.bin");
}

void killMap(void)
{
    freeModel(compassModel);
}

/* Where the map is on the screen, and how large */
void computeMapSize(void)
{
    if (!longRangeRadar) {
        radarX = 254;
        radarY = 7;
        radarWidth = 57;
        radarHeight = 47;
        if (screenWidth != 320) {
            radarX = 508;
            radarWidth = 114;
        }
    } else {
        radarWidth = fixMul(screenWidth * 256 / 320, boomZoom);
        radarHeight = fixMul(screenHeight * 192 / 200, boomZoom);
        radarX = (screenWidth - radarWidth) / 2;
        radarY = (screenHeight - radarHeight) / 2;
    }
    if (cockpitMode && !longRangeRadar) {
        radarX -= screenWidth - viewRight;
        radarY += viewTop;
    }
}

void displayMap(void)
{
    int n;

    if (cockpitMode != 1) {
        if (cockpitMode == 2)
            return;
        if (!longRangeRadar) {
            n = goalBearing;
            drawCompassArrow(n);
            computeMapSize();
            drawRadarBlips();
            return;
        }
    }
    computeMapSize();
    drawRadarBlips();
    n = goalBearing;
    drawCompassArrow(n);
}

/* A target on the map: hollow when it is higher than the player */
void drawMapDot(int x, int y, int z, int sinH, int cosH)
{
    int dx, dz, mapX, mapY;

    dx = (x << 4) - (ship.x << 4) >> 4;
    dz = (z << 4) - (ship.z << 4) >> 4;
    mapX = fixMul(dx, cosH) - fixMul(dz, sinH);
    mapY = fixMul(dx, sinH) + fixMul(dz, cosH);
    mapX /= 4096;
    mapY = -mapY / 4096;
    if (longRangeRadar) {
        mapX /= 4;
        mapY /= 4;
    }
    mapX = radarX + radarWidth * mapX / 2048 + radarWidth / 2;
    mapY = radarY + radarHeight * mapY / 2048 + radarHeight / 2;
    if (mapX >= radarX && mapX <= radarX + radarWidth && mapY >= radarY && mapY <= radarY + radarHeight) {
        if (longRangeRadar) {
            if (mapY < viewTop + 3)
                return;
            if (mapY > viewBottom - 3)
                return;
            if (mapX < viewLeft + 3)
                return;
            if (mapX > viewRight - 3)
                return;
        }
        if (y < ship.y)
            drawMapBlip(mapX, mapY, 1);
        else
            drawMapBlip(mapX, mapY, 0);
    }
}

/* The map of what is near the ship: enemies, tunnels and power-ups, which blink */
void drawRadarBlips(void)
{
    int i, sinH, cosH;
    ENEMY *enemy;
    ENEMYTYPE *type;

    if (levelKind == 1)
        return;
    sinH = sine(cameraHeading);
    cosH = cosine(cameraHeading);
    penColor = 151;
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if ((longRangeRadar || enemy->active) && enemy->health > 0 && enemy->state != 301) {
            type = &enemyTypes[enemy->type];
            if (type->logic != 18 && type->logic != 33) {
                switch ((unsigned)type->logic) {
                case 2:
                case 4:
                case 7:
                case 8:
                case 16:
                case 38:
                case 39:
                    penColor = 148;
                    break;
                default:
                    penColor = 63;
                    break;
                }
                drawMapDot(enemy->at.x, enemy->at.y, enemy->at.z, sinH, cosH);
            }
        }
    }
    for (i = 0; i < tunnelCount; i++) {
        penColor = 155;
        drawMapDot(tunnelFiles[i].at.x, tunnelFiles[i].at.y, tunnelFiles[i].at.z, sinH, cosH);
    }
    powerUpBlipColor += powerUpBlipStep;
    if (powerUpBlipColor > 127) {
        powerUpBlipColor = 126;
        powerUpBlipStep = -1;
    }
    if (powerUpBlipColor < 96) {
        powerUpBlipColor = 97;
        powerUpBlipStep = 1;
    }
    for (i = 0; i < powerUpCount; i++) {
        penColor = powerUpBlipColor;
        if (!(powerUps[i].kind & 0x80000000))
            drawMapDot(powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, sinH, cosH);
    }
    if (netGame)
        drawPlayerBlips(sinH, cosH);
}

void clearMapWindow(int color)
{
    int i;
    unsigned char *pixel;

    for (i = 0; i < radarHeight; i++) {
        pixel = rows[radarY + i] + radarX;
        memset(pixel, lightTable[color], radarWidth);
    }
}

/* The arrow of the compass, turned by the angle */
void drawCompassArrow(int angle)
{
    int oldX, oldY, at[4], oldZ, oldCenterX, oldScaleX, y, oldScaleY, oldCenterY, x, oldZoom;

    oldX = eyeX;
    oldY = eyeY;
    oldZ = eyeZ;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = zoom;
    radarX = 254;
    radarY = 7;
    radarWidth = 57;
    radarHeight = 47;
    if (screenWidth != 320) {
        radarX = 508;
        radarWidth = 114;
    }
    if (cockpitMode) {
        radarX -= screenWidth - viewRight;
        radarY += viewTop;
    }
    if (!cockpitMode) {
        if (longRangeRadar)
            clearMapWindow(36);
        else
            clearMapWindow(44);
    }
    scaleX = (radarWidth << 16) / 2;
    scaleY = (-radarHeight << 16) / 2;
    centerX = radarWidth / 2 + radarX << 16;
    centerY = radarHeight / 2 + radarY << 16;
    zoom = 65536;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    setCameraMatrix(0, 0, 0);
    pushTurnedMatrix(0, 0x8000 - angle, 0, 0, 0, 0);
    eyeX = 0;
    eyeY = 0;
    eyeZ = -0xc000;
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setPlace(at);
    drawModel(compassModel);
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = oldX;
    eyeY = oldY;
    eyeZ = oldZ;
    angle &= 65535;
    if (angle > 0x7800 && angle < 0x8800) {
        x = radarX + radarWidth / 2;
        y = radarY + 1;
        penColor = 138;
        drawPixel(x, y);
        drawPixel(x - 2, y);
        drawPixel(x - 1, y);
        drawPixel(x + 1, y);
        drawPixel(x + 2, y);
        y++;
        drawPixel(x - 1, y);
        drawPixel(x, y);
        drawPixel(x + 1, y);
        y++;
        drawPixel(x, y);
    }
}

void drawCompassOnly(int n)
{
    drawCompassArrow(n);
    endOfRadar();
}

void endOfRadar(void)
{
}
