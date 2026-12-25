#include "game.h"

/* declared by address */
extern int loginTime, zoom, plainPalette, lightZ, lightY, lightX, enemyCount, enemyTypeCount;
void drawText();
void popMatrix();
void showPicture();
void setWindow(int left, int top, int right, int bottom);
int readTimer();
void setMenuScreen();
void drawModel();
void drawAllStars();
void setCameraMatrix();
void pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ);
int missionBriefing(void);
void typeText();
int waitIdle();
void drawClearText();
void startMusic();
void stopMusic(void);
void matchPalette();
void waitNoKey();
int playFilm();

extern unsigned char *frameBuffer, colorMap[256], *rows[];

typedef struct { int startOfType[38], modelRadius, boxesAndWeapon[17], showOnBriefing, powerUpData[3]; char description[340]; } TYPE;
typedef struct { VEC at; int turn[3], type, restOfEnemy[38]; } ENEMY;
extern ENEMY *enemies;

typedef struct { int limits[9], size, hitBox[3]; } BOX;
BOX measureModel(int *);
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
void drawLoginShip(void);
typedef struct { void *data; int changed; char name[16]; } TEXTURE;

/* what drawSubModel draws; the model's address counts from here */
typedef struct { int command, model, pitch, bank, heading; VEC at; } NODE;
extern int tunnelCount, viewPitch, viewHeading, chaseView, crossHairFlag, throttle, briefing, inTunnel, ceilingFlag, quitFlag, finishing, gameTime,
    skyHeight, shipPitch, shipBank, airKills, greenKills, groundKills, hasSky, fireButton, shieldTime, shield, cameraBank, cameraHeading, cameraPitch,
    tunnelsFound[];
typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;
void clearObjects();
void setCamera();
int playSoundAt();
void processPowerup();
void screenShot();
int setTexture();
void moveShip();
void drawShip();
void setShipMatrix();
int drawSubModel();
void drawSky();
void drawFrame();
void moveWeapons();
int showFrame();
void moveEnemies(void);
int readJoystickNow();
void drawGround();
int groundHeight();
void initPowerUps();
void animateTextures(void);

int loginAngle = 0;

void recolorPicture(void)
{
    int v791;
    int i;
    unsigned c;

    if (!plainPalette) {
        for (i = 0; i < 64000; i++) {
            c = frameBuffer[i];
            v791 = colorMap[c];
            c = v791;
            frameBuffer[i] = lightTable[c];
        }
    } else {
        for (i = 0; 64000 > i; i++) {
            c = frameBuffer[i];
            frameBuffer[i] = lightTable[c];
        }
    }
}

extern TYPE *enemyTypes;
extern char keys[128];
int textWidth();

void drawBrightText();

/* Shows an enemy from all sides, and its description letter by letter: true if the player wants to see no more */
int briefEnemy(ENEMY *e)
{
    char s[80], *p, *q;
    unsigned char *picture, clear;
    int x, y, before, now, size, angle = 0, c, d, length, i;
    unsigned n = 0;
    TYPE *t;
    FILE *f;

    waitNoKey();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    before = readTimer();
    setWindow(29, 27, 290, 124);
    x = 48;
    y = 148;
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    for (;;) {
        setWindow(29, 27, 290, 124);
        clearObjects();
        t = &enemyTypes[e->type];
        size = t->modelRadius * 2;
        angle += frameTime / 4;
        c = fixCos(angle);
        d = fixSin(angle);
        eyeX = fixMul(size, c) + e->at.x;
        eyeZ = fixMul(size, d) + e->at.z;
        eyeY = groundHeight(eyeZ, eyeX);
        if (eyeY < e->at.y)
            eyeY = e->at.y;
        eyeY += size / 2;
        cameraHeading = -angle + 0xc000;
        cameraBank = 0;
        cameraPitch = atan2(eyeY - e->at.y, size) / PI * 32768.0;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        clearKeyBuffer();
        readJoystickNow();
        briefing = 1;
        moveWeapons();
        moveEnemies();
        initPowerUps();
        processPowerup();
        briefing = 0;
        animateTextures();
        drawSky();
        if (inTunnel != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            fatalError("Cannot brief a tunnel!");
        if (n < strlen(t->description)) {
            sprintf(s, "%c", t->description[n]);
            drawBrightText(s, x, y);
            x += textWidth(s);
            n++;
            if ((int)t->description[n] == ' ') {
                p = t->description + n + 1;
                q = strchr(p, ' ');
                if (q)
                    length = q - p;
                else
                    length = strlen(p);
                if (length * 7 + x > screenWidth - 48) {
                    x = 48;
                    y += 8;
                    n++;
                }
            }
        }
        drawFrame();
        setWindow(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        showFrame();
        now = readTimer();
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
        if (angle > 0x20000 && n >= strlen(t->description)) {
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

void briefMission(void)
{
    int i, j, done, shift;

    if (briefingFlag) {
        setMenuScreen();
        if (missionBriefing()) {
            shift = zoom;
            readTimer();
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

void hitShip();
void addJumpPoint();

/* The mission is over: the ship is seen from outside, then it blasts away */
void finishMission(void)
{
    int before;
    VEC at;
    int kept, sounded = 0, started = 0, now;

    if (!cinemaFlag || inTunnel == 1)
        return;
    before = readTimer();
    viewPitch = 0;
    viewHeading = 0;
    shipBank = 0;
    if (shipPitch > 0)
        shipPitch = 0;
    finishing = 1;
    kept = crossHairFlag;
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
        clearKeyBuffer();
        readJoystickNow();
        moveWeapons();
        moveEnemies();
        initPowerUps();
        processPowerup();
        animateTextures();
        addJumpPoint();
        drawSky();
        if (inTunnel != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            fatalError("Cannot finish tunnel");
        drawShip();
        drawFrame();
        showFrame();
        now = readTimer();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        before = now;
        fireButton = 0;
        keys[fireKey] = 0;
        moveShip();
        if (keys[1])
            goto end;
        if (keys[28])
            goto end;
        if (keys[59])
            goto end;
        if (viewHeading > 0x1c000 && !sounded) {
            sounded = 1;
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            playSoundAt("blast4.wav", 3, &at);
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
        clearKeyBuffer();
        readJoystickNow();
        moveWeapons();
        moveEnemies();
        initPowerUps();
        processPowerup();
        animateTextures();
        drawSky();
        if (inTunnel != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            fatalError("Cannot finish tunnel");
        if (viewHeading < 0x24000)
            drawShip();
        drawFrame();
        showFrame();
        now = readTimer();
        frameTime = (now - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        gameTime += frameTime;
        fireButton = 0;
        before = now;
        keys[fireKey] = 0;
        moveShip();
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
    crossHairFlag = kept;
}

/* A level starts: the camera sinks from high above to the ship */
void sinkToPlayer(void)
{
    int keptB, before, now, keptA;

    if (!cinemaFlag || inTunnel == 1)
        return;
    before = readTimer();
    keptA = crossHairFlag;
    keptB = shieldTime;
    crossHairFlag = 0;
    shieldTime = 0;
    eyeX = ship.x;
    eyeZ = ship.z;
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
        clearKeyBuffer();
        readJoystickNow();
        briefing = 1;
        moveWeapons();
        moveEnemies();
        initPowerUps();
        processPowerup();
        briefing = 0;
        animateTextures();
        drawSky();
        if (inTunnel != 1) {
            if (!ceilingFlag) {
                if (hasSky) {
                    if (eyeY < skyHeight)
                        drawGround();
                } else
                    drawGround();
            } else
                drawGround();
        } else
            fatalError("Cannot finish tunnel");
        drawShip();
        drawFrame();
        showFrame();
        now = readTimer();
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

extern LEVEL currentLevel;
void freeEnemyModels();

int setModelPlace();
void freeModel();

/* The mission is won: what was destroyed, and a model that turns */
void debriefing(void)
{
    char texture[20], s[80];
    NODE node;
    int n, before;
    FILE *f;
    unsigned char *picture, clear;
    int at[4];
    BOX b;
    int *model, y, angle, kept;
    char name[20];
    int now, time = 0, i;
    TEXTURE t;

    freeEnemyModels();
    if (!strcmp(currentLevel.briefingFile, "null.txt"))
        return;
    setMenuScreen();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        fatalError("Cannot find descr!");
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", texture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    b = measureModel(model);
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
    kept = zoom;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    setWindow(29, 27, 290, 124);
    before = readTimer();
    cameraPitch = cameraBank = cameraHeading = 0;
    angle = 0;
    for (;;) {
        readJoystickNow();
        setWindow(29, 27, 290, 124);
        fillWindow(0);
        drawAllStars();
        eyeY = 0;
        cameraPitch = 0;
        cameraBank = 0;
        angle += frameTime / 16;
        cameraHeading = -angle + 0xc000;
        eyeX = fixMul(b.size, fixCos(angle));
        eyeZ = fixMul(b.size, fixSin(angle));
        viewA = lightX;
        viewB = lightY;
        viewC = lightZ;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        setModelPlace(at);
        if (strcmp(texture, "null.raw")) {
            strcpy(t.name, texture);
            t.changed = 0;
            setTexture(&t);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        setWindow(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        flipFrame();
        now = readTimer();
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
    zoom = kept;
}

void rollBriefingText(void)
{
    int i;

    for (i = 148; i < 180; i++)
        memcpy(rows[i] + 48, rows[i + 1] + 48, 221);
}

extern char pilotName[], callSign[];
void insertCallSign(char *s);

extern char callSign[];

void insertCallSign(char *s)
{
    s = strchr(s, '$');
    if (s)
        sprintf(s, "%s", callSign);
}

int fileSize();

/* What the mission is: the text rolls by under a model that turns. False if there is none */
int missionBriefing(void)
{
    int i, before, size, *loaded, now;
    char *p, s[80];
    int angle;
    NODE node;
    int *model, done, kept;
    BOX b;
    int y, at[4];
    FILE *f;
    unsigned char *picture, clear;
    int x;
    TEXTURE t;
    char name[20];
    int time, lines;
    char texture[20];

    if (!strcmp(currentLevel.briefingFile, "null.txt"))
        return 0;
    setMenuScreen();
    f = openFile("art", "brief.raw", "rb");
    if (!f)
        fatalError("Unable to open brief.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    recolorPicture();
    picture = malloc(64000);
    if (picture)
        memcpy(picture, frameBuffer, 64000);
    f = openFile("data", currentLevel.briefingFile, "rt");
    if (!f)
        fatalError("Cannot find descr!");
    size = fileSize("data", currentLevel.briefingFile);
    fscanf(f, "%s\n", name);
    fscanf(f, "%s\n", texture);
    if (!strcmp(name, "aliensh.bin"))
        strcpy(name, "aliensh1.bin");
    model = loadModel(name);
    loaded = model;
    b = measureModel(loaded);
    waitNoKey();
    kept = zoom;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    setWindow(29, 27, 290, 124);
    time = 0;
    lines = 8;
    done = 0;
    before = readTimer();
    angle = 0;
    cameraHeading = 0;
    cameraBank = 0;
    cameraPitch = 0;
    do {
        setWindow(29, 27, 290, 124);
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
                    p = fgets(s, 80, f);
                    size = size - strlen(s);
                    if (size <= 0)
                        p = 0;
                    if ((int)s[0] == '.') {
                        p = 0;
                        size = 0;
                    }
                    insertCallSign(s);
                    if (p)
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
        fillWindow(0);
        drawAllStars();
        eyeY = 0;
        cameraPitch = 0;
        cameraBank = 0;
        angle += frameTime / 16;
        cameraHeading = -angle + 0xc000;
        eyeX = fixMul(b.size, fixCos(angle));
        eyeZ = fixMul(b.size, fixSin(angle));
        viewA = lightX;
        viewB = lightY;
        viewC = lightZ;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        setModelPlace(at);
        if (strcmp(texture, "null.raw")) {
            strcpy(t.name, texture);
            t.changed = 0;
            setTexture(&t);
        }
        node.model = (char *)model - (char *)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        setWindow(0, 0, screenWidth, screenHeight);
        if (picture) {
            clear = lightTable[0];
            for (i = 0; i < 64000; i++)
                if (picture[i] != clear)
                    frameBuffer[i] = picture[i];
        }
        flipFrame();
        clearKeyBuffer();
        readJoystickNow();
        now = readTimer();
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
    zoom = kept;
    fclose(f);
    return 1;
}

/* Lets the player type a line; draw is called for every picture. False after Escape */
int editLineAnimated(char *s, int max, int x, int y, char *question, void (*draw)())
{
    char t[256];
    int n, c, left;

    *s = 0;
    waitNoKey();
    n = 0;
    left = x;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, left, y);
        if (draw)
            draw();
        flipFrame();
        if (keyWaiting())
            c = (char)readKey();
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

extern int *shipModel;

/* The ship turns while the player types */
void drawLoginShip(void)
{
    BOX b;
    int at[4], now;

    setWindow(29, 27, 290, 124);
    fillWindow(0);
    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    zoom = 32768;
    setCameraMatrix(0, 0, 0);
    b = measureModel(shipModel);
    eyeX = 0;
    eyeY = 0;
    eyeZ = fixMul(-b.size, 0x18000);
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    setModelPlace(at);
    pushTurnedMatrix(4096, 0, loginAngle, 0, 0, 0);
    drawAllStars();
    drawModel(shipModel);
    popMatrix();
    now = readTimer();
    frameTime = (now - loginTime) / 18;
    if (frameTime > 0x4000)
        frameTime = 0x4000;
    loginTime = now;
    loginAngle += frameTime / 8;
    setWindow(0, 0, screenWidth, screenHeight);
}

/* The pictures have the palette already */
void matchPalette(unsigned char *to)
{
}

extern char cdRomPath[];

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
    last = readTimer();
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
        now = readTimer();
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
void playMissionFilms(void)
{
    if (cinemaFlag) {
        if (strcmp(currentLevel.storyFilm, "null"))
            playFilm("", currentLevel.storyFilm);
        if (strcmp(currentLevel.missionFilm, "null"))
            playFilm("", currentLevel.missionFilm);
    }
}

void playEndFilm(void)
{
    if (cinemaFlag && strcmp(currentLevel.endFilm, "null"))
        playFilm("", currentLevel.endFilm);
}

void typeStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.storyText, "null"))
        typeText(currentLevel.storyText, "vel2.raw", 0);
}

void typeEndStory(void)
{
    if (cinemaFlag && strcmp(currentLevel.endStoryText, "null"))
        typeText(currentLevel.endStoryText, "planet.raw", 1);
}
