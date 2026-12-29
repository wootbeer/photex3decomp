/* The program: its window, its idle time, its options, its start and end; without what is Hellbender's own */
#include "stdafx.h"
#include <winbase.h>
#include <mmsystem.h>

CTRIApp *theGame = 0;
/* Lies after it in the program and nothing uses it: only its size and its 0 are known */
int unusedAfterGame = 0;
extern "C" {
int squares[512];
}

/* Makes the picture as large as the window again */
extern "C" void resetWindow(void)
{
    setScreenSize(gamePIXX, gamePIXY);
    setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
    renewBitmap();
    resizeWindow();
    setViewZoom();
}

/* The product's number, the owner and the company are hidden among other bytes by the setup program. Gives 0 if they are right */
extern "C" int CALLBACK decodeProductId(unsigned char *from, unsigned char *owner, unsigned char *company, char *id)
{
    unsigned char plain[152], *at, c, *fillerAt;
    int i, j, ownerLength, companyLength, ownerSum, companySum, sum;

    char filler[] = "LtRrBceHabCT AhlenN";

    if (!from || from[127] || !owner || !company || !id)
        return 1;
    plain[127] = 'k';
    i = 16;
    for (j = 127; j-- > 0;) {
        plain[j] = from[i];
        i = i + 17 & 127;
    }
    for (j = 126; j-- > 0;)
        plain[j + 1] ^= plain[j];
    ownerLength = (plain[2] << 4) + plain[1] - 1717;
    if (ownerLength == 0 || ownerLength > 52)
        return 5;
    companyLength = (plain[4] << 4) + plain[3] - 1717;
    if (companyLength == 0 || companyLength > 52)
        return 6;
    ownerSum = (plain[6] << 4) + plain[5] - 1717;
    companySum = (plain[8] << 4) + plain[7] - 1717;
    at = plain + 15;
    sum = 0;
    for (i = ownerLength; i-- > 0;) {
        c = *at++;
        *owner++ = c;
        if (c < ' ')
            return 7;
        sum += c;
    }
    sum &= 255;
    *owner = 0;
    if (sum != ownerSum)
        return 8;
    sum = 0;
    for (i = companyLength; i-- > 0;) {
        c = *at++;
        *company++ = c;
        if (c < ' ')
            return 9;
        sum += c;
    }
    sum &= 255;
    *company = 0;
    if (sum != companySum)
        return 10;
    fillerAt = (unsigned char *)filler;
    for (i = 112 - ownerLength - companyLength; i-- > 0;) {
        if (!*fillerAt)
            fillerAt = (unsigned char *)filler;
        if (*at++ != *fillerAt++)
            return 11;
    }
    lstrcpy(id, (char *)from + 128);
    return lstrlen(id) == 20 ? 0 : 12;
}

/* Hellbender has them in the program itself */
extern "C" void readProductId(void)
{
    HRSRC resource;
    HGLOBAL data;
    unsigned char *from;

    memset(productOwner, 0, 768);
    resource = FindResource(instance, MAKEINTRESOURCE(196), MAKEINTRESOURCE(106));
    if (resource) {
        data = LoadResource(instance, resource);
        if (data) {
            from = (unsigned char *)LockResource(data);
            if (from)
                decodeProductId(from, (unsigned char *)productOwner, (unsigned char *)productCompany, productId);
        }
    }
}

CKeyQueue::CKeyQueue(int count)
{
    if (count < 5)
        error("Too few elements");
    if (count > 100)
        error("Too many elements");
    size = count;
    items = 0;
    tail = 0;
    head = 0;
}

CKeyQueue::~CKeyQueue()
{
    release();
}

void CKeyQueue::allocate()
{
    items = (int *)malloc(size * sizeof(int));
    if (!items)
        error("Cannot alloc a queue!");
}

void CKeyQueue::release()
{
    if (items)
        free(items);
    items = 0;
}

void CKeyQueue::add(int item)
{
    items[head++] = item;
    if (head >= size)
        head = 0;
}

void CKeyQueue::clearKeys()
{
    while (tail != head) {
        keys[items[tail++]] = 0;
        if (tail >= size)
            tail = 0;
    }
}

CKeyQueue releasedKeys(20);
char productOwner[256], productCompany[256], productId[256];

CTRIThread::CTRIThread(AFX_THREADPROC function, LPVOID parameter) : CWinThread(function, parameter)
{
}

BEGIN_MESSAGE_MAP(CTRIApp, CWinApp)
    ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
    ON_UPDATE_COMMAND_UI(32780, OnUpdateMute)
    ON_COMMAND(32780, OnMute)
    ON_UPDATE_COMMAND_UI(32774, OnUpdateHighScores)
    ON_COMMAND(32774, OnHighScores)
    ON_COMMAND(ID_APP_EXIT, OnExit)
    ON_UPDATE_COMMAND_UI(32787, OnUpdateFullScreen)
    ON_COMMAND(32787, OnFullScreen)
    ON_UPDATE_COMMAND_UI(32788, OnUpdateCheat)
    ON_COMMAND(32788, OnCheatInvincible)
    ON_COMMAND(32797, OnCheatPlanet1)
    ON_COMMAND(32798, OnCheatPlanet2)
    ON_COMMAND(32799, OnCheatPlanet3)
    ON_COMMAND(32800, OnCheatPlanet4)
    ON_COMMAND(32801, OnCheatPlanet5)
    ON_COMMAND(32802, OnCheatPlanet6)
    ON_COMMAND(32803, OnCheatPlanet7)
    ON_COMMAND(32804, OnCheatPlanet8)
    ON_COMMAND(32805, OnCheatPlanet9)
    ON_COMMAND(32806, OnCheatDispersionCannon)
    ON_COMMAND(32789, OnCheatShields)
    ON_COMMAND(32807, OnCheatWeapon2)
    ON_COMMAND(32808, OnCheatRapidFireLaser)
    ON_COMMAND(32809, OnCheatDeadOnMissile)
    ON_COMMAND(32810, OnCheatCruiseMissile)
    ON_COMMAND(32811, OnCheatViperMissile)
    ON_COMMAND(32812, OnCheatClusterMissile)
    ON_COMMAND(32813, OnCheatMirvMissile)
    ON_COMMAND(32814, OnCheatGuidedMirv)
    ON_COMMAND(32815, OnCheatFloatingMine)
    ON_COMMAND(32790, OnCheatNextLevel)
    ON_COMMAND(32791, OnCheatHover)
    ON_COMMAND(32792, OnCheatAfterburner)
    ON_COMMAND(32793, OnCheatOscilloscope)
    ON_COMMAND(32794, OnCheatTurbo)
    ON_COMMAND(32795, OnCheatFrameRate)
    ON_COMMAND(32796, OnCheatWeapons)
    ON_UPDATE_COMMAND_UI(ID_APP_EXIT, OnUpdateExit)
    ON_COMMAND(32817, sizeWindow)
    ON_UPDATE_COMMAND_UI(32817, OnUpdateSizeWindow)
    ON_COMMAND(32776, OnOptions)
    ON_UPDATE_COMMAND_UI(32776, OnUpdateOptions)
    ON_COMMAND(32820, OnHostGame)
    ON_UPDATE_COMMAND_UI(32820, OnUpdateHostGame)
    ON_COMMAND(32821, OnJoinGame)
    ON_UPDATE_COMMAND_UI(32821, OnUpdateJoinGame)
    ON_UPDATE_COMMAND_UI(32797, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32798, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32799, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32800, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32801, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32802, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32803, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32804, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32805, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32806, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32789, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32807, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32808, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32809, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32810, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32811, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32812, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32813, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32814, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32815, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32790, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32791, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32792, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32793, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32794, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32795, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(32796, OnUpdateCheat)
    ON_UPDATE_COMMAND_UI(ID_APP_ABOUT, OnUpdateAppAbout)
    ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
    ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
    ON_COMMAND(ID_FILE_PRINT_SETUP, CWinApp::OnFilePrintSetup)
END_MESSAGE_MAP()

CTRIApp::CTRIApp() : CWinApp(NULL)
{
    idleTime = 0;
    unused1 = 0;
    demoDelay = 60 * 65536;
    atTitle = 1;
    ready = 0;
    captions = 0;
    busyWindow = 0;
    strcpy(registryKey, "TerminalReality");
    title = 0;
    titlePalette = 0;
    command = 0;
    windowHidden = 1;
    documentTemplate = 0;
    resumeFileName[0] = 0;
}

int CTRIApp::Run()
{
    start();
    while (!quitFlag) {
        waitIdle();
        doCommand();
        OnIdle(0);
    }
    return ExitInstance();
}

void CTRIApp::doCommand()
{
    command = 0;
}

BOOL CTRIApp::InitApplication()
{
    return CWinApp::InitApplication();
}

void CTRIApp::readCommandLine()
{
    CTRICommandLine line;

    ParseCommandLine(line);
    useCommandLine(&line);
}

BOOL CTRIApp::InitInstance()
{
    int started = 0;
    CString text;
    CWnd *otherWindow, *popup;
    HANDLE semaphore;
    CFrameWnd *frame;
    CControlBar *bar;
    CMenu *menu;
    int i;

    setDirectory();
    readIni();
    arrowCursor = ::LoadCursor(0, IDC_ARROW);
    prepare();
    readCommandLine();
    text.LoadString(AFX_IDS_APP_TITLE);
    strcpy(windowTitle, text);
    strcpy(programName, windowTitle);
    text.LoadString(128);
    semaphore = CreateSemaphore(0, 0, 1, text);
    if (semaphore && GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(semaphore);
        otherWindow = CWnd::FindWindow(0, programName);
        if (otherWindow) {
            popup = otherWindow->GetLastActivePopup();
            otherWindow->SetForegroundWindow();
            if (otherWindow->IsIconic())
                otherWindow->ShowWindow(SW_RESTORE);
            otherWindow->BringWindowToTop();
            if (otherWindow != popup) {
                popup->BringWindowToTop();
                popup->SetForegroundWindow();
            }
        }
        return FALSE;
    }
    i = GetVersion();
    if (!(i & 0x80000000))
        windowsVersion = 0x350;
    else
        windowsVersion = (i & 255) << 8;
    readProductId();
    initPod();
    if (preferredDisplay > 2)
        preferredDisplay = 1;
    showBusy();
    Enable3dControls();
    LoadStdProfileSettings(0);
    addTemplates();
    frame = makeMainWindow();
    if (!frame->LoadFrame(128, WS_OVERLAPPEDWINDOW, 0, 0))
        return FALSE;
    m_pMainWnd = frame;
    frame->SetWindowText(windowTitle);
    EnableShellOpen();
    m_pMainWnd->DragAcceptFiles(TRUE);
    bar = frame->GetControlBar(AFX_IDW_TOOLBAR);
    if (bar)
        frame->ShowControlBar(bar, FALSE, FALSE);
    bar = frame->GetControlBar(AFX_IDW_STATUS_BAR);
    if (bar)
        frame->ShowControlBar(bar, FALSE, FALSE);
    document = openDocument();
    if (document && document->IsKindOf(RUNTIME_CLASS(CTRIDoc)))
        strcpy(((CTRIDoc *)document)->fileName, resumeFileName);
    menu = GetMainWnd()->GetMenu();
    if (menu) {
        menu = menu->GetSubMenu(6);
        if (menu)
            for (i = 0; i < 31; i++)
                menu->ModifyMenu(i, MF_BYPOSITION, menu->GetMenuItemID(i), cheatCodes[i]);
    }
    if (setUp()) {
        started = 1;
        ready = started;
    }
    return started;
}

void CTRIApp::warnWrongColors()
{
}

CFrameWnd *CTRIApp::makeMainWindow()
{
    return new CMainFrame;
}

void CTRIApp::setDirectory()
{
    int i;

    GetCurrentDirectory(256, previousDirectory);
    GetModuleFileName(m_hInstance, programDirectory, 256);
    for (i = strlen(programDirectory); i > 0; i--)
        if (programDirectory[i] == '\\') {
            programDirectory[i] = 0;
            break;
        }
    SetCurrentDirectory(programDirectory);
}

void CTRIApp::prepare()
{
    RECT rect;

    srand(timeGetTime());
    releasedKeys.allocate();
    ::GetWindowRect(::GetDesktopWindow(), &rect);
    desktopWidth = rect.right - rect.left;
    makeSquares();
    createFilmBitmap();
}

HWND CTRIApp::getViewWindow()
{
    POSITION position;
    CView *view;

    if (document) {
        position = document->GetFirstViewPosition();
        view = document->GetNextView(position);
        if (view)
            return view->m_hWnd;
        return m_pMainWnd->GetSafeHwnd();
    }
    return m_pMainWnd->GetSafeHwnd();
}

void CTRIApp::showBusy()
{
    if (busyWindow)
        busyWindow->ShowWindow(SW_SHOW);
}

void CTRIApp::endBusy()
{
    if (busyWindow) {
        busyWindow->ShowWindow(SW_HIDE);
        delete busyWindow;
        busyWindow = 0;
    }
}

void CTRIApp::beforeExit()
{
}

void CTRIApp::beforeClose()
{
}

unsigned CTRIApp::freeMemory()
{
    MEMORYSTATUS memory;

    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    return memory.dwAvailPhys;
}

void CTRIApp::waitSeconds(int seconds)
{
    DWORD limit, start;

    start = timeGetTime();
    limit = seconds;
    while ((timeGetTime() - start) / 1000 < limit)
        ;
}

int CTRIApp::setUp()
{
    CString text;
    HDC dc;
    int palettes, colorCount;
    MEMORYSTATUS memory;
    POSITION position;
    CView *view;
    DWORD threadId;
    BITMAPINFOHEADER *head;

    captions = new CObList(10);
    head = &frameInfo.head;
    head->biWidth = 0;
    head->biHeight = 0;
    instance = m_hInstance;
    mainWindow = m_pMainWnd->GetSafeHwnd();
    if (document) {
        position = document->GetFirstViewPosition();
        view = document->GetNextView(position);
        if (view) {
            window = view->m_hWnd;
            viewWindow = view;
        } else {
            window = m_pMainWnd->GetSafeHwnd();
            viewWindow = 0;
        }
    } else {
        window = m_pMainWnd->GetSafeHwnd();
        viewWindow = 0;
    }
    memset(&memory, 0, sizeof(memory));
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    physicalMemory = memory.dwTotalPhys;
    freePageFile = memory.dwAvailPageFile;
    text.LoadString(40002);
    if (memory.dwAvailPhys + memory.dwAvailPageFile < 16000000)
        ::MessageBox(window, text, programName, MB_ICONEXCLAMATION);
    dc = ::GetDC(0);
    palettes = GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE;
    if (palettes)
        colorCount = GetDeviceCaps(dc, SIZEPALETTE);
    else
        colorCount = GetDeviceCaps(dc, NUMCOLORS);
    ::ReleaseDC(0, dc);
    if (!palettes || colorCount != 256) {
        if (colorCount == 16) {
            text.LoadString(40001);
            ::MessageBox(window, text, programName, MB_ICONEXCLAMATION);
            ExitProcess(1);
        } else
            warnWrongColors();
        checkedColors = 1;
    }
    if (windowsVersion == 0x300) {
        winG = LoadLibrary("WING32.DLL");
        lpfnWinGBitBlt = (int (__stdcall *)(HDC, int, int, int, int, HDC, int, int))GetProcAddress((HINSTANCE)winG, "WinGBitBlt");
        lpfnWinGStretchBlt = (int (__stdcall *)(HDC, int, int, int, int, HDC, int, int, int, int))GetProcAddress((HINSTANCE)winG, "WinGStretchBlt");
        lpfnWinGCreateBitmap = GetProcAddress((HINSTANCE)winG, "WinGCreateBitmap");
        lpfnWinGRecommendDIBFormat = GetProcAddress((HINSTANCE)winG, "WinGRecommendDIBFormat");
        lpfnWinGCreateDC = GetProcAddress((HINSTANCE)winG, "WinGCreateDC");
        lpfnWinGSetDIBColorTable = GetProcAddress((HINSTANCE)winG, "WinGSetDIBColorTable");
    }
    if (windowsVersion >= 0x400) {
        winGFlag = 1;
        try {
            volatile char *screen = (volatile char *)0xa0000;
            *screen++;
        } catch (...) {
            winGFlag = 0;
        }
    }
    if (windowsVersion >= 0x350) {
        soundThreadHandle = ::CreateThread(0, 0, (LPTHREAD_START_ROUTINE)musicThread, 0, 0, &threadId);
        ::SetThreadPriority(soundThreadHandle, THREAD_PRIORITY_HIGHEST);
        SetThreadPriority(THREAD_PRIORITY_ABOVE_NORMAL);
    }
    if (windowsVersion != 0x350)
        findDisplayWindow();
    palettes = useDirect3D;
    displayDevices = findDirect3D();
    if (palettes)
        usedDirect3D = useDirect3D;
    gameMain();
    openCdAudio();
    lastTime = getTime();
    return 1;
}

BOOL CTRIApp::PumpMessage()
{
    int running = 1;

    releasedKeys.clearKeys();
    while (::PeekMessage(&m_msgCur, 0, 0, 0, PM_REMOVE)) {
        if (m_msgCur.message == WM_QUIT) {
            quitFlag = 1;
            if (m_pMainWnd)
                m_pMainWnd->SendMessage(WM_CLOSE);
            return FALSE;
        }
        if (m_msgCur.message != WM_KICKIDLE && !PreTranslateMessage(&m_msgCur)) {
            ::TranslateMessage(&m_msgCur);
            ::DispatchMessage(&m_msgCur);
        }
    }
    updateFilm();
    if (quitFlag && !levelRunning) {
        if (m_pMainWnd)
            m_pMainWnd->SendMessage(WM_CLOSE);
        else
            running = 0;
    }
    return running;
}

void CTRIApp::makeSquares()
{
    int i;

    for (i = 0; i < 512; i++)
        squares[i] = (i - 255) * (i - 255);
}

void CTRIApp::findDisplayWindow()
{
    CTRIWnd *child;
    BOOL maximized;

    if (m_pMainWnd->IsKindOf(RUNTIME_CLASS(CMainFrame))) {
        child = (CTRIWnd *)((CMDIFrameWnd *)m_pMainWnd)->MDIGetActive(&maximized);
        if (child && child->IsKindOf(RUNTIME_CLASS(CTRIWnd))) {
            child->openDisplay();
            displayDib = child->getDisplay();
            oldDisplayProc = (WNDPROC)::GetWindowLong(displayDib, GWL_WNDPROC);
            ::SetWindowLong(displayDib, GWL_WNDPROC, (LONG)displayDibProc);
            movieParent = displayDib;
        }
    }
}

void CTRIApp::addCaption(CTRIWnd *child)
{
    CCaption *caption = new CCaption;

    caption->set(child, 0);
    captions->InsertBefore(0, caption);
}

void CTRIApp::drawCaptions()
{
    CObList *list = captions;
    POSITION position = list->GetHeadPosition();
    int i;
    CCaption *caption;

    for (i = list->GetCount(); i > 0; i--) {
        caption = (CCaption *)list->GetNext(position);
        if (caption)
            caption->draw();
    }
}

void CTRIApp::v66(int)
{
}

void CTRIApp::setChecked(CWnd *dialog, int id, int on)
{
    CButton *button = (CButton *)dialog->GetDlgItem(id);

    if (button)
        button->SetCheck(on);
}

void CTRIApp::initListBox(CWnd *dialog, int id, char **items, int count, int first, int chosen)
{
    CListBox *list = (CListBox *)dialog->GetDlgItem(id);
    int i;

    if (list) {
        if (first < 0)
            list->ResetContent();
        for (i = 0; i < count; i++)
            if (first < 0)
                list->InsertString(-1, items[i]);
            else
                list->InsertString(first + i, items[i]);
        list->SetCurSel(chosen);
    }
}

int CTRIApp::isWindowHidden()
{
    return windowHidden;
}

int CTRIApp::readListBoxItem(CWnd *dialog, int id)
{
    int item = -1;
    CListBox *list = (CListBox *)dialog->GetDlgItem(id);

    if (list)
        item = list->GetCurSel();
    return item;
}

void CTRIApp::fillCombo(CWnd *dialog, int id, char **items, int count, int first, int chosen)
{
    CComboBox *combo = (CComboBox *)dialog->GetDlgItem(id);
    int i;

    if (combo) {
        if (first < 0)
            combo->ResetContent();
        for (i = 0; i < count; i++)
            if (first < 0)
                combo->InsertString(-1, items[i]);
            else
                combo->InsertString(first + i, items[i]);
        combo->SetCurSel(chosen);
    }
}

int CTRIApp::getComboItem(CWnd *dialog, int id)
{
    int item = -1;
    CComboBox *combo = (CComboBox *)dialog->GetDlgItem(id);

    if (combo)
        item = combo->GetCurSel();
    return item;
}

int CTRIApp::isChecked(CWnd *dialog, int id)
{
    int on = -1;
    CButton *button = (CButton *)dialog->GetDlgItem(id);

    if (button)
        on = button->GetCheck();
    return on;
}

void CTRIApp::setActive(int on)
{
    if (on) {
        SetThreadPriority(THREAD_PRIORITY_ABOVE_NORMAL);
        ::SetThreadPriority(soundThreadHandle, THREAD_PRIORITY_HIGHEST);
        soundOn();
    } else {
        soundOff();
        SetThreadPriority(THREAD_PRIORITY_LOWEST);
        ::SetThreadPriority(soundThreadHandle, THREAD_PRIORITY_LOWEST);
    }
}

/* 0: 320 by 200, 1: 320 by 400, 2: 640 by 480 */
void CTRIApp::setResolution(int wanted)
{
    switch (wanted) {
    case 0:
        if (resolution != wanted && fullScreen && (winGFlag || directDrawFlag))
            OnFullScreen();
        wideScreen = 0;
        gamePIXX = 320;
        gamePIXY = 200;
        break;
    case 1:
        if (resolution != wanted && fullScreen && (winGFlag || directDrawFlag))
            OnFullScreen();
        wideScreen = 0;
        gamePIXX = 320;
        gamePIXY = 400;
        break;
    case 2:
        if (resolution != wanted && fullScreen && winGFlag)
            OnFullScreen();
        wideScreen = 1;
        gamePIXX = 640;
        gamePIXY = 480;
        break;
    }
    resetWindow();
    resolution = wanted;
}

/* As in the header of Microsoft's display window */
inline BOOL DisplayDibWindowSetFmt(HWND hwnd, BITMAPINFO *info)
{
    COPYDATASTRUCT data;

    data.dwData = 0x400;
    data.cbData = sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD);
    if (!info)
        data.cbData = 0;
    data.lpData = info;
    return ::SendMessage(hwnd, WM_COPYDATA, 0, (LPARAM)&data);
}

/* 0: a window, 1: the main window fills the screen, 2: the screen itself, by DirectDraw or DisplayDib */
void CTRIApp::setDisplay(int display)
{
    CString text;
    int oldMode = displayMode, opened;
    CMainFrame *frame;

    if (oldMode == display)
        return;
    frame = (CMainFrame *)m_pMainWnd;
    if (frame && frame->isChanging())
        return;
    if (windowsVersion == 0x350 && (!displayDevices || !wideScreen) && display == 2)
        display = 0;
    switch (display) {
    case 0:
    case 1:
        if (directDrawFlag) {
            directDrawFlag = 0;
            frame->setChanging(1);
            stopDirectDraw();
            frame->forgetFullScreen();
            frame->setChanging(0);
        } else if (fullScreen)
            ::SendMessage(displayDib, 0x404, 0, 0);
        fullScreen = 0;
        if (frame) {
            if (display == 0) {
                if (frame->isFullScreen())
                    frame->leaveScreen();
                sizeWindow();
                frame->showAgain();
            } else if (!frame->isFullScreen()) {
                frame->fillScreen(1);
                frame->showAgain();
            }
            frame->hideEdge();
            frame->showAgain();
            window = getViewWindow();
            frame->DrawMenuBar();
        }
        displayMode = display;
        break;
    case 2:
        frame->fillScreen(1);
        frame->showAgain();
        if (titleShown == 1)
            deleteTitle();
        if (displayDevices && wideScreen) {
            frame->setChanging(1);
            opened = startDirectDraw();
            frame->setChanging(0);
            if (opened == 1) {
                directDrawFlag = 1;
                fullScreen = 1;
                clearFrame();
                theGame->showFrame();
                displayMode = display;
            } else {
                text.LoadString(50004);
                ::MessageBox(window, text, programName, MB_ICONEXCLAMATION);
                directDrawFlag = 0;
                fullScreen = 0;
            }
        } else {
            if (!DisplayDibWindowSetFmt(displayDib, (BITMAPINFO *)&frameInfo)) {
                frame->setChanging(1);
                opened = ::SendMessage(displayDib, 0x403, 0, 0);
                frame->setChanging(0);
                if (!opened) {
                    window = displayDib;
                    ::SetFocus(displayDib);
                    fullScreen = 1;
                    showFrame();
                    displayMode = display;
                } else {
                    ::SendMessage(displayDib, 0x404, 0, 0);
                    window = getViewWindow();
                    ::SetFocus(window);
                    ::MessageBox(0, "Error! Unable to start DisplayDIB Mode!  Program is aborting.", programName, 0);
                }
            } else
                ::MessageBox(0, "Error! Unable to start DisplayDIB Mode!  Program is aborting.", programName, 0);
        }
        break;
    }
    if (fullScreen)
        aspectRatio = 0;
    else
        aspectRatio = 1;
    if (oldMode == 2) {
        while (ShowCursor(TRUE) < 0)
            ;
        while (ShowCursor(FALSE) > -1)
            ;
        ShowCursor(TRUE);
        SetCursorPos(160, 100);
        ::SetCursor(arrowCursor);
    }
    redrawCockpit();
}

void CTRIApp::showFrame()
{
    RECT rect;
    unsigned char *oldBuffer;

    if (fullScreen) {
        m_pMainWnd->GetWindowRect(&rect);
        if (screenHeight != 480)
            SetCursorPos(rect.left + 160, rect.top + 100);
    }
    if (smack && moviePlaying == 1) {
        if (fullScreen == 1) {
            if (directDrawFlag) {
                showFilmDirect();
                return;
            }
            if (windowsVersion >= 0x400 && fullScreen && winGFlag) {
                oldBuffer = frameBuffer;
                frameBuffer = (unsigned char *)filmBits;
                if (screenHeight == 400)
                    showFilmTall();
                else
                    showFilmLow();
                frameBuffer = oldBuffer;
                return;
            }
        }
    }
    if (directDrawFlag)
        flipDirect3D();
    else if (windowsVersion >= 0x400 && fullScreen && winGFlag) {
        if (screenHeight == 400)
            copyTall();
        else
            memcpy((void *)0xa0000, frameBuffer, screenHeight * screenWidth);
    } else if (document && !quitFlag && viewWindow)
        viewWindow->RedrawWindow(0, 0, RDW_INVALIDATE | RDW_NOERASE | RDW_UPDATENOW);
}

CAboutDialog::CAboutDialog() : CDialog(100)
{
    credits = 0;
}

CAboutDialog::CAboutDialog(int which) : CDialog(100)
{
    credits = which;
}

void CAboutDialog::DoDataExchange(CDataExchange *exchange)
{
    DDX_Control(exchange, 1064, product);
}

BEGIN_MESSAGE_MAP(CAboutDialog, CDialog)
    ON_COMMAND(1000, OnCredits)
END_MESSAGE_MAP()

void CTRIApp::OnAppAbout()
{
    CAboutDialog dialog;

    dialog.DoModal();
}

void CTRIApp::resetIdleTime()
{
    idleTime = 0;
}

BOOL CTRIApp::OnIdle(LONG count)
{
    int now;

    CWinApp::OnIdle(count);
    if (quitFlag && !levelRunning && m_pMainWnd)
        m_pMainWnd->PostMessage(WM_QUIT);
    if (!atTitle)
        return TRUE;
    if (keys[44]) {
        keys[44] = 0;
        m_pMainWnd->PostMessage(2026);
    }
    if (keys[29] && keys[32]) {
        keys[32] = 0;
        m_pMainWnd->PostMessage(2027);
    }
    updateFilm();
    if (ready && appActive && showDemoFlag) {
        now = getTime();
        if (!idleTime)
            lastTime = now - 1;
        idleTime += now - lastTime;
        lastTime = now;
        if (demoDelay < idleTime * (1 / 18.0) && !demoPlaying && !levelRunning && showDemoFlag)
            m_pMainWnd->PostMessage(2024);
    } else
        idleTime = 0;
    return TRUE;
}

void CTRIApp::loadMenuBackground()
{
    if (!title) {
        if (!title && !(title = new CPicture)) {
            clearFrame();
            drawText("Low on memory...", 0, 0);
        } else {
            if (!titlePalette)
                titlePalette = new CPicturePalette;
            loadPalette("vga.act");
            title->load("splash.bmp", titlePalette, 10);
            titleShown = 1;
            setPalette();
        }
        showFrame();
    }
}

void CTRIApp::playTitleMusic()
{
    loadMod("sex.mod");
    startMusic();
    ::endBusy();
}

void CTRIApp::deleteTitle()
{
    if (title) {
        delete title;
        title = 0;
    }
    if (titlePalette) {
        delete titlePalette;
        titlePalette = 0;
    }
    titleShown = 0;
    pictureShown = 0;
}

void CTRIApp::OnUpdateMute(CCmdUI *item)
{
    if (!noSoundBoard && !movieOpen)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
    if (!soundFlag && !musicFlag)
        item->SetCheck(1);
    else
        item->SetCheck(0);
}

void CTRIApp::OnMute()
{
    if (!soundFlag && !musicFlag) {
        soundFlag = (muteFlag >> 8) & 255;
        musicFlag = muteFlag & 255;
        if (!levelRunning || frameTime)
            startMusic();
        soundOn();
    } else {
        stopMusic();
        muteFlag = ((soundFlag & 255) << 8) | (musicFlag & 255);
        musicFlag = 0;
        soundFlag = 0;
        soundOff();
    }
}

int CTRIApp::ExitInstance()
{
    if (inNetGame) {
        leaveNet();
        leftNetGame();
    }
    if (smackBuffer) {
        SmackBufferClose(smackBuffer);
        smackBuffer = 0;
    }
    if (smack) {
        SmackClose(smack);
        smack = 0;
    }
    movieParent = 0;
    if (appActive)
        setDisplay(0);
    writeIni();
    closeDirect3D();
    stopCd();
    if (captions) {
        delete captions;
        captions = 0;
    }
    deleteTitle();
    shutdownGame();
    deleteFrame();
    releasedKeys.release();
    ::DeleteObject(arrowCursor);
    arrowCursor = 0;
    return CWinApp::ExitInstance();
}

void CTRIApp::OnUpdateHighScores(CCmdUI *item)
{
    item->Enable(movieOpen == 0);
}

void CTRIApp::OnHighScores()
{
    ::MessageBox(0, "Application specific.  Override for correct functionality.", "High Scores", 0);
}

int CTRIApp::askQuit(int)
{
    int answer;

    {
        CDialog dialog(143, m_pMainWnd);

        answer = dialog.DoModal();
    }
    return answer == IDOK;
}

void CTRIApp::OnExit()
{
    if (!levelRunning) {
        if (!briefing)
            quitFlag = 1;
    } else if (m_pMainWnd)
        m_pMainWnd->SendMessage(WM_CLOSE);
    if (quitFlag) {
        closeHelp();
        if (movieOpen)
            closeMovie(window);
        if (m_pMainWnd)
            ((CMainFrame *)m_pMainWnd)->leaveScreen();
        beforeExit();
    }
}

void CTRIApp::OnUpdateFullScreen(CCmdUI *item)
{
    if (levelRunning) {
        if (preferredDisplay == 2)
            item->Enable(displayDevices);
        else
            item->Enable(TRUE);
    } else if (desktopWidth != 640 && !movieOpen)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
    if (movieOpen)
        item->Enable(FALSE);
}

int CTRIApp::isFullScreen()
{
    if (!levelRunning)
        return ((CMainFrame *)m_pMainWnd)->isFullScreen();
    return fullScreen;
}

void CTRIApp::OnFullScreen()
{
    int display;

    if (m_pMainWnd && ((CMainFrame *)m_pMainWnd)->isChanging())
        return;
    if (!levelRunning) {
        display = 1 - displayMode;
        if (display < 0 || display > 2)
            display = 1;
        setDisplay(display);
        return;
    }
    if (wasWindow && displayMode == 1) {
        wasWindow = 0;
        displayMode = 0;
    }
    switch (displayMode) {
    case 0:
        switch (preferredDisplay) {
        case 0:
            wideScreen = 0;
            gamePIXX = 320;
            gamePIXY = 200;
            break;
        case 1:
            wideScreen = 0;
            gamePIXX = 320;
            gamePIXY = 400;
            break;
        case 2:
            wideScreen = 1;
            gamePIXX = 640;
            gamePIXY = 480;
            break;
        }
        setScreenSize(gamePIXX, gamePIXY);
        setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
        renewBitmap();
        resizeWindow();
        setViewZoom();
        setDisplay(2);
        resolution = preferredDisplay;
        break;
    case 1:
        if (desktopWidth == 640) {
            switch (preferredDisplay) {
            case 0:
                wideScreen = 0;
                gamePIXX = 320;
                gamePIXY = 200;
                break;
            case 1:
                wideScreen = 0;
                gamePIXX = 320;
                gamePIXY = 400;
                break;
            case 2:
                wideScreen = 1;
                gamePIXX = 640;
                gamePIXY = 480;
                break;
            }
            resetWindow();
            setDisplay(2);
            resolution = preferredDisplay;
        } else
            setDisplay(0);
        break;
    case 2:
        toggleFullScreenMode();
        break;
    }
}

int CTRIApp::isTypedKey(MSG *message)
{
    int key = message->wParam;

    if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z'))
        return 1;
    switch (key) {
    case VK_BACK:
    case VK_TAB:
    case VK_RETURN:
    case VK_ESCAPE:
    case VK_SPACE:
        return 1;
    }
    return 0;
}

BOOL CTRIApp::PreTranslateMessage(MSG *message)
{
    int key;
    FILE *f;
    POSITION position;
    CView *view;
    RECT rect;

    switch (message->message) {
    case WM_QUIT:
        quitFlag = 1;
        break;
    case WM_KEYDOWN:
    case WM_DEADCHAR:
        key = (unsigned char)(message->lParam >> 16);
        keys[key] = 1;
        if (isTypedKey(message))
            bufferKey(typedKey(message->wParam));
        bufferScan(key);
        idleTime = 0;
        break;
    case WM_KEYUP:
        releasedKeys.add((unsigned char)(message->lParam >> 16));
        idleTime = 0;
        break;
    case WM_SYSCOMMAND:
        switch (message->wParam) {
        case SC_KEYMENU:
            return TRUE;
        case SC_SCREENSAVE:
        case SC_MONITORPOWER:
            if ((levelRunning && !attractMode && frameTime) || movieOpen)
                return FALSE;
            if (fullScreen)
                toggleFullScreenMode();
            break;
        }
        break;
    case 2024:
        playFirstDemo(0);
        return TRUE;
    case 2027:
        dumpViewSize();
        break;
    case 2029:
        message2029();
        break;
    case WM_SYSKEYDOWN:
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        if (levelRunning && fullScreen)
            wasWindow = 1;
        if (fullScreen)
            toggleFullScreenMode();
    case WM_MENUSELECT:
    case WM_MENUCHAR:
        idleTime = 0;
        if (movieOpen) {
            closeMovie(window);
            if (fullScreen)
                setMenuMode();
        }
        if (levelRunning && attractMode)
            keys[1] = 1;
        break;
    }
    return CWinThread::PreTranslateMessage(message);
}

void CTRIApp::soundOn()
{
}

void CTRIApp::soundOff()
{
}

void CTRIApp::playVideo(char *name)
{
    ::playVideo("", name);
}

void CTRIApp::message2029()
{
}

void CTRIApp::playFirstDemo(int)
{
    idleTime = 0;
}

void CTRIApp::nameCheats()
{
    CMenu *menu = GetMainWnd()->GetMenu();
    int i;

    if (menu) {
        menu = menu->GetSubMenu(6);
        if (menu)
            for (i = 0; i < 31; i++)
                menu->ModifyMenu(i, MF_BYPOSITION, menu->GetMenuItemID(i), cheatCodes[i]);
    }
}

void CTRIApp::OnUpdateCheat(CCmdUI *item)
{
    if (levelRunning)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
}

/* The commands of a menu with the 31 codes, which the game has no more. The names say what processCheatCodes does with the
   number; hover, afterburner, oscilloscope and turbo as in Fury3, as here they do nothing. Planet9 and Weapon2 do nothing here either:
   the case of the one is empty, and giveWeapon has none for 2. The map's order (1, 10 to 19, 2, 20 to 28, 3 to 9) shows that
   they were once only numbered, from 1 */
void CTRIApp::OnCheatInvincible()
{
    if (levelRunning == 1)
        processCheatCodes(0);
}

void CTRIApp::OnCheatPlanet1()
{
    if (levelRunning == 1)
        processCheatCodes(9);
}

void CTRIApp::OnCheatPlanet2()
{
    if (levelRunning == 1)
        processCheatCodes(10);
}

void CTRIApp::OnCheatPlanet3()
{
    if (levelRunning == 1)
        processCheatCodes(11);
}

void CTRIApp::OnCheatPlanet4()
{
    if (levelRunning == 1)
        processCheatCodes(12);
}

void CTRIApp::OnCheatPlanet5()
{
    if (levelRunning == 1)
        processCheatCodes(13);
}

void CTRIApp::OnCheatPlanet6()
{
    if (levelRunning == 1)
        processCheatCodes(14);
}

void CTRIApp::OnCheatPlanet7()
{
    if (levelRunning == 1)
        processCheatCodes(15);
}

void CTRIApp::OnCheatPlanet8()
{
    if (levelRunning == 1)
        processCheatCodes(16);
}

void CTRIApp::OnCheatPlanet9()
{
    if (levelRunning == 1)
        processCheatCodes(17);
}

void CTRIApp::OnCheatDispersionCannon()
{
    if (levelRunning == 1)
        processCheatCodes(18);
}

void CTRIApp::OnCheatShields()
{
    if (levelRunning == 1)
        processCheatCodes(1);
}

void CTRIApp::OnCheatWeapon2()
{
    if (levelRunning == 1)
        processCheatCodes(19);
}

void CTRIApp::OnCheatRapidFireLaser()
{
    if (levelRunning == 1)
        processCheatCodes(20);
}

void CTRIApp::OnCheatDeadOnMissile()
{
    if (levelRunning == 1)
        processCheatCodes(21);
}

void CTRIApp::OnCheatCruiseMissile()
{
    if (levelRunning == 1)
        processCheatCodes(22);
}

void CTRIApp::OnCheatViperMissile()
{
    if (levelRunning == 1)
        processCheatCodes(23);
}

void CTRIApp::OnCheatClusterMissile()
{
    if (levelRunning == 1)
        processCheatCodes(24);
}

void CTRIApp::OnCheatMirvMissile()
{
    if (levelRunning == 1)
        processCheatCodes(25);
}

void CTRIApp::OnCheatGuidedMirv()
{
    if (levelRunning == 1)
        processCheatCodes(26);
}

void CTRIApp::OnCheatFloatingMine()
{
    if (levelRunning == 1)
        processCheatCodes(27);
}

void CTRIApp::OnCheatNextLevel()
{
    if (levelRunning == 1)
        processCheatCodes(2);
}

void CTRIApp::OnCheatHover()
{
    if (levelRunning == 1)
        processCheatCodes(3);
}

void CTRIApp::OnCheatAfterburner()
{
    if (levelRunning == 1)
        processCheatCodes(4);
}

void CTRIApp::OnCheatOscilloscope()
{
    if (levelRunning == 1)
        processCheatCodes(5);
}

void CTRIApp::OnCheatTurbo()
{
    if (levelRunning == 1)
        processCheatCodes(6);
}

void CTRIApp::OnCheatFrameRate()
{
    if (levelRunning == 1)
        processCheatCodes(7);
}

void CTRIApp::OnCheatWeapons()
{
    if (levelRunning == 1)
        processCheatCodes(8);
}

void CTRIApp::dumpViewSize()
{
    POSITION position;
    CView *view;
    RECT rect;
    FILE *f = fopen("tridump.dbg", "wt");

    if (f) {
        if (document) {
            position = document->GetFirstViewPosition();
            view = document->GetNextView(position);
            if (view) {
                view->GetClientRect(&rect);
                fprintf(f, "View rectangle is %d wide and %d tall\n", rect.right - rect.left, rect.bottom - rect.top);
            }
        }
        fclose(f);
    }
}

void CTRIApp::OnUpdateExit(CCmdUI *item)
{
    if (!briefing)
        item->Enable(TRUE);
    else
        item->Enable(FALSE);
}

void CTRIApp::askOptions(int page)
{
    CPageGame *game;
    CPageGraphics *graphics;
    CPageSound *sound;
    CPageControls *controls;
    CTRIProperties *sheet;
    int oldDisplay, oldDouble, oldDirect3D, newDirect3D;

    game = new CPageGame;
    graphics = new CPageGraphics;
    sound = new CPageSound;
    controls = new CPageControls;
    sheet = new CTRIProperties(10000, 0, page);
    CString text;
    oldDisplay = preferredDisplay;
    oldDouble = pixelDoubleBlit;
    oldDirect3D = useDirect3D;
    sheet->AddPage(game);
    sheet->AddPage(graphics);
    sheet->AddPage(sound);
    sheet->AddPage(controls);
    sheet->DoModal();
    waitNoKey();
    delete sheet;
    delete game;
    delete graphics;
    delete sound;
    delete controls;
    if (oldDisplay != preferredDisplay || oldDouble != pixelDoubleBlit) {
        sizeWindow();
        makeFrame(screenWidth, screenHeight);
    }
    if (useDirect3D != oldDirect3D) {
        newDirect3D = useDirect3D;
        useDirect3D = oldDirect3D;
        closeDirect3D();
        useDirect3D = newDirect3D;
        findDirect3D();
        if (!useDirect3D && newDirect3D) {
            text.LoadString(50002);
            m_pMainWnd->MessageBox(text);
        }
    }
    writeIni();
}

void CTRIApp::OnOptions()
{
    askOptions(0);
}

void CTRIApp::OnUpdateOptions(CCmdUI *item)
{
    item->Enable(TRUE);
}

/* Makes the window as large as the picture that the options ask for, in the middle of the screen */
void CTRIApp::sizeWindow()
{
    CRect inside, outside;
    int canResize, x, y, width, desktopWide, height;
    CRect desktop;

    ::GetWindowRect(::GetDesktopWindow(), &desktop);
    desktopWide = desktop.Width();
    if (m_pMainWnd) {
        canResize = !((CMainFrame *)m_pMainWnd)->isFullScreen() && desktopWide > 640;
        m_pMainWnd->GetWindowRect(&outside);
        m_pMainWnd->GetClientRect(&inside);
    }
    switch (preferredDisplay) {
    case 0:
        if (pixelDoubleBlit) {
            width = outside.Width() - inside.Width() + 640;
            height = outside.Height() - inside.Height() + 480;
        } else {
            width = outside.Width() - inside.Width() + 640;
            height = outside.Height() - inside.Height() + 480;
        }
        x = (desktop.Width() - width) / 2;
        y = (desktop.Height() - height) / 2;
        if (canResize)
            m_pMainWnd->SetWindowPos(0, x, y, width, height, SWP_NOZORDER);
        gamePIXX = 320;
        gamePIXY = 200;
        wideScreen = 0;
        break;
    case 1:
        width = outside.Width() - inside.Width() + 640;
        height = outside.Height() - inside.Height() + 480;
        x = (desktop.Width() - width) / 2;
        y = (desktop.Height() - height) / 2;
        if (canResize)
            m_pMainWnd->SetWindowPos(0, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
        wideScreen = 0;
        gamePIXX = 320;
        gamePIXY = 400;
        break;
    case 2:
        width = outside.Width() - inside.Width() + 640;
        height = outside.Height() - inside.Height() + 480;
        x = (desktop.Width() - width) / 2;
        y = (desktop.Height() - height) / 2;
        if (canResize)
            m_pMainWnd->SetWindowPos(0, x, y, width, height, SWP_NOZORDER);
        wideScreen = 1;
        gamePIXX = 640;
        gamePIXY = 480;
        break;
    default:
        width = outside.Width() - inside.Width() + 640;
        height = outside.Height() - inside.Height() + 480;
        x = (desktop.Width() - width) / 2;
        y = (desktop.Height() - height) / 2;
        if (canResize)
            m_pMainWnd->SetWindowPos(0, x, y, width, height, SWP_NOZORDER);
        gamePIXX = 320;
        gamePIXY = 400;
        wideScreen = 0;
        break;
    }
    setScreenSize(gamePIXX, gamePIXY);
    setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
    renewBitmap();
    resizeWindow();
    setViewZoom();
    if (m_pMainWnd && desktopWide == 640)
        setDisplay(1);
    else
        m_pMainWnd->SetWindowPos(&CWnd::wndTop, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
}

void CTRIApp::OnUpdateSizeWindow(CCmdUI *item)
{
    item->Enable(TRUE);
}

void CTRIApp::getTitle(CPicture **picture, CPicturePalette **colors)
{
    *picture = title;
    *colors = titlePalette;
}

void CTRIApp::getWindowSize(int *width, int *height)
{
    CRect rect;

    if (m_pMainWnd) {
        m_pMainWnd->GetClientRect(&rect);
        *width = rect.Width();
        *height = rect.Height();
    } else {
        *width = 0;
        *height = 0;
    }
}

int CTRIApp::ignoresMessages()
{
    return 0;
}

void CTRIApp::clearPlayers()
{
    leftNetGame();
}

void CTRIApp::leftNetGame()
{
}

void CTRIApp::removePlayer(int)
{
}

void CTRIApp::v88()
{
}

void CTRIApp::sessionLost()
{
}

void CTRIApp::OnHostGame()
{
    hosting = 1;
    inNetGame = 1;
    atTitle = 0;
    netStart();
    hostGame();
    netEnd();
    inNetGame = 0;
    hosting = 0;
    atTitle = 1;
}

void CTRIApp::OnUpdateHostGame(CCmdUI *item)
{
    item->Enable(atTitle && !movieOpen);
}

void CTRIApp::OnJoinGame()
{
    hosting = 0;
    inNetGame = 1;
    atTitle = 0;
    netStart();
    joinGame();
    netEnd();
    inNetGame = 0;
    atTitle = 1;
}

void CTRIApp::OnUpdateJoinGame(CCmdUI *item)
{
    item->Enable(atTitle && !movieOpen);
}

int CTRIApp::hostGame()
{
    int answer = IDCANCEL, result;

    if (askPilot(1)) {
        CHostDialog dialog(0);

        answer = dialog.DoModal();
        if (answer == IDOK && joinedGame) {
            result = waitAsHost();
            playNet(result);
            leaveNet();
        }
    }
    return answer == IDOK;
}

int CTRIApp::joinGame()
{
    int answer = IDCANCEL, result;
    CString text;

    if (askPilot(2)) {
        CJoinDialog dialog(0);

        answer = dialog.DoModal();
        if (answer == IDOK && joinedGame) {
            if (askSession()) {
                result = waitAsGuest();
                if (result != 2)
                    playNet(result);
                else {
                    text.LoadString(50003);
                    m_pMainWnd->MessageBox(text);
                }
            }
            leaveNet();
        }
    }
    return answer == IDOK;
}

int CTRIApp::waitAsHost()
{
    return 2;
}

int CTRIApp::askSession()
{
    int answer;

    {
        CSessionDialog dialog(0);

        answer = dialog.DoModal();
    }
    return answer == IDOK;
}

int CTRIApp::waitAsGuest()
{
    return 2;
}

int CTRIApp::askPilot(int)
{
    return 0;
}

int CTRIApp::acceptPlayer(int)
{
    return 1;
}

void CTRIApp::addPlayer(NETPLAYER *)
{
}

void CTRIApp::playNet(int)
{
}

void CTRIApp::playMusic()
{
    startMusic();
}

CDocument *CTRIApp::getDocument()
{
    return document;
}

CDocument *CTRIApp::openDocument()
{
    CDocument *opened = 0;

    if (documentTemplate) {
        opened = documentTemplate->CreateNewDocument();
        if (opened)
            documentTemplate->openView();
    }
    return opened;
}

void CTRIApp::addTemplates()
{
    CTRIDocTemplate *docTemplate = new CTRIDocTemplate(129, RUNTIME_CLASS(CTRIDoc), RUNTIME_CLASS(CTRIWnd), RUNTIME_CLASS(CTRIView));

    AddDocTemplate(docTemplate);
    documentTemplate = docTemplate;
}

int CTRIApp::v76()
{
    return 0;
}

int CTRIApp::v77()
{
    return 0;
}

void CTRIApp::v73()
{
}

void CTRIApp::v72(int)
{
}

void CTRIApp::v74(int)
{
}

void CTRIApp::v75(int)
{
}

void CTRIApp::v78()
{
}

void CTRIApp::viewClosed()
{
    window = 0;
    viewWindow = 0;
}

void CTRIApp::viewMade(CWnd *frame)
{
    POSITION position;
    CView *view;

    if (document) {
        position = document->GetFirstViewPosition();
        view = document->GetNextView(position);
        if (view) {
            viewWindow = view;
            window = view->m_hWnd;
        } else {
            window = m_pMainWnd->GetSafeHwnd();
            viewWindow = 0;
        }
        if (view->IsKindOf(RUNTIME_CLASS(CTRIView))) {
            if (displayDib)
                ::SendMessage(displayDib, 0x402, 0, 0);
            findDisplayWindow();
        }
    } else {
        window = m_pMainWnd->GetSafeHwnd();
        viewWindow = 0;
    }
    frame->RedrawWindow(0, 0, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

int CTRIApp::useCommandLine(CTRICommandLine *)
{
    return 0;
}

CWnd *CTRIApp::getMainWindow()
{
    return m_pMainWnd;
}

void CTRIApp::start()
{
    if (m_pMainWnd) {
        loadMenuBackground();
        playTitleMusic();
        sizeWindow();
        OnFullScreen();
        if (windowHidden) {
            m_pMainWnd->ShowWindow(m_nCmdShow);
            m_pMainWnd->UpdateWindow();
        }
        if (document && document->IsKindOf(RUNTIME_CLASS(CTRIDoc)))
            ((CTRIDoc *)document)->restoreGame();
    }
}

void CTRIApp::loseFocus(CWnd *)
{
}

BOOL CAboutDialog::OnInitDialog()
{
    CString format;
    char text[256];

    CDialog::OnInitDialog();
    readRegistryText("SOFTWARE\\Microsoft\\Games\\Hellbender", "ProductID", "", productId, 100);
    format.LoadString(50000);
    sprintf(text, format, productOwner, productId);
    product.SetWindowText(text);
    return TRUE;
}

void CAboutDialog::OnCredits()
{
    EndDialog(0);
    if (credits) {
        CCreditsDialog dialog(0);

        dialog.DoModal();
    } else {
        CDialog dialog(153, 0);

        dialog.DoModal();
    }
}

CTRICommandLine::CTRICommandLine()
{
    address[0] = 0;
    wasOption = 0;
    lobbyKind = 0;
}

void CTRICommandLine::ParseParam(const char *text, BOOL option, BOOL)
{
    if (option) {
        if (!strncmp(text, "J:", 2) || !strncmp(text, "j:", 2)) {
            unused = 1;
            wasOption = 0;
            lobbyKind = 2;
            if (strlen(text) > 2)
                strcpy(address, text + 2);
            else
                address[0] = 0;
        } else if (!lstrcmp(text, "H") || !lstrcmp(text, "h")) {
            lobbyKind = 1;
            wasOption = 0;
        }
    } else {
        if (!wasOption) {
            m_strFileName = text;
            m_nShellCommand = FileOpen;
        }
        wasOption = 0;
    }
}

void CTRIApp::OnUpdateAppAbout(CCmdUI *item)
{
    item->Enable(!movieOpen);
}

void CTRIApp::closeHelp()
{
}
