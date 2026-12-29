/* wcc386 /4s /oatx /oe=20 /fpi /fp3 /zq */
#include "game.h"
char lastBriefing[40];
int levelStages[128];
#include "double.h"

/* declared by address */
extern unsigned char lightTable[4096];
extern int currentGoal, zoom, shipFlies, chaseView, developerFlag, crossHairFlag, throttle, unreadShip, unreadEnd,
    levelFinished, finishing, resumeFlag, plainPalette, soundPhase, playerCount, netGame, airKills, totalGreen;
char levelNames[128][40];
extern int totalAir, totalGround, greenKills, groundKills, shield, viewHeight, viewWidth, viewBottom, viewTop, viewRight,
    viewLeft, penColor, frameBuffer, songAt, songRow, soundBufferHalf, soundBuffer;
void updateHighScoreList(), enterHighScore(), showScores();
void drawText();
void loadLevel();
void loadMod();
void showOrderInfo();
int playLevel();
int getTime();
void drawBigText();
int bigTextWidth();
void drawLine();
void drawBrightText();
void loadQuickColorMap();
void setGameMode();
void setMenuMode();
void startMusic();
void stopMusic();
void waitSecondsOrKey();
void writeSave();
void drawBox();
void resetWeapons();
int loginScreen();
void restoreGameState();
int remove();
int textWidth();
void waitNoKey();
void playMission();
void tintPicture();
extern int viewDistance, viewPitch, viewBank, viewHeading, levelKind, deadTime, ceilingFlag, attractMode, quitFlag,
    gameTime, gameRunning, levelRunning, showSoundFlag, showFrameRate, skyHeight, demoPlaying, playerNumber, tunnelVisits,
    hasSky;
#include "level.h"
extern char **_argv;
extern LEVEL currentLevel;
void askClear(void);
int playLevel(char *name);
int askRetryMission();
void restoreSave(int quick), saveGame(int quick);
void clearObjects(), setCamera(), loadTexturesExplosion(), lookAround(), processPowerUp(), readCheatKeys();
void screenShot(), showGameOverPicture(), showInstructions(), showLoadingLevel(), processNav(), showStatus();
void processPlayerShip(), resetControls(), drawShip(), drawShipShadow(), drawSky(), drawFrame(), checkWeaponKeys(), updateWeaponStuff();
void stopAfterburner(), showFrame(), moveEnemies(), displayMap(), readMouse(), displayMouse(), readJoystickButtons(),
    drawTunnel();
void drawGround(), createJumpPointModel(), processEarthQuake(), animateTextures(), startDemo(), finishDemo(), processDemo(), checkTunnelStuff();
void levelBriefing(), finishMission(), sinkToPlayer(), levelDebriefing(), playLevelMovie(), playEndFilm(), typeMissionStory(),
    typeEndStory();
void processPacket(), addPlayers(), placeNetPlayer();
extern char missionFile[];
extern unsigned char colorMap[256];

/* What a saved game starts with */
typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;
void saveGameState();
typedef struct { char name[20], call[20]; int air, ground, green, score; } SCORE;
SAVE lastSave;
int levelPlanets[128];
char wordsOfWisdom[36];
extern char missionTitle[40];
unsigned char *loadMenuPicture(void);

extern unsigned char currentPalette[256][3], colorTable[];
extern char debugText[];

extern char keys[128];

int gameSpeed = 0x10000, saveSlot = -1, clearAsked = 0, unusedGame = 0, messageTime = 0;
char *difficultyNames[4] = { "Easy", "Normal", "Hard", "Terminal" };
int tintColors[] = { 144, 127, 31 };
int tintNumber = -1, tintTime = 0;
void drawScope(), emptySoundWave(), showFloat(), debugInfo();
char messageText[80];
SCORE highScores[5];
int levelCount, unreadShield;
FILE *saveFile;
void displayMessage(), drawMessage(), drawTimedMessage(), initViewMode(), loadMission(), newGame(), playSavedGame(),
    restoreGame(), editDescription(), resumeGame(), addColorFlash(), processScreenFlash(), loadHighScoreList(), saveHighScoreList(), editLineTimed();
int selectSaveGameSlot(), selectMission(), selectDifficulty();

/* Draws the sound that is playing, between three lines */
void drawScope(void)
{
    int sample, n, i, y, last, sampleAt;
    unsigned char *samples;
    int step;

    if (soundPhase == 2)
        sampleAt = soundBufferHalf;
    else
        sampleAt = 0;
    step = (soundBufferHalf << 8) / viewWidth;
    penColor = 56;
    drawLine(0, screenHeight / 2 - 64, screenWidth - 1, screenHeight / 2 - 64);
    drawLine(0, screenHeight / 2, screenWidth - 1, screenHeight / 2);
    drawLine(0, screenHeight / 2 + 64, screenWidth - 1, screenHeight / 2 + 64);
    sampleAt <<= 8;
    penColor = 63;
    for (i = 0; i < viewWidth; i++) {
        n = sampleAt / 256;
        n &= 0xfffe;
        samples = soundBuffer + n;
        n = samples[0];
        sample = samples[1];
        n -= 128;
        sample -= 128;
        y = (sample + n) / 4 + screenHeight / 2;
        if (i)
            drawLine(viewLeft + i - 1, last, viewLeft + i, y);
        last = y;
        sampleAt += step;
    }
}

char callSign[40];
char pilotName[40];
int levelNumber;

/* Nothing calls it */
void emptySoundWave(void)
{
}

void showFloat(int divisor)
{
    char s[80];

    sprintf(s, " %f", 65536. / divisor);
    drawText(s, viewRight - 80, viewBottom - 16);
}

/* What the map shows for the makers of the game */
void debugInfo(int n)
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
        drawText(debugText, viewLeft, viewTop + 16);
    }
}

void displayMessage(char *s, int time)
{
    if (strlen(s) != strlen(messageText) && messageTime)
        askClear();
    messageTime = time;
    strcpy(messageText, s);
}

/* A message on the screen, big if there is room */
void drawMessage(char *s)
{
    /* wording found by trying; the original's is not known */
    int x, y, left, top, right, height, n;

    y = viewTop + viewHeight / 4;
    x = (screenWidth - bigTextWidth(s)) / 2;
    if (x < viewLeft || playerCount > 1) {
        height = 24;
        y = viewBottom;
        x = (screenWidth - textWidth(s)) / 2;
        n = x;
        x = n;
        top = y - 26;
        left = x - 3;
        right = x + textWidth(s) + 1;
        y -= height;
        drawBox(left, top, right, y + 9, 8, 16);
        drawBrightText(s, x, y);
    } else
        drawBigText(s, x, y, 3);
}

char missionFiles[16][16];
int newHighScore, highScoreRank;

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

void initViewMode(void)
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

/* Plays a level; 1 if the next is to follow */
int playLevel(char *name)
{
    int last;
    char text[80];
    int now, before;
    char s[80];
    int paused = 0, ended, frame = 0, color;

    if (resumeFlag)
        setGameMode();
    else {
        currentGoal = 0;
        showLoadingLevel();
        initViewMode();
        stopMusic();
        messageTime = 0;
        resetWeapons(0);
        currentGoal = 0;
        loadLevel(name);
        groundKills = 0;
        airKills = 0;
        greenKills = 0;
        tunnelVisits = 0;
        if (saveFile) {
            restoreGameState(saveFile);
            fclose(saveFile);
            saveFile = 0;
            setGameMode();
            startMusic();
        } else {
            startMusic();
            if (!netGame && !attractMode && strcmp(lastBriefing, currentLevel.briefingFile)) {
                typeMissionStory();
                levelBriefing();
                playLevelMovie();
            }
            setGameMode();
            startDemo();
            loadTexturesExplosion();
            if (!netGame)
                sinkToPlayer();
            clearFrame();
        }
    }
    if (netGame) {
        placeNetPlayer();
        initViewMode();
        if (resumeFlag) {
            startMusic();
            resetControls();
        }
    }
    resumeFlag = 0;
    gameRunning = 0;
    last = getTime();
    viewDistance = 0x20000;
    viewPitch = 0;
    viewBank = 0;
    viewHeading = 0;
    strcpy(lastBriefing, currentLevel.briefingFile);
    if (!strcmp(_argv[1], "-hyper"))
        gameSpeed = 0x20000;
    if (!strcmp(_argv[1], "-turbo"))
        gameSpeed = 0x18000;
    tintNumber = -1;
    tintTime = 0x2000;
    for (;;) {
        levelRunning = 1;
        if (clearAsked) {
            clearAsked = 0;
            clearFrame();
        }
        clearObjects();
        processDemo();
        if (attractMode && !demoPlaying)
            break;
        if (attractMode && demoPlaying && keyPressed()) {
            keys[1] = 1;
            break;
        }
        readCheatKeys();
        readJoystickButtons();
        setCamera();
        checkWeaponKeys();
        updateWeaponStuff();
        moveEnemies();
        processEarthQuake();
        processPowerUp();
        if (netGame)
            addPlayers();
        animateTextures();
        if (!netGame)
            createJumpPointModel();
        drawSky();
        if (!netGame)
            drawShipShadow();
        if (levelKind != 1) {
            if (ceilingFlag || !hasSky || eyeY < skyHeight)
                drawGround();
        } else
            drawTunnel();
        if (tintNumber != -1) {
            color = tintColors[tintNumber];
            tintPicture(frameBuffer, color);
            tintTime -= frameTime;
            if (tintTime < 0) {
                tintTime = 0;
                tintNumber = -1;
            }
        }
        drawShip();
        drawFrame();
        if (netGame)
            processPacket();
        if (!netGame)
            processNav();
        displayMap();
        lookAround();
        showStatus();
        if (keys[1]) {
            if (attractMode || !shield)
                break;
            if (playerCount > 1 && !playerNumber)
                sprintf(s, "End the network game? (Y/N)");
            else
                sprintf(s, "Return to Menu (Y/N)");
            drawMessage(s);
            flipFrame();
            waitNoKey();
            if (toupper(getKey() & 255) == 'Y') {
                keys[1] = 1;
                if (shield > 0)
                    gameRunning = 1;
                break;
            }
            waitNoKey();
        }
        if (playerCount == 1) {
            if (keys[0x44]) {
                if (attractMode)
                    break;
                keys[0x44] = 0;
                sprintf(s, "Quit Game (Y/N)");
                drawMessage(s);
                flipFrame();
                waitNoKey();
                if (toupper(getKey() & 255) == 'Y') {
                    quitFlag = 1;
                    keys[1] = 1;
                    stopMusic();
                    break;
                }
                waitNoKey();
            }
            if (keys[0x42] && !developerFlag) {
                if (attractMode)
                    break;
                keys[0x42] = 0;
                sprintf(s, "End Game (Y/N)");
                drawMessage(s);
                flipFrame();
                waitNoKey();
                if (toupper(getKey() & 255) == 'Y') {
                    keys[1] = 1;
                    break;
                }
                waitNoKey();
            }
            if (keys[0x43]) {
                keys[0x43] = 0;
                sprintf(s, "Quick Restore (Y/N)");
                drawMessage(s);
                flipFrame();
                waitNoKey();
                if (toupper(getKey() & 255) == 'Y')
                    restoreSave(1);
                waitNoKey();
            }
            if (keys[0x3f] && !developerFlag) {
                keys[0x3f] = 0;
                musicFlag = 1 - musicFlag;
                soundFlag = musicFlag;
                if (musicFlag)
                    startMusic();
                else {
                    displayMessage("Sound Muted", 65536);
                    stopMusic();
                }
            }
            if (keys[0x40]) {
                keys[0x40] = 0;
                if (levelKind == 1)
                    displayMessage("Cannot save in tunnel!", 0x20000);
                else {
                    sprintf(s, "Quick Save (Y/N)");
                    drawMessage(s);
                    flipFrame();
                    waitNoKey();
                    if (toupper(getKey() & 255) == 'Y')
                        saveGame(1);
                    waitNoKey();
                }
            }
            if (keys[0x3e]) {
                keys[0x3e] = 0;
                screenShot();
                displayMessage("Screen Shot", 65536);
            }
            if (keys[0x3b] && !developerFlag) {
                keys[0x3b] = 0;
                setMenuMode();
                showInstructions();
                setGameMode();
            }
            if (keys[0x3c]) {
                keys[0x3c] = 0;
                if (levelKind != 1)
                    saveGame(0);
                else
                    displayMessage("Cannot save in tunnel!", 0x20000);
            }
            if (keys[0x3d]) {
                keys[0x3d] = 0;
                restoreSave(0);
            }
        }
        drawTimedMessage();
        debugInfo(frame);
        if (showSoundFlag)
            drawScope();
        if (showFrameRate)
            showFloat(frame);
        if (mouseControl) {
            readMouse();
            if (!mouseMotion)
                displayMouse();
        }
        showFrame();
        now = getTime();
        /* wording found by trying; the original's is not known */
        before = last;
        last = before;
        frameTime = (now - last) / 18;
        frame = frameTime;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (gameSpeed != 65536)
            frameTime = fixMul(frameTime, gameSpeed);
        gameTime += frameTime;
        if (paused) {
            frameTime = 0;
            stopMusic();
        }
        processPlayerShip();
        checkTunnelStuff();
        if (keys[0x3b] && developerFlag)
            levelFinished = 1;
        if (keys[0x19] && !netGame) {
            keys[0x19] = 0;
            paused = 1 - paused;
            if (!paused)
                startMusic();
            if (paused && !keys[0x1d]) {
                sprintf(text, "Paused %d-%d", levelPlanets[levelNumber], levelStages[levelNumber]);
                displayMessage(text, 65536);
            } else
                messageTime = 0;
        }
        if (levelFinished) {
            stopAfterburner();
            if (!attractMode) {
                finishMission();
                levelDebriefing();
                playEndFilm();
                typeEndStory();
            }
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
    setMenuMode();
    if (keys[0x3b]) {
        keys[0x3b] = 0;
        stopMusic();
        return 1;
    }
    if (attractMode) {
        stopMusic();
        finishDemo();
        return 0;
    }
    stopMusic();
    finishDemo();
    if (!ended && !netGame) {
        if (shield > 0)
            return 1;
        loadMod("sex.mod");
        startMusic();
        showGameOverPicture();
        if (askRetryMission()) {
            levelNumber--;
            stopMusic();
            return 1;
        }
        stopMusic();
    }
    return 0;
}

/* Reads the list of the levels; a mission without any is one of the full game */
void loadMission(char *name)
{
    int i;
    void *picture;
    FILE *f = fopen(name, "rt");

    if (!f)
        error("Unable to open mission");
    else {
        fscanf(f, "%d\n", &levelCount);
        fgets(missionTitle, 40, f);
        for (i = 0; i < levelCount; i++)
            fscanf(f, "%d,%d,%s\n", &levelPlanets[i], &levelStages[i], levelNames[i]);
        fclose(f);
    }
    if (levelCount == 0) {
        picture = loadMenuPicture();
        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        if (picture)
            free(picture);
        waitNoKey();
        drawText("This level is not included in the shareware", 32, 56);
        drawText("version.  Press any key for information on", 32, 64);
        drawText("how to order the rest of the game.", 32, 72);
        flipFrame();
        getKey();
        showOrderInfo();
    }
}

/* The picture behind the menus */
unsigned char *loadMenuPicture(void)
{
    unsigned char *picture = malloc(64000);
    int i;
    unsigned c;
    FILE *f;

    if (picture) {
        f = openFile("art", "savesc.raw", "rb");
        if (!f)
            error("Missing savesc");
        fread(picture, 320, 200, f);
        fclose(f);
        if (!plainPalette) {
            for (i = 0; i < 64000; i++) {
                c = picture[i];
                c = colorMap[c];
                picture[i] = lightTable[c];
            }
        } else {
            for (i = 0; i < 64000; i++) {
                c = picture[i];
                picture[i] = lightTable[c];
            }
        }
    }
    return picture;
}

char missionTitles[16][80];
int missionCount, missionNumber, saveListX, saveListY, unusedMission;

/* Lets the player choose one of eight saved games: -1 if none */
int selectSaveGameSlot(char *title, int canDelete, int first)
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
        y = (screenHeight - 64) / 2;
        row = y - 8;
        n = textWidth(title);
        drawText(title, (screenWidth - n) / 2, y - 40);
        y -= 24;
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
            f = fopen(s, "rb");
            if (!f) {
                sprintf(slot.pilot, "- Empty -");
                slot.callSign[0] = 0;
                sprintf(slot.mission, "- No mission -");
                sprintf(slot.text, "- No description -");
                slot.stage = 0;
                slot.planet = 0;
                slot.level = 0;
            } else {
                fread(&slot, 1, 112, f);
                fclose(f);
            }
            sprintf(s, "(%d-%d)", slot.planet, slot.stage);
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
        key = toupper(getKey() & 255);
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
            key = toupper(getKey() & 255);
            if (key == 'Y') {
                sprintf(s, "save%d.dat", chosen);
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

/* Lets the player choose an episode: 0 if none */
int selectMission(void)
{
    int ignored, j, y, x, i, chosen, key, count;
    char *picture, s[40];
    FILE *f, *g;

    picture = loadMenuPicture();
    waitNoKey();
    chosen = 0;
    f = fopen("mission.ini", "rt");
    if (!f) {
        count = 3;
        missionCount = 3;
        sprintf(missionFiles[0], "share.vox");
        sprintf(missionFiles[1], "retail1.vox");
        sprintf(missionFiles[2], "retail2.vox");
        sprintf(missionTitles[0], "Episode One: Tactical Strike");
        sprintf(missionTitles[1], "Episode Two: Heavy Fire");
        sprintf(missionTitles[2], "Episode Three: The Mad God");
    }
    if (f) {
        count = 0;
        fscanf(f, "%d\n", &count);
        missionNumber = 0;
        missionCount = count;
        if (count < 1)
            error("Bad mission file");
        if (count > 16)
            error("Too many missions!");
        for (j = 0; j < count; j++)
            fscanf(f, "%s\n", missionFiles[j]);
        fclose(f);
        for (j = 0; j < count; j++) {
            g = fopen(missionFiles[j], "rt");
            if (!g)
                error("Unable to find mission");
            fscanf(g, "%d\n", &ignored);
            fgets(missionTitles[j], 79, g);
            fclose(g);
        }
    }
    for (;;) {
        if (!picture)
            clearFrame();
        else
            memcpy(frameBuffer, picture, 64000);
        y = (200 - (count * 8 + 16)) / 2;
        sprintf(s, "Select Mission");
        x = (320 - textWidth(s)) / 2;
        y -= 16;
        drawText(s, x, y);
        y += 16;
        for (i = 0; i < count; i++) {
            x = (320 - textWidth(missionTitles[i])) / 2;
            if (i == chosen)
                drawBrightText(missionTitles[i], x, y);
            else
                drawText(missionTitles[i], x, y);
            y += 8;
        }
        flipFrame();
        if (keyPressed())
            key = toupper(getKey() & 255);
        else
            key = 0;
        if (keys[72]) {
            keys[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = count - 1;
        }
        if (keys[80]) {
            keys[80] = 0;
            chosen++;
            if (chosen >= count)
                chosen = 0;
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
        if (key == 13)
            break;
    }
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

int selectDifficulty(void)
{
    char s[40];
    int count, y, i, x, key, chosen;
    char *picture;

    picture = loadMenuPicture();
    chosen = 1;
    waitNoKey();
    count = 4;
    for (;;) {
        if (!picture)
            clearFrame();
        else
            memcpy(frameBuffer, picture, 64000);
        y = (200 - (count * 8 + 16)) / 2;
        y -= 16;
        sprintf(s, "Select Difficulty Level");
        x = (320 - textWidth(s)) / 2;
        drawText(s, x, y);
        y += 16;
        for (i = 0; i < count; i++) {
            x = (320 - textWidth(difficultyNames[i])) / 2;
            if (i == chosen)
                drawBrightText(difficultyNames[i], x, y);
            else
                drawText(difficultyNames[i], x, y);
            y += 8;
        }
        flipFrame();
        key = keyPressed();
        if (key)
            key = toupper(getKey() & 255);
        if (keys[72]) {
            keys[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = count - 1;
        }
        if (keys[80]) {
            keys[80] = 0;
            chosen++;
            if (chosen >= count)
                chosen = 0;
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
        if (key == 13)
            break;
    }
    if (chosen == -1)
        return 0;
    if (picture)
        free(picture);
    difficulty = chosen;
    return 1;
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
        showMissionComplete();
    }
    if (!escape) {
        updateHighScoreList();
        if (newHighScore)
            enterHighScore();
        newHighScore = 0;
        showScores();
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
    if (!selectDifficulty())
        return;
    if (!loginScreen())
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
    struct { char player[20], name[40], mission[40]; int level, planet, stage; } head;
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

void restoreGame(void)
{
    char s[80];
    int n;

    netGame = 0;
    stopMusic();
    loadQuickColorMap("vga.act");
    n = selectSaveGameSlot("Select Restore Game", 0, saveSlot);
    if (n != -1) {
        sprintf(s, "save%d.dat", n);
        playSavedGame(s);
        saveSlot = -1;
    }
}

void writeSave(char *name, SAVE save)
{
    FILE *f = fopen(name, "wb");

    strcpy(save.mission, missionFile);
    save.level = levelNumber;
    strcpy(save.pilot, pilotName);
    strcpy(save.callSign, callSign);
    save.planet = levelPlanets[levelNumber];
    save.stage = levelStages[levelNumber];
    fwrite(&save, 1, sizeof save, f);
    saveGameState(f);
    fclose(f);
}

/* Lets the player type a line no wider than width, with prefix before it */
void editDescription(char *s, int width, int x, int y, char *prefix)
{
    int c, textEnd, n;
    char shown[256];

    n = strlen(s);
    waitNoKey();
    for (;;) {
        sprintf(shown, "%s%s_   ", prefix, s);
        drawText(shown, x, y);
        flipFrame();
        c = (unsigned char)getKey();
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
        textEnd = textWidth(s);
        if ((c > 31) & (c < 128) & (textEnd < width - 8)) {
            s[n] = c;
            n++;
            s[n] = 0;
        }
    }
    flipFrame();
    waitNoKey();
}

/* Saves the game, in the same place as before without a question if quick is 1 */
void saveGame(int quick)
{
    char name[80];
    SAVE save;
    int slot;
    FILE *f;

    stopMusic();
    setMenuMode();
    if (quick == 1 && saveSlot != -1)
        slot = saveSlot;
    else {
        quick = 0;
        slot = selectSaveGameSlot("SAVE GAME", 1, saveSlot);
    }
    if (slot != -1) {
        sprintf(name, "save%d.dat", slot);
        f = fopen(name, "rb");
        if (!f)
            save.text[0] = 0;
        else {
            fread(&save, 1, sizeof save, f);
            fclose(f);
        }
        if (!quick) {
            drawText("                                     ", saveListX, saveListY + slot * 8);
            editDescription(save.text, textWidth("- No description -"), saveListX, saveListY + slot * 8, "");
        } else
            save = lastSave;
        writeSave(name, save);
        saveSlot = slot;
        lastSave = save;
    }
    setGameMode();
    startMusic();
}

void restoreSave(int quick)
{
    char name[80];
    SAVE save;
    int slot;
    FILE *f;

    stopMusic();
    setMenuMode();
    if (quick == 1 && saveSlot != -1)
        slot = saveSlot;
    else
        slot = selectSaveGameSlot("RESTORE GAME", 0, saveSlot);
    if (slot != -1) {
        sprintf(name, "save%d.dat", slot);
        f = fopen(name, "rb");
        if (f) {
            fread(&save, 1, sizeof save, f);
            strcpy(missionFile, save.mission);
            levelNumber = save.level;
            strcpy(pilotName, save.pilot);
            strcpy(callSign, save.callSign);
            loadMission(missionFile);
            loadLevel(levelNames[levelNumber]);
            restoreGameState(f);
            fclose(f);
            saveSlot = slot;
            lastSave = save;
        }
    }
    setGameMode();
    startMusic();
}

/* Plays the levels one after the other */
void resumeGame(void)
{
    resumeFlag = 1;
    loadMod(currentLevel.files[8]);
    startMusic();
    playMission();
}

void addColorFlash(int tint)
{
    tintNumber = tint;
    tintTime = 8192;
}

void processScreenFlash(void)
{
    if (tintNumber != -1) {
        int tint = tintColors[tintNumber];

        tintPicture(frameBuffer, tint);
        tintTime -= frameTime;
        if (tintTime < 0) {
            tintTime = 0;
            tintNumber = -1;
        }
    }
}

void loadHighScoreList(void)
{
    int i;
    FILE *f = fopen("score.dat", "rb");

    if (!f) {
        for (i = 0; i < 5; i++) {
            highScores[i].air = 5 - i;
            highScores[i].ground = 5 - i;
            highScores[i].green = 5 - i;
            highScores[i].score = 5 - i;
        }
        sprintf(highScores[0].name, "Mark");
        sprintf(highScores[1].name, "Brett");
        sprintf(highScores[2].name, "Karl");
        sprintf(highScores[3].name, "Drew");
        sprintf(highScores[4].name, "Joe");
        sprintf(highScores[0].call, "Ice Man");
        sprintf(highScores[1].call, "Bandit");
        sprintf(highScores[2].call, "Maniac");
        sprintf(highScores[3].call, "Drewbie");
        sprintf(highScores[4].call, "Wolverine");
        sprintf(wordsOfWisdom, "Order your copy today!");
        return;
    }
    fread(wordsOfWisdom, 1, 30, f);
    fread(highScores, 1, 280, f);
    fclose(f);
}

void saveHighScoreList(void)
{
    FILE *f = fopen("score.dat", "wb");

    if (!f)
        error("Unable to write score.dat");
    fwrite(wordsOfWisdom, 1, 30, f);
    fwrite(highScores, 1, 280, f);
    fclose(f);
}

/* Is this one of the best five? */
void updateHighScoreList(void)
{
    int i, rank, score;

    loadHighScoreList();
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
        saveHighScoreList();
    }
    highScoreRank = rank;
}

/* The five best pilots */
void showScores(void)
{
    char s[80];
    void *picture;
    int i, x, y;

    picture = loadMenuPicture();
    waitNoKey();
    loadHighScoreList();
    if (!picture)
        clearFrame();
    else
        memcpy(frameBuffer, picture, 64000);
    sprintf(s, "Top Aces");
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 32);
    sprintf(s, "Words of Wisdom from %s", highScores[0].call);
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 48);
    sprintf(s, "\"%s\"", wordsOfWisdom);
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 64);
    drawText("Callsign", 32, 80);
    drawText("Air", 112, 80);
    drawText("Ground", 152, 80);
    drawBrightText("Green", 200, 80);
    drawText("Score", 248, 80);
    y = 96;
    for (i = 0; i < 5; i++) {
        sprintf(s, "%s", highScores[i].call);
        if (i == highScoreRank)
            drawBrightText(s, 32, y);
        else
            drawText(s, 32, y);
        sprintf(s, "%d", highScores[i].air);
        if (i == highScoreRank)
            drawBrightText(s, 120, y);
        else
            drawText(s, 120, y);
        sprintf(s, "%d", highScores[i].ground);
        if (i == highScoreRank)
            drawBrightText(s, 168, y);
        else
            drawText(s, 168, y);
        sprintf(s, "%d", highScores[i].green);
        if (i == highScoreRank)
            drawBrightText(s, 216, y);
        else
            drawText(s, 216, y);
        sprintf(s, "%d", highScores[i].score);
        if (i == highScoreRank)
            drawBrightText(s, 264, y);
        else
            drawText(s, 264, y);
        y += 8;
    }
    flipFrame();
    waitNoKey();
    waitSecondsOrKey(0x1e0000);
    if (picture)
        free(picture);
}

/* Lets the player type a line, for 30 seconds */
void editLineTimed(char *s, int max, int x, int y, char *question)
{
    char shown[256];
    int n, c, last, now, time;

    *s = 0;
    waitNoKey();
    last = getTime();
    time = 0;
    n = 0;
    for (;;) {
        sprintf(shown, "%s%s_    ", question, s);
        drawText(shown, x, y);
        flipFrame();
        now = getTime();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        time += frameTime;
        if (time > 30 << 16) {
            *s = 0;
            break;
        }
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
    flipFrame();
    waitNoKey();
}

/* The best player leaves a message */
void enterHighScore(void)
{
    char s[80];
    void *picture;
    int x;

    if (newHighScore) {
        newHighScore = 0;
        picture = loadMenuPicture();
        if (!picture)
            clearFrame();
        else
            memcpy(frameBuffer, picture, 64000);
        sprintf(s, "You have the high score.");
        x = (320 - textWidth(s)) / 2;
        drawText(s, x, 48);
        sprintf(s, "Please type some words of wisdom");
        x = (320 - textWidth(s)) / 2;
        drawText(s, x, 64);
        editLineTimed(wordsOfWisdom, 29, 64, 80, "");
        if (strlen(wordsOfWisdom) == 0)
            sprintf(wordsOfWisdom, "Order the game today!");
        saveHighScoreList();
        if (picture)
            free(picture);
    }
}

void askClear(void)
{
    clearAsked = 1;
}

/* A picture in shades of one colour */
void tintPicture(void *picture, int color)
{
    int r, g, i, b, brightness, n;
    unsigned char tinted[256], *pixels;

    for (i = 0; i < 256; i++) {
        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        brightness = r * r + g * g + b * b;
        if (brightness > 0) {
            brightness = fixSqrt(brightness);
            if (brightness > 255)
                brightness = 255;
        } else
            brightness = 0;
        r = currentPalette[color][0] * brightness / 256;
        g = currentPalette[color][1] * brightness / 256;
        b = currentPalette[color][2] * brightness / 256;
        tinted[i] = lightTable[colorTable[(r / 16 << 10) + (g / 16 << 5) + b / 16]];
    }
    n = screenWidth * screenHeight;
    pixels = picture;
    for (i = 0; i < n; i++)
        pixels[i] = tinted[pixels[i]];
}
