/* The window that the view lies in */
#include "stdafx.h"

IMPLEMENT_DYNCREATE(CTRIWnd, CMDIChildWnd)

CTRIWnd::CTRIWnd()
{
}

CTRIWnd::~CTRIWnd()
{
}

void CTRIWnd::openDisplay()
{
    CWnd *view = GetTopWindow();

    if (view && view->IsKindOf(RUNTIME_CLASS(CTRIView)))
        ((CTRIView *)view)->openDisplay();
}

HWND CTRIWnd::getDisplay()
{
    HWND display = 0;
    CWnd *view = GetTopWindow();

    if (view && view->IsKindOf(RUNTIME_CLASS(CTRIView)))
        display = ((CTRIView *)view)->getDisplay();
    return display;
}

BEGIN_MESSAGE_MAP(CTRIWnd, CMDIChildWnd)
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_GETMINMAXINFO()
    ON_WM_SIZE()
END_MESSAGE_MAP()

BOOL CTRIWnd::OnEraseBkgnd(CDC *dc)
{
    return TRUE;
}

BOOL CTRIWnd::PreCreateWindow(CREATESTRUCT &how)
{
    how.style = WS_CHILD | WS_VISIBLE;
    how.dwExStyle = WS_EX_MDICHILD;
    how.x = -2;
    how.y = -2;
    switch (preferredDisplay) {
    case 1:
        how.cx = 640;
        how.cy = 400;
        break;
    case 2:
        how.cx = 640;
        how.cy = 480;
        break;
    default:
        how.cx = 640;
        how.cy = 400;
        break;
    }
    theGame->getWindowSize(&how.cx, &how.cy);
    how.cx += 4;
    how.cy += 2;
    return CMDIChildWnd::PreCreateWindow(how);
}

void CTRIWnd::OnPaint()
{
    Default();
}

void CTRIWnd::OnGetMinMaxInfo(MINMAXINFO *sizes)
{
    CMDIChildWnd::OnGetMinMaxInfo(sizes);
    sizes->ptMaxPosition.x = -1;
    sizes->ptMaxPosition.y = -1;
    switch (preferredDisplay) {
    case 1:
        sizes->ptMaxSize.x = 640;
        sizes->ptMaxSize.y = 400;
        break;
    case 2:
        sizes->ptMaxSize.x = 640;
        sizes->ptMaxSize.y = 480;
        break;
    default:
        sizes->ptMaxSize.x = 640;
        sizes->ptMaxSize.y = 400;
        break;
    }
}

void CTRIWnd::OnSize(UINT how, int width, int height)
{
    CMDIChildWnd::OnSize(how, width, height);
}

void CTRIWnd::OnUpdateFrameMenu(BOOL active, CWnd *window, HMENU menu)
{
    CMDIChildWnd::OnUpdateFrameMenu(active, window, menu);
}
