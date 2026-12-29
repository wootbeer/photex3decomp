#include "game.h"
char getKey(void);

int pictureShown = 0;

void showPicture(char *name)
{
    int i;
    char s[80];
    unsigned color;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open title: %s", name);
        error(s);
    }
    fread(frameBuffer, 320, 200, f);
    fclose(f);
    for (i = 0; i < 64000; i++) {
        color = frameBuffer[i];
        frameBuffer[i] = lightTable[color];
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
        error("Out of mem!");
    memcpy(picture, frameBuffer, 64000);
    flipFrame();
    end = time + getTime();
    initKeyBuffer();
    while (getTime() < end) {
        memcpy(frameBuffer, picture, 64000);
        flipFrame();
        if (keyPressed())
            break;
        waitIdle();
    }
    initKeyBuffer();
    waitNoKey();
    free(picture);
}

void showEpilogue(void)
{
    int end;
    FILE *f = openFile("art", "epil.raw", "rb");

    if (!f)
        error("Unable to open epil.raw");
    fread(frameBuffer, screenWidth, screenHeight, f);
    fclose(f);
    loadPalette("vga.act");
    setPalette();
    flipFrame();
    end = getTime() + 0x21c0000;
    initKeyBuffer();
    while (getTime() < end && !keyPressed())
        ;
    initKeyBuffer();
}

void showGameOverPicture(void)
{
    initKeyBuffer();
}

void showWinner(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "Winner!");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
    end = getTime() + 0x240000;
    initKeyBuffer();
    while (getTime() < end && !keyPressed())
        ;
    initKeyBuffer();
}

/* Is the mission to be flown again? No, after a minute */
int askRetryMission(void)
{
    char s[40];
    int time, last, now, c;

    waitNoKey();
    last = getTime();
    time = 60 << 16;
    do {
        clearFrame();
        sprintf(s, "Retry Mission (Y/N)");
        drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
        flipFrame();
        now = getTime();
        frameTime = (now - last) / 18;
        last = now;
        if (keyPressed()) {
            c = toupper(getKey());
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
            last = getTime();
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
    end = getTime() + 0x240000;
    initKeyBuffer();
    while (getTime() < end && !keyPressed())
        waitIdle();
    initKeyBuffer();
}

void playEndingFilms(void)
{
    stopMusic();
    levelRunning = 1;
    setGameMode();
    playVideo("", "ending.smk");
    playVideo("", "credits.smk");
    levelRunning = 0;
    setMenuMode();
    stopMusic();
}

void waitSeconds(int seconds)
{
    int now, end = getTime() / 18 + seconds;

    do {
        flipFrame();
        now = getTime() / 18;
        waitIdle();
        if (keyPressed())
            break;
    } while (now < end);
    endBusy();
}

/* Fury3 shows them; here nothing does */
char *storyPlanets[9] = { "Morbos", "Eyrie", "Iowah", "Kreash", "Chimera", "Asteroid", "Snow City", "Shiva", 0 };

/* The picture that is shown while a level is loaded, for the height of the screen */
void loadDataPicture(void)
{
    char s[80];
    int i, j;
    unsigned char *pixel;
    FILE *f;

    sprintf(s, "DATA%d.RAW", screenHeight);
    f = openFile("art", s, "rb");
    if (!f)
        error("Cannot find data.raw!");
    for (i = 0; screenHeight > i; i++) {
        pixel = rows[i];
        fread(pixel, screenWidth, 1, f);
        for (j = 0; j < screenWidth; j++)
            pixel[j] = lightTable[pixel[j]];
    }
    fclose(f);
}

void waitSecondsOrKey(int seconds)
{
    int now, end = getTime() / 18 + seconds;

    do {
        flipFrame();
        waitIdle();
        now = getTime() / 18;
        if (keyPressed())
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
    last = getTime();
    volume = from;
    while (volume >= 0 && volume <= 63 * 65536) {
        for (i = 8; i < 12; i++)
            voices[i].volume = voices[i].volumes[1] = voices[i].volumes[0] = volume / 65536;
        waitIdle();
        if (keys[1] || keys[28])
            break;
        i = getTime();
        frameTime = (i - last) / 18;
        last = i;
        volume += fixMul(frameTime, speed);
    }
}

void showIntro(void)
{
    closeSplash();
}

/* Empty in the program, and nothing calls them; the names are ours */
void emptyTitle1(void)
{
}

void emptyTitle2(void)
{
}

void emptyTitle3(void)
{
}

/* The makers' films */
void playIntroMovie(void)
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
    playVideo("", "logo.tvi");
    waitSeconds(0x8000);
    playVideo("", "depa.tvi");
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
    unsigned char line[256], *pixel;
    int i, y;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        char s[80];

        sprintf(s, "Unable to open help: %s", name);
        error(s);
    }
    y = 30;
    for (i = 0; i < 108; i++) {
        pixel = rows[y] + 34;
        fread(line, 1, 256, f);
        memcpy(pixel, line, 256);
        y++;
    }
    fclose(f);
}

void showHelp(char *name, int pages, int page)
{
    int key, n;
    int count;
    char s[80];

    count = pages;
    waitNoKey();
    n = page;
    do {
        sprintf(s, "%s%d.raw", name, n);
        showPicture("savesc.raw");
        showHelpPage(s);
        flipFrame();
        key = getKey();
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
    showHelp("order", 7, 1);
}

void showInstructions(void)
{
    showHelp("help", 7, 1);
}

/* A picture that appears out of the dark, stays for a while and goes again */
void fadeInScreen(char *raw, char *act, int time)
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

/* Empty in the program, and nothing calls it; the name is ours */
void emptyTitle4(void)
{
}

void hiJohn(void)
{
    printf("->Hi, John!<-");
}

void lowMemoryNoMusic(void)
{
    killMod();
    if (musicFlag) {
        musicFlag = 0;
        clearFrame();
        drawText("Low on memory.  Turning off music.", 0, 0);
        drawText("Press any key to continue...", 0, 7);
        flipFrame();
        getKey();
    }
}
