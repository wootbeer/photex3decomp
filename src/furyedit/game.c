/* Fury3's game.c. Changed in the editor: drawMessage, for the letters of 7 lines */
#include <windows.h>
#include "game.h"

extern int unreadShip, unreadEnd, resumeFlag;
int missionCount, missionNumber, saveListX, saveListY, newHighScore, highScoreRank, unreadShield;

char messageText[80];
extern int gameRunning;
extern HWND window;
FILE *saveFile;
extern SAVE lastSave;
extern char missionTitle[40];
char levelNames[128][40];

extern char debugText[];
char lastBriefing[48];
char missionFiles[16][16], missionTitles[16][80];
void processEarthQuake();
char *missionChoices[16];

int gameSpeed = 0x10000, saveSlot = -1, clearAsked = 0, unusedGame = 0, messageTime = 0;
int tintColors[] = { 144, 127, 31 };
int tintNumber = -1, tintTime = 0;

char callSign[40], wordsOfWisdom[30], pilotName[40];
int levelNumber, levelPlanets[128], levelCount, levelStages[128];
SCORE highScores[5];

/* Draws the sound that is playing, between three lines */
void drawScope(void)
{
    int sample, n, y, last, sampleAt, step;

    if (soundFlag || musicFlag) {
        int i, k;

        sampleAt = 0;
        penColor = 56;
        step = (soundBufferSize << 8) / viewWidth;
        drawLine(0, screenHeight / 2 - 64, screenWidth - 1, screenHeight / 2 - 64);
        drawLine(0, screenHeight / 2, screenWidth - 1, screenHeight / 2);
        drawLine(0, screenHeight / 2 + 64, screenWidth - 1, screenHeight / 2 + 64);
        penColor = 63;
        for (i = 0; i < viewWidth; i++) {
            k = sampleAt / 256 & 0xfffe;
            n = soundBuffer[k];
            sample = soundBuffer[k + 1];
            n -= 128;
            sample -= 128;
            y = (sample + n) / 4 + screenHeight / 2;
            if (i)
                drawLine(viewLeft + i - 1, last, viewLeft + i, y);
            last = y;
            sampleAt += step;
        }
    }
}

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
        sprintf(s, "Sector : %d,%d", ship.at.x / 0x100000, ship.at.z / 0x100000);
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

void displayMessage(char *s, int time)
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
        bottom = y + 8;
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
    updateHighScoreList();
    if (newHighScore)
        getWordsOfWisdom();
    newHighScore = 0;
    showHighScores();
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

int playLevel(char *name)
{
    int last;
    char s[80], text[80];
    int now;
    int paused = 0, ended, frame = 0, c;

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
        levelRunning = 2;
        loadLevel(name);
        levelRunning = 0;
        waitIdle();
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
            if (!netGame && !attractMode && strcmp(lastBriefing, currentLevel.briefingFile)) {
                levelRunning = 2;
                playLevelMovie();
                startMusic();
                typeMissionStory();
                levelBriefing();
                levelRunning = 0;
            } else
                startMusic();
            setGameMode();
            startDemo();
            loadTexturesExplosion();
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
    addColorFlash(-1);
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
        processScreenFlash();
        drawShip();
        drawFrame();
        if (netGame)
            processPacket();
        if (!netGame)
            processNav();
        lookAround();
        displayMap();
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
            c = toupper((char)getKey());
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
                displayMessage("Screen Shot", 65536);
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
        processPlayerShip();
        checkTunnelStuff();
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
                sprintf(text, "Paused--F3 to resume");
                displayMessage(text, 65536);
            } else
                messageTime = 0;
        }
        if (levelFinished) {
            stopAfterburner();
            if (!attractMode) {
                levelRunning = 2;
                finishMission();
                waitNoKey();
                levelDebriefing();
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
    if (ended && shield > 0)
        return 0;
    if (netGame)
        return 0;
    if (shield > 0)
        return 1;
    loadMod("sex.mod");
    startMusic();
    showGameOverPicture();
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
    void *picture;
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

char *loadMenuPicture(void)
{
    char *picture = malloc(64000);

    if (picture) {
        int i;
        FILE *f;

        f = openFile("art", "savesc.raw", "rb");
        if (!f)
            error("Missing savesc");
        fread(picture, 320, 200, f);
        fclose(f);
        if (!plainPalette) {
            for (i = 0; i < 64000; i++)
                picture[i] = lightTable[colorMap[picture[i]]];
        } else {
            for (i = 0; i < 64000; i++)
                picture[i] = lightTable[picture[i]];
        }
    }
    return picture;
}

/* Lets the player choose one of eight saved games: -1 if none */
int selectSaveGameSlot(char *title, int canDelete, int first)
{
    void *picture;
    int chosen, key;

    chosen = 0;
    picture = loadMenuPicture();
    waitNoKey();
    if (first != -1)
        chosen = first;
    do {
        char s[80];
        int hint, i, n, x, y, row;

        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        x = (screenWidth - screenWidth / 2) / 2;
        x += screenWidth / 8;
        y = (screenHeight - 64) / 2 - 8;
        n = textWidth(title);
        drawText(title, (screenWidth - n) / 2, y - 32);
        row = y;
        drawText("Name", x - screenWidth / 4, y - 16);
        drawText("Description", x, y - 16);
        drawText("Stage", screenWidth - screenWidth / 4, y - 16);
        if (canDelete) {
            n = textWidth("Press DEL to erase");
            hint = row + 72;
            drawText("Press DEL to erase", (screenWidth - n) / 2, hint);
        }
        saveListX = x;
        saveListY = row;
        for (i = 0; i < 8; i++) {
            SAVE slot;
            FILE *f;

            sprintf(s, "save%d.dat", i);
            f = openFile("data", s, "rb");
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
        key = toupper((char)getKey());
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
            key = toupper((char)getKey());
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

int selectMission(void)
{
    int chosen;
    FILE *g;
    int j, count, n, i;
    char *picture;
    FILE *f;

    picture = loadMenuPicture();
    waitNoKey();
    f = fopen("mission.ini", "rt");
    if (!f) {
        sprintf(missionFile, "cyber.vox");
        count = 1;
        missionNumber = 0;
        missionCount = 1;
        sprintf(missionFiles[0], "cyber.vox");
        sprintf(missionTitles[0], "The Cyber Fighter");
        return 1;
    }
    if (f) {
        count = 0;
        fscanf(f, "%d\n", &count);
        missionCount = count;
        missionNumber = 0;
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
    chosen = mission(count, missionChoices);
    if (chosen == -1)
        i = 27;
    if (chosen == -1)
        missionFile[0] = 0;
    else {
        strcpy(missionFile, missionFiles[chosen]);
        missionNumber = chosen;
    }
    if (picture)
        free(picture);
    return i != 27;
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
        if (missionCount > missionNumber) {
            strcpy(missionFile, missionFiles[missionNumber]);
            loadMission(missionFile);
            levelNumber = 0;
            goto again;
        }
        showVictory();
        updateHighScoreList();
        if (newHighScore)
            getWordsOfWisdom();
        newHighScore = 0;
        showHighScores();
    }
    if (escape) {
        updateHighScoreList();
        if (newHighScore)
            getWordsOfWisdom();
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
        sprintf(s, "data\\save%d.dat", n);
        playSavedGame(s);
        saveSlot = -1;
    }
}

int writeSave(char *name, SAVE save)
{
    FILE *f = fopen(name, "wb");

    if (!f) {
        if (fullScreen)
            toggleFullScreenMode();
        MessageBox(window, "Unable to save game.  Disk may be write protected!", programName, MB_ICONEXCLAMATION);
        return 0;
    }
    strcpy(save.mission, missionFile);
    save.level = levelNumber;
    strcpy(save.pilot, pilotName);
    strcpy(save.callSign, callSign);
    save.planet = levelPlanets[levelNumber];
    save.stage = levelStages[levelNumber];
    fwrite(&save, 1, sizeof save, f);
    if (!saveGameState(f)) {
        fclose(f);
        remove(name);
        if (fullScreen)
            toggleFullScreenMode();
        MessageBox(window, "Unable to write file.  Disk may be full.", programName, MB_ICONEXCLAMATION);
        return 0;
    }
    fclose(f);
    return 1;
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
        c = (char)getKey();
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

void saveGame(int quick)
{
    SAVE save;
    int saved;

    if (!saveFileName[0]) {
        startMusic();
        return;
    }
    sprintf(save.text, "Windows Version");
    saved = writeSave(saveFileName, save);
    startMusic();
    if (saved) {
        if (frameTime)
            displayMessage("Game is saved", 65536);
        else
            displayMessage("Paused--F3 to resume. Game is saved.", 65536);
    }
    waitNoKey();
}

void restoreSave(int quick)
{
    SAVE save;
    FILE *f;

    f = fopen(openFileName, "rb");
    if (f) {
        fread(&save, 1, sizeof save, f);
        strcpy(missionFile, save.mission);
        levelNumber = save.level;
        strcpy(pilotName, save.pilot);
        strcpy(callSign, save.callSign);
        showLoadingLevel();
        loadMission(missionFile);
        loadLevel(levelNames[levelNumber]);
        restoreGameState(f);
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

void addColorFlash(int tint)
{
    tintNumber = tint;
    tintTime = 8192;
}

void processScreenFlash(void)
{
    if (tintNumber != -1) {
        clearWindow(tintColors[tintNumber] * 0x1010101);
        tintTime -= frameTime;
        if (tintTime < 0) {
            tintTime = 0;
            tintNumber = -1;
        }
    }
}

void loadHighScoreList(void)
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

void saveHighScoreList(void)
{
    FILE *f = openFile("data", "score.dat", "wb");

    if (!f) {
        MessageBox(window, "Unable to write score file.", programName, MB_ICONEXCLAMATION);
        return;
    }
    fwrite(wordsOfWisdom, 1, 30, f);
    fwrite(highScores, 1, 280, f);
    fclose(f);
}

/* Is this one of the best five? */
void updateHighScoreList(void)
{
    int i, rank, score;

    loadHighScoreList();
    newHighScore = 0;
    score = totalAir + totalGround - totalGreen;
    rank = -1;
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

/* Lets the player type a line, for 30 seconds */
void editLineTimed(char *s, int max, int x, int y, char *question)
{
    int n, c, last, now, time;

    time = 0;
    *s = 0;
    waitNoKey();
    last = getTime();
    n = 0;
    for (;;) {
        char shown[256];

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
    flipFrame();
    waitNoKey();
}

void askClear(void)
{
    clearAsked = 1;
}

void tintPicture(void)
{
}
