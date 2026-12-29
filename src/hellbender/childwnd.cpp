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

BOOL CTRIWnd::PreCreateWindow(CREATESTRUCT &create)
{
    create.style = WS_CHILD | WS_VISIBLE;
    create.dwExStyle = WS_EX_MDICHILD;
    create.x = -2;
    create.y = -2;
    switch (preferredDisplay) {
    case 1:
        create.cx = 640;
        create.cy = 400;
        break;
    case 2:
        create.cx = 640;
        create.cy = 480;
        break;
    default:
        create.cx = 640;
        create.cy = 400;
        break;
    }
    theGame->getWindowSize(&create.cx, &create.cy);
    create.cx += 4;
    create.cy += 2;
    return CMDIChildWnd::PreCreateWindow(create);
}

void CTRIWnd::OnPaint()
{
    Default();
}

void CTRIWnd::OnGetMinMaxInfo(MINMAXINFO *info)
{
    CMDIChildWnd::OnGetMinMaxInfo(info);
    info->ptMaxPosition.x = -1;
    info->ptMaxPosition.y = -1;
    switch (preferredDisplay) {
    case 1:
        info->ptMaxSize.x = 640;
        info->ptMaxSize.y = 400;
        break;
    case 2:
        info->ptMaxSize.x = 640;
        info->ptMaxSize.y = 480;
        break;
    default:
        info->ptMaxSize.x = 640;
        info->ptMaxSize.y = 400;
        break;
    }
}

void CTRIWnd::OnSize(UINT type, int width, int height)
{
    CMDIChildWnd::OnSize(type, width, height);
}

void CTRIWnd::OnUpdateFrameMenu(BOOL active, CWnd *window, HMENU menu)
{
    CMDIChildWnd::OnUpdateFrameMenu(active, window, menu);
}
