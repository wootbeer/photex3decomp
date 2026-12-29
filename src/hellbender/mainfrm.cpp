/* The main window, which can become as large as the screen */
#include "stdafx.h"
#include <mmsystem.h>

extern "C" {
extern int windowsVersion, movieOpen, fullScreen, appActive, titleShown, frameTime, briefing, musicStarted;
extern int musicWasStarted, hadSound, hadMusic;
int openSoundDevice(void);
void closeSoundDevice(void);
void displayMessage(char *text, int time);
void toggleFullScreenMode(void);
int playMovie(HWND window, int resume);
void showCursorAgain(void);
void restartCdTrack(void);
}

/* Styles of the main window and of the area in it, with and without a border */
#define STYLE_FULL (WS_POPUP | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define CLIENT_STYLE (WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | 1)
#define FRAME_FLAGS (SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE | SWP_NOSIZE)

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

/* AppWizard's tool bar and status bar. The window has neither */
static UINT buttons[] = {
    ID_FILE_NEW, ID_FILE_OPEN, ID_FILE_SAVE, ID_SEPARATOR, ID_EDIT_CUT, ID_EDIT_COPY, ID_EDIT_PASTE, ID_SEPARATOR,
    ID_FILE_PRINT, ID_APP_ABOUT, ID_CONTEXT_HELP
};
static UINT indicators[] = { ID_SEPARATOR, ID_INDICATOR_CAPS, ID_INDICATOR_NUM, ID_INDICATOR_SCRL };

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
    ON_WM_CREATE()
    ON_COMMAND(ID_WINDOW_NEW, OnWindowNew)
    ON_WM_ACTIVATEAPP()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
    ON_WM_CLOSE()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_ERASEBKGND()
    ON_WM_MOUSEACTIVATE()
    ON_WM_MEASUREITEM()
    ON_WM_DRAWITEM()
    ON_WM_MENUCHAR()
    ON_WM_HELPINFO()
    ON_COMMAND(ID_HELP, OnHelp)
    ON_COMMAND(ID_HELP_INDEX, OnHelpIndex)
    ON_COMMAND(ID_HELP_USING, OnHelpUsing)
    ON_COMMAND(ID_CONTEXT_HELP, OnContextHelp)
    ON_COMMAND(ID_DEFAULT_HELP, OnHelpIndex)
END_MESSAGE_MAP()

CMainFrame::CMainFrame()
{
    changeDisplay = 0;
    fillsScreen = 0;
    unused1 = 0;
    modeChanged = 0;
    changing = 0;
    maximized = 0;
    unused2 = 0;
}

CMainFrame::~CMainFrame()
{
}

int CMainFrame::OnCreate(CREATESTRUCT *create)
{
    create->cx = 642;
    create->cy = 482;
    create->x = -1;
    create->y = -1;
    if (CMDIFrameWnd::OnCreate(create) == -1)
        return -1;
    if (windowsVersion >= 0x400)
        changeDisplay = (LONG (WINAPI *)(DEVMODE *, DWORD))GetProcAddress(GetModuleHandle("user32.dll"), "ChangeDisplaySettingsA");
    unused2 = 0;
    return 0;
}

/* A second window for the document. No menu has it */
void CMainFrame::OnWindowNew()
{
    CMDIChildWnd *active = MDIGetActive();
    CDocument *document;

    if (active && (document = active->GetActiveDocument()) != 0) {
        CDocTemplate *docTemplate = document->GetDocTemplate();
        CFrameWnd *frame = docTemplate->CreateNewFrame(document, active);

        if (frame) {
            docTemplate->InitialUpdateFrame(frame, document);
            theGame->addCaption((CTRIWnd *)frame);
        }
    } else
        AfxMessageBox(AFX_IDP_COMMAND_FAILURE);
}

/* Another program comes to the front, or this one comes back */
void CMainFrame::OnActivateApp(BOOL active, HTASK task)
{
    if (changing)
        return;
    if (!active) {
        if (movieOpen)
            closeMovie(window);
        if (fullScreen)
            toggleFullScreenMode();
        filledScreen = fillsScreen;
        if (appActive) {
            if (appActive && levelRunning && frameTime && !inNetGame) {
                keys[25] = 1;
                frameTime = 0;
            }
            if (!movieOpen) {
                musicWasStarted = musicStarted;
                stopMusic();
                hadSound = soundFlag;
                hadMusic = musicFlag;
                closeSoundDevice();
            }
        }
        appActive = 0;
        theGame->setActive(active);
    } else {
        if (keys[25]) {
            keys[25] = 0;
            displayMessage(0, 65536);
        }
        if (!appActive) {
            if (!movieOpen) {
                soundFlag = hadSound;
                musicFlag = hadMusic;
                openSoundDevice();
                if (musicWasStarted)
                    startMusic();
            } else
                playMovie(window, 1);
            appActive = 1;
            theGame->setActive(active);
            if (!filledScreen && desktopWidth == 640 && !isFullScreen())
                theGame->setDisplay(1);
        }
        theGame->resetIdleTime();
    }
    CMDIFrameWnd::OnActivateApp(active, task);
}

void CMainFrame::OnLButtonDown(UINT flags, CPoint point)
{
    showCursorAgain();
    CMDIFrameWnd::OnLButtonDown(flags, point);
}

void CMainFrame::OnRButtonDown(UINT flags, CPoint point)
{
    showCursorAgain();
    CMDIFrameWnd::OnRButtonDown(flags, point);
}

BOOL CMainFrame::PreTranslateMessage(MSG *message)
{
    switch (message->message) {
    case WM_SYSKEYDOWN:
    case WM_MENUSELECT:
    case WM_MENUCHAR:
    case WM_MBUTTONDOWN:
        showCursorAgain();
        break;
    }
    return CMDIFrameWnd::PreTranslateMessage(message);
}

/* Asks first when a game runs */
void CMainFrame::OnClose()
{
    BOOL running = levelRunning;

    if (running)
        running = appActive;
    if (!running) {
        quitFlag = 1;
        if (briefing)
            return;
        if (movieOpen) {
            closeMovie(window);
            return;
        }
        if (isFullScreen())
            leaveScreen();
        quitFlag = 0;
        theGame->beforeClose();
        theGame->closeHelp();
        quitFlag = 1;
        CMDIFrameWnd::OnClose();
    } else if (theGame->askQuit(1)) {
        theGame->beforeClose();
        theGame->closeHelp();
        quitFlag = 1;
        if (isFullScreen())
            leaveScreen();
        CMDIFrameWnd::OnClose();
    }
}

void CMainFrame::OnUpdateFrameTitle(BOOL add)
{
}

void CMainFrame::showAgain()
{
    int oldChanging = changing;

    setChanging(1);
    ShowWindow(SW_HIDE);
    ShowWindow(SW_SHOW);
    setChanging(oldChanging);
}

void CMainFrame::forgetFullScreen()
{
    fillsScreen = 0;
}

void CMainFrame::OnSize(UINT type, int width, int height)
{
    if (type == SIZE_MINIMIZED && isFullScreen()) {
        leaveScreen();
        hideEdge();
        maximized = 1;
    }
    CMDIFrameWnd::OnSize(type, width, height);
    if ((type == SIZE_MAXIMIZED || type == SIZE_RESTORED) && maximized == 1) {
        fillScreen(1);
        maximized = 0;
        showAgain();
    }
    fitView();
}

int CMainFrame::isChanging()
{
    return changing;
}

/* Takes the sunken border away from the area for the game's window */
void CMainFrame::hideEdge()
{
    if (windowsVersion >= 0x400) {
        LONG style = GetWindowLong(m_hWndMDIClient, GWL_STYLE);
        LONG exStyle = GetWindowLong(m_hWndMDIClient, GWL_EXSTYLE);

        if (style != CLIENT_STYLE || exStyle) {
            ::RedrawWindow(m_hWndMDIClient, 0, 0, RDW_INVALIDATE | RDW_ALLCHILDREN);
            SetWindowLong(m_hWndMDIClient, GWL_STYLE, CLIENT_STYLE);
            SetWindowLong(m_hWndMDIClient, GWL_EXSTYLE, 0);
            ::SetWindowPos(m_hWndMDIClient, 0, 0, 0, 0, 0, FRAME_FLAGS | SWP_NOCOPYBITS);
        }
    }
}

void CMainFrame::showEdge()
{
    if (windowsVersion >= 0x400) {
        LONG style = GetWindowLong(m_hWndMDIClient, GWL_STYLE);
        LONG exStyle = GetWindowLong(m_hWndMDIClient, GWL_EXSTYLE);

        if (style != CLIENT_STYLE || exStyle != WS_EX_CLIENTEDGE) {
            ::RedrawWindow(m_hWndMDIClient, 0, 0, RDW_INVALIDATE | RDW_ALLCHILDREN);
            SetWindowLong(m_hWndMDIClient, GWL_STYLE, CLIENT_STYLE);
            SetWindowLong(m_hWndMDIClient, GWL_EXSTYLE, WS_EX_CLIENTEDGE);
            ::SetWindowPos(m_hWndMDIClient, 0, 0, 0, 0, 0, FRAME_FLAGS | SWP_NOCOPYBITS);
        }
    }
}

/* The game's window fills this one */
void CMainFrame::fitView()
{
    CDocument *document = theGame->getDocument();
    POSITION position;
    CView *view;
    CFrameWnd *frame;
    CRect rect;
    int height, width;

    if (document) {
        position = document->GetFirstViewPosition();
        view = document->GetNextView(position);
        if (view) {
            GetClientRect(&rect);
            width = rect.Width();
            height = rect.Height();
            frame = view->GetParentFrame();
            frame->SetWindowPos(0, -1, -1, width + 3, height + 3, SWP_NOZORDER);
            if (isFullScreen())
                hideEdge();
        }
    }
}

void CMainFrame::fillScreen(int changeMode)
{
    CRect screen;
    int width;
    DEVMODE mode;

    if (changing)
        return;
    ::GetWindowRect(::GetDesktopWindow(), &screen);
    width = screen.Width();
    if (!isFullScreen()) {
        HWND window;

        changing = 1;
        ShowWindow(SW_HIDE);
        style = STYLE_FULL;
        exStyle = WS_EX_WINDOWEDGE | WS_EX_ACCEPTFILES;
        clientStyle = CLIENT_STYLE;
        clientExStyle = WS_EX_CLIENTEDGE;
        window = GetSafeHwnd();
        changeExStyle(window, WS_EX_WINDOWEDGE | WS_EX_ACCEPTFILES, 0, 0);
        changeStyle(window, style, WS_POPUP, SWP_FRAMECHANGED);
        mode.dmSize = sizeof mode;
        mode.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
        mode.dmPelsWidth = 640;
        mode.dmPelsHeight = 480;
        if (changeMode && changeDisplay && width != 640)
            if (!changeDisplay(&mode, 4))
                modeChanged = 1;
        SetWindowPos(&wndTop, -1, -1, 642, 482, 0);
        hideEdge();
        if (theGame->isWindowHidden())
            ShowWindow(SW_HIDE);
        fillsScreen = 1;
        changing = 0;
    } else
        SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

void CMainFrame::leaveScreen()
{
    CRect screen, rect, client;
    int x, height, width, y;
    HWND window;

    if (changing)
        return;
    ::GetWindowRect(::GetDesktopWindow(), &screen);
    if (modeChanged) {
        changing = 1;
        ShowWindow(SW_HIDE);
        style = WS_POPUP | WS_CLIPSIBLINGS | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        exStyle = 0;
        clientStyle = CLIENT_STYLE;
        clientExStyle = WS_EX_CLIENTEDGE;
        if (modeChanged && !changeDisplay(0, 4))
            modeChanged = 0;
        fillsScreen = 0;
        window = GetSafeHwnd();
        changeExStyle(window, 0, exStyle, 0);
        changeStyle(window, WS_POPUP | WS_VISIBLE, style, SWP_FRAMECHANGED);
        changeExStyle(m_hWndMDIClient, 0, clientExStyle, 0);
        changeStyle(m_hWndMDIClient, 0, clientStyle, SWP_FRAMECHANGED);
        UpdateWindow();
        hideEdge();
        ::GetWindowRect(::GetDesktopWindow(), &screen);
        GetWindowRect(&rect);
        GetClientRect(&client);
        width = 640 - client.Width() + rect.Width();
        height = 480 - client.Height() + rect.Height();
        x = (screen.Width() - width) / 2;
        y = (screen.Height() - height) / 2;
        SetWindowPos(&wndNoTopMost, x, y, width, height, SWP_SHOWWINDOW);
        changing = 0;
    } else
        fillsScreen = 0;
}

void CMainFrame::v66()
{
}

void CMainFrame::v67()
{
}

void CMainFrame::setChanging(int on)
{
    changing = on;
}

int CMainFrame::isFullScreen()
{
    CRect screen;
    int width, full;

    ::GetWindowRect(::GetDesktopWindow(), &screen);
    width = screen.Width();
    full = fillsScreen;
    if (full && width != 640)
        full = 0;
    return full;
}

int CMainFrame::v75()
{
    return unused1;
}

int CMainFrame::changeLong(HWND hwnd, int index, DWORD remove, DWORD add, UINT flags)
{
    DWORD oldStyle = GetWindowLong(hwnd, index), newStyle;

    newStyle = oldStyle & ~remove | add;
    if (newStyle == oldStyle)
        return 0;
    SetWindowLong(hwnd, index, newStyle);
    if (flags)
        ::SetWindowPos(hwnd, 0, 0, 0, 0, 0, flags | SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    return 1;
}

int CMainFrame::changeStyle(HWND hwnd, DWORD remove, DWORD add, UINT flags)
{
    return changeLong(hwnd, GWL_STYLE, remove, add, flags);
}

int CMainFrame::changeExStyle(HWND hwnd, DWORD remove, DWORD add, UINT flags)
{
    return changeLong(hwnd, GWL_EXSTYLE, remove, add, flags);
}

void CMainFrame::OnGetMinMaxInfo(MINMAXINFO *info)
{
    CRect rect, client;
    int width, height;

    GetWindowRect(&rect);
    GetClientRect(&client);
    width = 640 - client.Width() + rect.Width();
    height = 480 - client.Height() + rect.Height();
    info->ptMaxSize.x = width;
    info->ptMaxSize.y = height;
    info->ptMinTrackSize.x = width;
    info->ptMinTrackSize.y = height;
    info->ptMaxTrackSize.x = width;
    info->ptMaxTrackSize.y = height;
    CMDIFrameWnd::OnGetMinMaxInfo(info);
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT &create)
{
    create.style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    create.cx = 640;
    create.cy = 480;
    return CMDIFrameWnd::PreCreateWindow(create);
}

LRESULT CMainFrame::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_SYSCOMMAND:
        if (levelRunning && (wParam == SC_MONITORPOWER || wParam == SC_SCREENSAVE))
            return 0;
        break;
    case WM_DISPLAYCHANGE:
        if (!changing) {
            desktopWidth = LOWORD(lParam);
            if (fillsScreen && !isFullScreen())
                leaveScreen();
            ShowWindow(SW_MINIMIZE);
        }
        break;
    case WM_MDISETMENU:
        MDISetMenu(CMenu::FromHandle((HMENU)wParam), CMenu::FromHandle((HMENU)lParam));
        break;
    case MM_MCINOTIFY:
        if (wParam == MCI_NOTIFY_SUCCESSFUL)
            restartCdTrack();
        break;
    }
    return CMDIFrameWnd::WindowProc(message, wParam, lParam);
}

BOOL CMainFrame::OnEraseBkgnd(CDC *dc)
{
    if (!titleShown) {
        if (!levelRunning) {
            CRect rect;

            GetClientRect(&rect);
            CBrush brush((COLORREF)0), *oldBrush = dc->SelectObject(&brush);

            dc->Rectangle(&rect);
            dc->SelectObject(oldBrush);
            return TRUE;
        }
    }
    return TRUE;
}

void CMainFrame::v71(int)
{
}

int CMainFrame::OnMouseActivate(CWnd *desktop, UINT hitTest, UINT message)
{
    return CMDIFrameWnd::OnMouseActivate(desktop, hitTest, message);
}

/* What is left of menus that the program drew itself */
void CMainFrame::v76(int)
{
    CMenu menu;
    CString text;
}

/* Divides a menu's text at the letter with the line under it, and measures it. Nothing calls it */
void CMainFrame::splitMenuText(CDC *dc, char *text, char *plain, int *key, int *left, int *height, int *width)
{
    int i, count;
    char *mark = strchr(text, '&');
    SIZE size;
    TEXTMETRIC metric;

    if (mark) {
        count = mark - text;
        plain[0] = 0;
        strncpy(plain, text, count);
        plain[count] = 0;
        strcat(plain, mark + 1);
        *left = 0;
        *height = 0;
        for (i = 0; i < count; i++) {
            ::GetTextExtentPoint(dc->m_hAttribDC, plain + i, 1, &size);
            *left += size.cx;
        }
        ::GetTextExtentPoint(dc->m_hAttribDC, plain + count, 1, &size);
        *height = size.cy;
        *width = size.cx;
        if (::GetTextMetrics(dc->m_hAttribDC, &metric))
            *height = metric.tmAscent + 1;
        *key = plain[count];
    } else {
        strcpy(plain, text);
        *key = 0;
        *left = 0;
        *height = 0;
        *width = 0;
    }
}

void CMainFrame::OnMeasureItem(int id, MEASUREITEMSTRUCT *item)
{
    CString text;

    CMDIFrameWnd::OnMeasureItem(id, item);
}

void CMainFrame::OnDrawItem(int id, DRAWITEMSTRUCT *item)
{
    CDC dc;
    CString text;

    CMDIFrameWnd::OnDrawItem(id, item);
}

BOOL CMainFrame::LoadFrame(UINT id, DWORD style, CWnd *parent, CCreateContext *context)
{
    return CMDIFrameWnd::LoadFrame(id, style, parent, context);
}

LRESULT CMainFrame::OnMenuChar(UINT letter, UINT flags, CMenu *menu)
{
    CString text;
    CMenu item;
    CDC dc;

    return CMDIFrameWnd::OnMenuChar(letter, flags, menu);
}

BOOL CMainFrame::OnHelpInfo(HELPINFO *info)
{
    return CMDIFrameWnd::OnHelpInfo(info);
}

void CMainFrame::OnHelp()
{
    if (!movieOpen) {
        if (fullScreen)
            toggleFullScreenMode();
        theGame->WinHelp(0, HELP_FINDER);
    }
}
