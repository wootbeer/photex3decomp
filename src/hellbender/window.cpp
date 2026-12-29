/* What the game's own C files ask of the window: the frame and its colors, the display, films, the loading window.
   Most of it only hands the wish on to the program */
#include "app.h"
#include <afxcmn.h>
#include "direct3d.h"
#include <windowsx.h>
#include <dispdib.h>

/* The picture of a film in the Smacker library, and the buffer that shows it in a window */
typedef struct {
    unsigned version, width, height, frames, unused[22], newPalette;
    unsigned char palette[256][3];
    unsigned type, frame;
} SMACK;
typedef struct {
    unsigned reversed, scale, palettes, zoomed, width, height, unused1[4], colorCount, maxColors, unused2[2];
    unsigned char colors[256][4];
    unsigned paletteType;
    void *pixels;
} SMACKBUFFER;

/* What the loading window holds */
enum { LOADING_WINDOW = 159, LOADING_TEXT = 1015, LOADING_BAR = 1016, NO_POD_TEXT = 40003 };
enum { FILM_WIDTH = 320, FILM_HEIGHT = 240 };
/* The screen itself, as Windows 95 lets a program see it */
#define SCREEN ((unsigned char *)0xa0000)

extern "C" {
extern int brightRed, brightGreen, brightBlue, formShown, resolution, colorBits;
extern CPicturePalette *formColors;
extern unsigned char currentPalette[256][3], paletteMap[256], *rows[];
extern unsigned redStepWide, blueStepWide, greenStepWide, redShiftWide, blueShiftWide, greenShiftWide;
extern DDSURFACEDESC frontDescription;
extern char cdRomPath[];
void feedWaveOut(void);
void loadCockpitPictures(void);
int lockBackBuffer(void);
void unlockBackBuffer(void);
void setScreenPalette(void);
void setScreenColors(void *colors);
void createBitmap(void);

void __cdecl SmackDoFrame(void *smack);
void __cdecl SmackNextFrame(void *smack);
int __cdecl SmackWait(void *smack);
void __cdecl SmackToBuffer(void *smack, int left, int top, int pitch, int height, void *pixels, unsigned reversed);
void __cdecl SmackColorRemap(void *smack, void *colors, unsigned count, unsigned type);
void __cdecl SmackBufferNewPalette(void *buffer, void *palette, unsigned type);
unsigned short __cdecl SmackBufferFocused(void *buffer);
unsigned short __cdecl SmackBufferSetPalette(void *buffer);

/* The state of the window, for the files around it too */
void *smack = 0;
void *smackBuffer = 0;
HWND movieParent = 0;
WNDPROC oldDisplayProc = 0;
HDC filmDC = 0;
int unusedWindow1 = 0, winGFlag = 0, checkedColors = 0, viewStretched = 0, unusedWindow2 = 0, appActive = 1, windowChanged = 0;
int systemPaletteSaved = 0, keysChanged = 0, directDrawFlag = 0, displayDevices = 0, usedDirect3D = 1, wideScreen = 0;
int sizesView = 0, preferredDisplay = 0, autoFullScreen = 1, titleShown = 0, pixelDoubleBlit = 0, lobbyKind = 0;
int formShown = 0, unusedFlag = 0, desktopWidth = 0, displayMode = 0, wasWindow = 0, unusedWindow3 = 16;
HANDLE unusedHandle1 = 0, soundThreadHandle = 0, unusedHandle2 = 0;
HPALETTE palette = 0, framePalette = 0;
HWND displayDib = 0;
HANDLE unusedHandle3 = 0, winG = 0;
HDC frameDC = 0;
HGDIOBJ oldBitmap = 0;
HBITMAP frameBitmap = 0;
struct { WORD version, count; PALETTEENTRY entries[256]; } logicalPalette = { 0x300, 256 };
struct { WORD version, count; PALETTEENTRY entries[256]; } systemPalette = { 0x300, 256 };
CDialog *loadingWindow = 0;
CPicturePalette *formColors = 0;
CWnd *viewWindow = 0;
int oddFilmFrame = 0;

int sizedHeight, sizedWidth, windowWidth, windowHeight, fullScreen, resolution, windowsVersion;
int hadSound, musicWasStarted, hadMusic, answerGiven;
FRAMEINFO frameInfo, filmInfo;
void *frameBits, *filmBits;
unsigned short filmColors[256];
/* Nothing uses these; the room for them is there. Only their sizes are certain */
char unusedText1[1024], unusedText2[1024], unusedText3[256], unusedText4[1024], unusedText5[256];
HCURSOR arrowCursor;
HWND mainWindow, window;
HINSTANCE instance;
char netAddress[256], helpFileName[256], previousDirectory[256], resumeFileName[256], saveFileName[256];
char programDirectory[256], programName[256], windowTitle[32];
/* What the program takes from WinG's library */
FARPROC lpfnWinGCreateDC, lpfnWinGRecommendDIBFormat, lpfnWinGSetDIBColorTable, lpfnWinGCreateBitmap;
int (__stdcall *lpfnWinGStretchBlt)(HDC, int, int, int, int, HDC, int, int, int, int);
int (__stdcall *lpfnWinGBitBlt)(HDC, int, int, int, int, HDC, int, int);
/* These ten lie here, the other new keys in options.cpp */
int newWeaponKey, newFireKey, newLeftKey, newRightKey, newUpKey, newDownKey, newRollLeftKey, newRollRightKey, newThrottleUpKey,
    newThrottleDownKey;

/* Serves Windows, unless the program is closing */
void handleMessages(void);

void flipFrame(void)
{
    theGame->showFrame();
    handleMessages();
}

void handleMessages(void)
{
    if (!theGame->ignoresMessages())
        theGame->PumpMessage();
}

void drawAllCaptions(void)
{
    theGame->drawCaptions();
}

/* Between levels the game stands still as long as another program is in front */
void waitIdle(void)
{
    handleMessages();
    if (!levelRunning)
        while (!appActive && !quitFlag)
            handleMessages();
}

/* 128 leaves a color as it is, 256 makes it white */
int brightened(unsigned char value, int bright)
{
    unsigned level = value;

    if (level < 128)
        level = level * bright >> 7;
    else
        return ((level - 128) * (256 - bright) >> 7) + bright;
    return level;
}

/* The first and last ten colors stay Windows' own. A menu form brings its own colors */
void createWindowsPalette(void)
{
    HDC dc;
    int i;

    dc = GetDC(0);
    GetSystemPaletteEntries(dc, 0, 10, logicalPalette.entries);
    GetSystemPaletteEntries(dc, 246, 10, logicalPalette.entries + 246);
    if (!systemPaletteSaved) {
        GetSystemPaletteEntries(dc, 0, 256, systemPalette.entries);
        systemPaletteSaved = 1;
    }
    ReleaseDC(0, dc);
    for (i = 0; i < 10; i++) {
        frameInfo.colors[i].rgbRed = logicalPalette.entries[i].peRed;
        frameInfo.colors[i].rgbGreen = logicalPalette.entries[i].peGreen;
        frameInfo.colors[i].rgbBlue = logicalPalette.entries[i].peBlue;
        frameInfo.colors[i].rgbReserved = 0;
        logicalPalette.entries[i].peFlags = 0;
        frameInfo.colors[i + 246].rgbRed = logicalPalette.entries[i + 246].peRed;
        frameInfo.colors[i + 246].rgbGreen = logicalPalette.entries[i + 246].peGreen;
        frameInfo.colors[i + 246].rgbBlue = logicalPalette.entries[i + 246].peBlue;
        frameInfo.colors[i + 246].rgbReserved = 0;
        logicalPalette.entries[i + 246].peFlags = 0;
    }
    if (paletteMap[0]) {
        if (formShown == 1 && formColors) {
            formColors->GetPaletteEntries(0, 256, logicalPalette.entries);
            for (i = 0; i < 256; i++) {
                frameInfo.colors[i].rgbRed = logicalPalette.entries[i].peRed;
                frameInfo.colors[i].rgbGreen = logicalPalette.entries[i].peGreen;
                frameInfo.colors[i].rgbBlue = logicalPalette.entries[i].peBlue;
                frameInfo.colors[i].rgbReserved = 0;
            }
        } else {
            int lastEntry = -1, entry, color;

            for (i = 0; i < 256; i++) {
                entry = paletteMap[i];
                if (entry != lastEntry) {
                    lastEntry = entry;
                    color = brightened(currentPalette[i][0], brightRed);
                    logicalPalette.entries[entry].peRed = color;
                    frameInfo.colors[entry].rgbRed = color;
                    color = brightened(currentPalette[i][1], brightGreen);
                    logicalPalette.entries[entry].peGreen = color;
                    frameInfo.colors[entry].rgbGreen = color;
                    color = brightened(currentPalette[i][2], brightBlue);
                    logicalPalette.entries[entry].peBlue = color;
                    frameInfo.colors[entry].rgbBlue = color;
                    frameInfo.colors[entry].rgbReserved = 0;
                }
            }
        }
    }
    for (i = 10; i < 246; i++) {
        frameInfo.colors[i].rgbReserved = 1;
        logicalPalette.entries[i].peFlags = PC_RESERVED;
    }
    if (framePalette) {
        DeleteObject(framePalette);
        framePalette = 0;
    }
    framePalette = CreatePalette((LOGPALETTE *)&logicalPalette);
    if (windowsVersion != 0x300)
        SetDIBColorTable(frameDC, 0, 256, frameInfo.colors);
    else
        ((UINT (WINAPI *)(HDC, UINT, UINT, RGBQUAD *))lpfnWinGSetDIBColorTable)(frameDC, 0, 256, frameInfo.colors);
    if (displayDib)
        DisplayDibWindowSetFmt(displayDib, &frameInfo);
    if (palette) {
        DeleteObject(palette);
        palette = 0;
    }
    palette = CreatePalette((LOGPALETTE *)&logicalPalette);
}

/* ours: nothing reads the flag */
void clearUnusedFlag(void)
{
    unusedFlag = 0;
}

void setUnusedFlag(void)
{
    unusedFlag = 1;
}

/* Keeps the sound going while the game does something else */
int musicThread(void)
{
    while (!quitFlag) {
        feedWaveOut();
        Sleep(50);
    }
    return 0;
}

/* A text of the program's resources, cut off at the length */
void loadText(int id, char *buffer, int length)
{
    CString text;

    if (!text.LoadString(id))
        *buffer = 0;
    else if (text.GetLength() < length)
        strcpy(buffer, text);
    else {
        memcpy(buffer, (const char *)text, length - 1);
        buffer[length] = 0;
    }
}

/* Is there such a file here or on the CD? */
int fileExists(char *folder, char *name)
{
    char path[80];
    FILE *f;
    int found = 0;

    f = openFile(folder, name, "rb");
    if (!f) {
        sprintf(path, "%s\\%s", cdRomPath, name);
        f = openFile("", path, "rb");
        if (f) {
            found = 1;
            fclose(f);
        }
    } else {
        found = 1;
        fclose(f);
    }
    return found;
}

void showFrame(void)
{
    flipFrame();
}

/* The clock instead of the arrow while the game is busy; empty by now */
void endBusy(void)
{
}

void waitCursor(void)
{
}

void getWordsOfWisdom(void)
{
}

/* Less than 0 leaves the display or the resolution as it is */
void setMode(int display, int size)
{
    if (size < 0)
        size = resolution;
    theGame->setResolution(size);
    if (display >= 0)
        setDisplay(display);
}

void setResolution(int size)
{
    theGame->setResolution(size);
}

void setDisplay(int mode)
{
    if (displayMode != mode)
        theGame->setDisplay(mode);
}

/* 0 a window, 1 a full screen for the menus, 2 a full screen for the game */
void toggleFullScreenMode(void)
{
    switch (displayMode) {
    case 0:
        setDisplay(2);
        break;
    case 1:
        setDisplay(0);
        break;
    case 2:
        setDisplay(1);
        break;
    }
}

void AppExit(void)
{
}

void textMode(char *text)
{
    if (fullScreen)
        toggleFullScreenMode();
    setDisplay(0);
    MessageBox(window, text, programName, MB_ICONEXCLAMATION);
}

void showHighScores(void)
{
}

void setVideoMode(void)
{
}

void quitWindow(void)
{
}

/* A new bitmap for the frame, with the present palette */
void createBitmap(void)
{
    char numbers[32], message[256];
    HBITMAP bitmap;
    HDC dc;
    DWORD lastError;
    unsigned memory;

    if (!frameDC) {
        frameInfo.head.biSize = sizeof(BITMAPINFOHEADER);
        frameInfo.head.biPlanes = 1;
        frameInfo.head.biBitCount = 8;
        frameInfo.head.biCompression = BI_RGB;
        frameInfo.head.biSizeImage = 0;
        frameInfo.head.biClrUsed = 0;
        frameInfo.head.biClrImportant = 0;
        frameInfo.head.biWidth = screenWidth;
        frameInfo.head.biHeight = -screenHeight;
        if (windowsVersion != 0x300) {
            dc = GetDC(window);
            frameDC = CreateCompatibleDC(dc);
            ReleaseDC(window, dc);
        } else
            frameDC = ((HDC (WINAPI *)(void))lpfnWinGCreateDC)();
    } else {
        frameInfo.head.biPlanes = 1;
        frameInfo.head.biBitCount = 8;
        frameInfo.head.biWidth = screenWidth;
        frameInfo.head.biHeight = -screenHeight;
        frameInfo.head.biCompression = BI_RGB;
        frameInfo.head.biSizeImage = 0;
        frameInfo.head.biClrUsed = 0;
        frameInfo.head.biClrImportant = 0;
    }
    if (frameBitmap) {
        DeleteObject(SelectObject(frameDC, oldBitmap));
        frameBitmap = 0;
    }
    if (windowsVersion != 0x300)
        bitmap = CreateDIBSection(frameDC, (BITMAPINFO *)&frameInfo, DIB_RGB_COLORS, &frameBits, 0, 0);
    else
        bitmap = ((HBITMAP (WINAPI *)(HDC, void *, void **))lpfnWinGCreateBitmap)(frameDC, &frameInfo, &frameBits);
    if (!bitmap) {
        lastError = GetLastError();
        memory = theGame->freeMemory();
        strcpy(message, "Failed to create bitmap!  Out of memory!  Please review README.DOC for more information regarding this problem.");
        sprintf(numbers, " (error=%d,memfree=%d)", lastError, memory);
        strcat(message, numbers);
        error(message);
    }
    frameBitmap = bitmap;
    frameInfo.head.biSizeImage = -(int)(frameInfo.head.biWidth * frameInfo.head.biHeight);
    oldBitmap = SelectObject(frameDC, bitmap);
    createWindowsPalette();
    frameBuffer = (unsigned char *)frameBits;
    setScreenSize(screenWidth, screenHeight);
}

void setPalette(void)
{
    createBitmap();
    if (directDrawFlag && fullScreen)
        setScreenPalette();
}

/* With DirectDraw the game can draw straight into the picture that is shown next */
int lockFrame(void)
{
    if (!directDrawFlag)
        return 1;
    return lockBackBuffer();
}

void unlockFrame(void)
{
    if (directDrawFlag) {
        unlockBackBuffer();
        frameBuffer = (unsigned char *)frameBits;
        setScreenSize(screenWidth, screenHeight);
    }
}

void deleteBitmap(HGDIOBJ object)
{
    DeleteObject(object);
}

void deleteFrame(void)
{
    if (frameDC) {
        deleteBitmap(SelectObject(frameDC, oldBitmap));
        DeleteDC(frameDC);
        frameDC = 0;
    }
    if (palette)
        deleteBitmap(palette);
    frameBuffer = 0;
}

void renewBitmap(void)
{
    createBitmap();
}

/* To the size and display that the player wants for the game */
void setGameDisplay(void)
{
    int wasRunning;

    theGame->getMainWindow();
    wasRunning = levelRunning;
    levelRunning = 1;
    setResolution(preferredDisplay);
    if (autoFullScreen)
        setDisplay(2);
    loadCockpitPictures();
    levelRunning = wasRunning;
}

void setMenuDisplay(void)
{
    int wasRunning;

    theGame->getMainWindow();
    wasRunning = levelRunning;
    levelRunning = 0;
    setResolution(resolution);
    if (displayMode != 0 && displayMode != 1) {
        setDisplay(1);
        levelRunning = wasRunning;
        return;
    }
    levelRunning = wasRunning;
}

void callV66(int n)
{
    theGame->v66(n);
}

void closeSplash(void)
{
    theGame->endBusy();
}

/* The player wants to use the menu: back into a window, and no film */
void showCursorAgain(void)
{
    if (fullScreen)
        theGame->OnFullScreen();
    if (movieOpen)
        closeMovie(window);
    SetFocus(window);
}

void makeFrame(int width, int height)
{
    loadCockpitPictures();
    setViewZoom();
    redrawCockpit();
}

/* The window with a bar that shows how far the loading is, in the middle of the main window */
void showLoadingWindow(int steps)
{
    CProgressCtrl *bar;
    CRect mainRect, rect;
    int x, y;

    if (loadingWindow || fullScreen)
        return;
    loadingWindow = new CDialog(LOADING_WINDOW);
    if (!loadingWindow->Create(LOADING_WINDOW))
        return;
    theGame->GetMainWnd()->GetWindowRect(&mainRect);
    loadingWindow->GetWindowRect(&rect);
    x = mainRect.left;
    y = mainRect.top;
    mainRect.OffsetRect(-mainRect.left, -mainRect.top);
    rect.OffsetRect(-rect.left, -rect.top);
    x += mainRect.left + (mainRect.right - rect.right) / 2;
    y += mainRect.top + (mainRect.bottom - rect.bottom) / 2;
    loadingWindow->SetWindowPos(0, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    loadingWindow->ShowWindow(SW_SHOWNORMAL);
    bar = (CProgressCtrl *)loadingWindow->GetDlgItem(LOADING_BAR);
    if (bar) {
        bar->SetRange(0, steps);
        bar->SetStep(1);
    }
}

void showLoadingText(char *text)
{
    CProgressCtrl *bar;
    CWnd *field;

    if (loadingWindow) {
        bar = (CProgressCtrl *)loadingWindow->GetDlgItem(LOADING_BAR);
        field = loadingWindow->GetDlgItem(LOADING_TEXT);
        if (field)
            field->SetWindowText(text);
        if (bar)
            bar->StepIt();
    }
}

void closeLoadingWindow(void)
{
    if (loadingWindow) {
        delete loadingWindow;
        loadingWindow = 0;
    }
}

/* The sign of a key that Windows has only a number for (an American keyboard) */
char typedKey(unsigned char key)
{
    switch (key) {
    case 0xba:
        return ';';
    case 0xbb:
        return '=';
    case 0xbc:
        return ',';
    case 0xbd:
        return '-';
    case 0xbe:
        return '.';
    case 0xbf:
        return '?';
    case 0xc0:
        return '`';
    case 0xdb:
        return '[';
    case 0xdc:
        return '\\';
    case 0xdd:
        return ']';
    case 0xde:
        return '\'';
    }
    return key;
}

int askQuit(int kind)
{
    int wasFull = fullScreen, answer;

    if (wasFull)
        toggleFullScreenMode();
    answer = theGame->askQuit(kind);
    if (wasFull)
        setDisplay(2);
    return answer;
}

void callV72(int n)
{
    theGame->v72(n);
}

void callV73(void)
{
    theGame->v73();
}

void callV74(int n)
{
    theGame->v74(n);
}

void callV76(void)
{
    theGame->v76();
}

int isNetGame(void)
{
    return joinedGame != 0;
}

/* The bitmap that the films are put into */
void createFilmBitmap(void)
{
    HBITMAP bitmap;
    HDC dc;

    if (!filmDC) {
        filmInfo.head.biSize = sizeof(BITMAPINFOHEADER);
        filmInfo.head.biPlanes = 1;
        filmInfo.head.biBitCount = 8;
        filmInfo.head.biCompression = BI_RGB;
        filmInfo.head.biSizeImage = 0;
        filmInfo.head.biClrUsed = 0;
        filmInfo.head.biClrImportant = 0;
        filmInfo.head.biWidth = FILM_WIDTH;
        filmInfo.head.biHeight = -FILM_HEIGHT;
        dc = GetDC(window);
        filmDC = CreateCompatibleDC(dc);
        ReleaseDC(window, dc);
    }
    bitmap = CreateDIBSection(filmDC, (BITMAPINFO *)&filmInfo, DIB_RGB_COLORS, &filmBits, 0, 0);
    filmInfo.head.biSizeImage = -(int)(filmInfo.head.biWidth * filmInfo.head.biHeight);
    SelectObject(filmDC, bitmap);
}

/* The next picture of the film, with its colors. Closes the film after the last one */
void showFilmFrame(void)
{
    PALETTEENTRY colors[256];       /* only written */
    SMACK *film;
    SMACKBUFFER *buffer;
    HDC dc;
    int i, red, green, blue;

    if (fullScreen) {
        SmackToBuffer(smack, 0, 0, filmInfo.head.biWidth, filmInfo.head.biHeight, filmBits, 0);
        film = (SMACK *)smack;
        if (film->newPalette) {
            for (i = 0; i < 256; i++) {
                red = brightened(film->palette[i][0] << 2, brightRed);
                filmInfo.colors[i].rgbRed = red;
                colors[i].peRed = red;
                green = brightened(film->palette[i][1] << 2, brightGreen);
                filmInfo.colors[i].rgbGreen = green;
                colors[i].peGreen = green;
                blue = brightened(film->palette[i][2] << 2, brightBlue);
                filmInfo.colors[i].rgbBlue = blue;
                colors[i].peBlue = blue;
                filmInfo.colors[i].rgbReserved = 1;
                colors[i].peFlags = PC_RESERVED;
            }
            SetDIBColorTable(filmDC, 0, 256, filmInfo.colors);
            SetDIBColorTable(frameDC, 0, 256, filmInfo.colors);
            if (displayDib)
                DisplayDibWindowSetFmt(displayDib, &filmInfo);
            if (directDrawFlag && colorBits == 8)
                setScreenColors(((SMACK *)smack)->palette);
        }
        SmackDoFrame(smack);
        theGame->showFrame();
        film = (SMACK *)smack;
        if (film->frames - film->frame == 1) {
            SmackClose(smack);
            smackBuffer = 0;
            smack = 0;
            moviePlaying = 0;
            setPalette();
        } else
            SmackNextFrame(smack);
    } else {
        dc = GetDC(window);
        if (SmackBufferFocused(smackBuffer)) {
            if (((SMACK *)smack)->newPalette) {
                SmackBufferNewPalette(smackBuffer, ((SMACK *)smack)->palette, 0);
                buffer = (SMACKBUFFER *)smackBuffer;
                if (buffer->maxColors < 256)
                    SmackColorRemap(smack, buffer->colors, buffer->colorCount, buffer->paletteType);
            }
            SmackDoFrame(smack);
            theGame->showFrame();
            film = (SMACK *)smack;
            if (film->frames - film->frame == 1) {
                SmackBufferClose(smackBuffer);
                SmackClose(smack);
                smackBuffer = 0;
                smack = 0;
                moviePlaying = 0;
                setPalette();
            } else
                SmackNextFrame(smack);
        }
        ReleaseDC(window, dc);
    }
}

void updateFilm(void)
{
    if (smack && moviePlaying == 1 && !SmackWait(smack))
        showFilmFrame();
}

/* A film of 320x240 on a screen of 320x200: of each sixth row only what is not black, over the row before */
void showFilmLow(void)
{
    int pitch = filmInfo.head.biWidth;
    int y;
    unsigned char *from = (unsigned char *)filmBits;
    unsigned char *to = SCREEN;
    int x;

    oddFilmFrame = 1 - oddFilmFrame;
    for (y = 0; y < 240; y++) {
        if (y % 5 == 0) {
            memcpy(to, from, FILM_WIDTH);
            from += pitch;
            for (x = 0; x < FILM_WIDTH; x++)
                if (from[x])
                    to[x] = from[x];
            from += pitch;
            to += FILM_WIDTH;
            y++;
        } else {
            memcpy(to, from, FILM_WIDTH);
            to += FILM_WIDTH;
            from += pitch;
        }
    }
}

/* The film at double size into DirectDraw's picture */
void showFilmDirect(void)
{
    unsigned char *from;
    int i, y;
    int pitch = filmInfo.head.biWidth;
    unsigned pair, entry, left, right;
    unsigned short color;
    unsigned *to, *below;

    from = (unsigned char *)filmBits;
    lockBackBuffer();
    if (frontDescription.ddpfPixelFormat.dwRGBBitCount == 8) {
        for (y = 0; y < 2 * FILM_HEIGHT; y += 2) {
            to = (unsigned *)rows[y];
            below = (unsigned *)rows[y + 1];
            for (i = 0; i < FILM_WIDTH / 2; i++) {
                entry = *from++;
                left = (entry << 8) + entry;
                entry = *from++;
                right = (entry << 8) + entry;
                pair = right << 16 | left;
                *to++ = pair;
                *below++ = pair;
            }
            from += pitch - FILM_WIDTH;
        }
    } else {
        for (i = 0; i < 256; i++) {
            color = (unsigned)filmInfo.colors[i].rgbBlue / blueStepWide << blueShiftWide;
            color |= (unsigned)filmInfo.colors[i].rgbRed / redStepWide << redShiftWide;
            color |= (unsigned)filmInfo.colors[i].rgbGreen / greenStepWide << greenShiftWide;
            filmColors[i] = color;
        }
        for (y = 0; y < 2 * FILM_HEIGHT; y += 2) {
            to = (unsigned *)rows[y];
            below = (unsigned *)rows[y + 1];
            for (i = 0; i < FILM_WIDTH; i++) {
                entry = *from++;
                color = filmColors[entry];
                pair = color << 16 | color;
                *to++ = pair;
                *below++ = pair;
            }
            from += pitch - FILM_WIDTH;
        }
    }
    unlockBackBuffer();
    flipDirect3D();
}

/* DISPDIB's window. The answer to its own change of colors is whatever stands on the stack: a slip of the original */
LRESULT CALLBACK displayDibProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    LRESULT result;

    switch (message) {
    case WM_PALETTECHANGED:
        if (movieParent == hwnd)
            break;
    case WM_QUERYNEWPALETTE:
        if (smackBuffer)
            result = SmackBufferSetPalette(smackBuffer);
        else
            result = 0;
        break;
    default:
        result = CallWindowProc(oldDisplayProc, hwnd, message, wParam, lParam);
    }
    return result;
}

void noPodFile(void)
{
    char text[256];

    loadText(NO_POD_TEXT, text, sizeof text - 1);
    error(text);
}

/* Gives the length of the text, which is `instead` if the registry has none */
int readRegistryText(char *key, char *name, char *defaultText, char *buffer, int length)
{
    DWORD size = length;
    HKEY openedKey;

    if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, key, 0, KEY_QUERY_VALUE, &openedKey) == ERROR_SUCCESS) {
        if (RegQueryValueEx(openedKey, name, 0, 0, (BYTE *)buffer, &size) != ERROR_SUCCESS) {
            lstrcpyn(buffer, defaultText, length);
            size = lstrlen(defaultText);
        }
        RegCloseKey(openedKey);
        return size;
    }
    lstrcpyn(buffer, defaultText, length);
    return lstrlen(defaultText);
}
}
