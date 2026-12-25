#include "game.h"

/* declared by address */
extern int tunnelCount, powerUpCount, longRangeRadar, cockpitMode, inTunnel, radarX, radarY, radarWidth, radarHeight, powerUpBlipColor, powerUpBlipStep,
    netGame, goalBearing, viewBottom, viewTop, viewRight, viewLeft, penColor, cameraHeading, enemyCount;
void freeModel();
void drawPlayerBlips(int a, int b);
void drawNavCode(void);
void placeRadar(void);
void loadShellModel(void);
void drawPlanet(void);
void drawSatelliteMap(void);
extern int attractMode, chaseView;
void drawCompassOnly(int n);

extern int *compassModel;
extern unsigned char keys[128];

typedef struct { VEC at; int pitch, bank, heading, type, health, logicState[17], state, logicTimers[7], alive, matrixAndGun[11]; } ENEMY;
extern ENEMY *enemies;
typedef struct { int startOfType[3], logic, restOfType[141]; } TYPE;
extern struct { char name[48]; VEC at; int unknown[1472]; } tunnelFiles[10];
extern struct { VEC at; int flags, unknown[2]; } powerUps[];
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
extern int shipHeading, *simpleCockpitModel;
int *setTexture();
void drawLitFace();
void worldToView();

void drawBlip(int x, int y, int hollow);
void loadNavTarget(void);

/* A small diamond, for a target */
void drawBlip(int x, int y, int hollow)
{
    unsigned char *p, color = lightTable[penColor & 255], black = lightTable[0];

    if (!hollow)
        rows[y - 2][x] = black;
    p = rows[y - 1] + x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    p = rows[y] + x;
    p -= 2;
    p[0] = black;
    p[1] = color;
    p[2] = color;
    p[3] = color;
    p[4] = black;
    p = rows[y + 1];
    p += x;
    *--p = black;
    if (!hollow)
        p[1] = color;
    else
        p[1] = black;
    p[2] = black;
    if (!hollow)
        rows[y + 2][x] = black;
}

void drawBlip3D(int x, int y, int z, int hollow)
{
    int sx, sy;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        sx = centerX + mulDiv(x, scaleX, z);
        sy = centerY + mulDiv(y, scaleY, z);
        sx >>= 16;
        sy >>= 16;
        if (sx <= screenWidth - 5 && sx >= 5 && sy >= 5 && sy <= screenHeight - 5)
            drawBlip(sx, sy, hollow);
    }
}

void loadNavTarget(void)
{
    compassModel = loadModel("navtarg.bin");
    loadShellModel();
}

void freeShellModel(void);

void freeNavTarget(void)
{
    freeModel(compassModel);
    freeShellModel();
}

/* Where the map is on the screen, and how large */
void placeRadar(void)
{
    if (!longRangeRadar) {
        radarX = 274;
        radarY = 8;
        radarWidth = 37;
        radarHeight = 23;
        if (screenWidth != 320) {
            radarX = 548;
            radarWidth = 74;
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

void drawRadarBlips();

void drawRadar(void)
{
    if (attractMode)
        longRangeRadar = 0;
    if (longRangeRadar) {
        drawSatelliteMap();
        return;
    }
    if (cockpitMode == 2)
        return;
    if (!longRangeRadar) {
        placeRadar();
        drawPlanet();
        if (!cockpitMode || chaseView) {
            drawCompassOnly(goalBearing);
            placeRadar();
            drawRadarBlips();
        }
        if (cockpitMode == 1 && !chaseView) {
            placeRadar();
            drawRadarBlips();
        }
    } else {
        placeRadar();
        drawPlanet();
        placeRadar();
        drawRadarBlips();
        drawCompassOnly(goalBearing);
    }
}

/* A target on the map: hollow when it is higher than the player */
void drawRadarBlip(int x, int y, int z, int s, int c)
{
    int dx, dz, px, pz;

    dx = (x << 4) - (ship.x << 4) >> 4;
    dz = (z << 4) - (ship.z << 4) >> 4;
    px = fixMul(dx, c) - fixMul(dz, s);
    pz = fixMul(dx, s) + fixMul(dz, c);
    px /= 4096;
    pz = -pz / 4096;
    if (longRangeRadar) {
        px /= 4;
        pz /= 4;
    }
    px = radarX + radarWidth * px / 2048 + radarWidth / 2;
    pz = radarY + radarHeight * pz / 2048 + radarHeight / 2;
    if (px >= radarX && px <= radarX + radarWidth && pz >= radarY && pz <= radarY + radarHeight) {
        if (longRangeRadar) {
            if (pz < viewTop + 3)
                return;
            if (pz > viewBottom - 3)
                return;
            if (px < viewLeft + 3)
                return;
            if (px > viewRight - 3)
                return;
        }
        if (y < ship.y)
            drawBlip(px, pz, 1);
        else
            drawBlip(px, pz, 0);
    }
}

extern TYPE *enemyTypes;

/* The map of what is near the ship: enemies, tunnels and power-ups, which blink */
void drawRadarBlips(void)
{
    int i, s, c;
    ENEMY *p;
    TYPE *t;

    if (inTunnel == 1)
        return;
    s = fixSin(cameraHeading);
    c = fixCos(cameraHeading);
    for (i = 0; i < tunnelCount; i++) {
        penColor = 155;
        drawRadarBlip(tunnelFiles[i].at.x, tunnelFiles[i].at.y, tunnelFiles[i].at.z, s, c);
    }
    if (!cockpitMode || chaseView) {
    penColor = 151;
    for (i = 0; i < enemyCount; i++) {
        p = &enemies[i];
        if ((longRangeRadar || p->alive) && p->health > 0 && p->state != 301) {
            t = &enemyTypes[p->type];
            if (t->logic != 18 && t->logic != 33) {
                switch ((unsigned)t->logic) {
                case 2:
                case 4:
                case 7:
                case 8:
                case 16:
                case 38:
                case 39:
                case 40:
                    penColor = 148;
                    break;
                default:
                    penColor = 63;
                    break;
                }
                drawRadarBlip(p->at.x, p->at.y, p->at.z, s, c);
            }
        }
    }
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
        if (!(powerUps[i].flags & 0x80000000))
            drawRadarBlip(powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, s, c);
    }
    if (netGame)
        drawPlayerBlips(s, c);
}

void popMatrix(), drawPixel(), setModelPlace(), drawModel(), setCameraMatrix(), pushTurnedMatrix(), clearRadar();

void clearRadar(int color)
{
    int i;
    unsigned char *p;

    for (i = 0; i < radarHeight; i++) {
        p = rows[radarY + i] + radarX;
        memset(p, lightTable[color], radarWidth);
    }
}

void drawCompassArrow(int angle);
extern int zoom, lookPitch, lookHeading, joystickButtons;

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
    radarX = 270;
    radarY = 2;
    radarWidth = 45;
    radarHeight = 38;
    if (screenWidth != 320) {
        radarX = 540;
        radarWidth = 90;
    }
    if (cockpitMode) {
        radarX -= screenWidth - viewRight;
        radarY += viewTop;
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
    setModelPlace(at);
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
}

typedef struct { int command, id; char name[16]; } TEXTURE;

int triangleX[4] = { 0, 20, -20 }, triangleY[4] = { 20, -20, -20 };

/* The screen with the radar in the cockpit, which is a part of the cockpit's model */
void drawNavTarget(void)
{
    TEXTURE t;
    FACE f;
    VEC from, size, at;
    VEC *v;
    ENEMY *e;
    TYPE *type;
    int i, x, y, dx, dz, s, c, below;

    v = (VEC *)(simpleCockpitModel + 5);
    from.x = v[29].x;
    size.x = mulDiv(v[30].x - from.x, 45, 53);
    from.y = v[17].y + mulDiv(v[29].y - v[17].y, 80, 125);
    size.y = mulDiv(v[29].y - from.y, 26, 45);
    from.z = v[17].z + mulDiv(v[29].z - v[17].z, 80, 125);
    size.z = mulDiv(v[29].z - from.z, 26, 45);
    s = fixSin(goalBearing);
    c = fixCos(goalBearing);
    for (i = 0; i < 3; i++) {
        x = fixMul(triangleX[i], c) - fixMul(triangleY[i], s);
        y = fixMul(triangleX[i], s) + fixMul(triangleY[i], c);
        at.x = from.x + mulDiv(x, size.x, 24);
        at.y = from.y - mulDiv(y, size.y, 24);
        at.z = from.z - mulDiv(y, size.z, 24);
        worldToView(i, &at);
    }
    vertices[0].texture[0] = 128 * 65536;
    vertices[0].texture[1] = 0;
    vertices[1].texture[0] = 255 * 65536;
    vertices[1].texture[1] = 255 * 65536;
    vertices[2].texture[0] = 65536;
    vertices[2].texture[1] = 255 * 65536;
    strcpy(t.name, "navtar01.raw");
    t.id = 0;
    setTexture(&t);
    f.count = 3;
    f.normalX = 0;
    f.normalY = 0;
    f.normalZ = -65535;
    f.distance = 0;
    f.v[0] = 0;
    f.v[1] = 1;
    f.v[2] = 2;
    drawLitFace(&f);
    s = fixSin(shipHeading);
    c = fixCos(shipHeading);
    penColor = 63;
    for (i = 0; i < enemyCount; i++) {
        e = &enemies[i];
        if (e->health <= 0 || e->state == 301)
            continue;
        type = &enemyTypes[e->type];
        if (type->logic == 18 || type->logic == 33)
            continue;
        switch ((unsigned)type->logic) {
        case 2:
        case 4:
        case 7:
        case 8:
        case 16:
        case 38:
        case 39:
        case 40:
            penColor = 148;
            break;
        default:
            penColor = 63;
            break;
        }
        dx = DELTA(e->at.x, ship.x);
        dz = DELTA(e->at.z, ship.z);
        x = fixMul(dx, c) - fixMul(dz, s);
        y = fixMul(dx, s) + fixMul(dz, c);
        x /= 4096;
        y /= 4096;
        if (x < -2048 || x > 2048 || y < -2048 || y > 2048)
            continue;
        at.x = from.x + mulDiv(x, size.x, 2048);
        at.y = mulDiv(y, size.y, 2048) + from.y;
        at.z = mulDiv(y, size.z, 2048) + from.z;
        worldToView(0, &at);
        below = 0;
        if (e->at.y < ship.y)
            below = 1;
        drawBlip3D(vertices[0].x, vertices[0].y, vertices[0].z, below);
    }
}
