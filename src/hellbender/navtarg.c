#include "game.h"

/* The compass, the radar around it and the map in the corner */
int *compassModel, *mapShipModel;

int radarX = 0, radarY = 0, radarWidth = 10, radarHeight = 10;
int mapRange = 64; /* squares */
/* What is called unused has its place in the program, but nothing uses it */
int powerUpBlipColor = 96, powerUpBlipStep = 1, unusedBlip = 0, unusedBlipStep = 1;

/* What of the caverns is near: 1 is rock, 2 is open, 3 has an opening to the surface. The ship is in the middle */

int cavernOpen;
unsigned char cavernMap[128][128], cavernMarks[128][128];

static int mapY, mapX, cavernX, cavernZ, mapWidth, mapHeight;
static unsigned char cavernSeen[21][21];

void drawMapBlip(int x, int y, int hollow)
{
    if (colorBits == 8) {
        char *p, color = lightTable[penColor & 255], black = lightTable[0];

        if (!hollow)
            rows[y - 2][x] = black;
        p = rows[y - 1] + x - 1;
        p[0] = black;
        p[1] = color;
        if (hollow)
            p[1] = black;
        p[2] = black;
        p = rows[y] + x - 2;
        p[0] = black;
        p[1] = color;
        p[2] = color;
        p[3] = color;
        p[4] = black;
        p = rows[y + 1] + x - 1;
        p[0] = black;
        p[1] = color;
        if (hollow)
            p[1] = black;
        p[2] = black;
        if (!hollow)
            rows[y + 2][x] = black;
    } else {
        unsigned short *p, color = wideColors[penColor & 255];

        if (!hollow)
            ((unsigned short *)rows[y - 2])[x] = wideColors[0];
        p = (unsigned short *)rows[y - 1] + x - 1;
        p[0] = wideColors[0];
        if (!hollow)
            p[1] = color;
        else
            p[1] = wideColors[0];
        p[2] = wideColors[0];
        p = (unsigned short *)rows[y] + x - 2;
        p[0] = wideColors[0];
        p[1] = color;
        p[2] = color;
        p[3] = color;
        p[4] = wideColors[0];
        p = (unsigned short *)rows[y + 1] + x - 1;
        p[0] = wideColors[0];
        if (!hollow)
            p[1] = color;
        else
            p[1] = wideColors[0];
        p[2] = wideColors[0];
        if (!hollow)
            ((unsigned short *)rows[y + 2])[x] = wideColors[0];
    }
}

/* Fury3 and TV draw their radars' blips with it. Here nothing calls it and the program doesn't have it; that it was still in
   the source, as a static function, is a guess */
static void drawBlip3D(int x, int y, int z, int hollow)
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

/* The pilot's name beside the blip, on the big radar */
void drawRadarName(int x, int y, int z, int sinTurn, int cosTurn, int player)
{
    int up, right, dx, dz;

    if (bigRadar) {
        dx = DELTA(x, ship.at.x);
        dz = DELTA(z, ship.at.z);
        right = fixMul(dx, cosTurn) - fixMul(dz, sinTurn);
        up = fixMul(dx, sinTurn) + fixMul(dz, cosTurn);
        right = right / 2048;
        up = up / 2048;
        right = right / 4 * radarWidth / 2048;
        up = -(up / 4 * radarHeight / 2048);
        right += radarWidth / 2;
        up += radarHeight / 2;
        right += radarX;
        up += radarY;
        if (right >= radarX && right <= radarX + radarWidth && up >= radarY && up <= radarY + radarHeight
            && up >= viewTop + 3 && up <= viewBottom - 10 && right >= viewLeft + 3 && right <= viewRight - 3)
            drawText(players[player].name, right + 6, up);
    }
}

/* Empty in the program, and nothing calls them; the names are ours */
void emptyRadar1(void)
{
}

void emptyRadar2(void)
{
}

void emptyRadar3(void)
{
}

void emptyRadar4(void)
{
}

void emptyRadar5(int n)
{
}

void initMap(void)
{
    compassModel = loadModel("navtarg.bin");
    mapShipModel = loadModel("oldtarg.bin");
}

void killMap(void)
{
    freeModel(compassModel);
    freeModel(mapShipModel);
}

void setRadarPlace(void)
{
    radarX = screenWidth * 507 / 640;
    radarY = screenHeight * 6 / 480;
    radarWidth = screenWidth * 101 / 640;
    radarHeight = screenHeight * 101 / 480;
    if (chaseView && boomZoom != 65536)
        radarY = viewTop;
}

void setBigRadarPlace(void)
{
    radarWidth = viewRight - viewLeft;
    radarHeight = viewBottom - viewTop;
    radarX = viewLeft;
    radarY = viewTop;
}

void drawInstruments(void)
{
    int visible = mapOn && !lookHeading && !lookPitch && !shipFalling && !deadTime;

    if (visible) {
        if (ship.at.y > 0)
            drawGroundMap();
        else if (skyKind == 2)
            drawGroundMap();
        else
            drawCavernMap();
    }
    if (cockpitMode && !lookPitch && !lookHeading) {
        setRadarPlace();
        displayMap();
        if (netGame) {
            if (bigRadar) {
                setBigRadarPlace();
                drawNetRadar();
                setRadarPlace();
            } else
                drawNetRadar();
        }
        drawCompassArrow(goalHeading);
    }
}

/* A place in the world on the radar, which can be over the whole window */
void drawBigBlip(int x, int y, int z, int sinTurn, int cosTurn)
{
    int right, up;

    if (!bigRadar) {
        drawMapDot(x, y, z, sinTurn, cosTurn);
        return;
    }
    x -= ship.at.x;
    x = x << 6 >> 6;
    z -= ship.at.z;
    z = z << 6 >> 6;
    right = fixMul(x, cosTurn) - fixMul(z, sinTurn);
    up = fixMul(x, sinTurn) + fixMul(z, cosTurn);
    right = right / 2048 / 4 * radarWidth / 2048 + radarWidth / 2 + radarX;
    up = radarHeight / 2 - up / 2048 / 4 * radarHeight / 2048 + radarY;
    if (right >= radarX && radarX + radarWidth >= right && up >= radarY && radarY + radarHeight >= up && viewTop + 3 <= up &&
        viewBottom - 3 >= up && viewLeft + 3 <= right && viewRight - 3 >= right) {
        if (y < ship.at.y)
            drawMapBlip(right, up, 1);
        else
            drawMapBlip(right, up, 0);
    }
}

/* The same on the round one */
void drawMapDot(int x, int y, int z, int sinTurn, int cosTurn)
{
    int right, up, dx, dz, turnedX;

    dx = DELTA(x, ship.at.x);
    dz = DELTA(z, ship.at.z);
    right = fixMul(dx, cosTurn) - fixMul(dz, sinTurn);
    turnedX = fixMul(dx, sinTurn);
    up = turnedX + fixMul(dz, cosTurn);
    right = right / 2048;
    up = -(up / 2048);
    if (right > 1023 || right < -1023 || up > 1023 || up < -1023)
        return;
    if (right * right + up * up > 980000)
        return;
    right = right * radarWidth / 2048;
    up = up * radarHeight / 2048;
    right += radarX + radarWidth / 2;
    up += radarY + radarHeight / 2;
    if (radarX > right)
        error("Doh!");
    if (right > radarX + radarWidth)
        error("Doh2!");
    if (up < radarY)
        error("Doh3!");
    if (up > radarY + radarHeight)
        error("Doh4!");
    if (ship.at.y > y)
        drawMapBlip(right, up, 1);
    else
        drawMapBlip(right, up, 0);
}

/* The enemies and the power-ups on the radar */
void displayMap(void)
{
    int sinTurn, cosTurn, i;
    ENEMY *enemy;
    ENEMYTYPE *type;

    sinTurn = sine(cameraHeading);
    cosTurn = cosine(cameraHeading);
    penColor = 151;
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (!mapOn && !enemy->active)
            continue;
        if (enemy->health <= 0)
            continue;
        if (enemy->state == 301)
            continue;
        type = &enemyTypes[enemy->type];
        if (type->logic == 18 || type->logic == 33)
            continue;
        if (isGroundLogic(type->logic))
            penColor = 63;
        else
            penColor = 148;
        drawMapDot(enemy->at.x, enemy->at.y, enemy->at.z, sinTurn, cosTurn);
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
            drawMapDot(powerUps[i].at.x, powerUps[i].at.y, powerUps[i].at.z, sinTurn, cosTurn);
    }
}

/* The arrow to the next goal. It has another color, and a mark at the top, when the ship flies there */
void drawCompassArrow(int heading)
{
    CAMERA camera;
    int x, y;

    pushWindow3D(radarX, radarY, radarWidth, radarHeight);
    setLightVector(0, 0, 0);
    setAmbientLight(32768);
    setCameraTurn(0, 0, 0);
    setEye(0, 0, -49152);
    pushTurnedMatrix(0, 32768 - heading, 0, 0, 0, 0);
    heading &= 65535;
    if (heading > 30720 && heading < 34816)
        flatColor = -152;
    else
        flatColor = -101;
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
    drawModel(compassModel);
    popMatrix();
    heading &= 65535;
    popWindow3D();
    if (heading > 30720 && heading < 34816) {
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

void drawCompassOnly(int heading)
{
    drawCompassArrow(heading);
}

void setMapPlace(void)
{
    mapX = screenWidth * 479 / 640;
    mapY = screenHeight * 238 / 480;
    mapWidth = screenWidth * 160 / 640;
    mapHeight = screenHeight * 120 / 480;
}

/* The colors of the ground around the ship */
void drawGroundMap(void)
{
    CAMERA camera;
    char s[80];
    unsigned char *pixel;
    unsigned short *w;
    int range, stepX, stepZ, x, z, i, j, u, row, width, left, top, bottom, gridX, gridZ, columnWidth, columnLeft, columnTop;

    setMapPlace();
    range = mapRange << 16;
    stepX = range / mapWidth;
    stepZ = -(range / mapHeight);
    x = mulDiv(ship.at.x, 65536, 0x80000);
    z = mulDiv(ship.at.z, 65536, 0x80000);
    x -= range / 2;
    z += range / 2;
    if (colorBits == 8) {
        for (i = 0; i < mapHeight; i++) {
            j = mapWidth;
            u = x;
            row = z >> 16;
            pixel = rows[mapY + i];
            pixel += mapX;
            do {
                *pixel = lightTable[groundColors[groundSquares[row][u >> 16].texture]];
                u = u + stepX & 0x7fffff;
                pixel++;
                j--;
            } while (j > 0);
            z = z + stepZ & 0x7fffff;
        }
    } else {
        for (i = 0; i < mapHeight; i++) {
            j = mapWidth;
            u = x;
            row = z >> 16;
            w = (unsigned short *)rows[mapY + i];
            w += mapX;
            do {
                *w = wideColors[groundColors[groundSquares[row][u >> 16].texture]];
                u = u + stepX & 0x7fffff;
                w++;
                j--;
            } while (j > 0);
            z = z + stepZ & 0x7fffff;
        }
    }
    drawMapGoals();
    pushWindow3D(mapX, mapY, mapWidth, mapHeight);
    setLightVector(0, 0, 0);
    setCameraTurn(0, 0, 0);
    setAmbientLight(32768);
    setEye(0, 0, -98304);
    pushTurnedMatrix(0, -ship.heading, 0, 0, 0, 0);
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
    drawModel(mapShipModel);
    popMatrix();
    popWindow3D();
    gridX = computeGridX(ship.at.x);
    gridZ = computeGridX(ship.at.z);
    penColor = 159;
    drawLine(mapX + mapWidth / 2, mapY, mapX + mapWidth / 2, mapY + mapHeight);
    drawLine(mapX, mapY + mapHeight / 2, mapX + mapWidth, mapY + mapHeight / 2);
    sprintf(s, "%3d", gridZ);
    width = textWidth(s);
    left = mapWidth / 2 + mapX + 2;
    top = mapY + 1;
    solidBox(left, top, left + width, top + 7, 0, 0);
    drawTextInside(s, left, top + 1, left + width, top + 7, 47);
    sprintf(s, "%3d", gridX);
    columnWidth = textWidth(s);
    columnLeft = mapX;
    columnTop = mapHeight / 2 + mapY + 2;
    bottom = columnTop + 7;
    solidBox(columnLeft, columnTop, columnLeft + columnWidth, bottom, 0, 0);
    drawTextInside(s, columnLeft, columnTop + 1, columnLeft + columnWidth, bottom, 47);
    drawOutline(mapX, mapY, mapX + mapWidth - 1, mapY + mapHeight - 1, 47);
}

void drawMapGoals(void)
{
    int i, x, y, z;

    for (i = 1; i < goalCount; i++)
        if (goals[i].kind == GOAL_TUNNEL) {
            x = goals[i].at.x;
            y = goals[i].at.y;
            z = goals[i].at.z;
            drawGoalBlip(x, y, z, 143, 1);
        }
}

void drawGoalBlip(int x, int y, int z, int color, int hollow)
{
    int range, right, up;

    x -= ship.at.x;
    x = x << 6 >> 6;
    right = mulDiv(x, 65536, 0x80000);
    range = mapRange << 16;
    if (abs(right) < range / 2) {
        up = mulDiv((z - ship.at.z) << 6 >> 6, 65536, 0x80000);
        if (abs(up) < range / 2) {
            right += range / 2;
            up = range / 2 - up;
            right = mapX + mulDiv(right, mapWidth, range);
            up = mapY + mulDiv(up, mapHeight, range);
            penColor = color;
            drawMapBlip(right, up, hollow);
        }
    }
}

/* 0 where a cavern is closed, 2 where it goes up to the surface, 1 elsewhere */
int cavernSquareKind(int x, int z)
{
    int n, ceiling1, ceiling2, ceiling3, ceiling4, bottom, top, floors[4];

    x &= 127;
    z &= 127;
    floors[0] = cavernSquares[z][x].floor;
    floors[1] = cavernSquares[z][x + 1 & 127].floor;
    floors[2] = cavernSquares[z + 1 & 127][x + 1 & 127].floor;
    floors[3] = cavernSquares[z + 1 & 127][x].floor;
    ceiling1 = cavernSquares[z][x].ceiling;
    ceiling2 = cavernSquares[z][x + 1 & 127].ceiling;
    ceiling3 = cavernSquares[z + 1 & 127][x + 1 & 127].ceiling;
    ceiling4 = cavernSquares[z + 1 & 127][x].ceiling;
    n = 0;
    if (ceiling1 > floors[0])
        n++;
    if (ceiling2 > floors[1])
        n++;
    if (ceiling3 > floors[2])
        n++;
    if (ceiling4 > floors[3])
        n++;
    if (n > 0) {
        bottom = cavernBoxes[z][x].bottom;
        top = cavernBoxes[z][x].top;
        if (top >= ceiling1 && top >= ceiling2 && top >= ceiling3 && top >= ceiling4 && bottom <= floors[0] && bottom <= floors[1] &&
            bottom <= floors[2] && bottom <= floors[3])
            return 0;
        n = 0;
        if (ceiling1 == 0)
            n++;
        if (ceiling2 == 0)
            n++;
        if (ceiling3 == 0)
            n++;
        if (ceiling4 == 0)
            n++;
        return n >= 3 ? 2 : 1;
    }
    return 0;
}

/* Marks all that can be reached from a square, up to ten squares from the ship */
void exploreCavern(int column, int row, int x, int z)
{
    int kind;

    x &= 127;
    z &= 127;
    if (column < 0 || row < 0 || column > 20 || row > 20)
        return;
    if (cavernSeen[row][column])
        return;
    cavernSeen[row][column] = 1;
    kind = cavernSquareKind(x, z);
    if (kind <= 0)
        return;
    if (kind == 2) {
        if (ship.at.y < 0)
            cavernMap[z][x] = 152;
        cavernOpen = 1;
        cavernSeen[row][column] = 3;
    } else {
        if (ship.at.y < 0)
            cavernMap[z][x] = 31;
        cavernSeen[row][column] = 2;
    }
    exploreCavern(column + 1, row, x + 1, z);
    exploreCavern(column - 1, row, x - 1, z);
    exploreCavern(column, row + 1, x, z + 1);
    exploreCavern(column, row - 1, x, z - 1);
}

void lookIntoCaverns(void)
{
    int x, z;

    cavernOpen = 0;
    x = computeGridX(ship.at.x);
    z = computeGridZ(ship.at.z);
    memset(cavernSeen, 0, sizeof cavernSeen);
    if (ship.at.y < 0 || eyeY < 0 || groundHolesSeen)
        exploreCavern(10, 10, x, z);
    if (!cavernOpen && eyeY < 0) {
        cavernHolesSeen = 0;
        groundHolesSeen = 0;
    }
    cavernX = x - 10 & 127;
    cavernZ = z - 10 & 127;
}

int cavernSquareSeen(int x, int z)
{
    x = x - cavernX & 127;
    z = z - cavernZ & 127;
    if (x > 20)
        return 0;
    if (z > 20)
        return 0;
    return cavernSeen[z][x];
}

/* Not used */
void drawCavernsSeen(void)
{
    int x, z;

    for (z = 0; z <= 20; z++)
        for (x = 0; x < 20; x++) {
            switch (cavernSeen[z][x]) {
            case 0:
                penColor = 63;
                break;
            case 1:
                penColor = 0;
                break;
            case 2:
                penColor = 31;
                break;
            case 3:
                penColor = 152;
                break;
            }
            drawPixel(x, z);
        }
}

/* The parts of the caverns the ship has been near */
void drawCavernMap(void)
{
    unsigned char *pixel, c;
    char s[80];
    unsigned short *w;
    CAMERA camera;
    int u, stepX, stepZ, x, z, left, j, range, row, width, i, top, bottom;

    setMapPlace();
    range = mapRange << 16;
    stepX = range / mapWidth;
    stepZ = -(range / mapHeight);
    x = mulDiv(ship.at.x, 65536, 0x80000);
    z = mulDiv(ship.at.z, 65536, 0x80000);
    x -= range / 2;
    z += range / 2;
    if (colorBits == 8) {
        for (i = 0; i < mapHeight; i++) {
            j = mapWidth;
            u = x;
            row = z >> 16;
            pixel = rows[mapY + i];
            pixel += mapX;
            do {
                c = cavernMap[row][u >> 16];
                if (c)
                    *pixel = lightTable[c];
                u = u + stepX & 0x7fffff;
                pixel++;
                j--;
            } while (j > 0);
            z = z + stepZ & 0x7fffff;
        }
    } else {
        for (i = 0; i < mapHeight; i++) {
            j = mapWidth;
            u = x;
            row = z >> 16;
            w = (unsigned short *)rows[mapY + i];
            w += mapX;
            do {
                c = cavernMap[row][u >> 16];
                if (c)
                    *w = wideColors[c];
                u = u + stepX & 0x7fffff;
                w++;
                j--;
            } while (j > 0);
            z = z + stepZ & 0x7fffff;
        }
    }
    pushWindow3D(mapX, mapY, mapWidth, mapHeight);
    setLightVector(0, 0, 65535);
    setCameraTurn(0, 0, 0);
    setEye(0, 0, -196608);
    pushTurnedMatrix(0, -ship.heading, 0, 0, 0, 0);
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
    drawModel(mapShipModel);
    popMatrix();
    popWindow3D();
    x = computeGridX(ship.at.x);
    z = computeGridX(ship.at.z);
    sprintf(s, "%3d", z);
    width = textWidth(s);
    left = mapWidth / 2 + mapX + 2;
    top = mapY + 1;
    solidBox(left, top, left + width, top + 7, 0, 0);
    drawTextInside(s, left, top + 1, left + width, top + 7, 47);
    sprintf(s, "%3d", x);
    width = textWidth(s);
    left = mapX;
    top = mapHeight / 2 + mapY + 2;
    bottom = top + 7;
    solidBox(left, top, left + width, bottom, 0, 0);
    drawTextInside(s, left, top + 1, left + width, bottom, 47);
    drawOutline(mapX, mapY, mapX + mapWidth - 1, mapY + mapHeight - 1, 47);
}

void markCavern(int x, int z, int depth)
{
    int kind;

    if (depth > 256 || x < 0 || z < 0 || x >= 128 || z >= 128)
        return;
    if (cavernMarks[z][x])
        return;
    cavernMarks[z][x] = 1;
    kind = cavernSquareKind(x, z);
    if (kind <= 0)
        return;
    if (kind == 2)
        cavernMarks[z][x] = 3;
    else
        cavernMarks[z][x] = 2;
    depth++;
    markCavern(x + 1, z, depth);
    markCavern(x - 1, z, depth);
    markCavern(x, z + 1, depth);
    markCavern(x, z - 1, depth);
}

/* Empties the map of the caverns, when a level begins */
void markCaverns(void)
{
    int x, z;

    memset(cavernMap, 0, sizeof cavernMap);
    memset(cavernMap, 0, sizeof cavernMap);
    for (z = 0; z < 127; z++)
        for (x = 0; x < 127; x++)
            if (cavernSquareKind(x, z))
                markCavern(x, z, 0);
}

void loadCompassTextures(void)
{
    loadModelTextures(compassModel);
    loadModelTextures(mapShipModel);
}
