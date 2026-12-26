/* The view: the picture of the game in its window, and the window that displays the whole screen */
#include "app.h"
#include <windowsx.h>
#include <dispdib.h>

extern "C" {
extern int windowWidth, windowHeight, viewStretched, sizesView, sizedWidth, sizedHeight;
void __cdecl SmackBufferBlit(void *buffer, HDC dc, int x, int y, int left, int top, int width, int height);
unsigned short __cdecl SmackBufferFocused(void *buffer);
void showCursorAgain(void);
}

IMPLEMENT_DYNCREATE(CTRIView, CView)

BEGIN_MESSAGE_MAP(CTRIView, CView)
    ON_WM_ERASEBKGND()
    ON_WM_SIZE()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
    ON_WM_PALETTECHANGED()
    ON_WM_QUERYNEWPALETTE()
    ON_COMMAND(ID_FILE_PRINT, CView::OnFilePrint)
    ON_COMMAND(ID_FILE_PRINT_PREVIEW, CView::OnFilePrintPreview)
END_MESSAGE_MAP()

CTRIView::CTRIView()
{
    display = 0;
    shown = 1;
}

CTRIView::~CTRIView()
{
}

/* Opens the window of Microsoft's DISPDIB.DLL, which shows the whole screen in 320 x 200 */
void CTRIView::openDisplay()
{
    if (display)
        return;
    display = DisplayDibWindowCreate(GetSafeHwnd(), theGame->m_hInstance);
}

HWND CTRIView::getDisplay()
{
    return (HWND)display;
}

void CTRIView::OnDraw(CDC *dc)
{
    CPalette *colors;
    CBitmap unused;
    CDC memory;
    HDC to;
    RECT rect;
    int width, height, shownHeight, shownWidth;
    CPicture *picture;
    CPicturePalette *pictureColors;

    if (directDrawFlag || fullScreen)
        return;
    to = dc->GetSafeHdc();
    ::GetClientRect(m_hWnd, &rect);
    if (smack && smackBuffer) {
        SmackBufferBlit(smackBuffer, to, 0, 0, 0, 0, ((int *)smack)[1], ((int *)smack)[2]);
        return;
    }
    colors = CPalette::FromHandle(palette);
    dc->SelectPalette(colors, FALSE);
    dc->RealizePalette();
    if (shown)
        shown = 0;
    if (quitFlag)
        return;
    if (pictureShown) {
        width = 320;
        height = 200;
    } else {
        width = screenWidth;
        height = screenHeight;
    }
    windowWidth = shownWidth = rect.right - rect.left;
    windowHeight = shownHeight = rect.bottom - rect.top;
    viewStretched = width == shownWidth && height == shownHeight ? 0 : 1;
    if (titleShown) {
        theGame->getTitle(&picture, &pictureColors);
        if (picture)
            picture->stretch(dc, &rect, SRCCOPY);
        return;
    }
    if (windowsVersion != 0x300) {
        if (!viewStretched)
            BitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, SRCCOPY);
        else {
            SetStretchBltMode(to, COLORONCOLOR);
            StretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, width, height, SRCCOPY);
        }
    } else if (!viewStretched)
        lpfnWinGBitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0);
    else
        lpfnWinGStretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, screenWidth, screenHeight);
}

BOOL CTRIView::OnPreparePrinting(CPrintInfo *info)
{
    return DoPreparePrinting(info);
}

void CTRIView::OnBeginPrinting(CDC *dc, CPrintInfo *info)
{
    dc->SetMapMode(MM_ISOTROPIC);
}

void CTRIView::OnEndPrinting(CDC *dc, CPrintInfo *info)
{
}

BOOL CTRIView::OnEraseBkgnd(CDC *dc)
{
    return TRUE;
}

void CTRIView::OnSize(UINT how, int width, int height)
{
    CView::OnSize(how, width, height);
    sizedWidth = width;
    sizedHeight = height;
    if (sizesView) {
        gamePIXX = width;
        gamePIXY = height;
        if (levelRunning) {
            setScreenSize(width, height);
            setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
            stopDrawing();
            resizeWindow();
        }
    }
}

void CTRIView::OnLButtonDown(UINT flags, CPoint point)
{
    showCursorAgain();
    CView::OnLButtonDown(flags, point);
}

void CTRIView::OnRButtonDown(UINT flags, CPoint point)
{
    showCursorAgain();
    CView::OnRButtonDown(flags, point);
}

void CTRIView::OnPaletteChanged(CWnd *who)
{
    CView::OnPaletteChanged(who);
    if (smack && smackBuffer && who != this)
        SmackBufferFocused(smackBuffer);
}

BOOL CTRIView::OnQueryNewPalette()
{
    CDC *dc = CDC::FromHandle(::GetDC(m_hWnd));
    CPalette *colors;

    if (smack && smackBuffer)
        return SmackBufferFocused(smackBuffer);
    CView::OnQueryNewPalette();
    colors = CPalette::FromHandle(palette);
    dc->SelectPalette(colors, FALSE);
    dc->RealizePalette();
    ::ReleaseDC(m_hWnd, dc->m_hDC);
    return TRUE;
}

BEGIN_MESSAGE_MAP(CDisplayWnd, CButton)
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
END_MESSAGE_MAP()

CDisplayWnd::CDisplayWnd()
{
    shown = 1;
}

CDisplayWnd::~CDisplayWnd()
{
}

BOOL CDisplayWnd::OnEraseBkgnd(CDC *dc)
{
    return TRUE;
}

void CDisplayWnd::OnPaint()
{
    CPaintDC dc(this);
    CPalette *colors;
    CBitmap unused;
    CDC memory;
    HDC to = dc.m_hDC;
    RECT rect;
    int width, height, shownHeight, shownWidth;

    ::GetClientRect(m_hWnd, &rect);
    if (smack && smackBuffer) {
        SmackBufferBlit(smackBuffer, to, 0, 0, 0, 0, ((int *)smack)[1], ((int *)smack)[2]);
        return;
    }
    colors = CPalette::FromHandle(palette);
    dc.SelectPalette(colors, FALSE);
    dc.RealizePalette();
    if (shown) {
        shown = 0;
        PatBlt(to, 0, 0, rect.right - rect.left, rect.bottom - rect.top, BLACKNESS);
        return;
    }
    width = screenWidth;
    height = screenHeight;
    windowWidth = shownWidth = rect.right - rect.left;
    windowHeight = shownHeight = rect.bottom - rect.top;
    viewStretched = width == shownWidth && height == shownHeight ? 0 : 1;
    if (windowsVersion != 0x300) {
        if (!viewStretched)
            BitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, SRCCOPY);
        else {
            SetStretchBltMode(to, COLORONCOLOR);
            StretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, width, height, SRCCOPY);
        }
    } else if (!viewStretched)
        lpfnWinGBitBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0);
    else
        lpfnWinGStretchBlt(to, 0, 0, windowWidth, windowHeight, frameDC, 0, 0, width, height);
}

/* Makes the picture as large as the window again */
extern "C" void resetWindow(void)
{
    setScreenSize(gamePIXX, gamePIXY);
    setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
    stopDrawing();
    resizeWindow();
    setViewZoom();
}
