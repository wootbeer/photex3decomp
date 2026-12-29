#include "game.h"
int loginTime;
/* declared by address */
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int zoom, plainPalette, lightZ, lightY, lightX, enemyCount, enemyTypeCount;
void drawText();
void popMatrix();
void showPicture();
int getTime();
void setWindowSize();
void drawBrightText();
void setMenuMode();
int setPlace();
void drawModel();
void drawAllStars();
void setCameraMatrix();
void pushTurnedMatrix();
int missionBriefing(void);
void typeText();
int waitIdle();
void drawClearText();
void startMusic();
unsigned char pictureColors[256];
void stopMusic();
void matchPalette();
int playVideo();
void waitNoKey();
extern unsigned char *frameBuffer, colorMap[256], currentPalette[768], colorTable[];
extern char cdRomPath[];
extern char callSign[];

typedef struct { int startOfType[38], modelRadius, boxesAndWeapon[17], showOnBriefing, powerUpData[3]; char description[340]; } ENEMYTYPE;
extern ENEMYTYPE *enemyTypes;
typedef struct { VEC at; int turn[3], type, restOfEnemy[38]; } ENEMY;
extern ENEMY *enemies;

typedef struct { int limits[9], size, hitBox[3]; } BOX;
BOX computeModelSize(int *);
typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;
extern char pilotName[], callSign[];
extern int *shipModel;
void drawLoginShip(void);

/* what subModel draws; the model's address counts from here */
typedef struct { int command, model, pitch, bank, heading; VEC at; } NODE;
typedef struct { void *data; int changed; char name[16]; } TEXTURE;
extern int tunnelCount, viewPitch, viewHeading, chaseView, crossHairFlag, throttle, briefing, levelKind, ceilingFlag,
    quitFlag, finishing, gameTime, skyHeight, shipPitch, shipBank, airKills, greenKills, groundKills, hasSky, fireButton,
    shieldTime, shield, cameraBank, cameraHeading, cameraPitch, tunnelsFound[];
#include "level.h"
extern char keys[128];
extern LEVEL currentLevel;
void clearObjects();
void setCamera();
int playSFXPan();
void processPowerUp();
void screenShot();
int setTex();
void processPlayerShip();
void setShipMatrix();
void drawShip();
void hitShip();
int subModel();
void drawSky();
void drawFrame();
void updateWeaponStuff();
int showFrame();
void freeEnemyModels();
void moveEnemies();
int fileSize();
void readJoystickButtons();
void drawGround();
int groundHeight();
void createJumpPointModel();
void processEarthQuake();
void freeModel();
void animateTextures();
int textWidth();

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
    /* wording found by trying; the original's is not known */
    int amount;
    char s[80], *word, *space;
    int x, y, before, now, size, angle = 0, cosA, sinA, length;
    FILE *f;
    unsigned n = 0;
    ENEMYTYPE *type;

    waitNoKey();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        error("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    before = getTime();
    setWindowSize(80, 22, 239, 99);
    x = 62;
    y = 148;
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    do {
        setWindowSize(80, 22, 239, 99);
        clearObjects();
        type = &enemyTypes[enemy->type];
        amount = type->modelRadius * 2;
        size = amount;
        amount = frameTime / 4;
        angle += amount;
        cosA = cosine(angle);
        sinA = sine(angle);
        eyeX = fixMul(size, cosA) + enemy->at.x;
        eyeZ = fixMul(size, sinA) + enemy->at.z;
        eyeY = groundHeight(eyeZ, eyeX);
        if (eyeY < enemy->at.y)
            eyeY = enemy->at.y;
        amount = size / 2;
        eyeY += amount;
        cameraHeading = -angle + 0xc000;
        cameraBank = 0;
        cameraPitch = atan2(eyeY - enemy->at.y, size) / PI * 32768.0;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        initKeyBuffer();
        readJoystickButtons();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (ceilingFlag || !hasSky || eyeY < skyHeight)
                drawGround();
        } else
            error("Cannot brief a tunnel!");
        if (n < strlen(type->description)) {
            sprintf(s, "%c", type->description[n]);
            drawBrightText(s, x, y);
            x += textWidth(s);
            n++;
            if ((int)type->description[n] == ' ') {
                amount = (int)(type->description + n + 1);
                word = (char *)amount;
                space = strchr(word, ' ');
                if (space)
                    length = space - word;
                else
                    length = strlen(word);
                if (length * 7 + x > screenWidth - 62) {
                    x = 62;
                    y += 8;
                    n++;
                }
            }
        }
        drawFrame();
        setWindowSize(0, 0, screenWidth, screenHeight);
        showFrame();
        now = getTime();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = now;
        gameTime += frameTime;
        if (keys[1])
            break;
        if (keys[59])
            break;
        if (keys[57])
            return 0;
        if (angle > 0x20000 && n >= strlen(type->description))
            return 0;
        if (fireButton == 1) {
            fireButton = -1;
            return 0;
        }
        if (keys[62]) {
            keys[62] = 0;
            screenShot();
        }
    } while (!quitFlag);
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
    shipBank = 0;
    if (shipPitch > 0)
        shipPitch = 0;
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
        shipPitch -= frameTime / 4;
        if (shipPitch < -0x3f00)
            shipPitch = -0x3f00;
        setShipMatrix();
        throttle = 65535;
        setCamera();
        initKeyBuffer();
        readJoystickButtons();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        createJumpPointModel();
        drawSky();
        if (levelKind != 1) {
            if (ceilingFlag || !hasSky || eyeY < skyHeight)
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
        if (keys[59])
            goto end;
        if (viewHeading > 0x1c000 && !sounded) {
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            sounded = 1;
            playSFXPan("blast4.wav", 3, &at);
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
        viewHeading += frameTime / 4;
        throttle = 65535;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        if (viewHeading > 0x22000)
            cameraHeading += frameTime / 4;
        initKeyBuffer();
        readJoystickButtons();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (ceilingFlag || !hasSky || eyeY < skyHeight)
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
    int keptB, before, now, keptA;

    if (!cinemaFlag || levelKind == 1)
        return;
    before = getTime();
    eyeX = ship.x;
    eyeZ = ship.z;
    keptA = crossHairFlag;
    keptB = shieldTime;
    crossHairFlag = 0;
    shieldTime = 0;
    eyeY = skyHeight / 2 + groundHeight(ship.z, ship.x);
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
        if (ship.y + 65536 > eyeY)
            break;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        initKeyBuffer();
        readJoystickButtons();
        briefing = 1;
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        briefing = 0;
        animateTextures();
        drawSky();
        if (levelKind != 1) {
            if (ceilingFlag || !hasSky || eyeY < skyHeight)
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
        before = now;
        gameTime += frameTime;
        if (keys[1])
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
    shieldTime = keptB;
    chaseView = 0;
}

/* The mission is won: what was destroyed, and a model that turns */
void levelDebriefing(void)
{
    char picture[20], s[80];
    NODE node;
    int n, before;
    FILE *f;
    int at[4];
    BOX box;
    int *model, y, angle, oldZoom;
    char name[20];
    int now, time = 0, i;
    TEXTURE background;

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
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        error("Cannot find descr!");
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", picture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    box = computeModelSize(model);
    fclose(f);
    sprintf(s, "Air targets destroyed : %d", airKills);
    drawBrightText(s, 62, 148);
    sprintf(s, "Ground targets destroyed : %d", groundKills);
    drawBrightText(s, 62, 156);
    y = 164;
    if (greenKills) {
        sprintf(s, "Organic entities destroyed : %d", greenKills);
        drawBrightText(s, 62, y);
        y += 8;
    }
    if (tunnelCount) {
        n = 0;
        for (i = 0; i < tunnelCount; i++)
            if (tunnelsFound[i])
                n++;
        sprintf(s, "Tunnels found : %d%%", n * 100 / tunnelCount);
        drawBrightText(s, 62, y);
    }
    waitNoKey();
    oldZoom = zoom;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    setWindowSize(80, 22, 239, 99);
    before = getTime();
    cameraPitch = cameraBank = cameraHeading = 0;
    angle = 0;
    do {
        readJoystickButtons();
        setWindowSize(80, 22, 239, 99);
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
        if (strcmp(picture, "null.raw")) {
            strcpy(background.name, picture);
            background.changed = 0;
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
    } while (!quitFlag);
    waitNoKey();
    freeModel(model);
    zoom = oldZoom;
}

void rollBriefingText(void)
{
    int i;

    for (i = 148; i < 180; i++)
        memcpy(rows[i] + 62, rows[i + 1] + 62, 193);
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
    int before, size, *loaded, now;
    char *line, s[80];
    int angle;
    NODE node;
    int *model, done, oldZoom;
    BOX box;
    int y, at[4];
    FILE *f;
    int x;
    TEXTURE background;
    char name[20];
    int time, lines;
    char picture[20];

    if (!strcmp(currentLevel.briefingFile, "null.txt"))
        return 0;
    setMenuMode();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        error("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        error("Cannot find descr!");
    size = fileSize("data", currentLevel.briefingFile);
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", picture);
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
    setWindowSize(80, 22, 239, 99);
    time = 0;
    lines = 8;
    done = 0;
    before = getTime();
    angle = 0;
    cameraHeading = 0;
    cameraBank = 0;
    cameraPitch = 0;
    do {
        setWindowSize(80, 22, 239, 99);
        time = time + frameTime;
        if (time > 0x2801) {
            rollBriefingText();
            time -= 0x2801;
            lines++;
            if (!done) {
                if (lines >= 8) {
                    lines = 0;
                    x = 62;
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
        if (strcmp(picture, "null.raw")) {
            strcpy(background.name, picture);
            background.changed = 0;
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
            c = getKey() & 255;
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

    setWindowSize(80, 22, 239, 99);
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

/* Who is playing? */
int loginScreen(void)
{
    SAVE save;

    waitNoKey();
    showPicture("brief.raw");
    flipFrame();
    drawBrightText("Enter your name, pilot", 62, 148);
    if (!editLineAnimated(save.pilot, 9, 62, 156, ": ", drawLoginShip))
        return 0;
    if (strlen(save.pilot) == 0)
        sprintf(save.pilot, "John Doe");
    drawBrightText("Enter your call sign", 62, 164);
    if (!editLineAnimated(save.callSign, 9, 62, 172, ": ", drawLoginShip))
        return 0;
    if (strlen(save.callSign) == 0)
        sprintf(save.callSign, "Ice Man");
    strcpy(pilotName, save.pilot);
    strcpy(callSign, save.callSign);
    return 1;
}

/* Changes the screen's colours to those of the game's palette */
void matchPalette(unsigned char *to)
{
    int i, r, n, g, b;

    for (i = 0; i < 256; i++) {
        r = currentPalette[i * 3];
        g = currentPalette[i * 3 + 1];
        b = currentPalette[i * 3 + 2];
        pictureColors[i] = lightTable[colorTable[(r / 16 << 10) + (g / 16 << 5) + b / 16]];
    }
    n = screenWidth * screenHeight;
    for (i = 0; i < n; i++)
        to[i] = pictureColors[to[i]];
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
    int music;

    if (cinemaFlag) {
        if (strcmp(currentLevel.story[2], "null")) {
            stopMusic();
            music = musicFlag;
            musicFlag = 0;
            startMusic();
            playVideo("", currentLevel.story[2]);
            stopMusic();
            musicFlag = music;
            startMusic();
        }
        if (strcmp(currentLevel.story[0], "null"))
            playVideo("", currentLevel.story[0]);
    }
}

void playEndFilm(void)
{
    if (cinemaFlag && strcmp(currentLevel.story[1], "null"))
        playVideo("", currentLevel.story[1]);
}

void typeMissionStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.story[3], "null"))
        typeText(currentLevel.story[3], "vel2.raw", 0);
}

void typeEndStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.story[4], "null"))
        typeText(currentLevel.story[4], "planet.raw", 1);
}
