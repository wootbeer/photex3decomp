#include "win.h"
#include <mmsystem.h>
#include "game.h"
char getKey(void);

extern HWND window;
extern struct { BITMAPINFOHEADER head; RGBQUAD colors[256]; } frameInfo;
extern void *frameBits;

/* What the Smacker library shows of a film and of the buffer it is put into */
typedef struct { unsigned version, width, height, frameTime, frames; } SMACK;
typedef struct {
    unsigned reversed, scale, palettes, zoomed, width, height;
    unsigned char more[0x424];
    void *pixels;
} SMACKBUFFER;

SMACK *__cdecl SmackOpen(char *name, unsigned flags, int extra);
void __cdecl SmackClose(SMACK *smack);
void __cdecl SmackToBuffer(SMACK *smack, int left, int top, int pitch, int height, void *pixels, unsigned reversed);
SMACKBUFFER *__cdecl SmackBufferOpen(HWND hwnd, int blit, int width, int height, short zoomWidth, short zoomHeight);
void __cdecl SmackBufferClose(SMACKBUFFER *buffer);

extern SMACK *smack;
extern SMACKBUFFER *smackBuffer;
extern HWND movieParent;
HWND movieWindow;
int movieFullScreen;
/* What is called unused has its place in the program, but nothing uses it */
int moviePlaying = 0, movieOpen = 0, unusedMovie = 0;

int initAVI(void)
{
    return mciSendString("open avivideo", 0, 0, 0) == 0;
}

void killAVI(void)
{
    mciSendString("close avivideo", 0, 0, 0);
}

/* The film into the middle of the window, at double size if there is room */
void moveMovie(HWND hwnd)
{
    char s[128], *answer;
    RECT rect, movie;
    int x, y;

    if (!movieOpen)
        return;
    GetClientRect(hwnd, &rect);
    mciSendString("where mov source", s, sizeof s, 0);
    SetRectEmpty(&movie);
    answer = s;
    while (*answer == ' ')
        answer++;
    while (*answer != ' ')
        answer++;
    while (*answer == ' ')
        answer++;
    while (*answer != ' ')
        answer++;
    while (*answer == ' ')
        answer++;
    for (; *answer >= '0' && *answer <= '9'; answer++)
        movie.right = movie.right * 10 + (*answer - '0');
    while (*answer == ' ')
        answer++;
    for (; *answer >= '0' && *answer <= '9'; answer++)
        movie.bottom = movie.bottom * 10 + (*answer - '0');
    if (rect.right > 400 || rect.bottom > 300) {
        movie.bottom *= 2;
        movie.right *= 2;
    }
    x = rect.right / 2 - movie.right / 2;
    y = rect.bottom / 2 - movie.bottom / 2;
    MoveWindow(movieWindow, x, y, movie.right, movie.bottom, TRUE);
}

void closeMovie(HWND hwnd)
{
    int i;

    if (movieOpen) {
        if (smackBuffer) {
            SmackBufferClose(smackBuffer);
            smackBuffer = 0;
        }
        if (smack) {
            SmackClose(smack);
            smack = 0;
        }
        movieParent = 0;
        moviePlaying = 0;
        movieOpen = 0;
        for (i = 0; i < 3; i++) {
            lockFrame();
            clearFrame();
            unlockFrame();
            flipFrame();
        }
        InvalidateRect(hwnd, 0, TRUE);
        UpdateWindow(hwnd);
    }
}

void openMovie(HWND hwnd, char *path)
{
    RECT rect;

    if (movieOpen)
        closeMovie(hwnd);
    smack = 0;
    smackBuffer = 0;
    movieOpen = 0;
    smack = SmackOpen(path, 0xfe000, -1);
    if (smack) {
        GetClientRect(hwnd, &rect);
        if (fullScreen && (winGFlag || directDrawFlag)) {
            smackBuffer = 0;
            movieOpen = 1;
            movieParent = hwnd;
        } else {
            smackBuffer = SmackBufferOpen(hwnd, 0, smack->width, smack->height, (short)(rect.right - rect.left),
                (short)(rect.bottom - rect.top));
            if (smackBuffer) {
                movieOpen = 1;
                movieParent = hwnd;
            } else {
                SmackClose(smack);
                smack = 0;
            }
        }
    }
    if (!smack)
        MessageBox(hwnd, "Unable to open .SMK video!", 0, MB_ICONEXCLAMATION);
}

/* Plays the film, or stops it for a while */
void playMovie(HWND hwnd, int play)
{
    moviePlaying = !moviePlaying;
    if (!play)
        moviePlaying = 0;
    if (moviePlaying) {
        if (fullScreen && (winGFlag || directDrawFlag))
            SmackToBuffer(smack, 0, 0, frameInfo.head.biWidth, frameInfo.head.biHeight, frameBits, 1);
        else
            SmackToBuffer(smack, 0, 0, smackBuffer->width, smackBuffer->height, smackBuffer->pixels,
                (unsigned char)smackBuffer->reversed);
    }
}

/* Plays a film of the CD to its end, or until a key says to stop. Returns 0 if it is not there */
int playVideo(char *folder, char *name)
{
    char path[80];
    FILE *f;

    if (quitFlag)
        return 1;
    movieFullScreen = fullScreen;
    if (!strlen(folder)) {
        if (!strlen(cdRomPath))
            strcpy(path, name);
        else
            sprintf(path, "%s\\%s", cdRomPath, name);
    } else
        sprintf(path, "%s\\%s", folder, name);
    f = fopen(path, "rb");
    if (!f)
        return 0;
    fclose(f);
    clearFrame();
    flipFrame();
    stopMusic();
    closeSoundDevice();
    openMovie(window, path);
    if (fullScreen && (winGFlag || directDrawFlag))
        playMovie(window, 1);
    else
        playMovie(window, 1);
    do {
        waitIdle();
        if (!moviePlaying)
            break;
        if (keys[1]) {
            keys[1] = 0;
            break;
        }
        if (keys[28]) {
            keys[28] = 0;
            break;
        }
    } while (movieOpen && !quitFlag);
    closeMovie(window);
    setPalette();
    clearFrame();
    flipFrame();
    openSoundDevice();
    return 1;
}

void filmMenu(void)
{
    int music, key;

    waitNoKey();
    music = musicFlag;
    musicFlag = 0;
    startMusic();
    loadQuickColorMap("vga.act");
    do {
        clearFrame();
        drawText("Terminal Video Interface", 0, 0);
        drawText("2. Playback an .AVI file", 0, 21);
        flipFrame();
        key = getKey();
        if (key == '2') {
            clearFrame();
            playVideo("d:\\karl", "fury.avi");
            waitNoKey();
        }
    } while (key != 27);
    waitNoKey();
    stopMusic();
    musicFlag = music;
    startMusic();
}
