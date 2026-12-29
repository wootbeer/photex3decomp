/* Fury3's navtarg.c. Changed in the editor: drawSatelliteMap, for the letters of 7 lines */
#include "game.h"

int *compassModel;

BOX shellBox;
int *shellModel;
int radarX = 0, radarY = 0, radarWidth = 10, radarHeight = 10;
int triangleX[3] = { 0, 20, -20 };
int triangleY[3] = { 20, -20, -20 };
int shipMarkColor = 96, shipMarkStep = 1, powerUpBlipColor = 96, powerUpBlipStep = 1;

/* A small diamond, for a target */
void drawMapBlip(int x, int y, int hollow)
{
    char color = lightTable[penColor & 255], black = lightTable[0];
    unsigned char *pixel;

    if (!hollow)
        rows[y - 2][x] = black;
    pixel = rows[y - 1] + x - 1;
    pixel[0] = black;
    if (!hollow)
        pixel[1] = color;
    else
        pixel[1] = black;
    pixel[2] = black;
    pixel = rows[y] + x - 2;
    pixel[0] = black;
    pixel[1] = color;
    pixel[2] = color;
    pixel[3] = color;
    pixel[4] = black;
    pixel = rows[y + 1] + x - 1;
    pixel[0] = black;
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

/* The planet that turns in the cockpit */
void initPlanetMap(void)
{
    shellModel = loadModel("shell.bin");
    shellBox = computeModelSize(shellModel);
}

void killPlanetMap(void)
{
    freeModel(shellModel);
}

/* Draws the ground around the ship on the planet's texture */
void drawPlanetMap(void)
{
    TEXTURENAME texture;
    int pageX, pageY, x, z, i, j;
    unsigned char *pixel;

    texture.id = 0;
    strcpy(texture.name, "mplanet.raw");
    setTex(&texture);
    pageX = textureU / 65536;
    pageY = textureV / 65536;
    z = computeGridZ(ship.at.z) - 32 & 255;
    for (i = 0; i < 64; i++) {
        pixel = texturePage + (pageY << 8) + pageX;
        x = computeGridX(ship.at.x) - 32 & 255;
        for (j = 64; j > 0; j--) {
            *pixel = groundColors[groundTextures[(z << 8) + x]];
            x = x + 1 & 255;
            pixel++;
        }
        pageY++;
        z = z + 1 & 255;
    }
}

void displayMapBackground(void)
{
    int x, y, oldEyeX, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom, oldEyeY, oldEyeZ;
    CAMERA camera;

    if (levelKind == 1 || ceilingFlag)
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
    pushTurnedMatrix(0, ship.heading + 32768, 0, 0, 0, 0);
    eyeX = 0;
    eyeY = 0;
    eyeZ = -(shellBox.size * 7 / 8);
    camera.at.x = 0;
    camera.at.y = 0;
    camera.at.z = 0;
    setPlace(&camera);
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
        x = radarX + radarWidth / 2;
        y = radarY + radarHeight / 2;
        penColor = shipMarkColor;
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

    if (levelKind == 1 || ceilingFlag)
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
    setCameraMatrix(16383, 0, ship.heading);
    eyeX = ship.at.x;
    eyeZ = ship.at.z;
    eyeY = groundHeight(ship.at.z, ship.at.x) + skyHeight * 2;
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

/* The enemies, the ship, the tunnels and the power-ups on the satellite's map */
void drawMapModels(int color)
{
    ENEMYTYPE *type;
    ENEMY *enemy;
    int n, tunnel, i, x, y;
    VEC middle;
    int oldEyeX, oldEyeY, oldEyeZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom;
    CAMERA camera;

    if (levelKind == 1 || ceilingFlag)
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
    setCameraMatrix(16383, 0, ship.heading);
    eyeX = ship.at.x;
    eyeZ = ship.at.z;
    eyeY = groundHeight(eyeZ, eyeX) + skyHeight * 2;
    flatModels = 1;
    for (n = 0; n < enemyCount; n++) {
        enemy = &enemies[n];
        if (enemy->health <= 0)
            continue;
        camera.at.x = enemy->at.x;
        camera.at.y = enemy->at.y;
        camera.at.z = enemy->at.z;
        setPlace(&camera);
        middle.x = 0;
        middle.y = 0;
        middle.z = 0;
        worldToView(0, &middle);
        if (vertices[0].z < 0 || vertices[0].x > vertices[0].z || vertices[0].x < -vertices[0].z || vertices[0].z < vertices[0].y ||
            vertices[0].y < -vertices[0].z)
            continue;
        type = &enemyTypes[enemy->type];
        if (type->logic == 18 || type->logic == 33)
            continue;
        switch ((unsigned)type->logic) {
        case 2:
        case 4:
        case 7:
        case 8:
        case 16:
        case 26:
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
        pushTurnedMatrix(enemies[n].pitch, enemies[n].bank, enemies[n].heading, 0, 0, 0);
        drawModel(enemyTypes[enemies[n].type].complexModel);
        popMatrix();
    }
    faceColor = -96 - color;
    camera.at.x = ship.at.x;
    camera.at.y = eyeY - 0x100000;
    camera.at.z = ship.at.z;
    setPlace(&camera);
    pushTurnedMatrix(0, 0, ship.heading, 0, 0, 0);
    drawModel(shipModel);
    popMatrix();
    for (tunnel = 0; tunnel < tunnelCount; tunnel++) {
        camera.at.x = tunnelFiles[tunnel].from.x;
        camera.at.y = tunnelFiles[tunnel].from.y;
        camera.at.z = tunnelFiles[tunnel].from.z;
        setPlace(&camera);
        middle.x = 0;
        middle.y = 0;
        middle.z = 0;
        worldToView(0, &middle);
        penColor = 155;
        if (vertices[0].sx != -1) {
            x = vertices[0].sx >> 16;
            y = vertices[0].sy >> 16;
            if (screenWidth - 5 >= x && x >= 5 && y >= 5 && screenHeight - 5 >= y)
                drawMapBlip(x, y, 0);
        }
    }
    for (i = 0; i < powerUpCount; i++)
        if (!(powerUps[i].kind & 0x80000000)) {
            camera.at.x = powerUps[i].at.x;
            camera.at.y = powerUps[i].at.y;
            camera.at.z = powerUps[i].at.z;
            setPlace(&camera);
            middle.x = 0;
            middle.y = 0;
            middle.z = 0;
            worldToView(0, &middle);
            penColor = color + 96;
            if (vertices[0].sx != -1) {
                x = vertices[0].sx >> 16;
                y = vertices[0].sy >> 16;
                if (screenWidth - 5 >= x && x >= 5 && y >= 5 && screenHeight - 5 >= y)
                    drawMapBlip(x, y, 0);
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
            error("Cannot open mapback.raw");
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
    y = screenHeight / 2 - 7;
    drawText(s, x, y);
    flipFrame();
    if (levelKind != 1 && !ceilingFlag)
        drawMapGround();
    else
        clearFrame();
    for (;;) {
        if (levelKind == 1 || ceilingFlag) {
            sprintf(s, "Satellite Communication Unavailable.");
            x = (screenWidth - textWidth(s)) / 2;
            y = screenHeight / 2 - 7;
            drawText(s, x, y);
        } else {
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
            x = computeGridX(ship.at.x);
            y = computeGridZ(ship.at.z);
            sprintf(s, "Sect %d,%d", x, y);
            width = textWidth(s);
            x = (screenWidth - width) / 2;
            y = screenHeight / 2 + 49;
            solidBox(x, y, width + x, y + 6, 8);
            drawBrightText(s, x, y);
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

void initMap(void)
{
    compassModel = loadModel("navtarg.bin");
    initPlanetMap();
}

void killMap(void)
{
    freeModel(compassModel);
    killPlanetMap();
}

/* Where the map is on the screen, and how large */
void computeMapSize(void)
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

void displayMap(void)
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
        computeMapSize();
        displayMapBackground();
        if (!cockpitMode || chaseView) {
            drawCompassOnly(goalBearing);
            computeMapSize();
            drawRadarBlips();
        }
        if (cockpitMode == 1 && !chaseView) {
            computeMapSize();
            drawRadarBlips();
        }
    } else {
        computeMapSize();
        displayMapBackground();
        computeMapSize();
        drawRadarBlips();
        drawCompassOnly(goalBearing);
    }
}

/* A target on the map: hollow when it is higher than the player */
void drawMapDot(int x, int y, int z, int sinH, int cosH)
{
    int dx, dz, turnedX, mapX, mapY;

    dx = (x << 4) - (ship.at.x << 4) >> 4;
    dz = (z << 4) - (ship.at.z << 4) >> 4;
    mapX = fixMul(dx, cosH) - fixMul(dz, sinH);
    turnedX = fixMul(dx, sinH);
    mapY = turnedX + fixMul(dz, cosH);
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
        if (y < ship.at.y)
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
    for (i = 0; i < tunnelCount; i++) {
        penColor = 155;
        drawMapDot(tunnelFiles[i].from.x, tunnelFiles[i].from.y, tunnelFiles[i].from.z, sinH, cosH);
    }
    if (!cockpitMode || chaseView) {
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
                case 26:
                case 38:
                case 39:
                case 40:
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
    int oldX, oldY, oldZ, oldScaleX, oldScaleY, oldCenterX, oldCenterY, oldZoom, at[4];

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
        int y, x;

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

void endOfRadar(void)
{
}

/* The screen with the radar in the cockpit, which is a part of the cockpit's model */
void drawNavTarget(void)
{
    VEC size, *corners, from, at;
    TRIANGLE face;
    ENEMY *enemy;
    TEXTURENAME texture;
    int i, cosH, below, dx, sinH, x, y, dz;
    ENEMYTYPE *type;

    corners = (VEC *)(simpleCockpitModel + 5);
    from.x = corners[29].x;
    size.x = mulDiv(corners[30].x - from.x, 45, 53);
    from.y = corners[17].y + mulDiv(corners[29].y - corners[17].y, 80, 125);
    size.y = mulDiv(corners[29].y - from.y, 26, 45);
    from.z = corners[17].z + mulDiv(corners[29].z - corners[17].z, 80, 125);
    size.z = mulDiv(corners[29].z - from.z, 26, 45);
    sinH = sine(goalBearing);
    cosH = cosine(goalBearing);
    for (i = 0; i < 3; i++) {
        x = fixMul(triangleX[i], cosH) - fixMul(triangleY[i], sinH);
        y = fixMul(triangleX[i], sinH) + fixMul(triangleY[i], cosH);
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
    strcpy(texture.name, "navtar01.raw");
    texture.id = 0;
    setTex(&texture);
    face.count = 3;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    litFace(&face);
    sinH = sine(ship.heading);
    cosH = cosine(ship.heading);
    penColor = 63;
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (enemy->health <= 0 || enemy->state == 301)
            continue;
        type = &enemyTypes[enemy->type];
        if (type->logic == 18 || type->logic == 33)
            continue;
        switch ((unsigned)type->logic) {
        case 2:
        case 4:
        case 7:
        case 8:
        case 16:
        case 26:
        case 38:
        case 39:
        case 40:
            penColor = 148;
            break;
        default:
            penColor = 63;
            break;
        }
        dx = DELTA(enemy->at.x, ship.at.x);
        dz = DELTA(enemy->at.z, ship.at.z);
        x = fixMul(dx, cosH) - fixMul(dz, sinH);
        y = fixMul(dx, sinH) + fixMul(dz, cosH);
        x /= 4096;
        y /= 4096;
        if (x < -2048 || x > 2048 || y < -2048 || y > 2048)
            continue;
        at.x = from.x + mulDiv(x, size.x, 2048);
        at.y = mulDiv(y, size.y, 2048) + from.y;
        at.z = mulDiv(y, size.z, 2048) + from.z;
        worldToView(0, &at);
        below = 0;
        if (enemy->at.y < ship.at.y)
            below = 1;
        drawBlip3D(vertices[0].x, vertices[0].y, vertices[0].z, below);
    }
}
