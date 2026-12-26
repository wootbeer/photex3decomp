/* The bar with pictures and the window that the view lies in */
#include "app.h"

IMPLEMENT_DYNCREATE(CTRIStatusBar, CControlBar)

CTRIStatusBar::CTRIStatusBar()
{
}

CTRIStatusBar::~CTRIStatusBar()
{
}

BOOL CTRIStatusBar::Create(CWnd *parent, DWORD style, UINT id)
{
    CRect rect;

    m_dwStyle = style;
    style = (style & 0xffff0000) | (CCS_NOPARENTALIGN | CCS_NOMOVEY | CCS_NODIVIDER | CCS_NORESIZE);
    if (parent->GetStyle() & WS_THICKFRAME)
        style |= SBARS_SIZEGRIP;
    if (style & 0x800)
        style -= 0x800;
    rect.SetRectEmpty();
    return CWnd::Create(STATUSCLASSNAME, 0, style, rect, parent, id);
}

BEGIN_MESSAGE_MAP(CTRIStatusBar, CControlBar)
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()

void CTRIStatusBar::OnUpdateCmdUI(CFrameWnd *target, BOOL disable)
{
}

CSize CTRIStatusBar::CalcFixedLayout(BOOL stretch, BOOL horizontal)
{
    CSize size;

    size.cx = 32767;
    size.cy = 20;
    return size;
}

/* Four pictures of 16 x 16 beside each other */
void CTRIStatusBar::drawPictures(CDC *dc, RECT *rect, int right)
{
    CBitmap pictures, masks;
    CDC memory;
    int top, left, from;
    CBitmap *old;

    if (pictures.LoadBitmap(157) && masks.LoadBitmap(158) && memory.CreateCompatibleDC(dc)) {
        old = memory.SelectObject(&masks);
        left = rect->left;
        rect->right = left + 16;
        top = rect->top;
        rect->bottom = top + 16;
        for (from = 0; from < 64; from += 16) {
            MaskBlt(dc->m_hDC, left, top, 16, 16, memory.m_hDC, from, 0, (HBITMAP)masks.m_hObject, from, 0, 0x441100a6);
            memory.SelectObject(&pictures);
            BitBlt(dc->m_hDC, left, top, 16, 16, memory.m_hDC, from, 0, SRCCOPY);
            left += 20;
            memory.SelectObject(&masks);
            OffsetRect(rect, 20, 0);
            if (rect->right > right || !dc->RectVisible(rect))
                break;
        }
        memory.SelectObject(old);
    }
}

void CTRIStatusBar::DoPaint(CDC *dc)
{
    CRect rect;

    CControlBar::DoPaint(dc);
    GetClientRect(&rect);
    CalcInsideRect(rect, TRUE);
    rect.left = rect.right - 92;
    rect.right = rect.left + 100;
    if (dc->RectVisible(&rect))
        drawPictures(dc, &rect, rect.right);
}

void CTRIStatusBar::pressed(int number)
{
    theGame->askOptions(number);
}

void CTRIStatusBar::OnLButtonDown(UINT flags, CPoint point)
{
    CRect rect, picture;
    int i;

    GetClientRect(&rect);
    CalcInsideRect(rect, TRUE);
    rect.left = rect.right - 92;
    rect.right = rect.left + 100;
    for (i = 0; i < 4; i++) {
        picture = rect;
        picture.left += i * 20;
        picture.right = picture.left + 16;
        picture.bottom = picture.top + 16;
        if (PtInRect(&picture, point))
            pressed(i);
    }
    CControlBar::OnLButtonDown(flags, point);
}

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
