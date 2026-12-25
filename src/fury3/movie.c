#include <windows.h>
#include <mmsystem.h>
#include "game.h"

/* declared by address */
extern HWND window;
extern int fullScreen, musicFlag;
extern unsigned char keys[128];
extern char cdRomPath[], programName[];
void toggleFullScreen();
void stopMusic();
void startMusic();
void openWaveOut();
void closeWaveOut();
void waitIdle();
void clearFrame();
void flipFrame();
void loadColorMap();
void drawText();
int readKey();

HWND movieWindow;
int movieFullScreen;
int moviePlaying = 0, movieOpen = 0;

int openVideo(void)
{
    return mciSendString("open avivideo", 0, 0, 0) == 0;
}

void closeVideo(void)
{
    mciSendString("close avivideo", 0, 0, 0);
}

/* The film into the middle of the window, at double size if there is room */
void placeMovie(HWND hwnd)
{
    char s[128], *p;
    RECT rect, movie;
    int x, y;

    if (!movieOpen)
        return;
    GetClientRect(hwnd, &rect);
    mciSendString("where mov source", s, sizeof s, 0);
    SetRectEmpty(&movie);
    p = s;
    while (*p == ' ')
        p++;
    while (*p != ' ')
        p++;
    while (*p == ' ')
        p++;
    while (*p != ' ')
        p++;
    while (*p == ' ')
        p++;
    for (; *p >= '0' && *p <= '9'; p++)
        movie.right = movie.right * 10 + (*p - '0');
    while (*p == ' ')
        p++;
    for (; *p >= '0' && *p <= '9'; p++)
        movie.bottom = movie.bottom * 10 + (*p - '0');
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
    if (movieOpen) {
        mciSendString("close mov", 0, 0, 0);
        moviePlaying = 0;
        movieOpen = 0;
        InvalidateRect(hwnd, 0, TRUE);
        UpdateWindow(hwnd);
    }
}

void openMovie(HWND hwnd, char *path)
{
    char s[260];
    int error;

    if (movieOpen)
        closeMovie(hwnd);
    sprintf(s, "open \"%s\" alias mov style child parent %d", path, hwnd);
    error = mciSendString(s, 0, 0, 0);
    if (!error) {
        movieOpen = 1;
        error = mciSendString("status mov window handle", s, sizeof s, 0);
        if (!error)
            movieWindow = (HWND)atoi(s);
        else {
            mciGetErrorString(error, s, sizeof s);
            MessageBox(hwnd, s, 0, MB_ICONEXCLAMATION);
        }
        if (!movieFullScreen)
            placeMovie(hwnd);
    } else {
        MessageBox(hwnd, "Unable to open .AVI.  Verify that the Fury3 CD is inserted in the drive.  Or try re-installing Fury3.",
            0, MB_ICONEXCLAMATION);
        movieOpen = 0;
    }
}

/* Plays the film, or stops it for a while */
void playMovie(HWND hwnd, int play)
{
    moviePlaying = !moviePlaying;
    if (!play)
        moviePlaying = 0;
    if (moviePlaying) {
        if (movieFullScreen)
            mciSendString("play mov fullscreen notify", 0, 0, hwnd);
        else
            mciSendString("play mov window notify", 0, 0, hwnd);
    } else
        mciSendString("pause mov", 0, 0, 0);
}

/* Plays a film of the CD to its end, or until a key says to stop. Returns 0 if it is not there */
int playFilm(char *folder, char *name)
{
    char path[80];
    FILE *f;
    int full;

    stopMusic();
    movieFullScreen = full = fullScreen;
    if (full)
        toggleFullScreen();
    if (!strlen(folder))
        sprintf(path, "%s\\%s", cdRomPath, name);
    else
        sprintf(path, "%s\\%s", folder, name);
    f = fopen(path, "rb");
    if (!f) {
        if (full)
            toggleFullScreen();
        return 0;
    }
    fclose(f);
    clearFrame();
    flipFrame();
    openMovie(window, path);
    stopMusic();
    closeWaveOut();
    playMovie(window, 1);
    do
        waitIdle();
    while (moviePlaying && !keys[1] && !keys[28] && movieOpen);
    closeMovie(window);
    clearFrame();
    flipFrame();
    openWaveOut();
    if (full)
        toggleFullScreen();
    return 1;
}

void filmMenu(void)
{
    int music, key;

    waitNoKey();
    music = musicFlag;
    musicFlag = 0;
    startMusic();
    loadColorMap("vga.act");
    do {
        clearFrame();
        drawText("Terminal Video Interface", 0, 0);
        drawText("2. Playback an .AVI file", 0, 24);
        flipFrame();
        key = (char)readKey();
        if (key == '2') {
            clearFrame();
            playFilm("d:\\karl", "fury.avi");
            waitNoKey();
        }
    } while (key != 27);
    waitNoKey();
    stopMusic();
    musicFlag = music;
    startMusic();
}
