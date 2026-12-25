#include "game.h"

/* declared by address */
extern int inTunnel, ceilingFlag, zoom, centerX, centerY, scaleX, scaleY, viewA, viewB, viewC, longRangeRadar, radarX, radarY,
    radarWidth, radarHeight, shipHeading, cockpitMode, chaseView, penColor, faceColor, textureU, textureV, skyHeight, flatModels,
    enemyCount, tunnelCount, powerUpCount, windowChanged;
extern unsigned char *texturePage, *groundTextures, groundColors[256], *frameBuffer, keys[128];
void freeModel();
void drawModel();
void setTexture();
int sectorX();
int sectorZ();
int groundHeight();
int setModelPlace();
void setCameraMatrix();
void pushTurnedMatrix();
void popMatrix();
void drawPixel();
void drawMapSquares();
void drawBlip();
void worldToView();
void clearFrame();
void flipFrame();
void waitIdle();
void drawText();
void drawBrightText();
int textWidth();
void fillRectangle();
void screenShot();
void askClear();

typedef struct { VEC low, high, middle; int size; VEC half; } BOX;
BOX measureModel(int *);

typedef struct { int command; VEC at; } PLACE;
typedef struct { int command, id; char name[16]; } TEXTURE;
typedef struct { VEC at; int pitch, bank, heading, type, health, logicState[17], state, logicTimers[7], alive, matrixAndGun[11]; } ENEMY;
extern ENEMY *enemies;
typedef struct { int unknown, *model, more, logic, restOfType[141]; } TYPE;
extern TYPE *enemyTypes;
extern struct { char name[48]; VEC at; int unknown[1472]; } tunnelFiles[10];
extern struct { VEC at; int flags, unknown[2]; } powerUps[];

BOX shellBox;
int *shellModel;

int shipMarkColor = 96, shipMarkStep = 1;

/* The planet that turns in the cockpit */
void loadShellModel(void)
{
    shellModel = loadModel("shell.bin");
    shellBox = measureModel(shellModel);
}

void freeShellModel(void)
{
    freeModel(shellModel);
}

/* Draws the ground around the ship on the planet's texture */
void drawPlanetMap(void)
{
    TEXTURE t;
    int at, u, v, x, z, i, j;
    unsigned char *p;

    t.id = 0;
    strcpy(t.name, "mplanet.raw");
    setTexture(&t);
    u = textureU / 65536;
    v = textureV / 65536;
    at = (v << 8) + u;
    z = sectorZ(ship.z) - 32 & 255;
    for (i = 0; i < 64; i++) {
        p = texturePage + at;
        for (j = 0, x = sectorX(ship.x) - 32 & 255; j < 64; j++) {
            *p++ = groundColors[groundTextures[(z << 8) + x]];
            x = x + 1 & 255;
        }
        at += 256;
        z = z + 1 & 255;
    }
}

void drawPlanet(void)
{
    PLACE at;
    int x, y, oldEyeX, oldEyeY, oldEyeZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom;

    if (inTunnel == 1 || ceilingFlag)
        return;
    oldEyeX = eyeX;
    oldEyeY = eyeY;
    oldEyeZ = eyeZ;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = zoom;
    if (!longRangeRadar) {
        radarX = 270;
        radarY = 2;
        radarWidth = 45;
        radarHeight = 38;
    } else {
        radarX = 79;
        radarY = 34;
        radarWidth = 163;
        radarHeight = 116;
    }
    scaleX = (radarWidth << 16) / 2;
    scaleY = -((radarHeight << 16) / 2);
    centerX = (radarX + radarWidth / 2) << 16;
    centerY = (radarY + radarHeight / 2) << 16;
    zoom = 65536;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    setCameraMatrix(0, 0, 0);
    pushTurnedMatrix(0, shipHeading + 32768, 0, 0, 0, 0);
    eyeX = 0;
    eyeY = 0;
    eyeZ = -(shellBox.size * 7 / 8);
    at.at.x = 0;
    at.at.y = 0;
    at.at.z = 0;
    setModelPlace(&at);
    drawPlanetMap();
    drawModel(shellModel);
    popMatrix();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = oldEyeX;
    eyeY = oldEyeY;
    eyeZ = oldEyeZ;
    if (cockpitMode && !chaseView) {
        shipMarkColor += shipMarkStep;
        if (shipMarkColor > 127) {
            shipMarkStep = -1;
            shipMarkColor = 126;
        }
        if (shipMarkColor < 96) {
            shipMarkStep = 1;
            shipMarkColor = 97;
        }
        penColor = shipMarkColor;
        x = radarX + radarWidth / 2;
        y = radarY + radarHeight / 2;
        drawPixel(x, y);
        drawPixel(x - 1, y);
        drawPixel(x + 1, y);
        drawPixel(x, y - 1);
        y++;
        drawPixel(x - 2, y);
        drawPixel(x - 1, y);
        drawPixel(x, y);
        drawPixel(x + 1, y);
        drawPixel(x + 2, y);
    }
}

/* The ground from high above, for the satellite's map */
void drawMapGround(void)
{
    int oldEyeX, oldEyeY, oldEyeZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom;

    if (inTunnel == 1 || ceilingFlag)
        return;
    oldEyeX = eyeX;
    oldEyeY = eyeY;
    oldEyeZ = eyeZ;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = zoom;
    if (!longRangeRadar) {
        radarX = 270;
        radarY = 2;
        radarWidth = 45;
        radarHeight = 38;
    } else {
        radarX = 34;
        radarY = 1;
        radarWidth = 252;
        radarHeight = 198;
    }
    scaleX = (radarWidth << 16) / 2;
    scaleY = -((radarHeight << 16) / 2);
    centerX = (radarX + radarWidth / 2) << 16;
    centerY = (radarY + radarHeight / 2) << 16;
    zoom = 65536;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    setCameraMatrix(16383, 0, shipHeading);
    eyeX = ship.x;
    eyeZ = ship.z;
    eyeY = groundHeight(ship.z, ship.x) + skyHeight * 2;
    drawMapSquares();
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = oldEyeX;
    eyeY = oldEyeY;
    eyeZ = oldEyeZ;
}

extern int *shipModel;

/* The enemies, the ship, the tunnels and the power-ups on the satellite's map */
void drawMapModels(int color)
{
    PLACE at;
    VEC middle;
    ENEMY *e;
    TYPE *t;
    int i, x, y, oldEyeX, oldEyeY, oldEyeZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom;

    if (inTunnel == 1 || ceilingFlag)
        return;
    oldEyeX = eyeX;
    oldEyeY = eyeY;
    oldEyeZ = eyeZ;
    oldScaleX = scaleX;
    oldScaleY = scaleY;
    oldCenterX = centerX;
    oldCenterY = centerY;
    oldZoom = zoom;
    if (!longRangeRadar) {
        radarX = 270;
        radarY = 2;
        radarWidth = 45;
        radarHeight = 38;
    } else {
        radarX = 34;
        radarY = 1;
        radarWidth = 252;
        radarHeight = 198;
    }
    scaleX = (radarWidth << 16) / 2;
    scaleY = -((radarHeight << 16) / 2);
    centerX = (radarX + radarWidth / 2) << 16;
    centerY = (radarY + radarHeight / 2) << 16;
    zoom = 65536;
    viewA = 0;
    viewB = 0;
    viewC = 65535;
    setCameraMatrix(16383, 0, shipHeading);
    eyeX = ship.x;
    eyeZ = ship.z;
    eyeY = groundHeight(eyeZ, eyeX) + skyHeight * 2;
    flatModels = 1;
    for (i = 0; i < enemyCount; i++) {
        e = &enemies[i];
        if (e->health <= 0)
            continue;
        at.at.x = e->at.x;
        at.at.y = e->at.y;
        at.at.z = e->at.z;
        setModelPlace(&at);
        middle.x = 0;
        middle.y = 0;
        middle.z = 0;
        worldToView(0, &middle);
        if (vertices[0].z < 0 || vertices[0].x > vertices[0].z || vertices[0].x < -vertices[0].z || vertices[0].z < vertices[0].y ||
            vertices[0].y < -vertices[0].z)
            continue;
        t = &enemyTypes[e->type];
        if (t->logic == 18 || t->logic == 33)
            continue;
        switch ((unsigned)t->logic) {
        case 2:
        case 4:
        case 7:
        case 8:
        case 16:
        case 38:
        case 39:
        case 40:
            faceColor = 128;
            break;
        default:
            faceColor = 32;
            break;
        }
        faceColor += color;
        faceColor = -faceColor;
        pushTurnedMatrix(enemies[i].pitch, enemies[i].bank, enemies[i].heading, 0, 0, 0);
        drawModel(enemyTypes[enemies[i].type].model);
        popMatrix();
    }
    faceColor = -96 - color;
    at.at.x = ship.x;
    at.at.z = ship.z;
    at.at.y = eyeY - 0x100000;
    setModelPlace(&at);
    pushTurnedMatrix(0, 0, shipHeading, 0, 0, 0);
    drawModel(shipModel);
    popMatrix();
    for (i = 0; i < tunnelCount; i++) {
        at.at.x = tunnelFiles[i].at.x;
        at.at.y = tunnelFiles[i].at.y;
        at.at.z = tunnelFiles[i].at.z;
        setModelPlace(&at);
        middle.x = 0;
        middle.y = 0;
        middle.z = 0;
        worldToView(0, &middle);
        penColor = 155;
        if (vertices[0].sx != -1) {
            x = vertices[0].sx >> 16;
            y = vertices[0].sy >> 16;
            if (screenWidth - 5 >= x && x >= 5 && y >= 5 && screenHeight - 5 >= y)
                drawBlip(x, y, 0);
        }
    }
    for (i = 0; i < powerUpCount; i++)
        if (!(powerUps[i].flags & 0x80000000)) {
            at.at.x = powerUps[i].at.x;
            at.at.y = powerUps[i].at.y;
            at.at.z = powerUps[i].at.z;
            setModelPlace(&at);
            middle.x = 0;
            middle.y = 0;
            middle.z = 0;
            worldToView(0, &middle);
            penColor = color + 96;
            if (vertices[0].sx != -1) {
                x = vertices[0].sx >> 16;
                y = vertices[0].sy >> 16;
                if (screenWidth - 5 >= x && x >= 5 && y >= 5 && screenHeight - 5 >= y)
                    drawBlip(x, y, 0);
            }
        }
    scaleX = oldScaleX;
    scaleY = oldScaleY;
    centerX = oldCenterX;
    centerY = oldCenterY;
    zoom = oldZoom;
    eyeX = oldEyeX;
    eyeY = oldEyeY;
    eyeZ = oldEyeZ;
    flatModels = 0;
}

/* The map over the whole screen, until Tab is pressed */
void drawSatelliteMap(void)
{
    char s[80];
    unsigned char *back;
    FILE *f;
    int i, x, y, width, pixel, color = 16, step = 1;

    windowChanged = 0;
    back = malloc(screenHeight * screenWidth);
    if (back) {
        f = openFile("art", "mapback.raw", "rb");
        if (!f)
            fatalError("Cannot open mapback.raw");
        fread(back, screenWidth, screenHeight, f);
        fclose(f);
    }
    if (back)
        for (i = 0; i < 64000; i++)
            frameBuffer[i] = lightTable[back[i]];
    else
        clearFrame();
    sprintf(s, "Computing satellite view...");
    x = (screenWidth - textWidth(s)) / 2;
    y = screenHeight / 2 - 8;
    drawText(s, x, y);
    flipFrame();
    if (inTunnel != 1 && !ceilingFlag)
        drawMapGround();
    else
        clearFrame();
    for (;;) {
        if (inTunnel != 1 && !ceilingFlag) {
            color += step;
            if (color > 31) {
                step = -1;
                color = 30;
            }
            if (color < 16) {
                step = 1;
                color = 17;
            }
            drawMapModels(color);
            x = sectorX(ship.x);
            y = sectorZ(ship.z);
            sprintf(s, "Sect %d,%d", x, y);
            width = textWidth(s);
            x = (screenWidth - width) / 2;
            y = screenHeight / 2 + 56;
            fillRectangle(x, y, width + x, y + 7, 8);
            drawBrightText(s, x, y);
        } else {
            sprintf(s, "Satellite Communication Unavailable.");
            x = (screenWidth - textWidth(s)) / 2;
            y = screenHeight / 2 - 8;
            drawText(s, x, y);
        }
        if (back)
            for (i = 0; i < 64000; i++) {
                pixel = back[i];
                if (pixel)
                    frameBuffer[i] = lightTable[pixel];
            }
        flipFrame();
        waitIdle();
        if (keys[15]) {
            keys[15] = 0;
            longRangeRadar = 0;
            break;
        }
        if (keys[1])
            break;
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (!longRangeRadar)
            break;
        if (windowChanged) {
            longRangeRadar = 0;
            windowChanged = 0;
            break;
        }
    }
    askClear();
    if (back)
        free(back);
}
