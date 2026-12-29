#include "game.h"
#include "double.h"
char *filmSound;
char *filmSoundNext;

/* declared by address */
extern VOICE voices[12];
extern unsigned char lightTable[4096];
extern unsigned char *rows[];
extern int gameTime, fireButton;
void drawText();
void getString();
void showPicture();
int getTime();
int waitIdle();
void drawClearText();
void loadQuickColorMap();
void setMenuMode();
void startMusic();
void stopMusic();
void playSFXRepeat();
int fileSize();
void readJoystickButtons();
void drawFilmPicture();
int filmSoundHalf, filmPictureNumber;
int textWidth();
void waitNoKey();
int playVideo();

unsigned char getKey(void);
#pragma aux getKey parm caller [] value [al] modify [eax ebx ecx edx];
extern unsigned char currentPalette[768], colorTable[], pictureColors[256];

extern char cdRomPath[];

extern unsigned char *frameBuffer;
extern char keys[128];

char *filmPicture = 0;
char *filmBlock = 0;
char *filmSizes = 0;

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
    unsigned char g, k, r, b, *from, *colours;
    int x, count, j, i, run, y;
    unsigned char *to;

    from = filmBlock;
    for (y = 40; y < 160; y += 8)
        for (x = 0; x < 320; x += 8)
            switch (*from) {
            case 0:                             /* as in the last picture */
                from++;
                break;
            case 1:                             /* as it is */
                from++;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        *to = lightTable[*from];
                        to++;
                        from++;
                    }
                }
                break;
            case 2:                             /* 255, a count and a colour for equal ones */
                from++;
                run = 0;
                total = 0;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        if (!run) {
                            count = *from;
                            if (count == 255) {
                                run = from[1];
                                count = from[2];
                                from += 3;
                            } else {
                                run = 1;
                                from++;
                            }
                            total += run;
                        }
                        run--;
                        *to++ = lightTable[count];
                    }
                }
                if (total != 64)
                    error("Bad size");
                break;
            case 4:                             /* eight colours, three bits for each */
                from++;
                colours = from;
                from += 8;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    r = from[0];
                    g = from[1];
                    b = from[2];
                    from += 3;
                    for (j = 7; j != -1; j--) {
                        int red, green;

                        red = r >> j & 1;
                        green = (g >> j & 1) << 1;
                        count = green | red;
                        count |= (b >> j & 1) << 2;
                        k = colours[count];
                        *to++ = lightTable[k];
                    }
                }
                break;
            default:
                error("Bad token!");
            }
    flipFrame();
}

void readFilmSound(int size)
{
    if (soundFlag) {
        if (size > 11026) {
            memcpy(filmSound, filmBlock + 1, 22050);
            playSFXRepeat(filmSound, 22050, 11025);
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
int playVideo(char *directory, char *name)
{
    char s[80];
    int i, count, now, last;
    FILE *f;

    setMenuMode();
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
    last = getTime();
    while (i < count) {
        if (keyPressed())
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
            now = getTime();
            frameTime = (now - last) * 10 / 182;
        }
        last = now;
    }
    fclose(f);
    playSFXRepeat(0, 0, 0);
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
    loadQuickColorMap("vga.act");
    do {
        clearFrame();
        drawText("Terminal Video Interface", 0, 0);
        drawText("2. Playback a .TVI file", 0, 24);
        flipFrame();
        key = getKey();
        if (key == '2') {
            clearFrame();
            getString(s, 40, 0, 0, "Video to play : ");
            playVideo("", s);
            waitNoKey();
        }
    } while (key != 27);
    waitNoKey();
    stopMusic();
    musicFlag = music;
    startMusic();
}
