/* Pictures from .BMP files with their palettes, dialogs with a picture behind them and controls that draw themselves */
#include "stdafx.h"

extern "C" {
extern char helpFileName[256];
extern int formShown;
int openDialogs = 0;
extern CPicturePalette *formColors;
extern HPALETTE palette;
extern int directDrawFlag;
void __cdecl SmackBufferBlit(void *buffer, HDC dc, int x, int y, int left, int top, int width, int height);
}

/* Finds a sign in the text, or nothing */
char *findChar(char *text, char sign)
{
    char *at;

    for (at = text; *at != sign && *at; at = CharNext(at))
        ;
    if (*at == sign)
        return at;
    return NULL;
}

/* Copies up to the sign, and gives the place after it */
char *copyField(char *from, char *to, char sign)
{
    char *end, *next;

    if (from == NULL)
        return from;
    end = findChar(from, sign);
    if (end == NULL) {
        strcpy(to, from);
        return end;
    }
    next = CharNext(end);
    if (to != NULL) {
        char *fromAt = from, *toAt = to;

        for (; fromAt != next; fromAt++, toAt++)
            *toAt = *fromAt;
        if (fromAt != from)
            toAt = CharPrev(to, toAt);
        *toAt = 0;
    }
    return next;
}

int readNumbers(char *text, CString &name, POINT *point)
{
    char number[32], *buffer = name.GetBuffer(256);

    text = copyField(text, buffer, '#');
    name.ReleaseBuffer();
    if (!text)
        return 0;
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    point->x = atoi(number);
    text = copyField(text, number, ',');
    point->y = atoi(number);
    return 1;
}

int readNumbers(char *text, CString &name, POINT *point, int *width)
{
    char number[32], *buffer = name.GetBuffer(256);

    text = copyField(text, buffer, '#');
    name.ReleaseBuffer();
    if (!text)
        return 0;
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    point->x = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    point->y = atoi(number);
    text = copyField(text, number, ',');
    *width = atoi(number);
    return 1;
}

int readNumbers(char *text, CString &name, RECT *rect)
{
    char number[32], *buffer = name.GetBuffer(256);

    text = copyField(text, buffer, '#');
    name.ReleaseBuffer();
    if (!text)
        return 0;
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->left = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->top = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->right = atoi(number);
    text = copyField(text, number, ',');
    rect->bottom = atoi(number);
    return 1;
}

int readNumbers(char *text, CString &name, RECT *rect, int *width)
{
    char number[32], *buffer = name.GetBuffer(256);

    text = copyField(text, buffer, '#');
    name.ReleaseBuffer();
    if (!text)
        return 0;
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->left = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->top = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->right = atoi(number);
    text = copyField(text, number, ',');
    if (!text)
        return 0;
    rect->bottom = atoi(number);
    text = copyField(text, number, ',');
    *width = atoi(number);
    return 1;
}

CPicturePalette::CPicturePalette()
{
    colors = 0;
}

CPicturePalette::~CPicturePalette()
{
    if (colors) {
        free(colors);
        colors = 0;
    }
}

/* Makes the palette from the colors of a bitmap */
BOOL CPicturePalette::make(BITMAPINFO *info)
{
    unsigned count = countColors(&info->bmiHeader), i;
    RGBQUAD *from;

    if (!count || colors)
        return 0;
    from = info->bmiColors;
    colors = (LOGPALETTE *)malloc(sizeof(LOGPALETTE) - sizeof(PALETTEENTRY) + (count + 1) * sizeof(PALETTEENTRY));
    if (!colors)
        return 0;
    colors->palVersion = 0x300;
    colors->palNumEntries = count;
    for (i = 0; i < count; i++) {
        colors->palPalEntry[i].peRed = from[i].rgbRed;
        colors->palPalEntry[i].peGreen = from[i].rgbGreen;
        colors->palPalEntry[i].peBlue = from[i].rgbBlue;
        colors->palPalEntry[i].peFlags = 0;
    }
    return Attach(::CreatePalette(colors));
}

int CPicturePalette::countEntries()
{
    int count = 0;

    if (!::GetObject(m_hObject, sizeof(count), &count))
        return 0;
    return count;
}

/* Gives the palette the order that the screen has, so that colors need no translation */
int CPicturePalette::makeIdentity()
{
    int reserved;
    PALETTEENTRY entries[256];
    int done = 0;
    HWND hwnd = GetActiveWindow();
    int i, size;
    HPALETTE oldPalette;
    HDC dc = GetDC(hwnd);

    /* The ! belongs to the first part alone, so this never leaves */
    if (!GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE)
        goto end;
    reserved = GetDeviceCaps(dc, NUMCOLORS);
    size = GetDeviceCaps(dc, SIZEPALETTE);
    if (reserved > 256)
        goto end;
    SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
    SetSystemPaletteUse(dc, SYSPAL_STATIC);
    oldPalette = SelectPalette(dc, (HPALETTE)m_hObject, FALSE);
    RealizePalette(dc);
    SelectPalette(dc, oldPalette, FALSE);
    GetSystemPaletteEntries(dc, 0, size, entries);
    for (i = 0; i < reserved / 2; i++)
        entries[i].peFlags = 0;
    for (; i < size - reserved / 2; i++)
        entries[i].peFlags = PC_NOCOLLAPSE;
    for (; i < size; i++)
        entries[i].peFlags = 0;
    ResizePalette(size);
    SetPaletteEntries(0, size, entries);
    done = 1;
end:
    ReleaseDC(hwnd, dc);
    return done;
}

/* Puts the system's own colors at both ends of the palette */
int CPicturePalette::mixWithSystem()
{
    int done = 0, last, i, size, half;
    HPALETTE oldPalette;
    HWND hwnd = GetActiveWindow();
    PALETTEENTRY entries[256];
    HDC dc = GetDC(hwnd);
    int reserved;

    if (!GetDeviceCaps(dc, RASTERCAPS) & RC_PALETTE)
        goto end;
    reserved = GetDeviceCaps(dc, NUMCOLORS);
    size = GetDeviceCaps(dc, SIZEPALETTE);
    if (reserved > 256)
        goto end;
    SetSystemPaletteUse(dc, SYSPAL_NOSTATIC);
    SetSystemPaletteUse(dc, SYSPAL_STATIC);
    oldPalette = SelectPalette(dc, (HPALETTE)m_hObject, FALSE);
    RealizePalette(dc);
    SelectPalette(dc, oldPalette, FALSE);
    memset(entries, 0, sizeof(entries));
    half = reserved / 2;
    GetSystemPaletteEntries(dc, 0, half, entries);
    last = size - half;
    GetSystemPaletteEntries(dc, last, half, &entries[last]);
    GetPaletteEntries(half, size - reserved, &entries[half]);
    for (i = 0; i < half; i++)
        entries[i].peFlags = 0;
    for (; i < last; i++)
        entries[i].peFlags = PC_NOCOLLAPSE;
    for (; i < size; i++)
        entries[i].peFlags = 0;
    ResizePalette(size);
    SetPaletteEntries(0, size, entries);
    done = 1;
end:
    ReleaseDC(hwnd, dc);
    return done;
}

/* The entry that is most like a color, without the ten at each end */
int CPicturePalette::nearest(COLORREF color)
{
    PALETTEENTRY entries[256];
    int red, green, blue, entryRed, entryGreen, entryBlue, distance, bestDistance, best, i;

    if (!GetEntryCount()) {
        best = 0;
        bestDistance = 0x8000001;
        red = GetRValue(color);
        green = GetGValue(color);
        blue = GetBValue(color);
        for (i = 10; i < 246; i++) {
            entryRed = colors->palPalEntry[i].peRed;
            entryGreen = colors->palPalEntry[i].peGreen;
            entryBlue = colors->palPalEntry[i].peBlue;
            distance = squares[red - entryRed + 255] + squares[green - entryGreen + 255] + squares[blue - entryBlue + 255];
            if (bestDistance > distance) {
                best = i;
                bestDistance = distance;
            }
            if (entryRed == red && entryGreen == green && entryBlue == blue) {
                best = i;
                break;
            }
        }
    } else {
        GetPaletteEntries(0, 256, entries);
        best = 0;
        bestDistance = 0x8000001;
        red = GetRValue(color);
        green = GetGValue(color);
        blue = GetBValue(color);
        for (i = 10; i < 246; i++) {
            entryRed = entries[i].peRed;
            entryGreen = entries[i].peGreen;
            entryBlue = entries[i].peBlue;
            distance = squares[red - entryRed + 255] + squares[green - entryGreen + 255] + squares[blue - entryBlue + 255];
            if (bestDistance > distance) {
                best = i;
                bestDistance = distance;
            }
            if (entryRed == red && entryGreen == green && entryBlue == blue) {
                best = i;
                break;
            }
        }
    }
    return best;
}

/* Whether a bitmap has a header of Windows and not one of OS/2 */
int CPicturePalette::isNotCore(BITMAPINFOHEADER *head)
{
    return head->biSize != sizeof(BITMAPCOREHEADER);
}

int CPicturePalette::countColors(BITMAPINFOHEADER *head)
{
    int bits, count;

    if (head->biSize == sizeof(BITMAPCOREHEADER))
        bits = ((BITMAPCOREHEADER *)head)->bcBitCount;
    else
        bits = head->biBitCount;
    switch (bits) {
    case 1:
        count = 2;
        break;
    case 4:
        count = 16;
        break;
    case 8:
        count = 256;
        break;
    default:
        count = 0;
        break;
    }
    if (head->biSize != sizeof(BITMAPCOREHEADER) && head->biClrUsed)
        count = head->biClrUsed;
    return count;
}

CPicture::CPicture()
{
    unused = 0;
}

CPicture::~CPicture()
{
    DeleteObject(bitmap.Detach());
}

/* Reads a .BMP file. how: 2 makes the palette from it, 8 mixes the palette with the system's, 4 translates the picture
   to the palette */
int CPicture::load(char *name, CPicturePalette *palette, unsigned flags)
{
    unsigned char map[256];
    BITMAPFILEHEADER fileHead;
    int colorBytes, bytes;
    BITMAPINFO *info = 0;
    BITMAPINFOHEADER head;
    FILE *file;

    file = openFile("UI", name, "rb");
    if (!file && !(file = openFile("", name, "rb")))
        return 0;
    fread(&fileHead, sizeof(fileHead), 1, file);
    fread(&head, sizeof(head), 1, file);
    if (head.biSize != sizeof(head))
        goto bad;
    colorBytes = CPicturePalette::countColors(&head) * sizeof(RGBQUAD);
    bytes = head.biWidth;
    switch (head.biBitCount) {
    case 1:
        if (head.biWidth & 7)
            bytes = (head.biWidth >> 7) + 1;
        else
            bytes = head.biWidth >> 7;
        break;
    case 4:
        if (head.biWidth & 1)
            bytes = (head.biWidth >> 1) + 1;
        else
            bytes = head.biWidth >> 1;
        break;
    case 16:
        bytes = head.biWidth * 2;
        break;
    case 24:
        bytes = head.biWidth * 3;
        break;
    case 32:
        bytes = head.biWidth * 4;
        break;
    }
    bytes = ((bytes + 3) & ~3) * head.biHeight;
    if (bytes < 0)
        bytes = -bytes;
    info = (BITMAPINFO *)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    if (!info)
        goto bad;
    info->bmiHeader = head;
    fread(info->bmiColors, colorBytes, 1, file);
    if (!make(info, DIB_RGB_COLORS))
        goto bad;
    fread(bits, bytes, 1, file);
    fclose(file);
    ::GetObject(bitmap.GetSafeHandle(), sizeof(section), &section);
    if (palette && ((flags & 2) || (flags & 8)))
        palette->make(info);
    if (palette && (flags & 8))
        palette->mixWithSystem();
    if (palette && (flags & 4)) {
        CDC dc;

        dc.CreateCompatibleDC(0);
        if (dc.GetDeviceCaps(BITSPIXEL) > 8) {
            if (palette->colors) {
                RGBQUAD newColors[256], oldColors[256];
                unsigned char *at;
                unsigned i, j;

                CBitmap *oldBitmap = dc.SelectObject(&bitmap);

                for (i = 0; i < palette->colors->palNumEntries; i++) {
                    newColors[i].rgbRed = palette->colors->palPalEntry[i].peRed;
                    newColors[i].rgbGreen = palette->colors->palPalEntry[i].peGreen;
                    newColors[i].rgbBlue = palette->colors->palPalEntry[i].peBlue;
                    newColors[i].rgbReserved = 0;
                }
                GetDIBColorTable(dc.m_hDC, 0, 256, oldColors);
                for (j = 0; j < 256; j++)
                    map[j] = palette->nearest(RGB(oldColors[j].rgbRed, oldColors[j].rgbGreen, oldColors[j].rgbBlue));
                for (at = bits; at < bits + bytes; at++)
                    *at = map[*at];
                SetDIBColorTable(dc.m_hDC, 0, 256, newColors);
                dc.SelectObject(oldBitmap);
            }
        } else {
            RGBQUAD newColors[256];
            PALETTEENTRY entries[256];
            RGBQUAD oldColors[256];
            unsigned char *at;
            unsigned i, j;

            CBitmap *oldBitmap = dc.SelectObject(&bitmap);

            palette->GetPaletteEntries(0, 256, entries);
            for (i = 0; i < 256; i++) {
                newColors[i].rgbRed = entries[i].peRed;
                newColors[i].rgbGreen = entries[i].peGreen;
                newColors[i].rgbBlue = entries[i].peBlue;
                newColors[i].rgbReserved = 0;
            }
            GetDIBColorTable(dc.m_hDC, 0, 256, oldColors);
            for (j = 0; j < 256; j++)
                map[j] = palette->nearest(RGB(oldColors[j].rgbRed, oldColors[j].rgbGreen, oldColors[j].rgbBlue));
            for (at = bits; at < bits + bytes; at++)
                *at = map[*at];
            SetDIBColorTable(dc.m_hDC, 0, 256, newColors);
            dc.SelectObject(oldBitmap);
        }
    }
    if (info)
        free(info);
    return 1;
bad:
        if (info)
            free(info);
        if (file)
            fclose(file);
        return 0;
}

/* Makes the memory for a picture */
int CPicture::make(BITMAPINFO *info, int usage)
{
    HBITMAP handle;
    CDC dc;

    dc.CreateCompatibleDC(0);
    handle = CreateDIBSection(dc.m_hDC, info, usage, (void **)&bits, 0, 0);
    if (handle) {
        if (!bitmap.Attach(handle))
            return 0;
    } else
        return 0;
    ::GetObject(handle, sizeof(section), &section);
    topDown = section.dsBmih.biHeight < 0;
    return 1;
}

inline int CPicture::lineBytes()
{
    return (section.dsBmih.biWidth + 3) & ~3;
}

void CPicture::fill(unsigned char color)
{
    int width = section.dsBm.bmWidth, height = section.dsBm.bmHeight;
    int pitch = topDown ? lineBytes() : -lineBytes();
    unsigned char *to = bits;

    int y = height;

    while (y--) {
        memset(to, color, width);
        to += pitch;
    }
}

void CPicture::fill(int left, int top, int right, int bottom, unsigned char color)
{
    int pitch = topDown ? lineBytes() : -lineBytes();
    int height = bottom - top, width = right - left;
    unsigned char *to = bits + lineBytes() * top + left;

    while (height--) {
        memset(to, color, width);
        to += pitch;
    }
}

void CPicture::drawMasked(CPicture *to, RECT *rect, int mask)
{
    drawMasked(to, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top, 0, 0, mask);
}

void CPicture::drawMasked(CPicture *to, int x, int y, int width, int height, int mask)
{
    drawMasked(to, x, y, width, height, 0, 0, mask);
}

void CPicture::drawMasked(CPicture *to, RECT *rect, POINT *from, int mask)
{
    drawMasked(to, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top, from->x, from->y, mask);
}

/* Copies a part to another picture without the points that have the color mask, or that of the first point for -1 */
void CPicture::drawMasked(CPicture *to, int x, int y, int width, int height, int fromX, int fromY, int mask)
{
    int jump, toJump, i;
    unsigned char *from, *at;

    if (!width || !height)
        return;
    if (mask == -1)
        mask = *bits;
    jump = topDown ? lineBytes() - width : width - lineBytes();
    toJump = to->topDown ? to->lineBytes() - width : width - to->lineBytes();
    from = bits + lineBytes() * fromY + fromX;
    at = to->bits + to->lineBytes() * y + x;
    while (height--) {
        i = width;
        while (i--) {
            if (*from != (unsigned char)mask)
                *at = *from;
            from++;
            at++;
        }
        from += jump;
        at += toJump;
    }
}

/* The same in one color; all: every point */
void CPicture::drawShape(CPicture *to, int x, int y, int width, int height, int fromX, int fromY, unsigned char color,
                         int mask, int all)
{
    int jump, toJump, i;
    unsigned char *from, *at;

    if (!width || !height)
        return;
    if (mask == -1 && !all)
        mask = *bits;
    jump = topDown ? lineBytes() - width : width - lineBytes();
    toJump = to->topDown ? to->lineBytes() - width : width - to->lineBytes();
    from = bits + lineBytes() * fromY + fromX;
    at = to->bits + to->lineBytes() * y + x;
    while (height--) {
        i = width;
        while (i--) {
            if (*from != (unsigned char)mask || all)
                *at = color;
            from++;
            at++;
        }
        from += jump;
        at += toJump;
    }
}

void CPicture::draw(CPicture *to, RECT *rect)
{
    draw(to, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top, 0, 0);
}

void CPicture::draw(CPicture *to, int x, int y, int width, int height)
{
    draw(to, x, y, width, height, 0, 0);
}

void CPicture::draw(CPicture *to, RECT *rect, POINT *from)
{
    draw(to, rect->left, rect->top, rect->right - rect->left, rect->bottom - rect->top, from->x, from->y);
}

void CPicture::draw(CPicture *to, int x, int y, int width, int height, int fromX, int fromY)
{
    int pitch, toPitch;
    unsigned char *from, *at;

    if (!width || !height)
        return;
    if (topDown) {
        pitch = lineBytes();
        from = bits + fromY * lineBytes() + fromX;
    } else {
        pitch = -lineBytes();
        from = bits + (section.dsBm.bmHeight - fromY - 1) * lineBytes() + fromX;
    }
    if (to->topDown) {
        toPitch = to->lineBytes();
        at = to->bits + y * to->lineBytes() + x;
    } else {
        toPitch = -to->lineBytes();
        at = to->bits + (to->section.dsBm.bmHeight - y - 1) * to->lineBytes() + x;
    }
    while (height--) {
        memcpy(at, from, width);
        from += pitch;
        at += toPitch;
    }
}

/* Draws the whole picture to a window in any size */
void CPicture::stretch(CDC *dc, RECT *to, DWORD rop)
{
    CBitmap *oldBitmap;
    CDC memory;

    memory.CreateCompatibleDC(0);
    oldBitmap = memory.SelectObject(&bitmap);
    dc->SetStretchBltMode(COLORONCOLOR);
    dc->StretchBlt(to->left, to->top, to->right - to->left, to->bottom - to->top, &memory, 0, 0,
                   section.dsBm.bmWidth, section.dsBm.bmHeight, rop);
    memory.SelectObject(oldBitmap);
}

void CPicture::show(CDC *dc, RECT *to, DWORD rop)
{
    show(dc, to->left, to->top, to->right - to->left, to->bottom - to->top, rop);
}

void CPicture::show(CDC *dc, int x, int y, int width, int height, DWORD rop)
{
    CBitmap *oldBitmap;
    CDC memory;

    memory.CreateCompatibleDC(0);
    oldBitmap = memory.SelectObject(&bitmap);
    dc->BitBlt(x, y, width, height, &memory, 0, 0, rop);
    memory.SelectObject(oldBitmap);
}

void CPicture::show(CDC *dc, RECT *to, POINT *from, DWORD rop)
{
    show(dc, to->left, to->top, to->right - to->left, to->bottom - to->top, from->x, from->y, rop);
}

void CPicture::show(CDC *dc, int x, int y, int width, int height, int fromX, int fromY, DWORD rop)
{
    CBitmap *oldBitmap;
    CDC memory;

    memory.CreateCompatibleDC(0);
    oldBitmap = memory.SelectObject(&bitmap);
    dc->BitBlt(x, y, width, height, &memory, fromX, fromY, rop);
    memory.SelectObject(oldBitmap);
}

/* The first color that no point has, or -1 */
int CPicture::unusedColor()
{
    unsigned char *at, *end = bits + lineBytes() * section.dsBm.bmHeight;
    int color, unused;

    for (color = 0; color < 255; color++) {
        unused = 1;
        for (at = bits; at <= end; at++)
            if (*at == (unsigned char)color) {
                unused = 0;
                break;
            }
        if (unused)
            return color;
    }
    return -1;
}

IMPLEMENT_DYNCREATE(CUIDialog, CDialog)

CUIDialog::CUIDialog() : CDialog(id)
{
    openDialogs++;
}

CUIDialog::CUIDialog(UINT number) : CDialog(number)
{
    int i;

    id = number;
    unused1 = 0;
    unused2 = 0;
    strcpy(pictureName, "dialog.bmp");
    for (i = 0; i < 5; i++)
        timers[i] = 0;
    openDialogs++;
}

CUIDialog::~CUIDialog()
{
    int i, j;

    for (j = 0; j < fonts.GetSize(); j++)
        delete fonts[j];
    for (i = 0; i < 5; i++)
        if (timers[i]) {
            KillTimer(timers[i]);
            timers[i] = 0;
        }
    openDialogs--;
}

void CUIDialog::stopTimers()
{
    int i;

    for (i = 0; i < 5; i++)
        if (timers[i]) {
            KillTimer(timers[i]);
            timers[i] = 0;
        }
}

void CUIDialog::OnDestroy()
{
    int i;

    for (i = 0; i < 5; i++)
        if (timers[i]) {
            KillTimer(timers[i]);
            timers[i] = 0;
        }
    CDialog::OnDestroy();
}

BEGIN_MESSAGE_MAP(CUIDialog, CDialog)
    ON_WM_ERASEBKGND()
    ON_WM_CONTEXTMENU()
    ON_WM_DESTROY()
    ON_WM_HELPINFO()
END_MESSAGE_MAP()

void CUIDialog::drawBackground(CDC *dc)
{
    CRect rect;
    CPalette *oldPalette;

    GetClientRect(&rect);
    oldPalette = dc->SelectPalette(&colors, FALSE);
    dc->RealizePalette();
    if (strlen(pictureName))
        picture.show(dc, &rect, SRCCOPY);
    dc->SelectPalette(oldPalette, FALSE);
}

/* The picture takes the colors of the form behind it if there is one, else those of the game */
void CUIDialog::loadPicture()
{
    int size;
    struct { WORD version, count; PALETTEENTRY entries[256]; } system;
    CDC dc;

    dc.CreateCompatibleDC(0);
    if (formColors && dc.GetDeviceCaps(BITSPIXEL) > 8) {
        int count = formColors->colors->palNumEntries;
        size = sizeof(LOGPALETTE) + count * sizeof(PALETTEENTRY);
        LOGPALETTE *copy = (LOGPALETTE *)malloc(size);

        copy->palVersion = 0x300;
        copy->palNumEntries = count;
        colors.colors = copy;
        memcpy(copy, formColors->colors, size);
        colors.CreatePalette(copy);
        if (strlen(pictureName))
            picture.load(pictureName, &colors, 4);
    } else {
        /* A LOGPALETTE has room for one color already, so this copies 4 bytes more than there are */
        system.version = 0x300;
        system.count = 256;
        GetPaletteEntries(palette, 0, 256, system.entries);
        colors.colors = (LOGPALETTE *)malloc(sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY));
        memcpy(colors.colors, &system, sizeof(LOGPALETTE) + 256 * sizeof(PALETTEENTRY));
        colors.CreatePalette(colors.colors);
        if (strlen(pictureName))
            picture.load(pictureName, &colors, 4);
    }
}

void CUIDialog::addFont(char *name, int height)
{
    CFont *font;

    font = new CFont;
    font->CreateFont(height, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, name);
    fonts.Add(font);
}

CFont *CUIDialog::getFont(int number)
{
    CFont *font = 0;

    if (number < fonts.GetSize())
        font = (CFont *)fonts[number];
    return font;
}

BOOL CUIDialog::OnEraseBkgnd(CDC *dc)
{
    if (strlen(pictureName)) {
        drawBackground(dc);
        return TRUE;
    } else {
        CPalette *oldPalette = dc->SelectPalette(&colors, FALSE);
        BOOL erased;

        dc->RealizePalette();
        erased = CDialog::OnEraseBkgnd(dc);
        dc->SelectPalette(oldPalette, FALSE);
        return erased;
    }
}

BOOL CUIDialog::OnInitDialog()
{
    CDialog::OnInitDialog();
    loadPicture();
    return TRUE;
}

void CUIDialog::OnContextMenu(CWnd *window, CPoint point)
{
    HWND handle = window->GetSafeHwnd();
    DWORD topics[4];

    topics[0] = window->GetDlgCtrlID();
    topics[1] = window->GetDlgCtrlID();
    topics[2] = 0;
    topics[3] = 0;
    ::WinHelp(handle, helpFileName, HELP_WM_HELP, (DWORD)topics);
}

BOOL CUIDialog::OnHelpInfo(HELPINFO *info)
{
    if (info->iContextType == HELPINFO_WINDOW) {
        DWORD topics[4];

        topics[0] = info->iCtrlId;
        topics[1] = info->iCtrlId;
        topics[2] = 0;
        topics[3] = 0;
        ::WinHelp((HWND)info->hItemHandle, helpFileName, HELP_WM_HELP, (DWORD)topics);
        return TRUE;
    }
    return CDialog::OnHelpInfo(info);
}

IMPLEMENT_DYNCREATE(CUIFormView, CFormView)

CUIFormView::CUIFormView() : CFormView(id)
{
}

CUIFormView::CUIFormView(UINT number) : CFormView(number)
{
    int i;

    id = number;
    unused1 = 0;
    unused2 = 0;
    for (i = 0; i < 5; i++)
        timers[i] = 0;
}

CUIFormView::~CUIFormView()
{
    int i, j;

    for (j = 0; j < fonts.GetSize(); j++)
        delete fonts[j];
    formShown = 0;
    formColors = 0;
    for (i = 0; i < 5; i++)
        if (timers[i]) {
            KillTimer(timers[i]);
            timers[i] = 0;
        }
}

int CUIFormView::v67()
{
    return 0;
}

void CUIFormView::DoDataExchange(CDataExchange *exchange)
{
    CFormView::DoDataExchange(exchange);
}

BEGIN_MESSAGE_MAP(CUIFormView, CFormView)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

void CUIFormView::OnInitialUpdate()
{
    CFormView::OnInitialUpdate();
    loadPicture();
}

BOOL CUIFormView::OnEraseBkgnd(CDC *dc)
{
    drawBackground(dc);
    return TRUE;
}

void CUIFormView::drawBackground(CDC *dc)
{
    CRect rect;
    CPalette *oldPalette;

    GetClientRect(&rect);
    oldPalette = dc->SelectPalette(&colors, FALSE);
    dc->RealizePalette();
    picture.show(dc, &rect, SRCCOPY);
    dc->SelectPalette(oldPalette, FALSE);
}

void CUIFormView::loadPicture()
{
    picture.load(pictureName, &colors, 10);
    formShown = 1;
    formColors = &colors;
}

void CUIFormView::addFont(char *name, int height)
{
    CFont *font;

    font = new CFont;
    font->CreateFont(height, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, name);
    fonts.Add(font);
}

CFont *CUIFormView::getFont(int number)
{
    CFont *font = 0;

    if (number < fonts.GetSize())
        font = (CFont *)fonts[number];
    return font;
}

void CUIFormView::stopTimers()
{
    int i;

    for (i = 0; i < 5; i++)
        if (timers[i]) {
            KillTimer(timers[i]);
            timers[i] = 0;
        }
}

void CUIFormView::v73(int number)
{
    stopTimers();
    theGame->v72(number);
}

void CUIFormView::v74()
{
    stopTimers();
    theGame->v73();
}

void CUIFormView::v75(int number)
{
    stopTimers();
    theGame->v74(number);
}

CUIPictureButton::CUIPictureButton()
{
    colors = 0;
    picture = 0;
}

CUIPictureButton::~CUIPictureButton()
{
    if (picture) {
        delete picture;
        picture = 0;
    }
}

BEGIN_MESSAGE_MAP(CUIPictureButton, CButton)
END_MESSAGE_MAP()

void CUIPictureButton::load(char *name, CPicturePalette *palette)
{
    POINT place;
    CString text, label;

    if (picture) {
        delete picture;
        picture = 0;
    }
    picture = new CPicture;
    picture->load(name, palette, 4);
    colors = palette;
    GetWindowText(text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), label, &place);
    else {
        CRect rect;

        GetWindowRect(rect);
        GetParent()->ScreenToClient(&rect);
        label = text;
        place.x = rect.left;
        place.y = rect.top;
    }
    MoveWindow(place.x, place.y, picture->section.dsBm.bmWidth, picture->section.dsBm.bmHeight / 4);
}

void CUIPictureButton::DrawItem(DRAWITEMSTRUCT *item)
{
    CDC dc;
    CPalette *oldPalette = 0;
    int height, from;
    UINT state = item->itemState;
    int stateHeight;
    CRect rect;
    int width;

    dc.Attach(item->hDC);
    GetWindowRect(&rect);
    width = rect.Width();
    height = rect.Height();
    if (colors)
        oldPalette = dc.SelectPalette(colors, FALSE);
    stateHeight = picture->section.dsBm.bmHeight / 4;
    if (state & ODS_SELECTED)
        from = stateHeight;
    else if (state & ODS_FOCUS)
        from = stateHeight * 2;
    else if (state & ODS_DISABLED)
        from = stateHeight * 3;
    else
        from = 0;
    picture->show(&dc, 0, 0, width, height, 0, from, SRCCOPY);
    if (colors)
        dc.SelectPalette(oldPalette, FALSE);
    dc.Detach();
}

CUIText::CUIText()
{
    font = 0;
    background = 0;
    ready = 0;
    color = RGB(255, 255, 255);
    format = DT_SINGLELINE;
    transparent = 1;
}

CUIText::~CUIText()
{
}

BEGIN_MESSAGE_MAP(CUIText, CStatic)
    ON_WM_PAINT()
END_MESSAGE_MAP()

void CUIText::set(CFont *font, COLORREF color, COLORREF background, UINT format, int transparent)
{
    CString text, name;
    CRect rect;

    this->font = font;
    this->color = color;
    this->background = background;
    this->format = format;
    this->transparent = transparent;
    GetWindowText(text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), name, &rect);
    else {
        GetWindowRect(&rect);
        GetParent()->ScreenToClient(&rect);
        name = text;
    }
    MoveWindow(rect.left, rect.top, rect.Width(), rect.Height());
    SetWindowText("");
    this->text = name;
    ready = 1;
}

void CUIText::OnPaint()
{
    CPaintDC dc(this);
    CString unused;
    CRect rect;
    CFont *oldFont;
    int oldMode;
    UINT drawFormat;

    GetClientRect(&rect);
    oldMode = dc.SetBkMode(TRANSPARENT);
    drawFormat = format | DT_VCENTER | DT_WORDBREAK;
    oldFont = dc.SelectObject(font);
    if (!transparent) {
        CPen *oldPen = (CPen *)dc.SelectStockObject(NULL_PEN);
        CBrush brush(background), *oldBrush = dc.SelectObject(&brush);

        dc.Rectangle(rect);
        dc.SelectObject(oldPen);
        dc.SelectObject(oldBrush);
    }
    dc.SetTextColor(color);
    dc.SetBkColor(background);
    dc.DrawText(text, &rect, drawFormat);
    dc.SetBkMode(oldMode);
    dc.SelectObject(oldFont);
}

/* Keeps the text itself, for the window's own would be drawn */
LRESULT CUIText::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        if (!wParam)
            theGame->loseFocus(this);
        return CStatic::WindowProc(message, wParam, lParam);
    case WM_SETTEXT:
        text = (char *)lParam;
        return TRUE;
    case WM_GETTEXT:
        if (ready) {
            if ((UINT)text.GetLength() < wParam) {
                strcpy((char *)lParam, text);
                return text.GetLength();
            } else {
                strncpy((char *)lParam, text, wParam);
                return wParam;
            }
        }
        return CStatic::WindowProc(message, wParam, lParam);
    case WM_GETTEXTLENGTH:
        if (ready)
            return text.GetLength();
        return CStatic::WindowProc(message, wParam, lParam);
    }
    return CStatic::WindowProc(message, wParam, lParam);
}

CUIComboBox::CUIComboBox()
{
    font = 0;
    readOnly = 0;
    background = 0;
    edit = 0;
    color = RGB(255, 255, 255);
    selected = RGB(255, 255, 0);
}

CUIComboBox::~CUIComboBox()
{
    if (edit)
        delete edit;
}

BEGIN_MESSAGE_MAP(CUIComboBox, CComboBox)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

void CUIComboBox::set(CFont *font, COLORREF color, COLORREF background, COLORREF selected)
{
    CString text, name;
    CRect rect;
    HWND window = GetSafeHwnd();

    if (window) {
        window = ::GetWindow(window, GW_CHILD);
        if (window) {
            edit = new CUIEdit;
            edit->SubclassWindow(window);
            edit->set(font, color, background, selected);
            edit->SetDlgCtrlID(GetDlgCtrlID());
        }
    }
    this->font = font;
    this->color = color;
    this->background = background;
    this->selected = selected;
    GetLBText(0, text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), name, &rect);
    else {
        GetWindowRect(&rect);
        GetParent()->ScreenToClient(&rect);
        name = text;
    }
    DeleteString(0);
    InsertString(0, name);
    MoveWindow(rect.left, rect.top, rect.Width(), rect.Height());
}

void CUIComboBox::DrawItem(DRAWITEMSTRUCT *item)
{
    CDC dc;
    CString text;
    CRect rect;
    CFont *oldFont;

    dc.Attach(item->hDC);
    rect = item->rcItem;
    rect.right++;
    rect.bottom++;
    if (item->itemID != -1)
        GetLBText(item->itemID, text);
    CPen *oldPen = (CPen *)dc.SelectStockObject(NULL_PEN);
    CBrush brush(background), *oldBrush = dc.SelectObject(&brush);

    dc.Rectangle(rect);
    dc.SelectObject(oldPen);
    dc.SelectObject(oldBrush);
    oldFont = dc.SelectObject(font);
    dc.SetTextColor((item->itemState & ODS_SELECTED) == ODS_SELECTED ? selected : color);
    dc.SetBkColor(background);
    dc.DrawText(text, &rect, DT_VCENTER | DT_WORDBREAK | DT_SINGLELINE);
    dc.SelectObject(oldFont);
    dc.Detach();
}

BOOL CUIComboBox::OnEraseBkgnd(CDC *dc)
{
    CRect rect;

    GetClientRect(&rect);
    {
        CBrush brush((COLORREF)0), *oldBrush = dc->SelectObject(&brush);

        dc->Rectangle(&rect);
        dc->SelectObject(oldBrush);
    }
    return TRUE;
}

void CUIComboBox::MeasureItem(MEASUREITEMSTRUCT *item)
{
    item->itemHeight = 12;
}

int CUIComboBox::CompareItem(COMPAREITEMSTRUCT *item)
{
    CString text1, text2;

    GetLBText(item->itemID1, text1);
    GetLBText(item->itemID2, text2);
    if (text1 < text2)
        return -1;
    if (text1 > text2)
        return 1;
    return 0;
}

int CUIComboBox::setReadOnly(int on)
{
    int wasReadOnly = readOnly;
    HWND window;

    readOnly = on;
    window = GetSafeHwnd();
    if (window) {
        window = ::GetWindow(window, GW_CHILD);
        if (window)
            ::SendMessage(window, EM_SETREADONLY, readOnly, 0);
    }
    return wasReadOnly;
}

CUIListBox::CUIListBox()
{
    font = 0;
    background = 0;
    color = RGB(255, 255, 255);
    selected = RGB(255, 255, 0);
}

CUIListBox::~CUIListBox()
{
}

BEGIN_MESSAGE_MAP(CUIListBox, CListBox)
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR_REFLECT()
END_MESSAGE_MAP()

void CUIListBox::set(CFont *font, COLORREF color, COLORREF background, COLORREF selected)
{
    CString text, name;
    CRect rect;

    this->font = font;
    this->color = color;
    this->background = background;
    this->selected = selected;
    text.LoadString(GetDlgCtrlID());
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), name, &rect);
    else {
        GetWindowRect(&rect);
        GetParent()->ScreenToClient(&rect);
        name = text;
    }
    MoveWindow(rect.left, rect.top, rect.Width(), rect.Height());
}

void CUIListBox::DrawItem(DRAWITEMSTRUCT *item)
{
    CPen *oldPen;
    CBrush *oldBrush;
    CDC dc;
    CFont *oldFont;
    CRect rect;
    CString text;
    COLORREF color;

    dc.Attach(item->hDC);
    rect = item->rcItem;
    if (item->itemID != -1)
        GetText(item->itemID, text);
    if ((item->itemState & ODS_SELECTED) == ODS_SELECTED)
        color = selected;
    else
        color = background;
    CBrush brush(color);
    oldBrush = dc.SelectObject(&brush);
    CPen *pen = new CPen;

    if (!(item->itemState & ODS_FOCUS)) {
        pen->CreatePen(PS_SOLID, 1, color);
        oldPen = dc.SelectObject(pen);
    } else
        oldPen = (CPen *)dc.SelectStockObject(NULL_PEN);
    dc.Rectangle(&rect);
    dc.SelectObject(oldPen);
    dc.SelectObject(oldBrush);
    delete pen;
    oldFont = dc.SelectObject(font);
    if ((item->itemState & ODS_SELECTED) == ODS_SELECTED) {
        dc.SetTextColor(background);
        dc.SetBkColor(selected);
    } else {
        dc.SetTextColor(this->color);
        dc.SetBkColor(background);
    }
    dc.DrawText(text, &rect, DT_VCENTER | DT_WORDBREAK | DT_SINGLELINE);
    if (item->itemState & ODS_FOCUS) {
        CPen *frame = new CPen;

        frame->CreatePen(PS_SOLID, 1, RGB(255, 0, 0));
        oldPen = dc.SelectObject(frame);
        oldBrush = (CBrush *)dc.SelectStockObject(NULL_BRUSH);
        dc.Rectangle(&rect);
        dc.SelectObject(oldPen);
        dc.SelectObject(oldBrush);
        delete frame;
    }
    dc.SelectObject(oldFont);
    dc.Detach();
}

void CUIListBox::MeasureItem(MEASUREITEMSTRUCT *item)
{
    item->itemHeight = 12;
}

int CUIListBox::CompareItem(COMPAREITEMSTRUCT *item)
{
    CString text1, text2;

    GetText(item->itemID1, text1);
    GetText(item->itemID2, text2);
    if (text1 < text2)
        return -1;
    if (text1 > text2)
        return 1;
    return 0;
}

BOOL CUIListBox::OnEraseBkgnd(CDC *dc)
{
    CRect rect;

    GetClientRect(&rect);
    {
        CBrush brush((COLORREF)0), *oldBrush = dc->SelectObject(&brush);

        dc->Rectangle(&rect);
        dc->SelectObject(oldBrush);
    }
    return TRUE;
}

/* The brush is lost with every call; the program never gives it back */
HBRUSH CUIListBox::CtlColor(CDC *dc, UINT type)
{
    LOGBRUSH brush;

    if (type == CTLCOLOR_LISTBOX) {
        brush.lbStyle = BS_SOLID;
        brush.lbColor = background;
        return CreateBrushIndirect(&brush);
    }
    return 0;
}

CUIShapedButton::CUIShapedButton()
{
}

CUIShapedButton::~CUIShapedButton()
{
}

BEGIN_MESSAGE_MAP(CUIShapedButton, CUIPictureButton)
END_MESSAGE_MAP()

void CUIShapedButton::load(char *name, CPicture *behind, CPicturePalette *palette)
{
    CString text, label;
    POINT place;
    unsigned char *from, *to;
    int topDown, x, y, i, width, height, mask, fromPitch, toPitch;

    SetWindowContextHelpId(GetDlgCtrlID());
    if (picture) {
        delete picture;
        picture = 0;
    }
    picture = new CPicture;
    picture->load(name, palette, 4);
    colors = palette;
    GetWindowText(text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), label, &place);
    else {
        CRect rect;

        GetWindowRect(rect);
        GetParent()->ScreenToClient(&rect);
        label = text;
        place.x = rect.left;
        place.y = rect.top;
    }
    MoveWindow(place.x, place.y, picture->section.dsBm.bmWidth, picture->section.dsBm.bmHeight / 4);
    width = picture->section.dsBm.bmWidth;
    height = picture->section.dsBm.bmHeight / 4;
    mask = palette->nearest(RGB(255, 0, 255));
    fromPitch = behind->lineBytes();
    toPitch = picture->lineBytes();
    topDown = behind->topDown;
    i = 0;
    while (1) {
        if (i >= 4)
            break;
        if (!topDown)
            from = behind->bits + (behind->section.dsBm.bmHeight - place.y - height) * fromPitch + place.x;
        else
            from = behind->bits + place.y * fromPitch + place.x;
        to = picture->bits + height * i * toPitch;
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; x++)
                if (to[x] == mask)
                    to[x] = from[x];
            from += fromPitch;
            to += toPitch;
        }
        i++;
    }
}

CUIEdit::CUIEdit()
{
    font = 0;
    color = RGB(255, 255, 255);
    background = 0;
    selected = RGB(255, 255, 0);
}

CUIEdit::~CUIEdit()
{
}

BEGIN_MESSAGE_MAP(CUIEdit, CEdit)
    ON_WM_CTLCOLOR()
    ON_WM_CONTEXTMENU()
END_MESSAGE_MAP()

void CUIEdit::set(CFont *font, COLORREF color, COLORREF background, COLORREF selected)
{
    CString text, name;
    CRect rect;

    this->font = font;
    this->color = color;
    this->background = background;
    this->selected = selected;
    text.LoadString(GetDlgCtrlID());
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), name, &rect);
    else {
        GetWindowRect(&rect);
        GetParent()->ScreenToClient(&rect);
        name = text;
    }
    MoveWindow(rect.left, rect.top, rect.Width(), rect.Height());
}

HBRUSH CUIEdit::OnCtlColor(CDC *dc, CWnd *window, UINT type)
{
    HBRUSH brush = CEdit::OnCtlColor(dc, window, type);

    if (font) {
        dc->SetBkMode(OPAQUE);
        dc->SetTextColor(color);
        dc->SetBkColor(background);
        dc->SelectObject(font);
    }
    return brush;
}

void CUIEdit::OnContextMenu(CWnd *window, CPoint point)
{
    CEdit::OnContextMenu(window, point);
}

CUISwitch::CUISwitch()
{
    font = 0;
    colors = 0;
    transparent = 1;
    down = 0;
    ready = 0;
}

CUISwitch::~CUISwitch()
{
}

BEGIN_MESSAGE_MAP(CUISwitch, CButton)
    ON_CONTROL_REFLECT_EX(BN_CLICKED, OnClicked)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

void CUISwitch::load(char *name, CPicture *behind, CPicturePalette *palette, CFont *font, COLORREF color, COLORREF background,
    COLORREF disabledColor, UINT format, int transparent)
{
    CString text, label;
    CRect rect;
    POINT place;
    LONG labelledWidth;
    CPicture combined;
    PALETTEENTRY entries[256];
    BITMAPINFO *info;
    unsigned char *from, *to;
    int x, y, i, width, height, mask, fromPitch, toPitch;

    picture.load(name, palette, 4);
    colors = palette;
    this->font = font;
    this->color = color;
    this->background = background;
    this->disabledColor = disabledColor;
    this->format = format;
    this->transparent = transparent;
    GetWindowText(text);
    GetWindowRect(rect);
    GetParent()->ScreenToClient(&rect);
    if (text.Find('#') != -1) {
        readNumbers(text.GetBuffer(0), label, &place, (int *)&labelledWidth);
        SetWindowText(label);
    } else {
        label = text;
        place.x = rect.left;
        place.y = rect.top;
        labelledWidth = rect.Width();
    }
    width = picture.section.dsBm.bmWidth;
    height = picture.section.dsBm.bmHeight / 5;
    stateWidth = width;
    stateHeight = height;
    MoveWindow(place.x, place.y, labelledWidth, height);
    if (this->format == DT_RIGHT) {
        place.x -= width;
        place.x += labelledWidth;
    }
    info = (BITMAPINFO *)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    if (!info)
        return;
    memset(&info->bmiHeader, 0, sizeof(info->bmiHeader));
    info->bmiHeader.biSize = sizeof(info->bmiHeader);
    info->bmiHeader.biWidth = picture.section.dsBm.bmWidth;
    info->bmiHeader.biHeight = picture.section.dsBm.bmHeight;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biCompression = BI_RGB;
    info->bmiHeader.biBitCount = 8;
    palette->GetPaletteEntries(0, 256, entries);
    for (i = 0; i < 256; i++) {
        info->bmiColors[i].rgbBlue = entries[i].peBlue;
        info->bmiColors[i].rgbRed = entries[i].peRed;
        info->bmiColors[i].rgbGreen = entries[i].peGreen;
        info->bmiColors[i].rgbReserved = 0;
    }
    combined.make(info, DIB_RGB_COLORS);
    for (i = 0; i < 5; i++)
        behind->draw(&combined, 0, height * i, width, height, place.x, place.y);
    mask = palette->nearest(RGB(255, 0, 255));
    fromPitch = picture.lineBytes();
    toPitch = combined.lineBytes();
    i = 0;
    while (1) {
        if (i >= 5)
            break;
        from = picture.bits + fromPitch * i * height;
        to = combined.bits + toPitch * height * i;
        for (y = 0; y < height; y++) {
            for (x = 0; x < width; x++)
                if (from[x] != mask)
                    to[x] = from[x];
            from += fromPitch;
            to += toPitch;
        }
        i++;
    }
    rect.SetRect(0, 0, picture.section.dsBm.bmWidth, picture.section.dsBm.bmHeight);
    combined.draw(&picture, &rect);
    if (info)
        free(info);
    ready = 1;
}

void CUISwitch::DrawItem(DRAWITEMSTRUCT *item)
{
    CDC dc;
    int from = 0;
    CRect rect, textRect;
    UINT state = item->itemState;
    CPalette *oldPalette = 0;
    CFont *oldFont;
    int oldMode;
    UINT drawFormat;
    CString text;

    if (!ready)
        return;
    dc.Attach(item->hDC);
    GetClientRect(&rect);
    if (colors)
        oldPalette = dc.SelectPalette(colors, FALSE);
    if (format == DT_RIGHT)
        rect.left = rect.right - stateWidth - rect.left;
    else
        rect.right = rect.left + stateWidth;
    if (state & ODS_SELECTED) {
        if (!down)
            from = stateHeight;
        else
            from = stateHeight * 2;
    } else if (state & ODS_FOCUS) {
        if (!down)
            from = stateHeight * 2;
        else
            from = stateHeight * 3;
    } else if (state & ODS_DISABLED)
        from = stateHeight * 4;
    else if (!down)
        from = 0;
    else
        from = stateHeight;
    picture.show(&dc, rect.left, 0, stateWidth, stateHeight, 0, from, SRCCOPY);
    GetClientRect(&textRect);
    GetWindowText(text);
    if (format == DT_RIGHT)
        textRect.right -= stateWidth + 7;
    else
        textRect.left += stateWidth + 7;
    oldMode = dc.SetBkMode(TRANSPARENT);
    drawFormat = format | DT_VCENTER | DT_WORDBREAK | DT_SINGLELINE;
    oldFont = dc.SelectObject(font);
    if (!transparent) {
        CPen *oldPen = (CPen *)dc.SelectStockObject(NULL_PEN);
        CBrush brush(background), *oldBrush = dc.SelectObject(&brush);

        dc.Rectangle(textRect);
        dc.SelectObject(oldPen);
        dc.SelectObject(oldBrush);
    }
    if (state & ODS_DISABLED)
        dc.SetTextColor(disabledColor);
    else
        dc.SetTextColor(color);
    dc.SetBkColor(background);
    dc.DrawText(text, &textRect, drawFormat);
    dc.SetBkMode(oldMode);
    dc.SelectObject(oldFont);
    if (colors)
        dc.SelectPalette(oldPalette, FALSE);
    dc.Detach();
}

BOOL CUISwitch::OnClicked()
{
    return FALSE;
}

BOOL CUISwitch::OnEraseBkgnd(CDC *dc)
{
    return TRUE;
}

void CUISwitch::setDown(int on)
{
    down = on;
    if (!on)
        SetState(FALSE);
    Invalidate();
}

CUIRadioButton::CUIRadioButton()
{
}

CUIRadioButton::~CUIRadioButton()
{
}

BEGIN_MESSAGE_MAP(CUIRadioButton, CUISwitch)
    ON_CONTROL_REFLECT_EX(BN_CLICKED, OnClicked)
END_MESSAGE_MAP()

BOOL CUIRadioButton::OnClicked()
{
    down = 1;
    Invalidate();
    return FALSE;
}

CUICheckBox::CUICheckBox()
{
}

CUICheckBox::~CUICheckBox()
{
}

BEGIN_MESSAGE_MAP(CUICheckBox, CUISwitch)
    ON_CONTROL_REFLECT_EX(BN_CLICKED, OnClicked)
END_MESSAGE_MAP()

BOOL CUICheckBox::OnClicked()
{
    if (down == 1) {
        down = 0;
        SetState(FALSE);
        Invalidate();
    } else {
        down = 1;
        Invalidate();
    }
    return FALSE;
}

CUIPicture::CUIPicture()
{
    colors = 0;
    picture = 0;
    ready = 0;
}

CUIPicture::~CUIPicture()
{
    if (picture) {
        delete picture;
        picture = 0;
    }
}

BEGIN_MESSAGE_MAP(CUIPicture, CButton)
END_MESSAGE_MAP()

void CUIPicture::load(char *name, CPicturePalette *palette)
{
    CString text, label;
    POINT place;

    if (picture) {
        delete picture;
        picture = 0;
    }
    picture = new CPicture;
    picture->load(name, palette, 4);
    colors = palette;
    GetWindowText(text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), label, &place);
    else {
        CRect rect;

        GetWindowRect(&rect);
        GetParent()->ScreenToClient(&rect);
        label = text;
        place.x = rect.left;
        place.y = rect.top;
    }
    MoveWindow(place.x, place.y, picture->section.dsBm.bmWidth, picture->section.dsBm.bmHeight);
    EnableWindow(FALSE);
    ready = 1;
}

void CUIPicture::DrawItem(DRAWITEMSTRUCT *item)
{
    CDC dc;
    CPalette *oldPalette = 0;
    int width, height;

    if (!ready)
        return;
    if (!picture)
        return;
    dc.Attach(item->hDC);
    width = picture->section.dsBm.bmWidth;
    height = picture->section.dsBm.bmHeight;
    if (colors)
        oldPalette = dc.SelectPalette(colors, FALSE);
    picture->show(&dc, 0, 0, width, height, 0, 0, SRCCOPY);
    if (colors)
        dc.SelectPalette(oldPalette, FALSE);
    dc.Detach();
}

CUIShapedPicture::CUIShapedPicture()
{
}

CUIShapedPicture::~CUIShapedPicture()
{
}

BEGIN_MESSAGE_MAP(CUIShapedPicture, CUIPicture)
END_MESSAGE_MAP()

void CUIShapedPicture::load(char *name, CPicture *behind, CPicturePalette *palette)
{
    CString text, label;
    CRect rect;
    POINT place;
    CPicture combined;
    PALETTEENTRY entries[256];
    BITMAPINFO *info;
    unsigned char *from, *to;
    int x, y, i, width, height, mask, fromPitch, toPitch;

    if (picture) {
        delete picture;
        picture = 0;
    }
    picture = new CPicture;
    picture->load(name, palette, 4);
    colors = palette;
    GetWindowText(text);
    if (text.Find('#') != -1)
        readNumbers(text.GetBuffer(0), label, &place);
    else {
        CRect rect;

        GetWindowRect(rect);
        GetParent()->ScreenToClient(&rect);
        label = text;
        place.x = rect.left;
        place.y = rect.top;
    }
    MoveWindow(place.x, place.y, picture->section.dsBm.bmWidth, picture->section.dsBm.bmHeight);
    EnableWindow(FALSE);
    width = picture->section.dsBm.bmWidth;
    height = picture->section.dsBm.bmHeight;
    info = (BITMAPINFO *)malloc(sizeof(BITMAPINFOHEADER) + 256 * sizeof(RGBQUAD));
    if (!info)
        return;
    memset(&info->bmiHeader, 0, sizeof(info->bmiHeader));
    info->bmiHeader.biSize = sizeof(info->bmiHeader);
    info->bmiHeader.biWidth = picture->section.dsBm.bmWidth;
    info->bmiHeader.biHeight = picture->section.dsBm.bmHeight;
    info->bmiHeader.biPlanes = 1;
    info->bmiHeader.biBitCount = 8;
    info->bmiHeader.biCompression = BI_RGB;
    palette->GetPaletteEntries(0, 256, entries);
    for (i = 0; i < 256; i++) {
        info->bmiColors[i].rgbBlue = entries[i].peBlue;
        info->bmiColors[i].rgbRed = entries[i].peRed;
        info->bmiColors[i].rgbGreen = entries[i].peGreen;
        info->bmiColors[i].rgbReserved = 0;
    }
    combined.make(info, DIB_RGB_COLORS);
    behind->draw(&combined, 0, 0, width, height, place.x, place.y);
    mask = palette->nearest(RGB(255, 0, 255));
    fromPitch = picture->lineBytes();
    toPitch = combined.lineBytes();
    from = picture->bits;
    to = combined.bits;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++)
            if (from[x] != mask)
                to[x] = from[x];
        from += fromPitch;
        to += toPitch;
    }
    rect.SetRect(0, 0, picture->section.dsBm.bmWidth, picture->section.dsBm.bmHeight);
    combined.draw(picture, &rect);
    if (info)
        free(info);
    ready = 1;
}

/* What the window that gets a control's messages must know: the game stops its keys when the focus goes */
LRESULT CUICheckBox::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CUISwitch::WindowProc(message, wParam, lParam);
}

LRESULT CUIComboBox::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CComboBox::WindowProc(message, wParam, lParam);
}

LRESULT CUIEdit::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CEdit::WindowProc(message, wParam, lParam);
}

LRESULT CUIListBox::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CListBox::WindowProc(message, wParam, lParam);
}

LRESULT CUIPicture::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CButton::WindowProc(message, wParam, lParam);
}

LRESULT CUIRadioButton::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CUISwitch::WindowProc(message, wParam, lParam);
}

LRESULT CUIPictureButton::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CButton::WindowProc(message, wParam, lParam);
}

LRESULT CUISwitch::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_KILLFOCUS)
        theGame->loseFocus(this);
    return CButton::WindowProc(message, wParam, lParam);
}

LRESULT CUIShapedButton::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_KILLFOCUS:
        theGame->loseFocus(this);
        break;
    case WM_HELPHITTEST:
        return GetDlgCtrlID() | 0x80000000;
    }
    return CUIPictureButton::WindowProc(message, wParam, lParam);
}

LRESULT CUIShapedPicture::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_KILLFOCUS)
        theGame->loseFocus(this);
    return CUIPicture::WindowProc(message, wParam, lParam);
}

CUIFilm::CUIFilm()
{
}

CUIFilm::~CUIFilm()
{
}

BEGIN_MESSAGE_MAP(CUIFilm, CButton)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

void CUIFilm::DrawItem(DRAWITEMSTRUCT *item)
{
    if (!directDrawFlag && smack && smackBuffer)
        SmackBufferBlit(smackBuffer, item->hDC, 0, 0, 0, 0, ((int *)smack)[1], ((int *)smack)[2]);
}

BOOL CUIFilm::OnEraseBkgnd(CDC *dc)
{
    return TRUE;
}
