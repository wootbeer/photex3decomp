#include <windows.h>
#include "game.h"

/* declared by address */
extern int currentGoal, zoom, shipFlies, chaseView, developerFlag, crossHairFlag, throttle, unreadShip, unreadEnd, levelFinished,
    finishing, resumeFlag, plainPalette, playerCount, netGame, airKills, totalGreen, totalAir, totalGround,
    greenKills, groundKills, shield, viewHeight, viewWidth, viewBottom, viewTop, viewRight, viewLeft, penColor,
    songAt, songRow, missionCount, missionNumber, saveListX, saveListY,
    newHighScore, highScoreRank, levelNumber, levelCount, unreadShield;
void checkHighScore();
void drawText();
void loadLevel();
void loadMod();
void showOrderInfo();
int playLevel();
void drawSoundWave(void);
int readTimer();
void drawBigText();
int bigTextWidth();
void drawLine();
int selectMission(void);
void drawBrightText();
void loadColorMap();
void setGameScreen();
void setMenuScreen();
void startMusic();
void stopMusic();
void waitSecondsOrKey();
void drawBox();
void resetWeapons();
void readStates();
int textWidth();
void waitNoKey();
void playMission();

extern char messageText[];
extern int viewDistance, viewPitch, viewBank, viewHeading, inTunnel, deadTime, ceilingFlag, attractMode, quitFlag, gameTime,
    gameRunning, levelRunning, showSoundFlag, showFrameRate, skyHeight, demoPlaying, playerNumber, tunnelVisits, hasSky;
typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;
extern LEVEL currentLevel;
void askClear(void);
int playLevel();
int askRetryMission();
void restoreGame(int quick), saveGame(int quick);
void clearObjects(), setCamera(), loadExplosionTextures(), lookAround(), processPowerup(), readCheatKeys();
void moveShip(), resetControls(), drawShip(), addShipShadow(), drawSky(), drawFrame(), checkWeaponKeys(), moveWeapons();
void stopAfterburner(), showFrame(), moveEnemies(), drawRadar(), readMouse(), drawMouseCross(), readJoystickButtons(), drawTunnel();
void briefMission(), finishMission(), sinkToPlayer(), debriefing(), playMissionFilms(), playEndFilm(), typeStory(), typeEndStory();
void processNet(), addPlayers(), placeNetPlayer();
/* What a saved game starts with */
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
void waitIdle(), startTint(int n), drawTint(void), readJoystick(), fillWindow(), askWordsOfWisdom(), showHighScores(), showVictory();
void toggleFullScreen();
extern int fullScreen, nextSmall, nextLarge, soundBufferSize, writeStates();
extern HWND window;
extern unsigned char *soundBuffer, *frameBuffer;

extern char pilotName[], callSign[], missionFile[];
extern unsigned char colorMap[256];
extern FILE *saveFile;

extern SAVE lastSave;
typedef struct { char name[20], call[20]; int air, ground, green, score; } SCORE;
extern SCORE highScores[5];
extern char missionTitle[40], levelNames[][40];
char *loadMenuPicture(void);

extern unsigned char currentPalette[256][3], colorTable[];
extern char levelNames[][40], debugText[];

extern char lastBriefing[];

extern char keys[128];

extern char missionFiles[16][16], missionTitles[16][80];

extern char wordsOfWisdom[];
char *difficultyNames[4] = { "Easy", "Normal", "Hard", "Terminal" };
int tintColors[] = { 144, 127, 31 };
int tintNumber = -1, tintTime = 0;

int gameSpeed = 0x10000, saveSlot = -1, clearAsked = 0, unusedGame = 0, messageTime = 0;

/* Draws the sound that is playing, between three lines */
void drawSoundWave(void)
{
    int m, n, i, y, last, at, step;
    unsigned char *p;

    if (soundFlag || musicFlag) {
        at = 0;
        penColor = 56;
        step = (soundBufferSize << 8) / viewWidth;
        drawLine(0, screenHeight / 2 - 64, screenWidth - 1, screenHeight / 2 - 64);
        drawLine(0, screenHeight / 2, screenWidth - 1, screenHeight / 2);
        drawLine(0, screenHeight / 2 + 64, screenWidth - 1, screenHeight / 2 + 64);
        penColor = 63;
        for (i = 0; i < viewWidth; i++) {
            n = at / 256;
            n &= 0xfffe;
            p = soundBuffer + n;
            n = p[0];
            m = p[1];
            n -= 128;
            m -= 128;
            y = (m + n) / 4 + screenHeight / 2;
            if (i)
                drawLine(viewLeft + i - 1, last, viewLeft + i, y);
            last = y;
            at += step;
        }
    }
}

/* Nothing calls it */
void emptySoundWave(void)
{
}

void showFloat(int n)
{
    char s[80];

    sprintf(s, " %f", 65536. / n);
    drawText(s, viewRight - 80, viewBottom - 16);
}

/* What the map shows for the makers of the game */
void drawDebugInfo(int n)
{
    char s[80];

    if (developerFlag) {
        showFloat(n);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, viewRight - 120, viewTop);
        sprintf(s, "Sector : %d,%d", ship.x / 0x100000, ship.z / 0x100000);
        drawText(s, viewLeft, viewTop + 8);
        sprintf(s, "Level : %s", levelNames[levelNumber]);
        drawText(s, viewLeft, viewTop);
        sprintf(s, "Stage %d-%d", levelNumber + 1, currentGoal + 1);
        drawText(s, viewLeft, viewBottom - 16);
        sprintf(s, "Music: %d %d", songAt, songRow);
        drawText(s, viewLeft, viewBottom - 24);
        sprintf(debugText, "64: %d, 256: %d", nextSmall, nextLarge);
        drawText(debugText, viewLeft, viewTop + 16);
    }
}

void showMessage(char *s, int time)
{
    if (strlen(s) != strlen(messageText) && messageTime)
        askClear();
    messageTime = time;
    strcpy(messageText, s);
}

void drawMessage(char *s)
{
    int x, y, left, top, right, bottom;

    y = viewTop + viewHeight / 4;
    x = (screenWidth - bigTextWidth(s)) / 2;
    if (x < viewLeft || playerCount > 1) {
        y = viewHeight / 8 + viewHeight / 4 + viewTop;
        x = (screenWidth - textWidth(s)) / 2;
        left = x - 3;
        top = y - 2;
        right = x + textWidth(s) + 1;
        bottom = y + 9;
        drawBox(left, top, right, bottom, 4, 8);
        drawBrightText(s, x, y);
    } else
        drawBigText(s, x, y, 3);
}

void drawTimedMessage(void)
{
    if (messageTime > 0) {
        drawMessage(messageText);
        messageTime -= frameTime;
        if (messageTime < 0) {
            messageTime = 0;
            askClear();
        }
    }
}

/* Adds what the last level brought, and shows the best pilots */
void finishScore(void)
{
    totalAir += airKills;
    totalGround += groundKills;
    totalGreen += greenKills;
    airKills = 0;
    groundKills = 0;
    greenKills = 0;
    checkHighScore();
    if (newHighScore)
        askWordsOfWisdom();
    newHighScore = 0;
    showHighScores();
}

void resetView(void)
{
    zoom = 65536;
    shipFlies = 1;
    unreadShip = 1;
    throttle = 0;
    crossHairFlag = 1;
    chaseView = 0;
    shield = 65535;
    unreadShield = 0;
    unreadEnd = 0;
    levelFinished = 0;
    finishing = 0;
}

void screenShot(), showGameOver(), showInstructions(), showLoadingLevel(), checkGoal(), showStatus();
void drawGround(), addJumpPoint(), initPowerUps(), animateTextures(), startDemo(), stopDemo(), runDemo(), checkTunnels();

int playLevel(char *name)
{
    int last;
    char s[80], t[80];
    int now;
    int paused = 0, ended, frame = 0, c;

    if (resumeFlag)
        setGameScreen();
    else {
        currentGoal = 0;
        showLoadingLevel();
        resetView();
        stopMusic();
        messageTime = 0;
        resetWeapons(0);
        currentGoal = 0;
        levelRunning = 2;
        loadLevel(name);
        levelRunning = 0;
        waitIdle();
        groundKills = 0;
        airKills = 0;
        greenKills = 0;
        tunnelVisits = 0;
        if (saveFile) {
            readStates(saveFile);
            fclose(saveFile);
            saveFile = 0;
            setGameScreen();
            startMusic();
        } else {
            if (!netGame && !attractMode && strcmp(lastBriefing, currentLevel.briefingFile)) {
                levelRunning = 2;
                playMissionFilms();
                startMusic();
                typeStory();
                briefMission();
                levelRunning = 0;
            } else
                startMusic();
            setGameScreen();
            startDemo();
            loadExplosionTextures();
            if (!netGame && !attractMode) {
                levelRunning = 2;
                sinkToPlayer();
                levelRunning = 0;
            }
            clearFrame();
        }
    }
    if (netGame) {
        placeNetPlayer();
        resetView();
        if (resumeFlag) {
            startMusic();
            resetControls();
        }
    }
    resumeFlag = 0;
    gameRunning = 0;
    last = readTimer();
    viewDistance = 0x20000;
    viewPitch = 0;
    viewBank = 0;
    viewHeading = 0;
    strcpy(lastBriefing, currentLevel.briefingFile);
    startTint(-1);
    waitNoKey();
    if (joystickActive)
        readJoystick();
    for (;;) {
        levelRunning = 1;
        if (clearAsked) {
            clearAsked = 0;
            clearFrame();
        }
        clearObjects();
        runDemo();
        if (attractMode && !demoPlaying)
            break;
        if (attractMode && demoPlaying && keyWaiting()) {
            keys[1] = 1;
            break;
        }
        readCheatKeys();
        readJoystickButtons();
        setCamera();
        checkWeaponKeys();
        moveWeapons();
        moveEnemies();
        initPowerUps();
        processPowerup();
        if (netGame)
            addPlayers();
        animateTextures();
        if (!netGame)
            addJumpPoint();
        drawSky();
        if (!netGame)
            addShipShadow();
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
            drawTunnel();
        drawTint();
        drawShip();
        drawFrame();
        if (netGame)
            processNet();
        if (!netGame)
            checkGoal();
        lookAround();
        drawRadar();
        showStatus();
        if (keys[1]) {
            if (attractMode || !shield)
                break;
            if (playerCount > 1 && !playerNumber)
                sprintf(s, "End the network game? (Y/N)");
            else
                sprintf(s, "End Game? (Y/N)");
            drawMessage(s);
            flipFrame();
            waitNoKey();
            levelRunning = 0;
            c = toupper((char)readKey());
            levelRunning = 1;
            if (c == 'Y') {
                keys[1] = 1;
                if (shield > 0)
                    gameRunning = 1;
                break;
            }
            waitNoKey();
        }
        if (playerCount == 1) {
            if (keys[0x3e]) {
                keys[0x3e] = 0;
                screenShot();
                showMessage("Screen Shot", 65536);
            }
            if (keys[0x3c]) {
                keys[0x3c] = 0;
                if (inTunnel != 1)
                    saveGame(0);
                else
                    showMessage("Cannot save in tunnel!", 0x20000);
            }
            if (keys[0x3d]) {
                keys[0x3d] = 0;
                restoreGame(0);
            }
        }
        drawTimedMessage();
        drawDebugInfo(frame);
        if (showSoundFlag)
            drawSoundWave();
        if (showFrameRate)
            showFloat(frame);
        if (mouseControl) {
            readMouse();
            if (!mouseMotion)
                drawMouseCross();
        }
        showFrame();
        now = readTimer();
        frameTime = (now - last) / 18;
        frame = frameTime;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (frameTime < 0)
            frameTime = 0;
        if (gameSpeed != 65536)
            frameTime = fixMul(frameTime, gameSpeed);
        if (keys[0x19] && !paused)
            frameTime = 0;
        if (paused) {
            frameTime = 0;
            stopMusic();
        }
        gameTime += frameTime;
        moveShip();
        checkTunnels();
        if (keys[0x3b] && developerFlag)
            levelFinished = 1;
        if (keys[0x1c] && developerFlag)
            levelFinished = 1;
        if (keys[0x19] && !netGame) {
            keys[0x19] = 0;
            if (attractMode)
                paused = 1;
            paused = 1 - paused;
            if (!paused)
                startMusic();
            if (paused) {
                sprintf(t, "Paused--F3 to resume");
                showMessage(t, 65536);
            } else
                messageTime = 0;
        }
        if (levelFinished) {
            stopAfterburner();
            if (!attractMode) {
                levelRunning = 2;
                finishMission();
                waitNoKey();
                debriefing();
                waitNoKey();
                playEndFilm();
                waitNoKey();
                typeEndStory();
                waitNoKey();
                levelRunning = 0;
            }
            waitNoKey();
            break;
        }
        if (shield <= 0 && deadTime > 0x50000 && !developerFlag)
            break;
        if (quitFlag)
            return 0;
    }
    stopAfterburner();
    levelRunning = 0;
    ended = keys[1];
    setMenuScreen();
    if (keys[0x3b]) {
        keys[0x3b] = 0;
        stopMusic();
        return 1;
    }
    if (attractMode) {
        stopMusic();
        stopDemo();
        return 0;
    }
    stopMusic();
    stopDemo();
    if (ended && shield > 0)
        return 0;
    if (netGame)
        return 0;
    if (shield > 0)
        return 1;
    loadMod("sex.mod");
    startMusic();
    showGameOver();
    finishScore();
    if (askRetryMission()) {
        groundKills = 0;
        airKills = 0;
        greenKills = 0;
        totalGround = 0;
        totalAir = 0;
        totalGreen = 0;
        levelNumber--;
        stopMusic();
        return 1;
    }
    stopMusic();
    return 0;
}

extern int levelPlanets[], levelStages[];

/* The levels of the game, if there is no list of them on the disk */
void setMissionLevels(void)
{
    levelPlanets[0] = 1;
    levelStages[0] = 1;
    sprintf(levelNames[0], "terran.lvl");
    levelPlanets[1] = 1;
    levelStages[1] = 2;
    sprintf(levelNames[1], "terran2.lvl");
    levelPlanets[2] = 1;
    levelStages[2] = 3;
    sprintf(levelNames[2], "terran3.lvl");
    levelPlanets[3] = 2;
    levelStages[3] = 1;
    sprintf(levelNames[3], "atmos.lvl");
    levelPlanets[4] = 2;
    levelStages[4] = 2;
    sprintf(levelNames[4], "atmos2.lvl");
    levelPlanets[5] = 2;
    levelStages[5] = 3;
    sprintf(levelNames[5], "atmos3.lvl");
    levelPlanets[6] = 3;
    levelStages[6] = 1;
    sprintf(levelNames[6], "red.lvl");
    levelPlanets[7] = 3;
    levelStages[7] = 2;
    sprintf(levelNames[7], "red2.lvl");
    levelPlanets[8] = 3;
    levelStages[8] = 3;
    sprintf(levelNames[8], "red3.lvl");
    levelPlanets[9] = 4;
    levelStages[9] = 1;
    sprintf(levelNames[9], "city.lvl");
    levelPlanets[10] = 4;
    levelStages[10] = 2;
    sprintf(levelNames[10], "city2.lvl");
    levelPlanets[11] = 4;
    levelStages[11] = 3;
    sprintf(levelNames[11], "city3.lvl");
    levelPlanets[12] = 5;
    levelStages[12] = 1;
    sprintf(levelNames[12], "egypt.lvl");
    levelPlanets[13] = 5;
    levelStages[13] = 2;
    sprintf(levelNames[13], "egypt2.lvl");
    levelPlanets[14] = 5;
    levelStages[14] = 3;
    sprintf(levelNames[14], "egypt3.lvl");
    levelPlanets[15] = 6;
    levelStages[15] = 1;
    sprintf(levelNames[15], "astmine.lvl");
    levelPlanets[16] = 6;
    levelStages[16] = 2;
    sprintf(levelNames[16], "astmine2.lvl");
    levelPlanets[17] = 6;
    levelStages[17] = 3;
    sprintf(levelNames[17], "astmine3.lvl");
    levelPlanets[18] = 7;
    levelStages[18] = 1;
    sprintf(levelNames[18], "water.lvl");
    levelPlanets[19] = 7;
    levelStages[19] = 2;
    sprintf(levelNames[19], "water2.lvl");
    levelPlanets[20] = 7;
    levelStages[20] = 3;
    sprintf(levelNames[20], "water3.lvl");
    levelPlanets[21] = 8;
    levelStages[21] = 1;
    sprintf(levelNames[21], "borg.lvl");
    levelPlanets[22] = 8;
    levelStages[22] = 2;
    sprintf(levelNames[22], "borg2.lvl");
    levelPlanets[23] = 8;
    levelStages[23] = 3;
    sprintf(levelNames[23], "borg3.lvl");
    levelCount = 24;
}

/* Reads the list of the levels; a mission without any is one of the full game */
void loadMission(char *name)
{
    int i;
    void *p;
    FILE *f = fopen(name, "rt");

    if (!f)
        setMissionLevels();
    else {
        fscanf(f, "%d\n", &levelCount);
        fgets(missionTitle, 40, f);
        for (i = 0; i < levelCount; i++)
            fscanf(f, "%d,%d,%s\n", &levelPlanets[i], &levelStages[i], levelNames[i]);
        fclose(f);
    }
    if (levelCount == 0) {
        p = loadMenuPicture();
        if (p)
            memcpy(frameBuffer, p, 64000);
        else
            clearFrame();
        if (p)
            free(p);
        waitNoKey();
        drawText("This level is not included in the shareware", 32, 56);
        drawText("version.  Press any key for information on", 32, 64);
        drawText("how to order the rest of the game.", 32, 72);
        flipFrame();
        readKey();
        showOrderInfo();
    }
}

char *loadMenuPicture(void)
{
    char *p = malloc(64000);
    int i;
    FILE *f;

    if (p) {
        f = openFile("art", "savesc.raw", "rb");
        if (!f)
            fatalError("Missing savesc");
        fread(p, 320, 200, f);
        fclose(f);
        if (!plainPalette) {
            for (i = 0; i < 64000; i++)
                p[i] = lightTable[colorMap[p[i]]];
        } else {
            for (i = 0; i < 64000; i++)
                p[i] = lightTable[p[i]];
        }
    }
    return p;
}

/* Lets the player choose one of eight saved games: -1 if none */
int selectSaveSlot(char *title, int canDelete, int first)
{
    SAVE slot;
    char s[80];
    void *picture;
    int hint, chosen, i, n, x, y, row, key;
    FILE *f;

    chosen = 0;
    picture = loadMenuPicture();
    waitNoKey();
    if (first != -1)
        chosen = first;
    do {
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        x = (screenWidth - screenWidth / 2) / 2;
        x += screenWidth / 8;
        y = (screenHeight - 64) / 2 - 8;
        row = y;
        n = textWidth(title);
        drawText(title, (screenWidth - n) / 2, y - 32);
        y -= 16;
        drawText("Name", x - screenWidth / 4, y);
        drawText("Description", x, y);
        drawText("Stage", screenWidth - screenWidth / 4, y);
        if (canDelete) {
            n = textWidth("Press DEL to erase");
            hint = row + 72;
            drawText("Press DEL to erase", (screenWidth - n) / 2, hint);
        }
        saveListX = x;
        saveListY = row;
        for (i = 0; i < 8; i++) {
            sprintf(s, "save%d.dat", i);
            f = openFile("data", s, "rb");
            if (!f) {
                sprintf(slot.pilot, "- Empty -");
                slot.name[0] = 0;
                sprintf(slot.mission, "- No mission -");
                sprintf(slot.text, "- No description -");
                slot.next = 0;
                slot.kind = 0;
                slot.level = 0;
            } else {
                fread(&slot, 1, 112, f);
                fclose(f);
            }
            sprintf(s, "(%d-%d)", slot.kind, slot.next);
            if (i == chosen) {
                drawBrightText(slot.pilot, x - screenWidth / 4, row);
                drawBrightText(slot.text, x, row);
                drawBrightText(s, screenWidth - screenWidth / 4, row);
            } else {
                drawText(slot.pilot, x - screenWidth / 4, row);
                drawText(slot.text, x, row);
                drawText(s, screenWidth - screenWidth / 4, row);
            }
            row += 8;
        }
        flipFrame();
        key = toupper((char)readKey());
        if (keys[80]) {
            keys[80] = 0;
            chosen++;
            if (chosen >= 8)
                chosen = 0;
        }
        if (keys[72]) {
            keys[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = 7;
        }
        if (keys[83] && canDelete) {
            keys[83] = 0;
            sprintf(s, "Delete this slot (Y/N) ?");
            n = textWidth(s);
            drawText(s, (screenWidth - n) / 2, hint);
            flipFrame();
            waitNoKey();
            key = toupper((char)readKey());
            if (key == 'Y') {
                sprintf(s, "data\\save%d.dat", chosen);
                remove(s);
            }
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
    } while (key != 13);
    waitNoKey();
    if (picture)
        free(picture);
    return chosen;
}

int askPilot(), askMission(), writeSave(char *name, SAVE s);
extern char openFileName[], saveFileName[], *missionChoices[];

int selectMission(void)
{
    int count, n, j, i, chosen, key;
    char *picture;
    FILE *f, *g;

    picture = loadMenuPicture();
    waitNoKey();
    f = fopen("mission.ini", "rt");
    if (!f) {
        count = 1;
        sprintf(missionFile, "cyber.vox");
        missionNumber = 0;
        missionCount = 1;
        sprintf(missionFiles[0], "cyber.vox");
        sprintf(missionTitles[0], "The Cyber Fighter");
        return 1;
    }
    if (f) {
        count = 0;
        fscanf(f, "%d\n", &count);
        missionNumber = 0;
        missionCount = count;
        if (count < 1)
            fatalError("Bad mission file");
        if (count > 16)
            fatalError("Too many missions!");
        for (j = 0; j < count; j++)
            fscanf(f, "%s\n", missionFiles[j]);
        fclose(f);
        for (j = 0; j < count; j++) {
            g = fopen(missionFiles[j], "rt");
            if (!g)
                fatalError("Unable to find mission");
            fscanf(g, "%d\n", &n);
            fgets(missionTitles[j], 79, g);
            fclose(g);
        }
    }
    for (i = 0; i < count; i++) {
        n = strlen(missionTitles[i]);
        if (missionTitles[i][n - 1] == '\n')
            missionTitles[i][n - 1] = 0;
        missionChoices[i] = missionTitles[i];
    }
    chosen = askMission(count, missionChoices);
    if (chosen == -1)
        key = 27;
    if (chosen == -1)
        missionFile[0] = 0;
    else {
        strcpy(missionFile, missionFiles[chosen]);
        missionNumber = chosen;
    }
    if (picture)
        free(picture);
    return key != 27;
}

void playMission(void)
{
    int escape;

    if (!resumeFlag) {
        lastBriefing[0] = 0;
        loadMission(missionFile);
    }
again:
    while (levelNumber < levelCount && playLevel(levelNames[levelNumber])) {
        totalAir += airKills;
        totalGround += groundKills;
        totalGreen += greenKills;
        levelNumber++;
    }
    totalAir += airKills;
    totalGround += groundKills;
    totalGreen += greenKills;
    airKills = 0;
    groundKills = 0;
    greenKills = 0;
    escape = keys[1];
    keys[1] = 0;
    if (shield > 0 && levelNumber == levelCount && levelCount != 0) {
        missionNumber++;
        if (missionNumber < missionCount) {
            strcpy(missionFile, missionFiles[missionNumber]);
            loadMission(missionFile);
            levelNumber = 0;
            goto again;
        }
        showVictory();
        checkHighScore();
        if (newHighScore)
            askWordsOfWisdom();
        newHighScore = 0;
        showHighScores();
    }
    if (escape) {
        checkHighScore();
        if (newHighScore)
            askWordsOfWisdom();
        newHighScore = 0;
        showHighScores();
    }
}

/* A new game. The pilot "Terminal", "Reality" gets the missions of geiger.vox */
void newGame(void)
{
    FILE *f;

    totalAir = 0;
    totalGround = 0;
    totalGreen = 0;
    netGame = 0;
    if (!selectMission())
        return;
    loadMission(missionFile);
    if (!levelCount)
        return;
    if (!askPilot())
        return;
    if (!strcmp(pilotName, "Terminal") && !strcmp(callSign, "Reality")) {
        sprintf(missionFile, "geiger.vox");
        missionNumber = missionCount;
        f = fopen("geiger.vox", "rb");
        if (!f)
            return;
        fclose(f);
    }
    stopMusic();
    levelNumber = 0;
    saveFile = 0;
    if (missionFile[0]) {
        resetWeapons(1);
        playMission();
    }
}

void playSavedGame(char *name)
{
    struct { char player[20], name[40], mission[40]; int level, unknown[2]; } head;
    FILE *f = fopen(name, "rb");

    if (f) {
        fread(&head, 1, sizeof head, f);
        strcpy(missionFile, head.mission);
        levelNumber = head.level;
        strcpy(pilotName, head.player);
        strcpy(callSign, head.name);
        saveFile = f;
        playMission();
    }
}

void askRestoreGame(void)
{
    char s[80];
    int n;

    netGame = 0;
    stopMusic();
    loadColorMap("vga.act");
    n = selectSaveSlot("Select Restore Game", 0, saveSlot);
    if (n != -1) {
        sprintf(s, "data\\save%d.dat", n);
        playSavedGame(s);
        saveSlot = -1;
    }
}

int writeSave(char *name, SAVE s)
{
    FILE *f = fopen(name, "wb");

    if (!f) {
        if (fullScreen)
            toggleFullScreen();
        MessageBox(window, "Unable to save game.  Disk may be write protected!", "Microsoft Fury3", MB_ICONEXCLAMATION);
        return 0;
    }
    strcpy(s.mission, missionFile);
    s.level = levelNumber;
    strcpy(s.pilot, pilotName);
    strcpy(s.name, callSign);
    s.kind = levelPlanets[levelNumber];
    s.next = levelStages[levelNumber];
    fwrite(&s, 1, sizeof s, f);
    if (!writeStates(f)) {
        fclose(f);
        remove(name);
        if (fullScreen)
            toggleFullScreen();
        MessageBox(window, "Unable to write file.  Disk may be full.", "Microsoft Fury3", MB_ICONEXCLAMATION);
        return 0;
    }
    fclose(f);
    return 1;
}

/* Lets the player type a line no wider than width, with prefix before it */
void editDescription(char *s, int width, int x, int y, char *prefix)
{
    int c, w, n;
    char t[256];

    n = strlen(s);
    waitNoKey();
    for (;;) {
        sprintf(t, "%s%s_   ", prefix, s);
        drawText(t, x, y);
        flipFrame();
        c = (char)readKey();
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
        w = textWidth(s);
        if ((c > 31) & (c < 128) & (w < width - 8)) {
            s[n] = c;
            n++;
            s[n] = 0;
        }
    }
    flipFrame();
    waitNoKey();
}

void saveGame(int quick)
{
    SAVE s;
    int saved;

    if (!saveFileName[0]) {
        startMusic();
        return;
    }
    sprintf(s.text, "Windows Version");
    saved = writeSave(saveFileName, s);
    startMusic();
    if (saved) {
        if (frameTime)
            showMessage("Game is saved", 65536);
        else
            showMessage("Paused--F3 to resume. Game is saved.", 65536);
    }
    waitNoKey();
}

void restoreGame(int quick)
{
    SAVE s;
    FILE *f;

    f = fopen(openFileName, "rb");
    if (f) {
        fread(&s, 1, sizeof s, f);
        strcpy(missionFile, s.mission);
        levelNumber = s.level;
        strcpy(pilotName, s.pilot);
        strcpy(callSign, s.name);
        showLoadingLevel();
        loadMission(missionFile);
        loadLevel(levelNames[levelNumber]);
        readStates(f);
        fclose(f);
        startMusic();
        waitNoKey();
    }
}

/* Plays the levels one after the other */
void resumeGame(void)
{
    resumeFlag = 1;
    loadMod(currentLevel.files[8]);
    startMusic();
    playMission();
}

void startTint(int n)
{
    tintNumber = n;
    tintTime = 8192;
}

void drawTint(void)
{
    if (tintNumber != -1) {
        fillWindow(tintColors[tintNumber] * 0x1010101);
        tintTime -= frameTime;
        if (tintTime < 0) {
            tintTime = 0;
            tintNumber = -1;
        }
    }
}

extern char wordsOfWisdom[30];

void loadScores(void)
{
    FILE *f = openFile("data", "score.dat", "rb");

    if (!f) {
        highScores[0].air = atoi("10000") / 200;
        highScores[0].ground = atoi("10000") / 200;
        highScores[0].green = 0;
        highScores[0].score = atoi("10000") / 100;
        highScores[1].air = atoi("8000") / 200;
        highScores[1].ground = atoi("8000") / 200;
        highScores[1].green = 0;
        highScores[1].score = atoi("8000") / 100;
        highScores[2].air = atoi("6000") / 200;
        highScores[2].ground = atoi("6000") / 200;
        highScores[2].green = 0;
        highScores[2].score = atoi("6000") / 100;
        highScores[3].air = atoi("4000") / 200;
        highScores[3].ground = atoi("4000") / 200;
        highScores[3].green = 0;
        highScores[3].score = atoi("4000") / 100;
        highScores[4].air = atoi("2000") / 200;
        highScores[4].ground = atoi("2000") / 200;
        highScores[4].green = 0;
        highScores[4].score = atoi("2000") / 100;
        sprintf(highScores[0].name, "10000");
        sprintf(highScores[1].name, "8000");
        sprintf(highScores[2].name, "6000");
        sprintf(highScores[3].name, "4000");
        sprintf(highScores[4].name, "2000");
        sprintf(highScores[0].call, "Ice Man");
        sprintf(highScores[1].call, "Bandit");
        sprintf(highScores[2].call, "Maniac");
        sprintf(highScores[3].call, "Drewbie");
        sprintf(highScores[4].call, "Wolverine");
        sprintf(wordsOfWisdom, "Fury3 Rules!");
        return;
    }
    fread(wordsOfWisdom, 1, 30, f);
    fread(highScores, 1, 280, f);
    fclose(f);
}

void saveScores(void)
{
    FILE *f = openFile("data", "score.dat", "wb");

    if (!f) {
        MessageBox(window, "Unable to write score file.", "Microsoft Fury3", MB_ICONEXCLAMATION);
        return;
    }
    fwrite(wordsOfWisdom, 1, 30, f);
    fwrite(highScores, 1, 280, f);
    fclose(f);
}

/* Is this one of the best five? */
void checkHighScore(void)
{
    int i, rank, score;

    loadScores();
    rank = -1;
    newHighScore = 0;
    score = totalAir + totalGround - totalGreen;
    for (i = 0; i < 5; i++)
        if (score > highScores[i].score) {
            rank = i;
            break;
        }
    if (rank != -1) {
        if (rank == 0)
            newHighScore = 1;
        for (i = 4; i > rank; i--)
            highScores[i] = highScores[i - 1];
        strcpy(highScores[rank].name, pilotName);
        strcpy(highScores[rank].call, callSign);
        highScores[rank].air = totalAir;
        highScores[rank].ground = totalGround;
        highScores[rank].green = totalGreen;
        highScores[rank].score = score;
        saveScores();
    }
    highScoreRank = rank;
}

/* Lets the player type a line, for 30 seconds */
void editLineTimed(char *s, int max, int x, int y, char *question)
{
    char t[256];
    int n, c, last, now, time;

    *s = 0;
    waitNoKey();
    last = readTimer();
    time = 0;
    n = 0;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, x, y);
        flipFrame();
        now = readTimer();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        time += frameTime;
        if (time > 30 << 16) {
            *s = 0;
            break;
        }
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
    flipFrame();
    waitNoKey();
}

void askClear(void)
{
    clearAsked = 1;
}

