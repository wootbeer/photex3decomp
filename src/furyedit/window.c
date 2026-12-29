/* As in Fury3, but the editor knows the mouse, has a window of its own size, and removes pod.ini and mission.ini at the end */
#include "win.h"
#include <windowsx.h>
#include <mmsystem.h>
#include <dispdib.h>
#include "game.h"
/* Two messages of DISPDIB that its header does not have yet */
#define DDM_BEGIN (WM_USER + 3)
#define DDM_END (WM_USER + 4)
/* The screen itself, as Windows 95 lets a program see it */
#define SCREEN ((void *)0xa0000)

extern int virtualMemory;
BOOL (WINAPI *lpfnWinGBitBlt)(HDC, int, int, int, int, HDC, int, int);
BOOL (WINAPI *lpfnWinGStretchBlt)(HDC, int, int, int, int, HDC, int, int, int, int);
HBITMAP (WINAPI *lpfnWinGCreateBitmap)(HDC, void *, void **);
HDC (WINAPI *lpfnWinGCreateDC)(void);
UINT (WINAPI *lpfnWinGSetDIBColorTable)(HDC, UINT, UINT, RGBQUAD *);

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
char fury3Directory[256];
FARPROC lpfnWinGRecommendDIBFormat;
static int windowHeight, windowWidth, unusedWindow1, unusedWindow6;
static HANDLE process;
int unusedWindow2, unusedWindow3, unusedWindow4, unusedWindow5;
int splashClosed = 0, directScreen = 0, manyColors = 0, stretched = 0, minimized = 0, active = 1, windowChanged = 0;
HWND splash = 0;
HBITMAP splashBitmap = 0;
HINSTANCE winG = 0;
char className[] = "FURY3EDITOR", programName[] = "F!Zone Fury3 Editor";
HWND displayDib = 0;
struct { WORD version, count; PALETTEENTRY entries[256]; } logicalPalette = { 0x300, 256 };
int systemPaletteSaved = 0;
struct { WORD version, count; PALETTEENTRY entries[256]; } systemPalette = { 0x300, 256 };
HDC frameDC = 0;
HBITMAP frameBitmap = 0, oldBitmap = 0;
DWORD soundThreadId = 0;
HANDLE soundThreadHandle = 0;
int backgroundDrawn = 0;
char startDirectory[256], programDirectory[256], helpFile[256], commandFile[256];

void deleteBitmap(HGDIOBJ object)
{
    DeleteObject(object);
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

/* The clock instead of the arrow while the game is busy; empty by now */
void waitCursor(void)
{
}

void endBusy(void)
{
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
            shutdownGame();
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
        rect.left = 0;
        rect.bottom -= rect.top;
        rect.top = 0;
        GetWindowRect(GetDesktopWindow(), &desktop);
        rect.left = (desktop.right - rect.right) / 2;
        rect.top = (desktop.bottom - rect.bottom) / 2;
        MoveWindow(hwnd, rect.left, rect.top, rect.right, rect.bottom, TRUE);
    }
    if (fullScreen)
        aspectRatio = 0;
    else
        aspectRatio = 1;
    if (!fullScreen && windowsVersion != 0x350)
        ShowWindow(window, SW_MAXIMIZE);
}

int AppPaint(HWND hwnd, HDC dc)
{
    RECT rect;
    int height, width, differs;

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
            lpfnWinGBitBlt(dc, 0, 0, width, height, frameDC, 0, 0);
        else
            lpfnWinGStretchBlt(dc, 0, 0, width, height, frameDC, 0, 0, screenWidth, screenHeight);
    }
    return 1;
}

/* The first and last ten colors stay Windows' own */
void createWindowsPalette(void)
{
    HDC dc;
    int i, j, k, last, n, red, green, blue;   /* last: a guess, something more was declared here */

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
    if (paletteMap[0])
        for (j = 0; j < 256; j++) {
            n = paletteMap[j];
            red = currentPalette[j][0];
            frameInfo.colors[n].rgbRed = logicalPalette.entries[n].peRed = red;
            green = currentPalette[j][1];
            frameInfo.colors[n].rgbGreen = logicalPalette.entries[n].peGreen = green;
            blue = currentPalette[j][2];
            frameInfo.colors[n].rgbBlue = logicalPalette.entries[n].peBlue = blue;
            frameInfo.colors[n].rgbReserved = 0;
        }
    for (k = 10; k < 246; k++)
        logicalPalette.entries[k].peFlags = PC_RESERVED;
    if (palette)
        deleteBitmap(palette);
    palette = CreatePalette((LOGPALETTE *)&logicalPalette);
    if (windowsVersion != 0x300)
        SetDIBColorTable(frameDC, 0, 256, frameInfo.colors);
    else
        lpfnWinGSetDIBColorTable(frameDC, 0, 256, frameInfo.colors);
    if (displayDib)
        DisplayDibWindowSetFmt(displayDib, &frameInfo);
}

void endOfCreatePalette(void)
{
}

/* A new bitmap for the frame, with the present palette and the present picture */
void createBitmap(void)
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
            frameDC = lpfnWinGCreateDC();
    }
    createWindowsPalette();
    if (frameBitmap) {
        DeleteObject(SelectObject(frameDC, oldBitmap));
        frameBitmap = 0;
    }
    if (windowsVersion != 0x300)
        bitmap = CreateDIBSection(frameDC, (BITMAPINFO *)&frameInfo, DIB_RGB_COLORS, &frameBits, 0, 0);
    else
        bitmap = lpfnWinGCreateBitmap(frameDC, &frameInfo, &frameBits);
    if (!bitmap)
        error("Insufficient memory to create bitmap!  If you are using Windows for Workgroups 3.11, see README for information on creating a swap file.");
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
    if (!active)
        active = 1;
}

void newWindowSize(HWND hwnd, UINT message, WPARAM how, LPARAM size)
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
        moveMovie(window);
    }
    windowWidth = LOWORD(size);
    windowHeight = HIWORD(size);
    createBitmap();
    if (!backgroundDrawn) {
        PatBlt(frameDC, 0, 0, windowWidth, windowHeight, BLACKNESS);
        backgroundDrawn = 1;
    }
}

void toggleFullScreenMode(void)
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
    HWND focus;

    for (focus = GetFocus(); focus; focus = GetParent(focus))
        if (focus == window)
            return 1;
    return 0;
}

void drawBitmap(HDC dc, HBITMAP bitmap, int x, int y)
{
    BITMAP picture;
    HDC memory;
    POINT size, origin;
    HBITMAP oldBitmap;

    memory = CreateCompatibleDC(dc);
    oldBitmap = SelectObject(memory, bitmap);
    SetMapMode(memory, GetMapMode(dc));
    GetObject(bitmap, sizeof picture, &picture);
    size.x = picture.bmWidth;
    size.y = picture.bmHeight;
    DPtoLP(dc, &size, 1);
    origin.x = 0;
    origin.y = 0;
    DPtoLP(memory, &origin, 1);
    BitBlt(dc, x, y, size.x, size.y, memory, origin.x, origin.y, SRCCOPY);
    SelectObject(memory, oldBitmap);
    DeleteDC(memory);
}

/* The picture shown while the game starts: the first call opens its window, the next ones draw it */
void showSplash(void)
{
}

LRESULT CALLBACK AppWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT paint;
    HDC dc;
    HPALETTE oldPalette;
    RECT rect;
    int n;

    if (splash == hwnd) {
        if (message == WM_PAINT) {
            showSplash();
            return 0;
        }
        return DefWindowProc(hwnd, message, wParam, lParam);
    }
    updateMenu();
    if (!waveOutOpened && !minimized && active == 1 && videoStarted && !movieOpen && !moviePlaying) {
        openSoundDevice();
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
        newWindowSize(hwnd, message, wParam, lParam);
        if (frameTime)
            waitNoKey();
        break;
    case WM_PAINT:
        oldPalette = 0;
        dc = BeginPaint(hwnd, &paint);
        if (!movieOpen && active) {
            oldPalette = SelectPalette(dc, palette, FALSE);
            RealizePalette(dc);
        }
        AppPaint(hwnd, dc);
        if (oldPalette)
            SelectPalette(dc, oldPalette, FALSE);
        EndPaint(hwnd, &paint);
        return 0;
    case WM_CLOSE:
    case WM_QUERYENDSESSION:
        if (levelRunning && !attractMode) {
            if (MessageBox(window, "Exit Fury3 Editor?", programName, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK)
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
                toggleFullScreenMode();
            if (active) {
                if (levelRunning && frameTime) {
                    keys[25] = 1;
                    frameTime = 0;
                    if (!attractMode && levelRunning == 1) {
                        displayMessage("Paused--F3 to resume", 65536);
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
                    closeSoundDevice();
                }
            }
            active = 0;
        } else if (!minimized)
            openSoundOrFilm();
        break;
    case WM_KEYDOWN:
        n = (lParam & 0x7f0000) >> 16;
        keys[n] = 1;
        bufferKey(wParam);
        bufferScan(n);
        break;
    case WM_KEYUP:
        keys[(lParam & 0x7f0000) >> 16] = 0;
        break;
    case WM_SYSKEYDOWN:
    case WM_MENUSELECT:
    case WM_MENUCHAR:
        if (fullScreen)
            toggleFullScreenMode();
        if (movieOpen)
            closeMovie(window);
        break;
    case WM_MOUSEMOVE:
        mouseX = LOWORD(lParam);
        mouseY = HIWORD(lParam);
        GetClientRect(hwnd, &rect);
        mouseX = (double)screenWidth / (rect.right - rect.left) * mouseX;
        mouseY = (double)screenHeight / (rect.bottom - rect.top) * mouseY;
        break;
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (fullScreen)
            toggleFullScreenMode();
        if (movieOpen)
            closeMovie(window);
        mouseX = LOWORD(lParam);
        mouseY = HIWORD(lParam);
        GetClientRect(hwnd, &rect);
        mouseX = (double)screenWidth / (rect.right - rect.left) * mouseX;
        mouseY = (double)screenHeight / (rect.bottom - rect.top) * mouseY;
        mouseQueue[mouseQueueEnd].x = mouseX;
        mouseQueue[mouseQueueEnd].y = mouseY;
        mouseQueue[mouseQueueEnd].button = 1;
        mouseQueue[mouseQueueEnd].x2 = mouseX;
        mouseQueue[mouseQueueEnd].y2 = mouseY;
        mouseQueueEnd = mouseQueueEnd + 1 & 31;
        break;
    case WM_COMMAND:
        return AppCommand(hwnd, message, wParam, lParam);
    case WM_SYSCOMMAND:
        if (wParam == SC_SCREENSAVE) {
            if ((levelRunning && !attractMode && frameTime) || movieOpen)
                return 0;
            if (fullScreen)
                toggleFullScreenMode();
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

void AppExit(void)
{
    char name[256];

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
    strcpy(name, fury3Directory);
    strcat(name, "\\pod.ini");
    remove(name);
    strcpy(name, fury3Directory);
    strcat(name, "\\mission.ini");
    remove(name);
}

void textMode(char *s)
{
    char whole[512];

    if (fullScreen)
        toggleFullScreenMode();
    strcpy(whole, "A fatal error has occurred.\n\n");
    strcat(whole, s);
    MessageBox(window, whole, programName, MB_ICONEXCLAMATION);
}

void initDispDib(void)
{
    displayDib = DisplayDibWindowCreate(window, instance);
}

/* Opens the window. Returns 0 if the program is running already or cannot run here */
int AppInit(HINSTANCE self, HINSTANCE previous, int show, char *command)
{
    WNDCLASS windowClass;
    MEMORYSTATUS memory;
    HWND running, popup;
    DWORD version;
    HDC dc;
    RECT desktop;
    int hasPalette, colors, x, y;
    char *screen;

    running = FindWindow(className, 0);
    if (running) {
        popup = GetLastActivePopup(running);
        if (popup)
            running = popup;
        BringWindowToTop(running);
        if (IsIconic(running))
            ShowWindow(running, SW_RESTORE);
        SetForegroundWindow(running);
        return 0;
    }
    instance = self;
    version = GetVersion();
    if (!(version & 0x80000000))
        windowsVersion = 0x350;
    else
        windowsVersion = (version & 255) << 8;
    if (!previous) {
        windowClass.hCursor = LoadCursor(0, IDC_ARROW);
        arrowCursor = windowClass.hCursor;
        windowClass.hIcon = LoadIcon(self, MAKEINTRESOURCE(128));
        icon = windowClass.hIcon;
        windowClass.lpszMenuName = 0;
        windowClass.lpszClassName = className;
        windowClass.hbrBackground = GetStockObject(BLACK_BRUSH);
        windowClass.hInstance = self;
        windowClass.cbWndExtra = 0;
        windowClass.cbClsExtra = 0;
        windowClass.style = CS_BYTEALIGNCLIENT | CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = AppWndProc;
        if (!RegisterClass(&windowClass))
            return 0;
    } else {
        error("This is Win32.  Should never get here");
        exit(0);
    }
    menu = LoadMenu(self, MAKEINTRESOURCE(128));
    GetWindowRect(GetDesktopWindow(), &desktop);
    x = (desktop.right - desktop.left) / 2 - 324;
    y = (desktop.bottom - desktop.top) / 2 - 223;
    window = CreateWindow(className, programName, WS_OVERLAPPEDWINDOW, x, y, 648, 446, 0, menu, self, 0);
    ShowWindow(window, SW_HIDE);
    memset(&memory, 0, sizeof memory);
    memory.dwLength = sizeof memory;
    GlobalMemoryStatus(&memory);
    physicalMemory = memory.dwTotalPhys;
    virtualMemory = memory.dwAvailPageFile;
    if (virtualMemory + memory.dwAvailPhys < 6000000)
        if (MessageBox(window, "Warning!  Insufficient memory. Fury3 Editor Requires 6MB of free RAM memory.  Fury3 Editor may stop running without warning.  Click OK to continue, or Cancel to quit.",
            programName, MB_OKCANCEL | MB_ICONEXCLAMATION) != IDOK)
            return 0;
    accelerators = LoadAccelerators(instance, MAKEINTRESOURCE(128));
    if (!accelerators)
        error("Cannot load accel!");
    busyCursor = LoadCursor(0, IDC_WAIT);
    waitCursor();
    dc = GetDC(0);
    hasPalette = GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE;
    if (hasPalette)
        colors = GetDeviceCaps(dc, SIZEPALETTE);
    else
        colors = GetDeviceCaps(dc, NUMCOLORS);
    ReleaseDC(0, dc);
    if (!hasPalette || colors != 256) {
        if (colors == 16) {
            MessageBox(window, "Error! Fury3 Editor requires 256 or more colors on your desktop.", programName, MB_ICONEXCLAMATION | MB_SYSTEMMODAL);
            return 0;
        }
        manyColors = 1;
    }
    if (windowsVersion == 0x300) {
        winG = LoadLibrary("WING32.DLL");
        lpfnWinGBitBlt = (void *)GetProcAddress(winG, "WinGBitBlt");
        lpfnWinGStretchBlt = (void *)GetProcAddress(winG, "WinGStretchBlt");
        lpfnWinGCreateBitmap = (void *)GetProcAddress(winG, "WinGCreateBitmap");
        lpfnWinGRecommendDIBFormat = GetProcAddress(winG, "WinGRecommendDIBFormat");
        lpfnWinGCreateDC = (void *)GetProcAddress(winG, "WinGCreateDC");
        lpfnWinGSetDIBColorTable = (void *)GetProcAddress(winG, "WinGSetDIBColorTable");
    }
    readProductId();
    if (windowsVersion >= 0x400) {
        directScreen = 1;
        __try {
            screen = SCREEN;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            directScreen = 0;
        }
    }
    if (windowsVersion >= 0x350) {
        soundThreadHandle = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)musicThread, 0, 0, &soundThreadId);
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
            initDispDib();
        showSplash();
        return 1;
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE self, HINSTANCE previous, char *command, int show)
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
    sprintf(helpFile, "%s\\%s", programDirectory, "fury3.hlp");
    n = 0;
    for (i = 0; i < strlen(command); i++)
        if (command[i] != '"')
            commandFile[n++] = command[i];
    commandFile[n] = 0;
    if (!AppInit(self, previous, show, command)) {
        SetCurrentDirectory(startDirectory);
        DestroyWindow(window);
        return 0;
    }
    waitIdle();
    waitCursor();
    gameMain();
    waitIdle();
    shutdownGame();
    SetCurrentDirectory(startDirectory);
    return 0;
}

void setVideoMode(void)
{
}

void quitWindow(void)
{
    if (fullScreen)
        toggleFullScreenMode();
    AppExit();
    PostMessage(window, WM_CLOSE, 0, 0);
}

void closeSplash(void)
{
    ShowWindow(window, SW_SHOWNORMAL);
    SetForegroundWindow(window);
    DestroyWindow(splash);
    splash = 0;
    deleteBitmap(splashBitmap);
    splashClosed = 1;
    checkColorWarning();
}

void setPalette(void)
{
    createBitmap();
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

void endOfShowFrame(void)
{
}

void showOutOfDate(void)
{
    MessageBox(window, "WARNING: This version is out of date", programName, MB_ICONEXCLAMATION);
}
