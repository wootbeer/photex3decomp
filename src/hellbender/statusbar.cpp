/* The bar with pictures. A file of its own: what the compiler makes for the class stands before the next one */
#include "stdafx.h"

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
    style &= 0xffff0000;
    style |= CCS_NOPARENTALIGN | CCS_NOMOVEY | CCS_NODIVIDER | CCS_NORESIZE;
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
    int top, left, from;
    CBitmap pictures, masks;
    CDC memory;
    CBitmap *oldBitmap;

    if (pictures.LoadBitmap(157) && masks.LoadBitmap(158) && memory.CreateCompatibleDC(dc)) {
        oldBitmap = memory.SelectObject(&masks);
        left = rect->left;
        rect->right = left + 16;
        rect->bottom = rect->top + 16;
        top = rect->top;
        for (from = 0; from < 64; from += 16) {
            MaskBlt(dc->m_hDC, left, top, 16, 16, memory.m_hDC, from, 0, (HBITMAP)masks.m_hObject, from, 0, 0x441100a6);
            memory.SelectObject(&pictures);
            BitBlt(dc->m_hDC, left, top, 16, 16, memory.m_hDC, from, 0, SRCCOPY);
            memory.SelectObject(&masks);
            left += 20;
            OffsetRect(rect, 20, 0);
            if (rect->right > right || !dc->RectVisible(rect))
                break;
        }
        memory.SelectObject(oldBitmap);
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

void CTRIStatusBar::pressed(int page)
{
    theGame->askOptions(page);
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
        if (picture.PtInRect(point))
            pressed(i);
    }
    CControlBar::OnLButtonDown(flags, point);
}
