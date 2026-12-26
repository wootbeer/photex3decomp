#include "game.h"
char readKey(void);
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
    pictureShown = 1;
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
            c = toupper(readKey());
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

void playEndingFilms(void)
{
    stopMusic();
    levelRunning = 1;
    setGameScreen();
    playFilm("", "ending.smk");
    playFilm("", "credits.smk");
    levelRunning = 0;
    setMenuScreen();
    stopMusic();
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

/* The picture that is shown while a level is loaded, for the height of the screen */
void loadDataPicture(void)
{
    char s[80];
    int i, j;
    unsigned char *p;
    FILE *f;

    sprintf(s, "DATA%d.RAW", screenHeight);
    f = openFile("art", s, "rb");
    if (!f)
        fatalError("Cannot find data.raw!");
    for (i = 0; i < screenHeight; i++) {
        p = rows[i];
        fread(p, screenWidth, 1, f);
        for (j = 0; j < screenWidth; j++)
            p[j] = lightTable[p[j]];
    }
    fclose(f);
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
    closeSplash();
}

/* The makers' films */
void playLogoFilms(void)
{
    int music;

    if (playerCount > 1)
        return;
    stopMusic();
    music = musicFlag;
    musicFlag = 0;
    startMusic();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    clearFrame();
    playFilm("", "logo.tvi");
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
        key = readKey();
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
        drawText("Press any key to continue...", 0, 7);
        flipFrame();
        readKey();
    }
}
