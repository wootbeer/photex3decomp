#include "game.h"

int loginTime;
void processEarthQuake();

int loginAngle = 0;

void recolorPicture(void)
{
    int mapped;
    int i;
    unsigned c;

    if (!plainPalette) {
        for (i = 0; i < 64000; i++) {
            c = frameBuffer[i];
            mapped = colorMap[c];
            c = mapped;
            frameBuffer[i] = lightTable[c];
        }
    } else {
        for (i = 0; 64000 > i; i++) {
            c = frameBuffer[i];
            frameBuffer[i] = lightTable[c];
        }
    }
}

/* Shows an enemy from all sides, and its description letter by letter: true if the player wants to see no more */
int briefEnemy(ENEMY *enemy)
{
    unsigned char *picture, clear;
    FILE *f;
    char s[80], *word, *space;
    ENEMYTYPE *type;

    int x, y, before, now, size, angle = 0, cosA, sinA, length, i;
    unsigned n = 0;

    waitNoKey();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        error("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    before = getTime();
    setWindowSize(29, 27, 290, 124);
    x = 48;
    y = 148;
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    for (;;) {
        setWindowSize(29, 27, 290, 124);
        clearObjects();
        type = &enemyTypes[enemy->type];
        size = type->modelRadius * 2;
        angle += frameTime / 4;
        cosA = cosine(angle);
        sinA = sine(angle);
        eyeX = fixMul(size, cosA) + enemy->at.x;
        eyeZ = fixMul(size, sinA) + enemy->at.z;
        eyeY = groundHeight(eyeZ, eyeX);
        if (eyeY < enemy->at.y)
            eyeY = enemy->at.y;
        eyeY += size / 2;
        cameraHeading = -angle + 0xc000;
        cameraBank = 0;
        cameraPitch = atan2(eyeY - enemy->at.y, size) / PI * 32768.0;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        initKeyBuffer();
        readJoystickNow();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            error("Cannot brief a tunnel!");
        if (n < strlen(type->description)) {
            sprintf(s, "%c", type->description[n]);
            n++;
            drawBrightText(s, x, y);
            x += textWidth(s);
            if ((int)type->description[n] == ' ') {
                word = type->description + n + 1;
                space = strchr(word, ' ');
                if (space)
                    length = space - word;
                else
                    length = strlen(word);
                if (length * 7 + x > screenWidth - 48) {
                    x = 48;
                    y += 8;
                    n++;
                }
            }
        }
        drawFrame();
        setWindowSize(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        showFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = now;
        gameTime += frameTime;
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[59]) {
            if (picture)
                free(picture);
            return 1;
        }
        if (keys[57]) {
            if (picture)
                free(picture);
            return 0;
        }
        if (angle > 0x20000 && n >= strlen(type->description)) {
            if (picture)
                free(picture);
            return 0;
        }
        if (fireButton == 1) {
            fireButton = -1;
            if (picture)
                free(picture);
            return 0;
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (quitFlag) {
            if (picture)
                free(picture);
            return 1;
        }
        if (keys[25]) {
            keys[25] = 0;
            startMusic();
        }
    }
    if (picture)
        free(picture);
    return 1;
}

void levelBriefing(void)
{
    int i, j, done, shift;

    if (briefingFlag) {
        setMenuMode();
        if (missionBriefing()) {
            shift = zoom;
            getTime();
            for (i = 0; i < enemyTypeCount; i++) {
                done = 0;
                if (enemyTypes[i].showOnBriefing)
                    for (j = 0; j < enemyCount; j++)
                        if (enemies[j].type == i) {
                            done = briefEnemy(&enemies[j]);
                            break;
                        }
                if (done)
                    break;
            }
            zoom = shift;
        }
    }
}

/* The mission is over: the ship is seen from outside, then it blasts away */
void finishMission(void)
{
    int before;
    VEC at;
    int oldCrossHairFlag, sounded = 0, started = 0, now;

    if (!cinemaFlag || levelKind == 1)
        return;
    before = getTime();
    viewPitch = 0;
    viewHeading = 0;
    ship.bank = 0;
    if (ship.pitch > 0)
        ship.pitch = 0;
    finishing = 1;
    oldCrossHairFlag = crossHairFlag;
    crossHairFlag = 0;
    waitNoKey();
    clearFrame();
    for (;;) {
        shield = 65535;
        clearObjects();
        chaseView = 2;
        viewHeading += frameTime / 4;
        if (viewHeading < 65536) {
            viewPitch += frameTime / 8;
            if (viewPitch > 0x3f00)
                viewPitch = 0x3f00;
        } else {
            viewPitch -= frameTime / 4;
            if (viewPitch < -0x3f00)
                viewPitch = -0x3f00;
        }
        ship.pitch -= frameTime / 4;
        if (ship.pitch < -0x3f00)
            ship.pitch = -0x3f00;
        setShipMatrix();
        throttle = 65535;
        setCamera();
        initKeyBuffer();
        readJoystickNow();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        createJumpPointModel();
        drawSky();
        if (levelKind != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            error("Cannot finish tunnel");
        drawShip();
        drawFrame();
        showFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        before = now;
        fireButton = 0;
        keys[fireKey] = 0;
        processPlayerShip();
        if (keys[1])
            goto end;
        if (keys[28])
            goto end;
        if (keys[59])
            goto end;
        if (viewHeading > 0x1c000 && !sounded) {
            sounded = 1;
            at.x = ship.at.x;
            at.y = ship.at.y;
            at.z = ship.at.z;
            playSFXPan("blast4.wav", 3, &at);
        }
        if (viewHeading > 0x20000)
            break;
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (keys[25]) {
            keys[25] = 0;
            startMusic();
        }
        if (quitFlag)
            goto end;
    }
    do {
        shield = 65535;
        clearObjects();
        viewHeading += frameTime / 4;
        throttle = 65535;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        if (viewHeading > 0x22000)
            cameraHeading += frameTime / 4;
        initKeyBuffer();
        readJoystickNow();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            error("Cannot finish tunnel");
        if (viewHeading < 0x24000)
            drawShip();
        drawFrame();
        showFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        fireButton = 0;
        before = now;
        keys[fireKey] = 0;
        processPlayerShip();
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[59])
            break;
        if (viewHeading > 0x22000 && !started) {
            hitShip(1);
            started = 1;
        }
        if (viewHeading > 0x2c000)
            break;
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (keys[25]) {
            keys[25] = 0;
            startMusic();
        }
    } while (!quitFlag);
end:
    finishing = 0;
    crossHairFlag = oldCrossHairFlag;
}

/* A level starts: the camera sinks from high above to the ship */
void sinkToPlayer(void)
{
    int before, keptA, keptB, now;

    if (!cinemaFlag || levelKind == 1)
        return;
    before = getTime();
    keptA = crossHairFlag;
    keptB = shieldTime;
    crossHairFlag = 0;
    shieldTime = 0;
    eyeX = ship.at.x;
    eyeZ = ship.at.z;
    eyeY = skyHeight / 2 + groundHeight(ship.at.z, ship.at.x);
    cameraPitch = 0x3fff;
    cameraBank = 0;
    cameraHeading = 0;
    waitNoKey();
    do {
        shield = 65535;
        clearObjects();
        chaseView = 2;
        cameraHeading += frameTime / 4;
        eyeY -= fixMul(0x100000, frameTime);
        if (ship.at.y + 65536 > eyeY)
            break;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        initKeyBuffer();
        readJoystickNow();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            error("Cannot finish tunnel");
        drawShip();
        drawFrame();
        showFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        before = now;
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[59])
            break;
        if (keys[57])
            break;
        if (fireButton == 1) {
            fireButton = -1;
            break;
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
    } while (!quitFlag);
    finishing = 0;
    crossHairFlag = keptA;
    chaseView = 0;
    shieldTime = keptB;
}

/* The mission is won: what was destroyed, and a model that turns */
void levelDebriefing(void)
{
    char texture[20], s[80];
    unsigned char *picture;
    TEXTURENAME background;
    int oldZoom;
    char name[20];
    int before;
    BOX box;
    int y, angle;
    FILE *f;
    int *model;
    unsigned char clear;
    int n;

    int now, time = 0, i;

    freeEnemyModels();
    if (!strcmp(currentLevel.briefingFile, "null.txt"))
        return;
    setMenuMode();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        error("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        error("Cannot find descr!");
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", texture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    box = computeModelSize(model);
    fclose(f);
    sprintf(s, "Air targets destroyed: %d", airKills);
    drawBrightText(s, 48, 148);
    sprintf(s, "Ground targets destroyed: %d", groundKills);
    drawBrightText(s, 48, 156);
    y = 164;
    if (greenKills) {
        sprintf(s, "Vegetation destroyed: %d", greenKills);
        drawBrightText(s, 48, y);
        y += 8;
    }
    if (tunnelCount) {
        n = 0;
        for (i = 0; i < tunnelCount; i++)
            if (tunnelsFound[i])
                n++;
        sprintf(s, "Tunnels found: %d%%", n * 100 / tunnelCount);
        drawBrightText(s, 48, y);
    }
    waitNoKey();
    oldZoom = zoom;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    setWindowSize(29, 27, 290, 124);
    before = getTime();
    cameraPitch = cameraBank = cameraHeading = 0;
    angle = 0;
    for (;;) {
        NODE node;
        int at[4];

        readJoystickNow();
        setWindowSize(29, 27, 290, 124);
        clearWindow(0);
        drawAllStars();
        eyeY = 0;
        cameraPitch = 0;
        cameraBank = 0;
        angle += frameTime / 16;
        cameraHeading = -angle + 0xc000;
        eyeX = fixMul(box.size, cosine(angle));
        eyeZ = fixMul(box.size, sine(angle));
        viewA = lightX;
        viewB = lightY;
        viewC = lightZ;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        setPlace(at);
        if (strcmp(texture, "null.raw")) {
            strcpy(background.name, texture);
            background.id = 0;
            setTex(&background);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        subModel(&node);
        setWindowSize(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        flipFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        before = now;
        time += frameTime;
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[59])
            break;
        if (keys[57] && time > 0x20000)
            break;
        if (fireButton == 1 && time > 0x20000) {
            fireButton = -1;
            break;
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (quitFlag)
            break;
        if (time > 0xf0000)
            break;
        if (keys[25]) {
            keys[25] = 0;
            startMusic();
        }
    }
    waitNoKey();
    freeModel(model);
    if (picture)
        free(picture);
    zoom = oldZoom;
}

void rollBriefingText(void)
{
    int i;

    for (i = 148; i < 180; i++)
        memcpy(rows[i] + 48, rows[i + 1] + 48, 221);
}

void insertCallSign(char *s)
{
    s = strchr(s, '$');
    if (s)
        sprintf(s, "%s", callSign);
}

/* What the mission is: the text rolls by under a model that turns. False if there is none */
int missionBriefing(void)
{
    int before, size;
    unsigned char clear;
    int *loaded, now;
    char *line, s[80];
    int angle;
    NODE node;
    int *model, done, oldZoom;
    BOX box;
    int i, y, at[4];
    FILE *f;
    unsigned char *picture;
    int x;
    char name[20];
    int time, lines;
    char texture[20];

    if (!strcmp(currentLevel.briefingFile, "null.txt"))
        return 0;
    setMenuMode();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        error("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        error("Cannot find descr!");
    size = fileSize("data", currentLevel.briefingFile);
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", texture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    loaded = model;
    box = computeModelSize(loaded);
    waitNoKey();
    oldZoom = zoom;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    setWindowSize(29, 27, 290, 124);
    time = 0;
    lines = 8;
    done = 0;
    before = getTime();
    angle = 0;
    cameraHeading = 0;
    cameraBank = 0;
    cameraPitch = 0;
    do {
        setWindowSize(29, 27, 290, 124);
        time = time + frameTime;
        if (time > 0x2801) {
            rollBriefingText();
            time -= 0x2801;
            lines++;
            if (!done) {
                if (lines >= 8) {
                    lines = 0;
                    x = 48;
                    y = 172;
                    line = fgets(s, 80, f);
                    size = size - strlen(s);
                    if (size <= 0)
                        line = 0;
                    if ((int)s[0] == '.') {
                        line = 0;
                        size = 0;
                    }
                    insertCallSign(s);
                    if (line)
                        drawBrightText(s, x, y);
                    else
                        done = 1;
                }
            } else {
                done++;
                if (done > 32)
                    break;
            }
        }
        clearWindow(0);
        drawAllStars();
        eyeY = 0;
        cameraPitch = 0;
        cameraBank = 0;
        angle += frameTime / 16;
        cameraHeading = -angle + 0xc000;
        eyeX = fixMul(box.size, cosine(angle));
        eyeZ = fixMul(box.size, sine(angle));
        viewA = lightX;
        viewB = lightY;
        viewC = lightZ;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        setPlace(at);
        if (strcmp(texture, "null.raw")) {
            TEXTURENAME background;

            strcpy(background.name, texture);
            background.id = 0;
            setTex(&background);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        subModel(&node);
        setWindowSize(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        flipFrame();
        initKeyBuffer();
        readJoystickNow();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        before = now;
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[59])
            break;
        if (keys[57])
            break;
        if (fireButton == 1) {
            fireButton = -1;
            break;
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (keys[25]) {
            keys[25] = 0;
            startMusic();
        }
    } while (!quitFlag);
    waitNoKey();
    if (picture)
        free(picture);
    freeModel(loaded);
    zoom = oldZoom;
    fclose(f);
    return 1;
}

/* Lets the player type a line; draw is called for every picture. False after Escape */
int editLineAnimated(char *s, int max, int x, int y, char *question, void (*draw)())
{
    char shown[256];
    int n, c, left;

    *s = 0;
    waitNoKey();
    n = 0;
    left = x;
    for (;;) {
        sprintf(shown, "%s%s_    ", question, s);
        drawText(shown, left, y);
        if (draw)
            draw();
        flipFrame();
        if (keyPressed())
            c = (char)getKey();
        else
            c = 0;
        if (c == 13)
            break;
        if (c == 27) {
            *s = 0;
            break;
        }
        if ((c == 8) & (n > 0)) {
            n--;
            s[n] = 0;
        }
        if ((c > 31) & (c < 128) & (n < max)) {
            s[n] = c;
            n++;
            s[n] = 0;
        }
    }
    waitNoKey();
    return c != 27;
}

/* The ship turns while the player types */
void drawLoginShip(void)
{
    BOX box;
    int at[4], now;

    setWindowSize(29, 27, 290, 124);
    clearWindow(0);
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    setCameraMatrix(0, 0, 0);
    box = computeModelSize(shipModel);
    eyeX = 0;
    eyeY = 0;
    eyeZ = fixMul(-box.size, 0x18000);
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setPlace(at);
    pushTurnedMatrix(4096, 0, loginAngle, 0, 0, 0);
    drawAllStars();
    drawModel(shipModel);
    popMatrix();
    now = getTime();
    frameTime = (now - loginTime) / 18;
    if (frameTime > 0x4000)
        frameTime = 0x4000;
    loginTime = now;
    loginAngle += frameTime / 8;
    setWindowSize(0, 0, screenWidth, screenHeight);
}

/* The pictures have the palette already */
void matchPalette(unsigned char *to)
{
}

/* Shows a text, letter by letter, on a picture */
void typeText(char *name, char *picture, int noFade)
{
    char s[20];
    int last, size, now, x, y, c;
    FILE *f;

    f = openFile("data", name, "rb");
    if (!f) {
        f = openFile(cdRomPath, name, "rb");
        if (!f)
            return;
    }
    size = fileSize("data", name);
    showPicture(picture);
    if (!noFade)
        matchPalette(frameBuffer);
    last = getTime();
    x = 8;
    y = 8;
    now = gameTime = 0;
    for (;;) {
        waitIdle();
        readJoystickNow();
        if (now != -1) {
            c = getc(f);
            size--;
            if (size < 0)
                c = -1;
            if (c != 10) {
                sprintf(s, "%c", c);
                drawClearText(s, x, y);
                x += textWidth(s);
            } else {
                x = 8;
                y += 8;
            }
        }
        flipFrame();
        now = getTime();
        c = (now - last) / 18;
        frameTime = c;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        last = now;
        if (keys[1])
            break;
        if (keys[28])
            break;
        if (keys[fireKey])
            break;
        if (fireButton == 1) {
            fireButton = -1;
            break;
        }
        if (keys[28])
            break;
        if (noFade) {
            if (gameTime > 10 << 16)
                break;
        } else if (gameTime > 45 << 16)
            break;
    }
    fclose(f);
    waitNoKey();
}

/* The films before a mission */
void playLevelMovie(void)
{
    if (cinemaFlag) {
        if (strcmp(currentLevel.storyFilm, "null"))
            playVideo("", currentLevel.storyFilm);
        if (strcmp(currentLevel.missionFilm, "null"))
            playVideo("", currentLevel.missionFilm);
    }
}

void playEndFilm(void)
{
    if (cinemaFlag && strcmp(currentLevel.endFilm, "null"))
        playVideo("", currentLevel.endFilm);
}

void typeMissionStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.storyText, "null"))
        typeText(currentLevel.storyText, "vel2.raw", 0);
}

void typeEndStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.endStoryText, "null"))
        typeText(currentLevel.endStoryText, "planet.raw", 1);
}
