/* wcc386 /4s /oatx /oe=20 /fpi87 /fp3 /zq */
#include "game.h"
/* The division that a Pentium with the divide bug gets wrong */
#define DIVIDE(quotient) \
    do { \
        float a = fdivScale * fdivA, b = fdivB / fdivScale; \
\
        quotient = a / b; \
    } while (0)

extern float fdivA, fdivScale, fdivB;     /* 4195835, 256 and 3145727 as integers */

char *planetNames[9] = { 0, "Terran", "L24-D", "Ares", "New Kroy", "Sebek", "Vestra", "Tiamat", "Fury" };
int screenShotNumber = 0;

void showPicture(char *name)
{
    char s[80];
    int i;
    unsigned c;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open title: %s", name);
        fatalError(s);
    }
    fread(frameBuffer, 320, 200, f);
    fclose(f);
    for (i = 0; i < 64000; i++) {
        c = frameBuffer[i];
        frameBuffer[i] = lightTable[c];
    }
}

void showTitle(char *name, int time)
{
    int end;
    unsigned char *picture;

    stopMusic();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    setPalette();
    showPicture(name);
    picture = malloc(64000);
    if (!picture)
        fatalError("Out of mem!");
    memcpy(picture, frameBuffer, 64000);
    flipFrame();
    end = time + readTimer();
    clearKeyBuffer();
    while (readTimer() < end) {
        memcpy(frameBuffer, picture, 64000);
        flipFrame();
        if (keyWaiting())
            break;
        waitIdle();
    }
    clearKeyBuffer();
    waitNoKey();
    free(picture);
}

void showEpilogue(void)
{
    int end;
    FILE *f = openFile("art", "epil.raw", "rb");

    if (!f)
        fatalError("Unable to open epil.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    loadPalette("vga.act");
    setPalette();
    flipFrame();
    end = readTimer() + 0x21c0000;
    clearKeyBuffer();
    while (readTimer() < end && !keyWaiting())
        ;
    clearKeyBuffer();
}

void showGameOver(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "GAME OVER");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
    end = readTimer() + 0x240000;
    clearKeyBuffer();
    while (readTimer() < end && !keyWaiting())
        if (windowChanged) {
            windowChanged = 0;
            end = readTimer() + 0x240000;
        }
    clearKeyBuffer();
}

void showWinner(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "Winner!");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
    end = readTimer() + 0x240000;
    clearKeyBuffer();
    while (readTimer() < end && !keyWaiting())
        ;
    clearKeyBuffer();
}

/* Is the mission to be flown again? No, after a minute */
int askRetryMission(void)
{
    char s[40];
    int time, last, now, c;

    waitNoKey();
    last = readTimer();
    time = 60 << 16;
    do {
        clearFrame();
        sprintf(s, "Retry Mission (Y/N)");
        drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
        flipFrame();
        now = readTimer();
        frameTime = (now - last) / 18;
        last = now;
        if (keyWaiting()) {
            c = toupper((char)readKey());
            if (c == 'Y')
                return 1;
            if (c == 'N')
                return 0;
            if (c == 27)
                return 0;
        }
        if (windowChanged) {
            time = 60 << 16;
            windowChanged = 0;
            last = readTimer();
            frameTime = 0;
        }
        time -= frameTime;
    } while (time > 0);
    return 0;
}

void showLevelComplete(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "Level Complete");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
    end = readTimer() + 0x240000;
    clearKeyBuffer();
    while (readTimer() < end && !keyWaiting())
        waitIdle();
    clearKeyBuffer();
}

static void drawBigTextInMiddle(char *s, int line)
{
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2 - line + line * 24, 3);
}

/* The end of the whole game */
void showVictory(void)
{
    char s[20];
    int music, end;

    music = musicFlag;
    musicFlag = 0;
    startMusic();
    clearFrame();
    drawBigTextInMiddle("You have saved", -1);
    drawBigTextInMiddle("the Coalition!", 0);
    sprintf(s, "Thanks, %s!", callSign);
    drawBigTextInMiddle(s, 2);
    flipFrame();
    end = readTimer() + 90 * 65536;
    while (readTimer() < end)
        clearKeyBuffer();
    startMusic();
    playFilm("", "ending.avi");
    stopMusic();
    musicFlag = music;
}

void waitSeconds(int seconds)
{
    int now, end = readTimer() / 18 + seconds;

    do {
        flipFrame();
        now = readTimer() / 18;
        waitIdle();
        if (keyWaiting())
            break;
    } while (now < end);
    endBusy();
}

void showLoadingLevel(void)
{
    char s[80];

    clearFrame();
    if (briefing)
        sprintf(s, "Loading level");
    else if (attractMode)
        sprintf(s, "Demo");
    else if (!netGame) {
        if (!strcmp(missionFile, "cyber.vox"))
            sprintf(s, "%s, Mission %d", planetNames[levelPlanets[levelNumber]], levelStages[levelNumber]);
        else
            sprintf(s, "Planet %d, Mission %d", levelPlanets[levelNumber], levelStages[levelNumber]);
    }
    else
        sprintf(s, "GET READY!");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
}

void waitSecondsOrKey(int seconds)
{
    int now, end = readTimer() / 18 + seconds;

    do {
        flipFrame();
        waitIdle();
        now = readTimer() / 18;
        if (keyWaiting())
            break;
    } while (now < end);
}

/* From one volume to another, for the four voices of the music. A key ends it */
void fadeMusic(int from, int to, int time)
{
    int i, last, speed, volume;

    from = from << 16;
    to = to << 16;
    speed = fixDiv(to - from, time);
    last = readTimer();
    volume = from;
    while (volume >= 0 && volume <= 63 * 65536) {
        for (i = 8; i < 12; i++)
            voices[i].volume = voices[i].volumes[1] = voices[i].volumes[0] = volume / 65536;
        waitIdle();
        if (keys[1] || keys[28])
            break;
        i = readTimer();
        frameTime = (i - last) / 18;
        last = i;
        volume += fixMul(frameTime, speed);
    }
}

void showIntro(void)
{
    waitSeconds(0x30000);
    closeSplash();
    if (!commandFile[0] && cinemaFlag)
        playFilm("", "fury.avi");
}

/* Draws a sphere and boxes as fast as it can, and shows how fast that is; Escape ends it */
void benchmark(void)
{
    int y;
    char s[80];
    int now, x, end, z, quotient, flip, at[4], before;
    float speed, blit, slowest, fastest;
    int shortest = 0x7fffffff, longest = 0x80000000, shown = 0;
    NODE node;
    int *sphere, *box;

    loadPalette("vga.act");
    loadLightTable("vga.lte");
    setPalette();
    sphere = loadModel("sphere.bin");
    box = loadModel("rectangl.bin");
    waitNoKey();
    x = 0;
    y = 0;
    z = 0;
    zoom = 65536;
    lightX = 0;
    lightY = -46333;
    lightZ = 46333;
    loadLightTable("vga.lte");
    before = readTimer();
    do {
        clearFrame();
        clearDepthBuffer();
        now = readTimer();
        eyeX = 0;
        eyeY = 0;
        eyeZ = -0x2000;
        cameraPitch = 0;
        cameraBank = 0;
        cameraHeading = 0;
        viewA = lightX;
        viewB = lightY;
        viewC = lightZ;
        setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
        at[1] = 0;
        at[2] = 0;
        at[3] = 0;
        setModelPlace(at);
        faceColor = 0;
        node.model = (int)sphere - (int)&node;
        node.pitch = x;
        node.bank = y;
        node.heading = z;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 1;
        node.model = (int)box - (int)&node;
        node.pitch = y;
        node.bank = z;
        node.heading = x;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 2;
        node.model = (int)box - (int)&node;
        node.pitch = z;
        node.bank = x;
        node.heading = y;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 3;
        node.model = (int)box - (int)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = z;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 3;
        node.model = (int)box - (int)&node;
        node.pitch = x;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        if (localBusVideo) {
            sprintf(s, "Copy : %f MB/s  %f%% blit", speed, blit);
            drawText(s, 0, viewBottom - 8);
        }
        speed = (now - before) * (1 / 18.0 / 65536.0);
        speed = screenWidth * viewBottom * 5 / speed * 0.000001;
        sprintf(s, "Memory Write BW : %f MB/Sec", speed);
        drawText(s, 0, viewBottom - 16);
        sprintf(s, "fps:%f", 65536.0 / frameTime);
        drawText(s, screenWidth - 80, viewBottom - 8);
        if (frameTime > longest)
            longest = frameTime;
        if (frameTime < shortest)
            shortest = frameTime;
        shown += frameTime;
        if (shown > 0x50000) {
            shortest = 0x7fffffff;
            longest = 0x80000000;
            shown = 0;
        }
        slowest = 65536.0 / longest;
        fastest = 65536.0 / shortest;
        sprintf(s, "Min/Max/Avg : %f,%f,%f", slowest, fastest, (fastest + slowest) * 0.5f);
        drawText(s, 0, 0);
        if (directScreen && fullScreen)
            drawText("Direct", 0, 8);
        else
            drawText("GDI", 0, 8);
        flip = readTimer();
        flipFrame();
        end = readTimer();
        blit = ((float)end - (float)flip) / ((float)end - (float)before) * 100.0;
        frameTime = (end - before) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        before = end;
        speed = (end - flip) * (1 / 18.0 / 65536.0);
        speed = screenWidth * viewBottom / speed * 0.000001;
        x += frameTime / 16;
        y += frameTime / 8;
        DIVIDE(quotient);
        z += frameTime / 4;
        if (quotient == 0x1556f) {
            sprintf(s, "Pentium divide bug");
            drawText(s, 0, 0);
        }
        if (keys[61]) {
            keys[61] = 0;
            endOfLogoFilms();
        }
    } while (!keys[1]);
    waitNoKey();
    freeModel(sphere);
    freeModel(box);
}

/* Nothing calls it */
void emptyBenchmark(void)
{
}

void showLogos(void)
{
    fadePicture("trilogo.raw", "trilogo.act", 0x20000);
}

void playLogoFilms(void)
{
    int music;

    if (playerCount > 1) {
        showLogos();
        return;
    }
    stopMusic();
    music = musicFlag;
    musicFlag = 0;
    startMusic();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    clearFrame();
    if (!playFilm("", "logo.tvi"))
        showLogos();
    waitSeconds(0x8000);
    playFilm("", "depa.tvi");
    stopMusic();
    musicFlag = music;
}

/* The makers' films, or in a game over a network only their pictures */
void endOfLogoFilms(void)
{
}

void screenShot(void)
{
    char number[80], name[80];
    int n;

    screenShotNumber++;
    sprintf(number, "0000%d", screenShotNumber);
    n = strlen(number);
    sprintf(name, "vel%s.pcx", number + n - 4);
    writePcx(name);
}

void showHelpPage(char *name)
{
    unsigned char line[256], *p;
    int i, y;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        char s[80];

        sprintf(s, "Unable to open help: %s", name);
        fatalError(s);
    }
    y = 30;
    for (i = 0; i < 108; i++) {
        p = rows[y] + 34;
        fread(line, 1, 256, f);
        memcpy(p, line, 256);
        y++;
    }
    fclose(f);
}

void showPages(char *name, int pages, int page)
{
    char s[80];
    int key, n;

    waitNoKey();
    n = page;
    do {
        sprintf(s, "%s%d.raw", name, n);
        showPicture("savesc.raw");
        showHelpPage(s);
        flipFrame();
        key = (char)readKey();
        if (keys[0x49] || keys[0x4b]) {
            n--;
            if (n < 1)
                n = 1;
        }
        if (keys[0x51] || keys[0x4d]) {
            n++;
            if (n > pages)
                n = pages;
        }
    } while (key != 27);
    waitNoKey();
}

void showOrderInfo(void)
{
    showPages("order", 7, 1);
}

void showInstructions(void)
{
    showPages("help", 7, 1);
}

/* A picture that appears out of the dark, stays for a while and goes again */
void fadePicture(char *raw, char *act, int time)
{
    loadPalette(act);
    setPalette();
    showPicture(raw);
    flipFrame();
    if (time)
        waitSeconds(time);
    clearFrame();
    loadPalette("vga.act");
    setPalette();
    flipFrame();
}

void showPublisher(void)
{
    fadePicture("publish.raw", "publish.act", 131072);
    loadPalette("vga.act");
    setPalette();
}

void hiJohn(void)
{
    printf("->Hi, John!<-");
}

void lowMemoryNoMusic(void)
{
    freeMod();
    if (musicFlag) {
        musicFlag = 0;
        clearFrame();
        drawText("Low on memory.  Turning off music.", 0, 0);
        drawText("Press any key to continue...", 0, 8);
        flipFrame();
        readKey();
    }
}
