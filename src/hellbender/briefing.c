#include "game.h"
#include <string.h>
#include <ctype.h>

void setLightVector(), findHoles(void), setViewZoom(void), addShipDrawing(void), clearDynamicLights(void);
extern int missionLost;

int loginTime;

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
    unsigned char *picture;
    int x, y, before, size, angle = 0, cosA, sinA, length, i, atX, atY, atZ, pitch, heading;
    int now;
    unsigned shown = 0;
    FILE *f;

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
    setLightVector(0, -46333, 46333);
    zoom = 32768;
    for (;;) {
        ENEMYTYPE *type;

        setWindowSize(29, 27, 290, 124);
        clearObjects();
        clearDynamicLights();
        type = &enemyTypes[enemy->type];
        size = type->modelRadius * 2;
        angle += frameTime / 4;
        cosA = cosine(angle);
        sinA = sine(angle);
        atX = fixMul(size, cosA) + enemy->at.x;
        atZ = fixMul(size, sinA) + enemy->at.z;
        atY = groundHeight(atZ, atX);
        setEye(atX, atY, atZ);
        if (atY < enemy->at.y)
            atY = enemy->at.y;
        atY += size / 2;
        heading = -angle + 0xc000;
        pitch = atan2(atY - enemy->at.y, size) / PI * 32768.0;
        setCameraTurn(pitch, 0, heading);
        initKeyBuffer();
        readJoystickButtons();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        if (levelKind != 1)
            drawGround();
        else
            error("Cannot brief a tunnel!");
        if (shown < strlen(type->description)) {
            char s[80];

            sprintf(s, "%c", type->description[shown]);
            shown++;
            drawBrightText(s, x, y);
            x += textWidth(s);
            if ((int)type->description[shown] == ' ') {
                char *word, *end;

                word = type->description + shown + 1;
                end = strchr(word, ' ');
                if (end)
                    length = end - word;
                else
                    length = strlen(word);
                if (length * 5 + x > screenWidth - 48) {
                    x = 48;
                    y += 7;
                    shown++;
                }
            }
        }
        drawFrame();
        setWindowSize(0, 0, screenWidth, screenHeight);
        if (picture) {
            unsigned char clear;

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
        gameTime += frameTime;
        before = now;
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
        if (angle > 0x20000 && shown >= strlen(type->description)) {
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
    }
    if (picture)
        free(picture);
    return 1;
}

/* The place of fury3's levelBriefing: nothing before a level is left */
void beforeLevel(void)
{
}

/* The mission is over: the ship is seen from outside, then it blasts away */
void finishMission(void)
{
    int before;
    VEC at;
    int oldCrossHairFlag, sounded = 0, started = 0, now, x, y, z;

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
    chaseView = 2;
    setViewZoom();
    for (;;) {
        shield = 65535;
        clearObjects();
        clearDynamicLights();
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
        x = eyeX;
        y = eyeY;
        z = eyeZ;
        findHoles();
        initKeyBuffer();
        readJoystickButtons();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        lockFrame();
        clearFrame();
        createJumpPointModel();
        addShipDrawing();
        if (levelKind != 1)
            drawGround();
        else
            error("Cannot finish tunnel");
        drawFrame();
        unlockFrame();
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
            playSFXPan("blast4.wav", 4, &at);
        }
        if (viewHeading > 0x20000)
            break;
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
        if (quitFlag)
            goto end;
    }
    do {
        shield = 65535;
        clearObjects();
        clearDynamicLights();
        viewHeading += frameTime / 4;
        throttle = 65535;
        setEye(x, y, z);
        setCameraTurn(cameraPitch, cameraBank, cameraHeading);
        if (viewHeading > 0x22000)
            cameraHeading += frameTime / 4;
        initKeyBuffer();
        readJoystickButtons();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        lockFrame();
        clearFrame();
        if (viewHeading < 0x24000)
            addShipDrawing();
        if (levelKind != 1)
            drawGround();
        else
            error("Cannot finish tunnel");
        drawFrame();
        unlockFrame();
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
    } while (!quitFlag);
end:
    finishing = 0;
    crossHairFlag = oldCrossHairFlag;
}

/* A level starts: the camera sinks from high above to the ship */
void sinkToPlayer(void)
{
    int keptB, before, now, keptA, x, z, heading, y;

    if (!cinemaFlag || levelKind == 1)
        return;
    before = getTime();
    keptA = crossHairFlag;
    crossHairFlag = 0;
    keptB = shieldTime;
    shieldTime = 0;
    x = ship.at.x;
    z = ship.at.z;
    y = skyHeight / 2 + groundHeight(z, x);
    heading = 0;
    setEye(x, y, z);
    setCameraTurn(0x3fff, 0, heading);
    waitNoKey();
    chaseView = 2;
    setViewZoom();
    do {
        shield = 65535;
        clearObjects();
        clearDynamicLights();
        findHoles();
        chaseView = 2;
        heading += frameTime / 4;
        y -= fixMul(0x100000, frameTime);
        if (ship.at.y + 0x20000 > y)
            break;
        setEye(x, y, z);
        setCameraMatrix(0x3fff, 0, heading);
        initKeyBuffer();
        readJoystickButtons();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        lockFrame();
        clearFrame();
        addShipDrawing();
        if (levelKind != 1)
            drawGround();
        else
            error("Cannot finish tunnel");
        drawFrame();
        unlockFrame();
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
    chaseView = 0;
    setViewZoom();
    crossHairFlag = keptA;
    shieldTime = keptB;
}

/* The mission is won: what was destroyed, and a model that turns */
void levelDebriefing(void)
{
    char texture[20], s[80];
    unsigned char *picture;
    FILE *f;
    TEXTURENAME background;
    int oldZoom;
    char name[20];
    int before;
    BOX box;
    int y, angle, n;
    int *model;
    unsigned char clear;

    int now, time = 0, i, x, z, heading;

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
    drawBrightText(s, 48, 155);
    y = 162;
    if (greenKills) {
        sprintf(s, "Vegetation destroyed: %d", greenKills);
        drawBrightText(s, 48, y);
        y += 7;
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
    setLightVector(0, -46333, 46333);
    setWindowSize(29, 27, 290, 124);
    before = getTime();
    angle = 0;
    for (;;) {
        NODE node;
        int at[4];

        readJoystickButtons();
        setWindowSize(29, 27, 290, 124);
        clearWindow(0);
        drawAllStars();
        angle += frameTime / 16;
        heading = -angle + 0xc000;
        x = fixMul(box.size, cosine(angle));
        z = fixMul(box.size, sine(angle));
        setLightVector(0, -46333, 46333);
        setEye(x, 0, z);
        setCameraTurn(0, 0, heading);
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

    for (i = 148; i < 176; i++)
        memcpy(rows[i] + 48, rows[i + 1] + 48, 221);
}

void insertCallSign(char *text)
{
    text = strchr(text, '$');
    if (text)
        sprintf(text, "%s", callSign);
}

/* What the mission is: the text rolls by under a model that turns. False if there is none */
int missionBriefing(void)
{
    BOX box;
    NODE node;
    char texture[20];
    int lines, time;
    char name[20];
    int heading, z, x;
    unsigned char *picture;
    FILE *f;
    int at[4], y, i, oldZoom, done, *model, angle;
    char s[80], *line;
    int now, *loaded;
    unsigned char clear;
    int size, before;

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
    setLightVector(0, -46333, 46333);
    setWindowSize(29, 27, 290, 124);
    time = 0;
    lines = 7;
    done = 0;
    before = getTime();
    angle = 0;
    do {
        setWindowSize(29, 27, 290, 124);
        time = time + frameTime;
        if (time > 0x2801) {
            rollBriefingText();
            time -= 0x2801;
            lines++;
            if (!done) {
                if (lines >= 7) {
                    lines = 0;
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
                        drawBrightText(s, 48, 169);
                    else
                        done = 1;
                }
            } else {
                done++;
                if (done > 28)
                    break;
            }
        }
        clearWindow(0);
        drawAllStars();
        angle += frameTime / 16;
        heading = -angle + 0xc000;
        x = fixMul(box.size, cosine(angle));
        z = fixMul(box.size, sine(angle));
        setLightVector(0, -46333, 46333);
        setEye(x, 0, z);
        setCameraTurn(0, 0, heading);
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
        readJoystickButtons();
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
    waitNoKey();
    if (picture)
        free(picture);
    freeModel(loaded);
    zoom = oldZoom;
    fclose(f);
    return 1;
}

/* Lets the player type a line; draw is called for every picture. False after Escape */
int editLineAnimated(char *text, int max, int x, int y, char *question, void (*draw)())
{
    char shown[256];
    int n, c, left;

    *text = 0;
    waitNoKey();
    n = 0;
    left = x;
    for (;;) {
        sprintf(shown, "%s%s_    ", question, text);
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
            *text = 0;
            break;
        }
        if ((c == 8) & (n > 0)) {
            n--;
            text[n] = 0;
        }
        if ((c > 31) & (c < 128) & (n < max)) {
            text[n] = c;
            n++;
            text[n] = 0;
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
    setLightVector(0, -46333, 46333);
    zoom = 32768;
    setCameraTurn(0, 0, 0);
    box = computeModelSize(shipModel);
    setEye(0, 0, fixMul(-box.size, 0x18000));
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
void matchPalette(unsigned char *picture)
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
    last = getTime();
    x = 6;
    y = 7;
    now = gameTime = 0;
    for (;;) {
        waitIdle();
        readJoystickButtons();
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
                x = 6;
                y += 7;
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

/* When the level begins */
void playStartScene(void)
{
    if (cinemaFlag && strcmp(currentLevel.startScene, "null"))
        playVideo("", currentLevel.startScene);
}

/* When the player dies: the level's own film if the mission is lost by it, and that of the pilot */
void playDeathFilm(void)
{
    int i;

    if (cinemaFlag && strcmp(currentLevel.deathScene, "null")) {
        if (missionLost) {
            playVideo("", currentLevel.deathScene);
            for (i = 0; i < strlen(currentLevel.deathScene); i++)
                currentLevel.deathScene[i] = tolower(currentLevel.deathScene[i]);
            if (!strcmp(currentLevel.deathScene, "eyrdie.smk") || !strcmp(currentLevel.deathScene, "iowahdie.smk") || !strcmp(currentLevel.deathScene, "kreshdie.smk"))
                playVideo("", "youdie.smk");
        } else
            playVideo("", "youdie.smk");
    }
}

/* Terminal Reality's and the game's */
void playLogoFilms(void)
{
    if (cinemaFlag) {
        playVideo("", "tri.smk");
        playVideo("", "hell.smk");
    }
}

void playMicrosoftLogo(void)
{
    if (cinemaFlag)
        playVideo("", "mslogo.smk");
}

void playIntroFilm(void)
{
    if (cinemaFlag)
        playVideo("", "intro.smk");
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
