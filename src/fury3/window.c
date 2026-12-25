#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <dispdib.h>
#include "game.h"

/* Two messages of DISPDIB that its header does not have yet */
#define DDM_BEGIN (WM_USER + 3)
#define DDM_END (WM_USER + 4)

/* The screen itself, as Windows 95 lets a program see it */
#define SCREEN ((void *)0xa0000)

/* declared by address */
extern int levelRunning, attractMode, graphicsStarted, frameTime, aspectRatio, soundFlag, musicFlag, movieOpen, moviePlaying,
    waveOutOpened, quitFlag, physicalMemory, virtualMemory;
extern unsigned char *frameBuffer, currentPalette[768], paletteMap[256], keys[128];
void finishScore();
void showMessage();
void drawTimedMessage();
void updateMenu();
long windowCommand();
void openWaveOut();
void closeWaveOut();
void startMusic();
void stopMusic();
void feedWaveOut();
void playMovie();
void closeMovie();
void placeMovie();
void centerDialog();
void setPressedKey();
void setScanCode();
void readProductId();
void checkColorWarning();
void beginBusy();
void gameMain();
void endProgram();
void flipFrame();
void handleMessages();
int setScreenSize();
void openDisplayDib();

int windowsVersion, fullScreen, appActive, hadMusic, savedSoundFlag, savedMusicFlag, clientWidth, clientHeight;
HINSTANCE instance;
HWND window, openDialog;
HACCEL accelerators;
HMENU menu;
HPALETTE palette;
HCURSOR arrowCursor, busyCursor;
HICON icon;
struct { BITMAPINFOHEADER head; RGBQUAD colors[256]; } frameInfo;
void *frameBits;
BOOL (WINAPI *winGBitBlt)(HDC, int, int, int, int, HDC, int, int);
BOOL (WINAPI *winGStretchBlt)(HDC, int, int, int, int, HDC, int, int, int, int);
HBITMAP (WINAPI *winGCreateBitmap)(HDC, void *, void **);
FARPROC winGRecommendDIBFormat;
HDC (WINAPI *winGCreateDC)(void);
UINT (WINAPI *winGSetDIBColorTable)(HDC, UINT, UINT, RGBQUAD *);

int windowHeight, windowWidth;
HANDLE process;

int splashClosed = 0, directScreen = 0, manyColors = 0, stretched = 0, minimized = 0, active = 1, windowChanged = 0;
HWND splash = 0;
HBITMAP splashBitmap = 0;
HINSTANCE winG = 0;
char className[] = "IDR_MAINFRAME", programName[] = "Microsoft Fury3";
HWND displayDib = 0;
struct { WORD version, count; PALETTEENTRY entries[256]; } logicalPalette = { 0x300, 256 };
int systemPaletteSaved = 0;
PALETTEENTRY systemPalette[256] = { 0 };
HDC frameDC = 0;
HBITMAP frameBitmap = 0, oldBitmap = 0;
DWORD soundThreadId = 0;
HANDLE soundThreadHandle = 0;
int backgroundDrawn = 0;

void deleteBitmap(HGDIOBJ object)
{
    DeleteObject(object);
}

/* Keeps the sound going while the game does something else */
int soundThread(void)
{
    while (!quitFlag) {
        feedWaveOut();
        Sleep(50);
    }
    return 0;
}

/* Serves Windows, and waits here as long as the window is minimized or another program is in front */
void handleMessages(void)
{
    MSG msg;

    for (;;) {
        while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                quitFlag = 1;
                break;
            }
            if (openDialog && IsDialogMessage(openDialog, &msg))
                continue;
            if (TranslateAccelerator(window, accelerators, &msg))
                continue;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (quitFlag) {
            if (movieOpen)
                closeMovie(window);
            endProgram();
            ExitProcess(0);
        }
        if (minimized) {
            windowChanged = 1;
            continue;
        }
        if (active)
            break;
        windowChanged = 1;
    }
}

void waitIdle(void)
{
    handleMessages();
}

void setFullScreen(HWND hwnd, int full)
{
    RECT rect, desktop;

    if (windowsVersion == 0x350)
        full = 0;
    if (!full)
        ShowWindow(window, SW_SHOWDEFAULT);
    else
        ShowWindow(window, SW_MAXIMIZE);
    if (full) {
        if (!DisplayDibWindowSetFmt(displayDib, &frameInfo)) {
            if (!SendMessage(displayDib, DDM_BEGIN, 0, 0)) {
                fullScreen = 1;
                flipFrame();
            } else {
                SendMessage(displayDib, DDM_END, 0, 0);
                GetClientRect(hwnd, &rect);
                SetFocus(hwnd);
                MessageBox(0, "Unable to display in Full Screen mode. Fury3 will terminate.", "Error", MB_OK);
            }
        }
    } else {
        SendMessage(displayDib, DDM_END, 0, 0);
        fullScreen = 0;
        GetClientRect(hwnd, &rect);
        rect.right = rect.left + screenWidth;
        rect.bottom = rect.top + screenHeight;
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, TRUE);
        SetFocus(hwnd);
        rect.right -= rect.left;
        rect.bottom -= rect.top;
        rect.top = 0;
        rect.left = 0;
        GetWindowRect(GetDesktopWindow(), &desktop);
        rect.left = (desktop.right - rect.right) / 2;
        rect.top = (desktop.bottom - rect.bottom) / 2;
        MoveWindow(hwnd, rect.left, rect.top, rect.right, rect.bottom, TRUE);
    }
    aspectRatio = 0;
    if (!fullScreen)
        aspectRatio = 1;
    if (!fullScreen && windowsVersion != 0x350)
        ShowWindow(window, SW_MAXIMIZE);
}

int paintWindow(HWND hwnd, HDC dc)
{
    RECT rect;
    int width, height, differs;

    if (quitFlag)
        return 1;
    GetClientRect(hwnd, &rect);
    width = rect.right - rect.left;
    height = rect.bottom - rect.top;
    clientWidth = width;
    clientHeight = height;
    if (screenWidth == width && screenHeight == height)
        differs = 0;
    else
        differs = 1;
    stretched = differs;
    if (fullScreen) {
        if (windowsVersion >= 0x400 && directScreen)
            memcpy(SCREEN, frameBuffer, 64000);
        else if (DisplayDibWindowDraw(displayDib, 0, frameBits, screenWidth * screenHeight))
            setFullScreen(window, 0);
    } else {
        stretched = differs;
        if (windowsVersion != 0x300) {
            if (!differs)
                BitBlt(dc, 0, 0, width, height, frameDC, 0, 0, SRCCOPY);
            else {
                SetStretchBltMode(dc, COLORONCOLOR);
                StretchBlt(dc, 0, 0, rect.right - rect.left, rect.bottom - rect.top, frameDC, 0, 0, screenWidth, screenHeight, SRCCOPY);
            }
        } else if (!differs)
            winGBitBlt(dc, 0, 0, width, height, frameDC, 0, 0);
        else
            winGStretchBlt(dc, 0, 0, width, height, frameDC, 0, 0, screenWidth, screenHeight);
    }
    return 1;
}

/* The first and last ten colors stay Windows' own */
void createPalette(void)
{
    HDC dc;
    int i, n;

    dc = GetDC(0);
    GetSystemPaletteEntries(dc, 0, 10, logicalPalette.entries);
    GetSystemPaletteEntries(dc, 246, 10, logicalPalette.entries + 246);
    if (!systemPaletteSaved) {
        GetSystemPaletteEntries(dc, 0, 256, systemPalette);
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
    if (paletteMap[0])
        for (i = 0; i < 256; i++) {
            n = paletteMap[i];
            frameInfo.colors[n].rgbRed = logicalPalette.entries[n].peRed = currentPalette[i * 3];
            frameInfo.colors[n].rgbGreen = logicalPalette.entries[n].peGreen = currentPalette[i * 3 + 1];
            frameInfo.colors[n].rgbBlue = logicalPalette.entries[n].peBlue = currentPalette[i * 3 + 2];
            frameInfo.colors[n].rgbReserved = 0;
        }
    for (i = 10; i < 246; i++)
        logicalPalette.entries[i].peFlags = PC_RESERVED;
    if (palette)
        deleteBitmap(palette);
    palette = CreatePalette((LOGPALETTE *)&logicalPalette);
    if (windowsVersion != 0x300)
        SetDIBColorTable(frameDC, 0, 256, frameInfo.colors);
    else
        winGSetDIBColorTable(frameDC, 0, 256, frameInfo.colors);
    if (displayDib)
        DisplayDibWindowSetFmt(displayDib, &frameInfo);
}

/* A new bitmap for the frame, with the present palette and the present picture */
void createFrameBitmap(void)
{
    HBITMAP bitmap;
    void *saved = 0;
    HDC dc;

    if (frameBuffer) {
        saved = malloc(64000);
        if (saved)
            memcpy(saved, frameBuffer, 64000);
    }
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
            frameDC = winGCreateDC();
    }
    createPalette();
    if (frameBitmap) {
        DeleteObject(SelectObject(frameDC, oldBitmap));
        frameBitmap = 0;
    }
    if (windowsVersion != 0x300)
        bitmap = CreateDIBSection(frameDC, (BITMAPINFO *)&frameInfo, DIB_RGB_COLORS, &frameBits, 0, 0);
    else
        bitmap = winGCreateBitmap(frameDC, &frameInfo, &frameBits);
    if (!bitmap)
        fatalError("Insufficient memory to create bitmap!  If you are using Windows for Workgroups 3.11, see README for information on creating a swap file.");
    frameBitmap = bitmap;
    oldBitmap = SelectObject(frameDC, bitmap);
    frameInfo.head.biSizeImage = -(int)(frameInfo.head.biWidth * frameInfo.head.biHeight);
    frameBuffer = frameBits;
    setScreenSize(screenWidth, screenHeight);
    if (saved) {
        memcpy(frameBuffer, saved, 64000);
        free(saved);
    }
}

/* The program is in front again */
void openSoundOrFilm(void)
{
    if (!active) {
        if (!movieOpen) {
            soundFlag = savedSoundFlag;
            musicFlag = savedMusicFlag;
            openWaveOut();
            if (hadMusic && !levelRunning)
                startMusic();
        } else
            playMovie(window, 1);
        active = 1;
    }
}

void windowSizeChanged(HWND hwnd, UINT message, WPARAM how, LPARAM size)
{
    if (how == SIZE_MINIMIZED) {
        minimized = 1;
        if (levelRunning && frameTime) {
            frameTime = 0;
            keys[25] = 1;
        }
    } else {
        minimized = 0;
        openSoundOrFilm();
    }
    if (how == SIZE_MINIMIZED) {
        if (movieOpen)
            closeMovie(window);
    } else if (movieOpen) {
        if (!moviePlaying)
            playMovie(window, 1);
        placeMovie(window);
    }
    windowWidth = LOWORD(size);
    windowHeight = HIWORD(size);
    createFrameBitmap();
    if (!backgroundDrawn) {
        PatBlt(frameDC, 0, 0, windowWidth, windowHeight, BLACKNESS);
        backgroundDrawn = 1;
    }
}

void toggleFullScreen(void)
{
    setFullScreen(window, 1 - fullScreen);
    if (!fullScreen) {
        while (ShowCursor(TRUE) < 0)
            ;
        while (ShowCursor(FALSE) > -1)
            ;
        ShowCursor(TRUE);
        SetCursorPos(160, 100);
        SetCursor(arrowCursor);
    }
}

int hasFocus(void)
{
    HWND w;

    for (w = GetFocus(); w; w = GetParent(w))
        if (w == window)
            return 1;
    return 0;
}

void drawBitmap(HDC dc, HBITMAP bitmap, int x, int y)
{
    BITMAP info;
    HDC memory;
    POINT size, origin;
    HBITMAP old;

    memory = CreateCompatibleDC(dc);
    old = SelectObject(memory, bitmap);
    SetMapMode(memory, GetMapMode(dc));
    GetObject(bitmap, sizeof info, &info);
    size.x = info.bmWidth;
    size.y = info.bmHeight;
    DPtoLP(dc, &size, 1);
    origin.x = 0;
    origin.y = 0;
    DPtoLP(memory, &origin, 1);
    BitBlt(dc, x, y, size.x, size.y, memory, origin.x, origin.y, SRCCOPY);
    SelectObject(memory, old);
    DeleteDC(memory);
}

/* The picture shown while the game starts: the first call opens its window, the next ones draw it */
void showSplash(void)
{
    RECT rect;
    PAINTSTRUCT paint;
    int width, height;
    HDC dc;

    GetWindowRect(GetDesktopWindow(), &rect);
    width = rect.right - rect.left;
    height = rect.bottom - rect.top;
    if (!splash) {
        splash = CreateWindow(className, 0, WS_POPUP, CW_USEDEFAULT, 0, width, height, window, 0, instance, 0);
        centerDialog(splash);
        ShowWindow(splash, SW_SHOW);
        return;
    }
    dc = BeginPaint(splash, &paint);
    PatBlt(dc, 0, 0, width, height, BLACKNESS);
    if (!splashBitmap)
        splashBitmap = LoadBitmap(instance, MAKEINTRESOURCE(156));
    drawBitmap(dc, splashBitmap, (width - 320) / 2, (height - 244) / 2);
    EndPaint(splash, &paint);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT paint;
    HDC dc;
    HPALETTE old;
    int n;

    if (splash == hwnd) {
        if (message == WM_PAINT) {
            showSplash();
            return 0;
        }
        return DefWindowProc(hwnd, message, wParam, lParam);
    }
    updateMenu();
    if (!waveOutOpened && !minimized && active == 1 && graphicsStarted && !movieOpen && !moviePlaying) {
        openWaveOut();
        if (levelRunning == 1)
            startMusic();
    }
    switch (message) {
    case WM_DESTROY:
        if (displayDib)
            SendMessage(displayDib, DDM_END, 0, 0);
        if (window == hwnd)
            PostQuitMessage(0);
        return 0;
    case WM_SIZE:
        windowSizeChanged(hwnd, message, wParam, lParam);
        if (frameTime)
            waitNoKey();
        break;
    case WM_PAINT:
        old = 0;
        dc = BeginPaint(hwnd, &paint);
        if (!movieOpen && active) {
            old = SelectPalette(dc, palette, FALSE);
            RealizePalette(dc);
        }
        paintWindow(hwnd, dc);
        if (old)
            SelectPalette(dc, old, FALSE);
        EndPaint(hwnd, &paint);
        return 0;
    case WM_CLOSE:
    case WM_QUERYENDSESSION:
        if (levelRunning && !attractMode) {
            if (MessageBox(window, "Exit Fury3?", programName, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK)
                return 0;
            finishScore();
        }
        if (displayDib)
            DisplayDibWindowClose(displayDib);
        break;
    case WM_ERASEBKGND:
        return 1;
    case WM_ACTIVATEAPP:
        appActive = wParam;
        if (!appActive) {
            if (fullScreen)
                toggleFullScreen();
            if (active) {
                if (levelRunning && frameTime) {
                    keys[25] = 1;
                    frameTime = 0;
                    if (!attractMode && levelRunning == 1) {
                        showMessage("Paused--F3 to resume", 65536);
                        drawTimedMessage();
                        flipFrame();
                    }
                }
                if (movieOpen)
                    closeMovie(window);
                if (!movieOpen) {
                    hadMusic = musicFlag;
                    stopMusic();
                    savedSoundFlag = soundFlag;
                    savedMusicFlag = musicFlag;
                    closeWaveOut();
                }
            }
            active = 0;
        } else if (!minimized)
            openSoundOrFilm();
        break;
    case WM_KEYDOWN:
        n = (lParam & 0x7f0000) >> 16;
        keys[n] = 1;
        setPressedKey(wParam);
        setScanCode(n);
        break;
    case WM_KEYUP:
        keys[(lParam & 0x7f0000) >> 16] = 0;
        break;
    case WM_SYSKEYDOWN:
    case WM_MENUSELECT:
    case WM_MENUCHAR:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (fullScreen)
            toggleFullScreen();
        if (movieOpen)
            closeMovie(window);
        break;
    case WM_COMMAND:
        return windowCommand(hwnd, message, wParam, lParam);
    case WM_SYSCOMMAND:
        if (wParam == SC_SCREENSAVE) {
            if ((levelRunning && !attractMode && frameTime) || movieOpen)
                return 0;
            if (fullScreen)
                toggleFullScreen();
        }
        break;
    case WM_INITMENU:
        if (frameTime)
            waitNoKey();
        break;
    case WM_PALETTECHANGED:
        if ((HWND)wParam == hwnd)
            break;
    case WM_QUERYNEWPALETTE:
        if (!movieOpen) {
            dc = GetDC(hwnd);
            if (palette)
                SelectPalette(dc, palette, FALSE);
            n = RealizePalette(dc);
            ReleaseDC(hwnd, dc);
            if (n) {
                InvalidateRect(hwnd, 0, TRUE);
                return 1;
            }
            return 0;
        }
        break;
    case MM_MCINOTIFY:
        closeMovie(window);
        return 0;
    case MM_WOM_DONE:
        if (!quitFlag && !soundThreadHandle)
            feedWaveOut();
        return 0;
    }
    return DefWindowProc(hwnd, message, wParam, lParam);
}

void freeDisplay(void)
{
    if (frameDC) {
        deleteBitmap(SelectObject(frameDC, oldBitmap));
        DeleteDC(frameDC);
        frameDC = 0;
    }
    if (palette)
        deleteBitmap(palette);
    if (winG)
        FreeLibrary(winG);
    deleteBitmap(arrowCursor);
    deleteBitmap(busyCursor);
    deleteBitmap(icon);
}

void textMode(char *s)
{
    if (fullScreen)
        toggleFullScreen();
    MessageBox(window, s, programName, MB_ICONEXCLAMATION);
}

void openDisplayDib(void)
{
    displayDib = DisplayDibWindowCreate(window, instance);
}

/* Opens the window. Returns 0 if the program is running already or cannot run here */
int initApplication(HINSTANCE self, HINSTANCE previous, char *command, int show)
{
    WNDCLASS wc;
    MEMORYSTATUS memory;
    HWND other, popup;
    DWORD version;
    HDC dc;
    int hasPalette, colors;
    char first;

    other = FindWindow(className, 0);
    if (other) {
        popup = GetLastActivePopup(other);
        if (popup)
            other = popup;
        BringWindowToTop(other);
        if (IsIconic(other))
            ShowWindow(other, SW_RESTORE);
        SetForegroundWindow(other);
        return 0;
    }
    instance = self;
    version = GetVersion();
    if (!(version & 0x80000000))
        windowsVersion = 0x350;
    else
        windowsVersion = (version & 255) << 8;
    if (!previous) {
        wc.hCursor = LoadCursor(0, IDC_ARROW);
        arrowCursor = wc.hCursor;
        wc.hIcon = LoadIcon(self, MAKEINTRESOURCE(128));
        icon = wc.hIcon;
        wc.lpszMenuName = 0;
        wc.lpszClassName = className;
        wc.hbrBackground = GetStockObject(BLACK_BRUSH);
        wc.hInstance = self;
        wc.cbWndExtra = 0;
        wc.cbClsExtra = 0;
        wc.style = CS_BYTEALIGNCLIENT | CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = windowProc;
        if (!RegisterClass(&wc))
            return 0;
    } else {
        fatalError("This is Win32.  Should never get here");
        exit(0);
    }
    menu = LoadMenu(self, MAKEINTRESOURCE(128));
    window = CreateWindow(className, programName, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, 328, 246, 0, menu, self, 0);
    ShowWindow(window, SW_HIDE);
    memset(&memory, 0, sizeof memory);
    memory.dwLength = sizeof memory;
    GlobalMemoryStatus(&memory);
    physicalMemory = memory.dwTotalPhys;
    virtualMemory = memory.dwAvailPageFile;
    if (virtualMemory + memory.dwAvailPhys < 6000000)
        if (MessageBox(window, "Warning!  Insufficient memory. Fury3 Requires 6MB of free RAM memory.  Fury3 may stop running without warning.  Click OK to continue, or Cancel to quit.",
            programName, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK)
            return 0;
    accelerators = LoadAccelerators(instance, MAKEINTRESOURCE(128));
    if (!accelerators)
        fatalError("Cannot load accel!");
    busyCursor = LoadCursor(0, IDC_WAIT);
    beginBusy();
    dc = GetDC(0);
    hasPalette = GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE;
    if (hasPalette)
        colors = GetDeviceCaps(dc, SIZEPALETTE);
    else
        colors = GetDeviceCaps(dc, NUMCOLORS);
    ReleaseDC(0, dc);
    if (!hasPalette || colors != 256) {
        if (colors == 16) {
            MessageBox(window, "Error! Fury3 requires 256 or more colors on your desktop.", programName, MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
            return 0;
        }
        manyColors = 1;
    }
    if (windowsVersion == 0x300) {
        winG = LoadLibrary("WING32.DLL");
        winGBitBlt = (void *)GetProcAddress(winG, "WinGBitBlt");
        winGStretchBlt = (void *)GetProcAddress(winG, "WinGStretchBlt");
        winGCreateBitmap = (void *)GetProcAddress(winG, "WinGCreateBitmap");
        winGRecommendDIBFormat = GetProcAddress(winG, "WinGRecommendDIBFormat");
        winGCreateDC = (void *)GetProcAddress(winG, "WinGCreateDC");
        winGSetDIBColorTable = (void *)GetProcAddress(winG, "WinGSetDIBColorTable");
    }
    readProductId();
    if (windowsVersion >= 0x400) {
        directScreen = 1;
        __try {
            first = *(char *)SCREEN;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            directScreen = 0;
        }
    }
    if (windowsVersion >= 0x350) {
        soundThreadHandle = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)soundThread, 0, 0, &soundThreadId);
        if (!soundThreadHandle)
            MessageBox(window, "Unable to create sound thread.", programName, MB_OK);
        else if (!SetThreadPriority(soundThreadHandle, THREAD_PRIORITY_TIME_CRITICAL))
            MessageBox(window, "Unable to set thread priority.", programName, MB_OK);
        process = GetCurrentProcess();
        if (!process)
            MessageBox(window, "Cannot get current process handle", programName, MB_OK);
        if (SetThreadPriority(process, THREAD_PRIORITY_ABOVE_NORMAL))
            MessageBox(window, "Cannot raise my priority!  Bool!", programName, MB_OK);
    }
    if (window) {
        if (windowsVersion != 0x350)
            openDisplayDib();
        showSplash();
        return 1;
    }
    return 0;
}

char startDirectory[256], programDirectory[256], helpFile[256], commandFile[256];

int WINAPI runProgram(HINSTANCE self, HINSTANCE previous, char *command, int show)
{
    int i, n;

    GetCurrentDirectory(256, startDirectory);
    GetModuleFileName(self, programDirectory, 256);
    for (i = strlen(programDirectory); i > 0; i--)
        if (programDirectory[i] == '\\') {
            programDirectory[i] = 0;
            break;
        }
    SetCurrentDirectory(programDirectory);
    n = 0;
    sprintf(helpFile, "%s\\%s", programDirectory, "fury3.hlp");
    for (i = 0; i < strlen(command); i++)
        if (command[i] != '"')
            commandFile[n++] = command[i];
    commandFile[n] = 0;
    if (!initApplication(self, previous, command, show)) {
        SetCurrentDirectory(startDirectory);
        DestroyWindow(window);
        return 0;
    }
    waitIdle();
    beginBusy();
    gameMain();
    waitIdle();
    endProgram();
    SetCurrentDirectory(startDirectory);
    return 0;
}

void quitWindow(void)
{
    if (fullScreen)
        toggleFullScreen();
    freeDisplay();
    PostMessage(window, WM_CLOSE, 0, 0);
}

void closeSplash(void)
{
    ShowWindow(window, SW_MAXIMIZE);
    SetForegroundWindow(window);
    DestroyWindow(splash);
    splash = 0;
    deleteBitmap(splashBitmap);
    splashClosed = 1;
    checkColorWarning();
}

void setPalette(void)
{
    createFrameBitmap();
}

void flipFrame(void)
{
    if (fullScreen)
        SetCursorPos(160, 100);
    if (windowsVersion >= 0x400 && fullScreen && directScreen) {
        memcpy(SCREEN, frameBuffer, 64000);
        handleMessages();
    } else {
        InvalidateRect(window, 0, FALSE);
        handleMessages();
        handleMessages();
    }
}

void showFrame(void)
{
    flipFrame();
}

void showOutOfDate(void)
{
    MessageBox(window, "WARNING: This version is out of date", programName, MB_ICONEXCLAMATION);
}

/* The clock instead of the arrow while the game is busy; empty by now */
void beginBusy(void)
{
}

void endBusy(void)
{
}

void findVideoMode(void)
{
}
