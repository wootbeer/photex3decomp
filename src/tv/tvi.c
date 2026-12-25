#include "game.h"

/* declared by address */
extern int filmSoundHalf, filmPictureNumber, gameTime, fireButton;
void drawText();
void editLine();
void showPicture();
int readTimer();
int waitIdle();
void drawClearText();
void loadColorMap();
void setMenuScreen();
void startMusic();
void stopMusic();
void loopSound();
int fileSize();
void readJoystickButtons();
void drawFilmPicture();
int textWidth();
void waitNoKey();
int playFilm();

extern char *filmSound, *filmSoundNext, *filmBlock;

unsigned char readKey(void);
#pragma aux readKey parm caller [] value [al] modify [eax ebx ecx edx];
extern unsigned char currentPalette[768], colorTable[], pictureColors[256];
extern char storyFilm[], missionFilm[];

extern char *filmPicture, *filmSizes;

extern char cdRomPath[];

extern unsigned char *frameBuffer;
extern char keys[128];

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
    last = readTimer();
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
        now = readTimer();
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
void playMissionFilms(void)
{
    int music;

    if (cinemaFlag) {
        if (strcmp(storyFilm, "null")) {
            stopMusic();
            music = musicFlag;
            musicFlag = 0;
            startMusic();
            playFilm("", storyFilm);
            stopMusic();
            musicFlag = music;
            startMusic();
        }
        if (strcmp(missionFilm, "null"))
            playFilm("", missionFilm);
    }
}

/* Room for the pictures and the sound of a film */
int allocFilm(void)
{
    filmPicture = malloc(64000);
    if (!filmPicture)
        return 0;
    filmBlock = malloc(39000);
    if (!filmBlock) {
        free(filmPicture);
        filmPicture = 0;
        return 0;
    }
    filmSizes = malloc(16384);
    if (!filmSizes) {
        free(filmPicture);
        free(filmBlock);
        filmPicture = 0;
        filmBlock = 0;
        return 0;
    }
    filmSound = malloc(22050);
    if (!filmSound) {
        free(filmPicture);
        free(filmBlock);
        free(filmSizes);
        filmPicture = 0;
        filmBlock = 0;
        filmSizes = 0;
        return 0;
    }
    filmSoundNext = malloc(11025);
    if (!filmSoundNext) {
        free(filmPicture);
        free(filmBlock);
        free(filmSizes);
        free(filmSound);
        filmPicture = 0;
        filmBlock = 0;
        filmSizes = 0;
        filmSound = 0;
        return 0;
    }
    memset(filmSoundNext, 0, 11025);
    return 1;
}

void freeFilm(void)
{
    if (filmPicture) {
        free(filmPicture);
        filmPicture = 0;
    }
    if (filmBlock) {
        free(filmBlock);
        filmBlock = 0;
    }
    if (filmSizes) {
        free(filmSizes);
        filmSizes = 0;
    }
    if (filmSound) {
        free(filmSound);
        filmSound = 0;
    }
    if (filmSoundNext) {
        free(filmSoundNext);
        filmSoundNext = 0;
    }
}

/* Draws the picture that was read: 40 x 15 squares of 8 x 8, each kept in one of four ways */
void drawFilmPicture(void)
{
    int total;
    unsigned char g, k, r, b, *p, *colours;
    int x, c, j, i, run, y;
    unsigned char *to;

    p = filmBlock;
    for (y = 40; y < 160; y += 8)
        for (x = 0; x < 320; x += 8)
            switch (*p) {
            case 0:                             /* as in the last picture */
                p++;
                break;
            case 1:                             /* as it is */
                p++;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        *to = lightTable[*p];
                        to++;
                        p++;
                    }
                }
                break;
            case 2:                             /* 255, a count and a colour for equal ones */
                p++;
                run = 0;
                total = 0;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        if (!run) {
                            c = *p;
                            if (c == 255) {
                                run = p[1];
                                c = p[2];
                                p += 3;
                            } else {
                                run = 1;
                                p++;
                            }
                            total += run;
                        }
                        run--;
                        *to++ = lightTable[c];
                    }
                }
                if (total != 64)
                    fatalError("Bad size");
                break;
            case 4:                             /* eight colours, three bits for each */
                p++;
                colours = p;
                p += 8;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    r = p[0];
                    g = p[1];
                    b = p[2];
                    p += 3;
                    for (j = 7; j != -1; j--) {
                        c = (r >> j & 1) | (g >> j & 1) << 1;
                        c |= (b >> j & 1) << 2;
                        k = colours[c];
                        *to++ = lightTable[k];
                    }
                }
                break;
            default:
                fatalError("Bad token!");
            }
    flipFrame();
}

void readFilmSound(int size)
{
    if (soundFlag) {
        if (size > 11026) {
            memcpy(filmSound, filmBlock + 1, 22050);
            loopSound(filmSound, 22050, 11025);
            filmSoundHalf = 0;
        } else
            memcpy(filmSoundNext, filmBlock + 1, 11025);
    }
}

/* The sound of a film: half of the buffer is filled while the other is played */
void feedFilmSound(void)
{
    int at = voices[11].at / 256;

    if (!filmSoundHalf) {
        if (at > 11025) {
            memcpy(filmSound, filmSoundNext, 11025);
            filmSoundHalf = 1;
        }
    } else if (at < 11025) {
        memcpy(filmSound + 11025, filmSoundNext, 11025);
        filmSoundHalf = 0;
    }
}

/* Reads the next picture; pieces that start with 3 are sound */
int readFilmPicture(FILE *f, int count)
{
    int size;

    *filmBlock = 13;
    if (filmPictureNumber >= count)
        return 0;
again:
    if (!fread(&size, 1, 4, f))
        return 0;
    *filmBlock = 0;
    if (!fread(filmBlock, 1, size, f))
        return 0;
    if ((*filmBlock & 255) == 3) {
        readFilmSound(size);
        goto again;
    }
    filmPictureNumber++;
    if (filmPictureNumber >= count)
        return 0;
    return size;
}

/* Plays a film; it can also be on the CD */
int playFilm(char *directory, char *name)
{
    char s[80];
    int i, count, now, last;
    FILE *f;

    setMenuScreen();
    clearFrame();
    flipFrame();
    f = openFile(directory, name, "rb");
    i = 0;
    if (!f) {
        sprintf(s, "%s\\%s", cdRomPath, name);
        f = fopen(s, "rb");
        if (!f)
            return 0;
    }
    fread(&count, 1, 4, f);
    allocFilm();
    fread(filmSizes, count, 4, f);
    filmPictureNumber = 0;
    readFilmPicture(f, count);
    waitNoKey();
    last = readTimer();
    while (i < count) {
        if (keyWaiting())
            break;
        readJoystickButtons();
        if (fireButton == 1) {
            fireButton = -1;
            break;
        }
        flipFrame();
        drawFilmPicture();
        if (!readFilmPicture(f, count))
            break;
        feedFilmSound();
        i++;
        frameTime = 0;
        while (frameTime < 0x1111) {
            now = readTimer();
            frameTime = (now - last) * 10 / 182;
        }
        last = now;
    }
    fclose(f);
    loopSound(0, 0, 0);
    freeFilm();
    return 1;
}

/* A menu to play films */
void filmMenu(void)
{
    char s[80];
    int music, key;

    waitNoKey();
    music = musicFlag;
    musicFlag = 0;
    startMusic();
    loadColorMap("vga.act");
    do {
        clearFrame();
        drawText("Terminal Video Interface", 0, 0);
        drawText("2. Playback a .TVI file", 0, 24);
        flipFrame();
        key = readKey();
        if (key == '2') {
            clearFrame();
            editLine(s, 40, 0, 0, "Video to play : ");
            playFilm("", s);
            waitNoKey();
        }
    } while (key != 27);
    waitNoKey();
    stopMusic();
    musicFlag = music;
    startMusic();
}
