/* wcc386 /4s /oatx /oe=20 /fpi /fp3 /zq */
#include "game.h"
int textLineCount;
/* declared by address */
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int briefing, attractMode, playerCount, netGame, levelNumber;
void drawText();
void loadPalette();
void showPicture();
int readTimer();
int waitIdle();
void drawBigText();
int bigTextWidth();
void drawBrightText();
void drawClearText();
void loadLightTable();
void loadColorMap();
void freeMod();
char textLines[40][60];
void startMusic();
void stopMusic();
void matchPalette();
int playFilm();
int textWidth();
void waitNoKey();
void writePcx();
int showLogos();
void endOfLogoFilms();
void showPublisher();
void emptyTool();
void playLogoFilms();
int fadePicture();

/* what drawSubModel draws; the model's address counts from here */
typedef struct { int command, model, pitch, bank, heading; VEC at; } NODE;
extern int zoom, lightZ, lightY, lightX, viewBottom, faceColor, cameraBank, cameraHeading, cameraPitch, eyeX, eyeY, eyeZ;
extern int localBusVideo;
extern float fdivA, fdivScale, fdivB;     /* 4195835, 256 and 3145727 as integers */
int *loadModel(char *);
void drawSubModel();
int *setModelPlace();
void setCameraMatrix();
void freeModel();
void clearDepthBuffer();

extern unsigned char *frameBuffer;
extern char keys[128];
extern int levelPlanets[], levelStages[];

extern unsigned char currentPalette[768];
extern char cdRomPath[];

char *creditLines[54] = {
    "Terminal Velocity 1.2", "iConceived, Designed, and Programmed by", "Mark Randel", "iMusic and Sound Effects by",
    "Kyle Richards", "iOriginal Artwork and Animations by", "Karl Hagood", "Drew Haworth", "Brad Heitmeyer",
    "Mark Humphrey", "Ray Rodriguez", "Terry Simmons", "iCreative Coordinator", "Joseph Selinske",
    "iBiz/Resident Psychologist", "Brett Combs", "iModem/Network Transport Layer", "Mark Dochtermann", "iAdditional Art",
    "James Storey", "Stephen Hornback", "iManual Design", "Robert M. Atkins", "iCo-produced by", "Tom Hall at 3D Realms",
    "iSpecial Thanks to: ", "George Broussard", "Scott Miller", "Gaither Simmons", "Ron and Geoff", "iBeta Testers",
    "iTest Pilot                           Call Sign", "Todd Aubin^Sly Fox", "Mike Bartelt^Sandman",
    "Wayne Benner^TygerHawk", "Neil Bonner^T-Rex", "Glenn Brensinger^Doc Shadow", "Michael Callahan^Bogie",
    "Daniel Creeron^Cupelix", "Jason Ewasiuk^Arch Mage", "Erik Harris^Leviathan", "Ken Heckbert^Islander",
    "John Howard^Howard", "Terry Herrin^Deathstar", "Greg Hively^DocNsanE", "Doug Howell^Flash", "Lee Jackson^Fnord",
    "Dennis Kurek^Techlord", "Hank Leukart^Covox/Baxter", "Ken Mayer^Hirsch", "Jeff Rausch^Phoenix", "Kelly Rogers^Angel",
    "Joe Siegler^Dopefish", "iTerminal Velocity (c) 1995 Terminal Reality, Inc."
};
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

void showTitlePicture(char *name, int time)
{
    int end;

    stopMusic();
    loadPalette("vga.act");
    loadLightTable("vga.lte");
    setPalette();
    showPicture(name);
    flipFrame();
    end = time + readTimer();
    clearKeyBuffer();
    while (readTimer() < end) {
        flipFrame();
        if (keyWaiting())
            break;
        waitIdle();
    }
    clearKeyBuffer();
    waitNoKey();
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
            c = toupper(readKey() & 255);
            if (c == 'Y')
                return 1;
            if (c == 'N' || c == 27)
                return 0;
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

void showMissionComplete(void)
{
    char s[20];
    int end, music = musicFlag;

    musicFlag = 0;
    startMusic();
    clearFrame();
    sprintf(s, "Mission Complete");
    drawBigText(s, (screenWidth - bigTextWidth(s)) / 2, (screenHeight - 23) / 2, 3);
    flipFrame();
    end = readTimer() + 0x240000;
    while (readTimer() < end)
        clearKeyBuffer();
    startMusic();
    playFilm("", "endg.tvi");
    stopMusic();
    musicFlag = music;
}

/* The credits roll. A line can begin with i for a bright one, or give a name and what it is between quotes */
void showCredits(void)
{
    int passed, time, top, i, x, speed;
    char s[80], nick[40], name[40];
    unsigned char *picture;
    FILE *f;
    char *p;

    passed = 0;
    speed = 0x2000;
    clearFrame();
    waitNoKey();
    picture = malloc(64000);
    if (!picture)
        return;
    f = openFile("art", "vel2.raw", "rb");
    if (!f)
        fatalError("Unable to load credits");
    fread(picture, 320, 200, f);
    fclose(f);
    loadColorMap("vga.map");
    matchPalette(picture);
    clearFrame();
    time = readTimer();
    top = screenHeight;
    for (;;) {
        memcpy(frameBuffer, picture, 64000);
        for (i = 0; i < 54; i++) {
            x = (screenWidth - textWidth(creditLines[i])) / 2;
            strcpy(s, creditLines[i]);
            p = strchr(s, '^');
            if (p) {
                *p = 0;
                strcpy(name, s);
                p++;
                sprintf(nick, "\"%s\"", p);
                drawClearText(name, screenWidth / 4 - screenWidth / 8, top + i * 16);
                drawClearText(nick, screenWidth - screenWidth / 4 - screenWidth / 8, top + i * 16);
            } else if ((int)*creditLines[i] == 'i')
                drawBrightText(creditLines[i] + 1, x, top + i * 16);
            else
                drawClearText(creditLines[i], x, top + i * 16);
        }
        memcpy(frameBuffer, picture, 2560);
        memcpy(frameBuffer + 61440, picture + 61440, 2560);
        passed += frameTime;
        if (passed > speed) {
            passed -= speed;
            top--;
        }
        flipFrame();
        i = readTimer();
        frameTime = (i - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = i;
        if (keyWaiting())
            readKey();
        if (keys[1] || top < -864)
            break;
        if (keys[75]) {
            keys[75] = 0;
            speed -= 2048;
            if (speed < 2048)
                speed = 2048;
        }
        if (keys[77]) {
            keys[77] = 0;
            speed += 2048;
            if (speed > 0x10000)
                speed = 0x10000;
        }
    }
    flipFrame();
    waitNoKey();
    free(picture);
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
}

void showLoadingLevel(void)
{
    char s[80];

    clearFrame();
    if (briefing)
        sprintf(s, "Loading level");
    else if (attractMode)
        sprintf(s, "Demo");
    else if (!netGame)
        sprintf(s, "Stage %d-%d", levelPlanets[levelNumber], levelStages[levelNumber]);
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

/* Rolls the lines of a text file over the picture */
void rollTextFile(char *name)
{
    int passed, y, i;
    FILE *f;
    unsigned char *picture;
    int top, time, now, speed;
    FILE *pictureFile;

    passed = 0;
    speed = 0x2000;
    f = openFile("data", name, "rt");
    if (!f) {
        f = openFile(cdRomPath, name, "rt");
        if (!f)
            return;
    }
    textLineCount = 0;
    while (fgets(textLines[textLineCount], 59, f))
        textLineCount++;
    fclose(f);
    clearFrame();
    waitNoKey();
    picture = malloc(64000);
    if (!picture)
        return;
    pictureFile = openFile("art", "vel2.raw", "rb");
    if (!pictureFile)
        fatalError("Unable to load credits");
    fread(picture, 320, 200, pictureFile);
    fclose(pictureFile);
    for (i = 0; i < 64000; i++)
        picture[i] = lightTable[picture[i]];
    clearFrame();
    time = readTimer();
    top = screenHeight;
    for (;;) {
        memcpy(frameBuffer, picture, 64000);
        for (i = 0; i < textLineCount; i++) {
            y = top + i * 8;
            drawClearText(textLines[i], 8, y);
        }
        memcpy(frameBuffer, picture, 2560);
        memcpy(frameBuffer + 61440, picture + 61440, 2560);
        passed += frameTime;
        if (passed > speed) {
            passed -= speed;
            top--;
        }
        flipFrame();
        now = readTimer();
        frameTime = (now - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = now;
        if (keyWaiting())
            readKey();
        if (keys[1] || keys[28] || -(textLineCount * 8) > top)
            break;
        if (keys[75]) {
            keys[75] = 0;
            speed -= 2048;
            if (speed < 2048)
                speed = 2048;
        }
        if (keys[77]) {
            keys[77] = 0;
            speed += 2048;
            if (speed > 0x10000)
                speed = 0x10000;
        }
    }
    flipFrame();
    waitNoKey();
    free(picture);
}

void showIntro(void)
{
    showPublisher();
    playLogoFilms();
}

/* The division that a Pentium with the divide bug gets wrong */
#define DIVIDE(quotient) \
    do { \
        quotient = fdivA * fdivScale / (fdivB / fdivScale); \
    } while (0)

/* Draws a sphere and boxes as fast as it can, and shows how fast that is; Escape ends it */
void benchmark(void)
{
    int y;
    char s[80];
    int cube, now, x, end, z, quotient, flip, at[4], before;
    float speed, blit;
    int ball;
    NODE node;
    int *sphere, *box;

    loadPalette("vga.act");
    loadLightTable("vga.lte");
    setPalette();
    sphere = (int *)(ball = (int)loadModel("sphere.bin"));
    box = (int *)(cube = (int)loadModel("rectangl.bin"));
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
        node.model = ball - (int)&node;
        node.pitch = x;
        node.bank = y;
        node.heading = z;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 1;
        node.model = cube - (int)&node;
        node.pitch = y;
        node.bank = z;
        node.heading = x;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 2;
        node.model = cube - (int)&node;
        node.pitch = z;
        node.bank = x;
        node.heading = y;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 3;
        node.model = cube - (int)&node;
        node.pitch = 0;
        node.bank = 0;
        node.heading = z;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        faceColor = 3;
        node.model = cube - (int)&node;
        node.pitch = x;
        node.bank = 0;
        node.heading = 0;
        node.at.x = 0;
        node.at.y = 0;
        node.at.z = 0;
        drawSubModel(&node);
        if (localBusVideo) {
            sprintf(s, "Copy BW: %f MB/sec %f blit time", speed, blit);
            drawText(s, 0, viewBottom - 8);
        }
        speed = (now - before) / 18.0 / 65536.0;
        speed = screenWidth * viewBottom * 5 / speed / 1000000.0;
        sprintf(s, "Memory Write BW : %f MB/Sec", speed);
        drawText(s, 0, viewBottom - 16);
        sprintf(s, "%f", 65536.0 / frameTime);
        drawText(s, screenWidth - 80, viewBottom - 8);
        flip = readTimer();
        flipFrame();
        end = readTimer();
        blit = ((float)end - (float)flip) / ((float)end - (float)before) * 100.0;
        frameTime = (end - before) / 18;
        before = end;
        speed = (end - flip) / 18.0 / 65536.0;
        speed = screenWidth * viewBottom / speed / 1000000.0;
        x += frameTime / 16;
        y += frameTime / 8;
        DIVIDE(quotient);
        z += frameTime / 4;
        if (quotient == 0x1556f) {
            sprintf(s, "Pentium divide bug");
            drawText(s, 0, 0);
        }
        if (keys[61])
            keys[61] = 0;
    } while (!keys[1]);
    waitNoKey();
    freeModel(sphere);
    freeModel(box);
}

/* Nothing calls it */
void emptyBenchmark(void)
{
}

int showLogos(void)
{
    return fadePicture("trilogo.raw", "trilogo.act", 0x20000);
}

void playLogoFilms(void)
{
    int music, end, now;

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
    end = readTimer() / 18 + 0x8000;
    do {
        flipFrame();
        now = readTimer() / 18;
        waitIdle();
        if (keyWaiting())
            break;
    } while (now < end);
    playFilm("", "depa.tvi");
    stopMusic();
    musicFlag = music;
    endOfLogoFilms();
}

/* The makers' films, or in a game over a network only their pictures */
void endOfLogoFilms(void)
{
}

void screenShot(void)
{
    char name[80], number[80];

    screenShotNumber++;
    sprintf(number, "0000%d", screenShotNumber);
    sprintf(name, "vel%s.pcx", number + strlen(number) - 4);
    writePcx(name);
}

void showHelpPage(char *name)
{
    unsigned char line[256], *p;
    char s[80];
    int i, y;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open help: %s", name);
        fatalError(s);
    }
    y = 30;
    for (i = 0; i < 108; i++) {
        p = rows[y] + 34;
        y++;
        fread(line, 1, 256, f);
        memcpy(p, line, 256);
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
        key = readKey() & 255;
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
int fadePicture(char *raw, char *act, int time)
{
    unsigned char *palette;
    FILE *f;
    int i, j;

    palette = malloc(768);
    if (!palette)
        fatalError("SPL hose");
    f = openFile("art", raw, "rb");
    if (!f)
        fatalError("fade in raw missing");
    fread(frameBuffer, 320, 200, f);
    fclose(f);
    f = openFile("art", act, "rb");
    if (!f)
        fatalError("Publish.act missing");
    fread(palette, 256, 3, f);
    fclose(f);
    waitNoKey();
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 768; j++)
            currentPalette[j] = palette[j] * i / 15;
        setPalette();
        waitSeconds(4369);
        if (keyWaiting())
            break;
    }
    waitSeconds(time);
    for (i = 15; i >= 0; i--) {
        for (j = 0; j < 768; j++)
            currentPalette[j] = palette[j] * i / 15;
        setPalette();
        waitSeconds(4369);
        if (keyWaiting())
            break;
    }
    free(palette);
    waitNoKey();
}

void showPublisher(void)
{
    fadePicture("publish.raw", "publish.act", 131072);
}

void showModifiedWarning(void)
{
    printf("==============================================================================\n");
    printf("ATTENTION: This version of TV has been modified.  If you would like to get\n");
    printf("a copy of the original game, call 1-800-APOGEE1 or run TVHELP.EXE.\n");
    printf("      You will not receive technical support for this modified version.\n");
    printf("                        Press any key to continue\n");
    printf("==============================================================================\n");
    waitNoKey();
    readKey();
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
