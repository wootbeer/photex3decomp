#include <windows.h>
#include "game.h"

extern int unreadShip, unreadEnd, resumeFlag, gameRunning, allGoalsDone, cockpitMode, chosenCockpitMode;
extern int escapeAsked, saveAfterGame, netState, newGameStarted, trail[], recordingCourse;
int missionCount, missionNumber, saveListX, saveListY, newHighScore, highScoreRank, unreadShield, endTime, debugTextY;

char messageText[256];
extern HWND window;
FILE *saveFile;
extern char missionTitle[40], resumeFileName[];
char levelNames[128][40];

extern char lastTextureText[];
char lastBriefing[48];
char missionFiles[16][16], missionTitles[16][80];
char *missionChoices[16];

int gameSpeed = 0x10000, saveSlot = -1, framesToClear = 0, gamePaused = 0, unusedGame = 0, messageTime = 0;
int tintColors[] = { 144, 127, 31 };
int tintNumber = -1, tintTime = 0;

char callSign[40], wordsOfWisdom[30], pilotName[40];
int levelNumber, levelPlanets[128], levelCount, levelStages[128];
SCORE highScores[5];

/* Draws the sound that is playing, between three lines */

static char wrappedText[256];

/* Whether two texts have the same first letters, in any case. Nothing calls it */
int startsAlike(char *a, char *b, int length)
{
    int i;

    if (!a)
        return 0;
    if (!b)
        return 0;
    if (strlen(a) < length)
        return 0;
    if (strlen(b) < length)
        return 0;
    for (i = 0; i < length; i++)
        if (toupper(b[i]) != toupper(a[i]))
            return 0;
    return 1;
}

/* The last fight with Nyx among the asteroids. Whoever loses it goes on all the same, and keeps the pieces of the super weapon */
int isNyxDuel(void)
{
    return goals[currentGoal].kind == GOAL_DUEL;
}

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
            n -= 128;
            sample = soundBuffer[k + 1];
            sample -= 128;
            y = (sample + n) / 4 + screenHeight / 2;
            if (i)
                drawLine(viewLeft + i - 1, last, viewLeft + i, y);
            last = y;
            sampleAt += step;
        }
    }
}

void emptySoundWave(int time)
{
}

void showFloat(int divisor)
{
    char s[80];

    sprintf(s, " %f", 65536. / divisor);
    drawText(s, viewRight - 60, viewBottom - 14);
}

/* What the makers of the game wanted to see */
void debugInfo(int time)
{
    char s[80];

    if (developerFlag) {
        showFloat(time);
        sprintf(s, "Zoom : %f", 65536.0 / zoom);
        drawText(s, viewRight - 90, viewTop);
        sprintf(s, "Sector : %d,%d", computeGridX(ship.at.x), computeGridZ(ship.at.z));
        drawText(s, viewLeft, viewTop + 7);
        sprintf(s, "Level : %s, textures : %d", levelNames[levelNumber], nextSmall);
        drawText(s, viewLeft, viewTop);
        sprintf(s, "Stage %d-%d", levelNumber + 1, currentGoal + 1);
        drawText(s, viewLeft, viewBottom - 14);
        sprintf(s, "Music: %d %d", songAt, songRow);
        drawText(s, viewLeft, viewBottom - 21);
        drawText(lastTextureText, viewLeft, viewTop + 14);
        debugTextY = 14;
    }
}

/* A message for a time: on the cockpit's display if there is one */
void displayMessage(char *text, int time)
{
    if (!text) {
        messageTime = 0;
        return;
    }
    if (!chaseView && cockpitMode) {
        showCockpitMessage(text, time);
        return;
    }
    if (strlen(text) != strlen(messageText) && messageTime)
        redrawCockpit();
    messageTime = time;
    strcpy(messageText, text);
}

void drawMessage(char *text)
{
    int x, y, left, top, right, bottom;

    x = (screenWidth - bigTextWidth(text)) / 2;
    y = viewHeight / 8 + viewHeight / 4 + viewTop;
    x = (screenWidth - textWidth(text)) / 2;
    left = x - 3;
    top = y - 2;
    right = x + textWidth(text) + 1;
    bottom = y + 8;
    drawBox(left, top, right, bottom, 4, 8);
    drawBrightText(text, x, y);
}

/* The same for a text of several lines */
void drawWrappedMessage(char *text)
{
    int x, y, width, height, lines, n, i, left, top, right, bottom;

    n = textWidth(text);
    if (n > 240)
        width = 240;
    else
        width = n;
    wrappedText[0] = 0;
    breakText(text, width, wrappedText);
    lines = 1;
    for (i = 0; i < strlen(wrappedText); i++)
        if (wrappedText[i] == '\n')
            lines++;
    height = lines * 7;
    y = viewHeight / 8 + viewHeight / 4 + viewTop;
    x = (screenWidth - width) / 2;
    left = x - 3;
    top = y - 2;
    right = x + width + 1;
    bottom = y + height + 1;
    drawBox(left, top, right, bottom, 0, 8);
    drawTextWrapped(wrappedText, x, y, x + width, y + height);
}

void drawTimedMessage(void)
{
    if (messageTime > 0) {
        drawWrappedMessage(messageText);
        messageTime -= frameTime;
        if (messageTime < 0) {
            messageTime = 0;
            redrawCockpit();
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
    allGoalsDone = 0;
    finishing = 0;
    endTime = 0x30000;
}

/* The picture may have moved in memory */
void relockFrame(void)
{
    unlockFrame();
    lockFrame();
}

/* Draws all of a frame */
void drawFrameOfLevel(void)
{
    if (directDrawFlag)
        lockFrame();
    if (!netGame)
        createJumpPointModel();
    if (!netGame)
        drawShipShadow();
    addShipDrawing();
    sortLights();
    drawGround();
    unlockFrame();
    if (directDrawFlag)
        lockFrame();
    if (developerFlag && longRangeRadar) {
        if (recordingCourse)
            drawCourse(trail);
        drawCourses();
    }
    processScreenFlash();
    drawSnow();
    drawRain();
    trackTarget();
    drawFrame();
    showNaviComp();
    lookAround();
    drawInstruments();
    emptyStatus();
    drawTimedMessage();
    debugInfo(frameTime);
    if (showSoundFlag) {
        drawScope();
        emptySoundWave(0);      /* a guess: any statement more here, and playLevel calls this function, as in the program */
    }
    if (showFrameRate)
        showFloat(frameTime);
    if (mouseControl) {
        readMouse();
        if (!mouseMotion)
            displayMouse();
    }
    unlockFrame();
}

void loadLevelTextures(void)
{
    findGroundColors();
    loadEnemyTextures();
    reloadWeaponPictures();
    loadAnimatedTextures();
    loadCockpitTextures();
    loadPowerUpTextures();
    loadCompassTextures();
    loadShadowTextures();
    emptyLightTextures();
    loadSwitchTextures();
}

int playLevel(char *name)
{
    int music = 0;
    int last;
    int now, ended, c;

    if (quitFlag)
        return 0;
    if (resumeFlag) {
        setGameMode();
        loadLevelTextures();
    } else {
        currentGoal = 0;
        loadDataPicture();
        initViewMode();
        stopMusic();
        messageTime = 0;
        resetWeapons(0);
        clearLightning();
        placeSnow();
        startRain();
        currentGoal = 0;
        levelRunning = 2;
        loadLevel(name);
        levelRunning = 0;
        if (netGame)
            setNetGoals();
        if (quitFlag)
            return 0;
        loadLevelTextures();
        waitIdle();
        if (quitFlag)
            return 0;
        groundKills = 0;
        airKills = 0;
        greenKills = 0;
        tunnelVisits = 0;
        missionLost = 0;
        friendlyKills = 0;
        if (saveFile) {
            restoreGameState(saveFile);
            fclose(saveFile);
            saveFile = 0;
            setGameMode();
        } else {
            if (quitFlag)
                return 0;
            setGameMode();
            if (!netGame && !attractMode && strcmp(lastBriefing, currentLevel.briefingFile)) {
                levelRunning = 1;
                playLevelMovie();
                typeMissionStory();
                beforeLevel();
                levelRunning = 0;
            }
            startDemo();
            stopCountdown();
            loadWeaponPictures();
            clearRecordedCourse();
            clearBursts();
            if (!attractMode) {
                levelRunning = 1;
                playStartScene();
                waitNoKey();
                levelRunning = 0;
            }
            waitNoKey();
            setGameMode();
            if (!netGame && !attractMode) {
                music = 1;
                startMusic();
                levelRunning = 2;
                sinkToPlayer();
                levelRunning = 0;
            }
            clearFrame();
        }
    }
    clearCockpitMessages();
    cockpitMode = chosenCockpitMode;
    redrawCockpit();
    if (netGame) {
        placeNetPlayer();
        initViewMode();
        if (resumeFlag)
            resetControls();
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
    if (!music)
        startMusic();
    setViewZoom();
    escapeAsked = 0;
    if (quitFlag)
        return 0;
    waitIdle();
    if (quitFlag)
        return 0;
    for (;;) {
        BODY before;
        char s[80], text[80];

        levelRunning = 1;
        if (framesToClear > 0) {
            if (directDrawFlag)
                lockFrame();
            framesToClear--;
            clearFrame();
            unlockFrame();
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
        processEarthQuake();
        if (shipFlies == 1)
            checkCrushed(&ship);
        setCamera();
        findHoles();
        lookIntoCaverns();
        clearDynamicLights();
        addDynamicLights();
        checkWeaponKeys();
        runHeadlight();
        updateWeaponStuff();
        moveEnemies();
        processPowerUp();
        moveBursts();
        moveSmokeTrails();
        moveMines();
        moveEnemyMines();
        countDown();
        runLightning();
        if (netGame)
            addPlayers();
        animateTextures();
        drawFrameOfLevel();
        if (netGame)
            processPacket();
        processNav();
        if (keys[1]) {
            if (attractMode || !shield)
                break;
            if (netGame) {
                if (!playerNumber)
                    sprintf(s, "End the network game? (Y/N)");
                else
                    sprintf(s, "Leaving so soon? (Y/N)");
            } else
                sprintf(s, "End without saving? (Y/N)");
            lockFrame();
            drawMessage(s);
            unlockFrame();
            flipFrame();
            waitNoKey();
            c = toupper((char)getKey());
            if (c == 'Y') {
                keys[1] = 1;
                if (shield > 0)
                    gameRunning = 1;
                break;
            }
            waitNoKey();
            escapeAsked = saveAfterGame = 0;
        }
        if (playerCount == 1) {
            if (keys[0x3c] == 99) {
                keys[0x3c] = 0;
                saveGame(0);
            }
            if (keys[0x3d] == 99) {
                keys[0x3d] = 0;
                restoreSave(0);
            }
        }
        if (!direct3DActive)
            showFrame();
        else
            flipFrame3D();
        now = getTime();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (frameTime < 0)
            frameTime = 0;
        if (gameSpeed != 65536)
            frameTime = fixMul(frameTime, gameSpeed);
        if (!netGame) {
            if (keys[0x19] && !gamePaused && !typingMessage)
                frameTime = 0;
            if (gamePaused) {
                frameTime = 0;
                stopMusic();
            }
        }
        gameTime += frameTime;
        before = ship;
        processPlayerShip();
        if (netGame && gamePaused) {
            ship = before;
            stopMusic();
        }
        checkTunnelStuff();
        if (keys[0x3b] && developerFlag)
            levelFinished = 1;
        if (keys[0x1c] && developerFlag)
            levelFinished = 1;
        if (keys[0x19] && !typingMessage) {
            keys[0x19] = 0;
            if (attractMode)
                gamePaused = 1;
            gamePaused = 1 - gamePaused;
            if (!gamePaused)
                startMusic();
            if (gamePaused) {
                sprintf(text, "Paused--F3 to resume.");
                displayMessage(text, 65536);
            } else {
                messageTime = 0;
                displayMessage("Game is resumed", 65536);
            }
        }
        if (missionLost) {
            if (endTime == 0x30000) {
                displayMessage("Your mission failed", 0x30000);
                stopAfterburner();
                stopMissileLockSound();
                waitNoKey();
                endTime -= frameTime;
            } else if (endTime <= 0) {
                if (!attractMode) {
                    levelRunning = 1;
                    playDeathFilm();
                    waitNoKey();
                    levelRunning = 0;
                }
                waitNoKey();
                shield = 0;
                break;
            } else
                endTime -= frameTime;
        }
        if (netGame && netState) {
            if (endTime == 0x30000) {
                switch (netState) {
                case 1:
                    displayMessage("Lost network connection", 0x30000);
                    break;
                case 2:
                    displayMessage("Game ended by host", 0x30000);
                    break;
                }
                stopAfterburner();
                stopMissileLockSound();
                waitNoKey();
                endTime -= frameTime;
            } else if (endTime <= 0) {
                keys[1] = 1;
                break;
            } else
                endTime -= frameTime;
        }
        if (levelFinished) {
            stopAfterburner();
            stopMissileLockSound();
            if (!attractMode) {
                levelRunning = 1;
                finishMission();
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
        if (allGoalsDone) {
            stopAfterburner();
            stopMissileLockSound();
            if (!attractMode) {
                levelRunning = 1;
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
        if (shield <= 0 && !developerFlag && (goals[currentGoal].kind == GOAL_DUEL || deadTime > 0x50000))
            break;
        if (quitFlag) {
            stopMusic();
            levelRunning = 0;
            return 0;
        }
        if (escapeAsked)
            keys[1] = 1;
    }
    stopAfterburner();
    stopMissileLockSound();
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
    if (!levelFinished && shield <= 0 && !missionLost) {
        if (goals[currentGoal].kind == GOAL_DUEL) {
            airKills = 0;
            groundKills = 0;
            greenKills = 0;
            missionLost = 1;
            setGameMode();
            playDeathFilm();
            setMenuMode();
            missionLost = 0;
            return 1;
        }
        setGameMode();
        playDeathFilm();
        setMenuMode();
    }
    if (shield > 0)
        return 1;
    loadMod("sex.mod");
    startMusic();
    showGameOverPicture();
    totalAir += airKills;
    totalGround += groundKills;
    totalGreen += greenKills;
    airKills = 0;
    groundKills = 0;
    greenKills = 0;
    if (askRetryMission()) {
        groundKills = 0;
        airKills = 0;
        greenKills = 0;
        totalGround = 0;
        totalAir = 0;
        totalGreen = 0;
        levelNumber--;
        stopMusic();
        resetWeapons(1);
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
    sprintf(levelNames[0], "morbos.lvl");
    levelPlanets[1] = 1;
    levelStages[1] = 2;
    sprintf(levelNames[1], "morbos2.lvl");
    levelPlanets[2] = 1;
    levelStages[2] = 3;
    sprintf(levelNames[2], "morbos3.lvl");
    levelPlanets[3] = 2;
    levelStages[3] = 1;
    sprintf(levelNames[3], "float.lvl");
    levelPlanets[4] = 2;
    levelStages[4] = 2;
    sprintf(levelNames[4], "float2.lvl");
    levelPlanets[5] = 3;
    levelStages[5] = 3;
    sprintf(levelNames[5], "iowah.lvl");
    levelPlanets[6] = 3;
    levelStages[6] = 1;
    sprintf(levelNames[6], "iowah2.lvl");
    levelPlanets[7] = 3;
    levelStages[7] = 2;
    sprintf(levelNames[7], "iowah3.lvl");
    levelPlanets[8] = 4;
    levelStages[8] = 1;
    sprintf(levelNames[8], "kreash.lvl");
    levelPlanets[9] = 4;
    levelStages[9] = 2;
    sprintf(levelNames[9], "kreash2.lvl");
    levelPlanets[10] = 4;
    levelStages[10] = 3;
    sprintf(levelNames[10], "kreash3.lvl");
    levelPlanets[11] = 5;
    levelStages[11] = 1;
    sprintf(levelNames[11], "jurasic.lvl");
    levelPlanets[12] = 5;
    levelStages[12] = 2;
    sprintf(levelNames[12], "jurasic2.lvl");
    levelPlanets[13] = 5;
    levelStages[13] = 3;
    sprintf(levelNames[13], "jurasic3.lvl");
    levelPlanets[14] = 6;
    levelStages[14] = 1;
    sprintf(levelNames[14], "roid.lvl");
    levelPlanets[15] = 6;
    levelStages[15] = 2;
    sprintf(levelNames[15], "roid2.lvl");
    levelPlanets[16] = 6;
    levelStages[16] = 3;
    sprintf(levelNames[16], "roid3.lvl");
    levelPlanets[17] = 6;
    levelStages[17] = 4;
    sprintf(levelNames[17], "roid4.lvl");
    levelPlanets[18] = 7;
    levelStages[18] = 1;
    sprintf(levelNames[18], "hoth.lvl");
    levelPlanets[19] = 7;
    levelStages[19] = 2;
    sprintf(levelNames[19], "hoth2.lvl");
    levelPlanets[20] = 7;
    levelStages[20] = 3;
    sprintf(levelNames[20], "hoth3.lvl");
    levelPlanets[21] = 8;
    levelStages[21] = 1;
    sprintf(levelNames[21], "ship.lvl");
    levelPlanets[22] = 8;
    levelStages[22] = 2;
    sprintf(levelNames[22], "ship2.lvl");
    levelCount = 23;
}

/* Reads the list of the levels */
void loadMission(char *name)
{
    int i;
    void *p;                            /* left over: Fury3 shows the shareware notice here */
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
            for (i = 0; i < 64000; i++) {
                int color = colorMap[picture[i]];

                picture[i] = lightTable[color];
            }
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
    int chosen = 0, key;
    char *picture;

    picture = loadMenuPicture();
    waitNoKey();
    if (first != -1)
        chosen = first;
    do {
        char s[80];
        int hint, i, width, x, y;

        if (picture)
            memcpy(frameBuffer, picture, 64000);
        else
            clearFrame();
        x = (screenWidth - screenWidth / 2) / 2;
        x += screenWidth / 8;
        y = (screenHeight - 56) / 2 - 7;
        width = textWidth(title);
        drawText(title, (screenWidth - width) / 2, y - 28);
        drawText("Name", x - screenWidth / 4, y - 14);
        drawText("Description", x, y - 14);
        drawText("Stage", screenWidth - screenWidth / 4, y - 14);
        if (canDelete) {
            width = textWidth("Press DEL to erase");
            hint = y + 63;
            drawText("Press DEL to erase", (screenWidth - width) / 2, hint);
        }
        saveListX = x;
        saveListY = y;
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
                drawBrightText(slot.pilot, x - screenWidth / 4, y);
                drawBrightText(slot.text, x, y);
                drawBrightText(s, screenWidth - screenWidth / 4, y);
            } else {
                drawText(slot.pilot, x - screenWidth / 4, y);
                drawText(slot.text, x, y);
                drawText(s, screenWidth - screenWidth / 4, y);
            }
            y += 7;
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
            width = textWidth(s);
            drawText(s, (screenWidth - width) / 2, hint);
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
    FILE *file;
    int j, count, n, i, read;
    FILE *f;
    char *line;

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
            read = fscanf(f, "%s\n", missionFiles[j]);
        fclose(f);
        for (j = 0; j < count; j++) {
            file = fopen(missionFiles[j], "rt");
            if (!file)
                error("Unable to find mission");
            fscanf(file, "%d\n", &n);
            line = fgets(missionTitles[j], 79, file);
            fclose(file);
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
    return i != 27;
}

int askNewPilot(void)
{
    return askDifficulty();
}

void playMission(void)
{
    resetCheats();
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
    keys[1] = 0;
    if (shield > 0 && levelNumber == levelCount && levelCount != 0) {
        missionNumber++;
        if (missionNumber < missionCount) {
            strcpy(missionFile, missionFiles[missionNumber]);
            loadMission(missionFile);
            levelNumber = 0;
            goto again;
        }
        playEndingFilms();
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
    int chosen;

    stopMusic();
    newGameStarted = 1;
    totalAir = 0;
    totalGround = 0;
    totalGreen = 0;
    netGame = 0;
    chosen = selectMission();
    if (!chosen)
        return;
    loadMission(missionFile);
    if (!levelCount)
        return;
    if (!askDifficulty())
        return;
    setGameMode();
    playMicrosoftLogo();
    playLogoFilms();
    playIntroFilm();
    setMenuMode();
    sprintf(pilotName, "John Doe");
    sprintf(callSign, "Ice Man");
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

/* Lets the player type a line no wider than width, with prefix before it */
void editDescription(char *text, int width, int x, int y, char *prefix)
{
    int c, textEnd, length;
    char shown[256];

    length = strlen(text);
    waitNoKey();
    for (;;) {
        sprintf(shown, "%s%s_   ", prefix, text);
        drawText(shown, x, y);
        flipFrame();
        c = (char)getKey();
        if (c == 13)
            break;
        if (c == 27) {
            *text = 0;
            break;
        }
        if ((c == 8) & (length > 0)) {
            length--;
            text[length] = 0;
        }
        textEnd = textWidth(text);
        if ((c > 31) & (c < 128) & (textEnd < width - 6)) {
            text[length] = c;
            length++;
            text[length] = 0;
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
    sprintf(save.text, "hellbender");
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

    f = fopen(resumeFileName, "rb");
    if (f) {
        fread(&save, 1, sizeof save, f);
        strcpy(missionFile, save.mission);
        levelNumber = save.level;
        strcpy(pilotName, save.pilot);
        strcpy(callSign, save.callSign);
        stopMusic();
        loadDataPicture();
        loadMission(missionFile);
        loadLevel(levelNames[levelNumber]);
        loadLevelTextures();
        setGameMode();
        clearCockpitMessages();
        restoreGameState(f);
        fclose(f);
        startMusic();
        waitNoKey();
        setViewZoom();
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
        sprintf(wordsOfWisdom, "Hellbender Rules!");
        return;
    }
    fread(wordsOfWisdom, 1, 30, f);
    fread(highScores, 1, 280, f);
    fclose(f);
}

/* The scores are no longer written */
void saveHighScoreList(void)
{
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
void editLineTimed(char *text, int max, int x, int y, char *question)
{
    int n, c, last, now, time;

    time = 0;
    *text = 0;
    waitNoKey();
    last = getTime();
    n = 0;
    for (;;) {
        char shown[256];

        sprintf(shown, "%s%s_    ", question, text);
        drawText(shown, x, y);
        flipFrame();
        now = getTime();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        time += frameTime;
        if (time > 30 << 16) {
            *text = 0;
            break;
        }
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
    flipFrame();
    waitNoKey();
}

/* The next frames clear the screen first */
void redrawCockpit(void)
{
    framesToClear = 8;
    redrawCockpitPicture();
}

void tintPicture(void *picture, int color)
{
}
