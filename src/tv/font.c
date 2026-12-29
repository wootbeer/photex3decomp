/* wcc386 /4s /oatx /oe=20 /fpi /fp3 /zq */
#include "game.h"
#include "double.h"
int bigWidths[256];
unsigned char plainTable[256];
char unusedLetters[176];
unsigned char colorMap[256];
unsigned char *bigFontPictures[256];
unsigned char colorTable[32][32][32];
/* declared by address */
extern int clearColor, svgaFlag, viewHeight, viewWidth, viewBottom, viewTop, viewRight, viewLeft, penColor;
int allocFrameBuffer();
void createLightTable();
void computeMapSize();
int fileSize();
void loadPalette();
void finishLightTables();
unsigned char fogTable[4096];
unsigned char fogTableEnd[256];
void loadMixTable();
int drawLetter();
void setWindowSize();
void saveFogTable();
void saveLightTable();
int setScreenSize();
void resizeWindow();
extern unsigned char currentPalette[256][3];
extern unsigned char *frameBuffer;
typedef struct { unsigned short offset, segment; } DOSMEM;
DOSMEM allocDosMemory(int size);

/* The small letters, from the space: 64 bytes each, the width and then 8 rows. They stand here in the program, before
   plainPalette, and are the game's picture: link.py takes them from your GAME.EXE. */
extern unsigned char smallFont[96][64];
int plainPalette = 1;
void initLightTables(), initGraphics(), freeFont(), drawText(), drawLetterEdge(), drawBigText(), drawLine(),
    loadLevelMixTable(), drawPixel(), drawPoint3D();
int *depthLines[768];
unsigned char lightTable[4096];
unsigned char fogTableNear[256];
int *depthBuffer;
void *bigFont;
void drawClippedPoint3D(), clearRow(), drawBrightText(), drawColoredText(), drawClearText(), createFogTable(),
    loadFogTable(), loadLightTable(), createQuickColorMap(), loadQuickColorMap(), setGameMode(), setMenuMode();
int drawBigLetter(), bigTextWidth(), nearestColor(), textWidth(), drawBrightLetter(), drawColoredLetter(),
    drawClearLetter();

#include "level.h"
unsigned char *rows[768];
unsigned char mixedColors[65536];
DOSMEM frameBufferMemory;
extern LEVEL currentLevel;

void initLightTables(void)
{
    int i;

    for (i = 0; i < 256; i++)
        plainTable[i] = i;
    finishLightTables();
}

void finishLightTables(void)
{
}

int allocFrameBuffer(int width, int height)
{
    printf("Allocating frame buffer from DOS memory pool\n");
    if (!frameBufferMemory.segment) {
        frameBufferMemory = allocDosMemory(153600);
        if (!frameBufferMemory.segment)
            return 0;
    }
    frameBuffer = (unsigned char *)(frameBufferMemory.segment << 4);
    if (svgaFlag)
        depthBuffer = malloc(614400);
    else
        depthBuffer = malloc(256000);
    if (!depthBuffer)
        return 0;
    return 1;
}

/* The frame buffer, the palette and the large letters */
void initGraphics(void)
{
    int i, n, at;
    FILE *f;

    screenWidth = 0;
    screenHeight = 0;
    if (!allocFrameBuffer(gamePIXX, gamePIXY))
        error("No room for frame buffer.  Please run SETUP");
    if (!setScreenSize(320, 200))
        error("VRAM hose!");
    for (i = 0; i < 256; i++)
        plainTable[i] = i;
    setWindowSize(0, 0, screenWidth, screenHeight);
    loadPalette("vga.act");
    loadMixTable("vga.act");
    f = openFile("startup", "font.ndx", "rb");
    if (!f)
        error("Unable to open font.ndx");
    for (i = 32; i < 128; i++)
        fscanf(f, "%d\n", &bigWidths[i]);
    fclose(f);
    n = fileSize("startup", "font.bin");
    bigFont = malloc(n);
    if (!bigFont)
        error("Unable to malloc font memory");
    f = openFile("startup", "font.bin", "rb");
    if (!f)
        error("Unable to open font.bin");
    fread(bigFont, n, 1, f);
    fclose(f);
    at = 0;
    for (i = 32; i < 128; i++) {
        bigFontPictures[i] = (unsigned char *)bigFont + at;
        at += bigWidths[i] * 23;
    }
}

void freeFont(void)
{
    free(bigFont);
    bigFont = 0;
}

void drawText(unsigned char *s, int left, int y)
{
    int i, c, x = left, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128) {
            x += drawLetter(c, x, y);
            if (x > screenWidth) {
                x = left;
                y += 8;
            }
        }
    }
}

/* The black edge of a big letter */
void drawLetterEdge(int c, int x, int y)
{
    unsigned char *b;
    int width;
    unsigned char *p;
    int j;
    unsigned char *d, pixel, color, *a;

    if (y >= 1 && y + 24 < screenHeight && x >= 1 && x + 23 < screenWidth) {
        color = lightTable[0];
        if (c >= 32 && c < 128) {
            a = rows[y] + x;
            a--;
            b = rows[y + 1] + x;
            b--;
            d = rows[y - 1] + x;
            d--;
            width = bigWidths[c];
            p = bigFontPictures[c];
            for (y = 0; y < 23; y++) {
                for (j = 0; j < width; j++) {
                    pixel = *p;
                    if (pixel) {
                        a[0] = color;
                        a[1] = color;
                        a[2] = color;
                        b[0] = color;
                        b[1] = color;
                        b[2] = color;
                        d[0] = color;
                        d[1] = color;
                        d[2] = color;
                    }
                    p++;
                    a++;
                    b++;
                    d++;
                }
                a += screenWidth - width;
                b += screenWidth - width;
                d += screenWidth - width;
            }
        }
    }
}

/* A character with its shadow, darker by a shift */
int drawBigLetter(int c, int x, int y, int shift)
{
    int i, width;
    unsigned char *p, *from, pixel;

    drawLetterEdge(c, x, y);
    if (c >= 32 && c < 128) {
        width = bigWidths[c];
        from = bigFontPictures[c];
        p = frameBuffer + (y * screenWidth + x);
        for (y = 0; y < 23; y++) {
            for (i = 0; i < width; i++) {
                pixel = *from;
                if (pixel)
                    *p = lightTable[pixel >> shift];
                from++;
                p++;
            }
            p += screenWidth - width;
        }
        i = width;
    } else
        i = 0;
    return i;
}

void drawBigText(unsigned char *s, int x, int y, int shift)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++)
        x += drawBigLetter(*s++, x, y, shift);
}

int bigTextWidth(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0;
    unsigned i;

    for (i = 0; i < strlen(s); i++)
        n += bigWidths[*p++];
    return n;
}

/* A line, in the colour penColor */
void drawLine(int x1, int y1, int x2, int y2)
{
    int i, t, d, dx, dy, step = 1;
    unsigned char *pixel, color = lightTable[penColor & 255];

    if (y1 > y2) {
        t = x1;
        x1 = x2;
        x2 = t;
        t = y1;
        y1 = y2;
        y2 = t;
    }
    dx = x2 - x1;
    dy = y2 - y1;
    if (dx < 0) {
        step = -1;
        dx = -dx;
    }
    pixel = rows[y1] + x1;
    if (dx > dy) {
        d = dy * 2 - dx;
        for (i = 0; i <= dx; i++) {
            *pixel = color;
            if (d > 0) {
                pixel += screenWidth;
                d -= dx;
            }
            pixel += step;
            d += dy;
        }
    } else {
        d = dx * 2 - dy;
        for (i = 0; i <= dy; i++) {
            *pixel = color;
            if (d > 0) {
                pixel += step;
                d -= dy;
            }
            pixel += screenWidth;
            d += dx;
        }
    }
}

/* The colour of the palette nearest to this one */
int nearestColor(int r, int g, int b, int from, int to)
{
    int i, best, min = 9999999;

    for (i = from; i <= to; i++) {
        int dr, dg, db, d;

        dr = abs(r - currentPalette[i][0]);
        dg = abs(g - currentPalette[i][1]);
        db = abs(b - currentPalette[i][2]);
        d = dr * 30 + dg * 59 + db * 11;
        if (d < min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* The table of what two colours make together, or the file it was once kept in */
void loadMixTable(char *name)
{
    int b1;
    char *extension;
    int g1, i, g2, b;
    FILE *f;
    int j;
    char s[80];
    int r2, b2, r1, r, g;

    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("hose!");
    sprintf(extension, ".mix");
    f = openFile("fog", s, "rb");
    if (f) {
        fread(mixedColors, 256, 256, f);
        fclose(f);
    } else {
        for (i = 0; i < 256; i++)
            for (j = 0; j < 256; j++) {
                r1 = currentPalette[i][0];
                g1 = currentPalette[i][1];
                b1 = currentPalette[i][2];
                r2 = currentPalette[j][0];
                g2 = currentPalette[j][1];
                b2 = currentPalette[j][2];
                r = (r2 + r1) / 2;
                g = (g2 + g1) / 2;
                b = (b1 + b2) / 2;
                if (!(r1 | g1 | b1)) {
                    r = r2;
                    g = g2;
                    b = b2;
                }
                if (!(r2 | g2 | b2)) {
                    r = r1;
                    g = g1;
                    b = b1;
                }
                mixedColors[i * 256 + j] = nearestColor(r, g, b, 0, 256);
            }
        f = openFile("fog", s, "wb");
        if (!f)
            error("Unable to create mix file");
        fwrite(mixedColors, 256, 256, f);
        fclose(f);
    }
}

/* The table of a level's palette: with a plain palette all of it is worked out; else only the last 16 rows
   and columns, the others stay */
void loadLevelMixTable(char *name)
{
    int r, g, b, r1, g1, b1, r2, g2, b2;
    char *extension;
    int i, j;
    FILE *f;
    char s[80];

    if (!plainPalette) {
        for (i = 0; i < 256; i++)
            for (j = 0; j < 256; j++) {
                r1 = currentPalette[i][0];
                g1 = currentPalette[i][1];
                b1 = currentPalette[i][2];
                r2 = currentPalette[j][0];
                g2 = currentPalette[j][1];
                b2 = currentPalette[j][2];
                r = (r1 + r2) / 2;
                g = (g1 + g2) / 2;
                b = (b1 + b2) / 2;
                if (!(r1 | g1 | b1)) {
                    r = r2;
                    g = g2;
                    b = b2;
                }
                if (!(r2 | g2 | b2)) {
                    r = r1;
                    g = g1;
                    b = b1;
                }
                mixedColors[i * 256 + j] = colorTable[r / 8][g / 8][b / 8];
            }
        return;
    }
    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("hose!");
    sprintf(extension, ".mix");
    f = openFile("fog", s, "rb");
    if (f) {
        for (i = 0; i < 240; i++)
            fread(&mixedColors[i * 256 + 240], 16, 1, f);
        fread(&mixedColors[240 * 256], 4096, 1, f);
        fclose(f);
    } else {
        for (i = 0; i < 240; i++)
            for (j = 240; j < 256; j++) {
                r1 = currentPalette[i][0];
                g1 = currentPalette[i][1];
                b1 = currentPalette[i][2];
                r2 = currentPalette[j][0];
                g2 = currentPalette[j][1];
                b2 = currentPalette[j][2];
                r = (r1 + r2) / 2;
                g = (g1 + g2) / 2;
                b = (b1 + b2) / 2;
                if (!(r1 | g1 | b1)) {
                    r = r2;
                    g = g2;
                    b = b2;
                }
                if (!(r2 | g2 | b2)) {
                    r = r1;
                    g = g1;
                    b = b1;
                }
                mixedColors[i * 256 + j] = nearestColor(r, g, b, 0, 256);
            }
        for (i = 240; i < 256; i++)
            for (j = 0; j < 256; j++) {
                r1 = currentPalette[i][0];
                g1 = currentPalette[i][1];
                b1 = currentPalette[i][2];
                r2 = currentPalette[j][0];
                g2 = currentPalette[j][1];
                b2 = currentPalette[j][2];
                r = (r1 + r2) / 2;
                g = (g1 + g2) / 2;
                b = (b1 + b2) / 2;
                if (!(r1 | g1 | b1)) {
                    r = r2;
                    g = g2;
                    b = b2;
                }
                if (!(r2 | g2 | b2)) {
                    r = r1;
                    g = g1;
                    b = b1;
                }
                mixedColors[i * 256 + j] = nearestColor(r, g, b, 0, 256);
            }
        f = openFile("fog", s, "wb");
        if (!f)
            error("Unable to create mix file");
        for (i = 0; i < 240; i++)
            fwrite(&mixedColors[i * 256 + 240], 16, 1, f);
        fwrite(&mixedColors[240 * 256], 4096, 1, f);
        fclose(f);
    }
}

void loadPalette(char *name)
{
    FILE *f = openFile("art", name, "rb");

    if (!f)
        error("Unable to open VGA palette");
    fread(currentPalette, 768, 1, f);
    fclose(f);
}

int drawLetter(int c, int x, int y)
{
    int i, j, width;
    unsigned char *pixel, *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 8)
        return 0;
    if (y > screenHeight - 8)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++)
            *pixel++ = lightTable[*from++];
        *pixel = 0;
        pixel += screenWidth - width;
    }
    return width + 1;
}

void drawPixel(int x, int y)
{
    unsigned char *pixel;

    pixel = rows[y] + x;
    *pixel = lightTable[penColor & 255];
}

void drawPoint3D(int x, int y, int z)
{
    int screenX = mulDiv(x, scaleX, z) + centerX;
    int screenY = mulDiv(y, scaleY, z) + centerY;

    drawPixel(screenX >> 16, screenY >> 16);
}

void drawClippedPoint3D(int x, int y, int z)
{
    if (x <= z && x >= -z && y <= z && y >= -z)
        drawPoint3D(x, y, z);
}

void clearRow(int y)
{
    memset(rows[y], clearColor, screenWidth);
}

/* The part of the screen the world is seen in */
void setWindowSize(int left, int top, int right, int bottom)
{
    int width, height, x, y, edge;

    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right > screenWidth - 1)
        right = screenWidth - 1;
    if (bottom > screenHeight - 1)
        bottom = screenHeight - 1;
    width = right - left + 1;
    height = bottom - top;
    height++;
    x = (width / 2 & 0xfffe) - 1;
    y = height / 2;
    y = (y & 0xfffe) - 1;
    scaleX = x << 16;
    centerX = x + left + 1 << 16;
    scaleY = -y << 16;
    centerY = top + y + 1 << 16;
    edge = (centerX - scaleX) / 65536;
    viewLeft = edge;
    viewTop = (centerY + scaleY) / 65536;
    viewRight = (centerX + scaleX) / 65536;
    viewBottom = (centerY - scaleY) / 65536;
    viewWidth = width;
    viewHeight = height;
}

int textWidth(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0, c;
    unsigned i;

    for (i = 0; i < strlen(s); i++) {
        c = *p;
        if (c >= 32 && c < 128)
            n += smallFont[c - 32][0] + 1;
        p++;
    }
    return n;
}

int drawBrightLetter(int c, int x, int y)
{
    int i, j, width;
    unsigned char *pixel, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 8)
        return 0;
    if (y > screenHeight - 8)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, pixel++) {
            b = *from;
            if (b)
                *pixel = lightTable[b + 32];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

int drawColoredLetter(int c, int x, int y)
{
    int i, j, width;
    unsigned char *pixel, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 8)
        return 0;
    if (y > screenHeight - 8)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, pixel++) {
            b = *from;
            if (b)
                *pixel = lightTable[b + 32];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

int drawClearLetter(int c, int x, int y)
{
    int i, j, width;
    unsigned char *pixel, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 8)
        return 0;
    if (y > screenHeight - 8)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, pixel++) {
            b = *from;
            if (b)
                *pixel = lightTable[b];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

void drawBrightText(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += drawBrightLetter(c, x, y);
    }
}

void drawColoredText(unsigned char *s, int x, int y, int color)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += drawColoredLetter(c, x, y, color);
    }
}

void drawClearText(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += drawClearLetter(c, x, y);
    }
}

/* Sixteen steps of every colour towards one of them */
void createFogTable(int color)
{
    float toR, dr, r, toG, g;
    int j;
    float b, toB, dg;
    int i;
    float db;

    toR = currentPalette[color][0];
    toG = currentPalette[color][1];
    toB = currentPalette[color][2];
    for (i = 0; i < 256; i++) {
        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        dr = (toR - r) / 15.0f;
        dg = (toG - g) / 15.0f;
        db = (toB - b) / 15.0f;
        fogTable[i] = i;
        for (j = 1; j < 16; j++) {
            r += dr;
            g += dg;
            b += db;
            fogTable[j * 256 + i] = nearestColor((int)r, (int)g, (int)b, 0, 255);
        }
        penColor = i;
        drawPixel(i, screenHeight / 2);
        if (i & 31)
            flipFrame();
    }
}

void loadFogTable(char *name)
{
    int i;
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        createFogTable(currentLevel.fogColor);
        saveFogTable(name);
    }
    fread(fogTable, 256, 16, f);
    fclose(f);
    for (i = 0; i < 256; i++) {
        fogTableNear[i] = fogTable[i];
        fogTableEnd[i] = fogTable[15 * 256 + i];
    }
}

void saveFogTable(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        error("Unable to write fog tab");
    fwrite(fogTable, 256, 16, f);
    fclose(f);
}

/* The same for the light table; the first 96 colours change, the others are always bright */
void createLightTable(int color)
{
    float toB, toR, toG, b, g, r, dr, db, dg;
    int i, j;

    toR = currentPalette[color][0];
    toG = currentPalette[color][1];
    toB = currentPalette[color][2];
    for (i = 0; i < 256; i++) {
        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        dr = (toR - r) / 15.0f;
        dg = (toG - g) / 15.0f;
        db = (toB - b) / 15.0f;
        lightTable[i] = i;
        for (j = 1; j < 16; j++) {
            r += dr;
            g += dg;
            b += db;
            if (i < 96)
                lightTable[j * 256 + i] = nearestColor((int)r, (int)g, (int)b, 0, 239);
            else
                lightTable[j * 256 + i] = i;
        }
        penColor = i;
        drawPixel(i, screenHeight / 2);
        if (i & 31)
            flipFrame();
    }
}

void loadLightTable(char *name)
{
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        createLightTable(0);
        saveLightTable(name);
        return;
    }
    fread(lightTable, 256, 16, f);
    fclose(f);
}

void saveLightTable(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        error("Unable to write light tab");
    fwrite(lightTable, 256, 16, f);
    fclose(f);
}

/* The size of the screen, and where its rows begin */
int setScreenSize(int w, int h)
{
    int y;

    screenWidth = w;
    screenHeight = h;
    for (y = 0; y < screenHeight; y++) {
        rows[y] = frameBuffer + y * screenWidth;
        depthLines[y] = depthBuffer + y * screenWidth;
    }
    return 1;
}

void createQuickColorMap(void)
{
    int r, g, b;

    for (r = 0; r < 32; r++)
        for (g = 0; g < 32; g++)
            for (b = 0; b < 32; b++)
                colorTable[r][g][b] = nearestColor(r * 8, g * 8, b * 8, 0, 240);
}

/* Which colour of the palette is nearest to every other, and how its first one becomes this one */
void loadQuickColorMap(char *name)
{
    char s[80], *extension;
    unsigned char *palette;
    int i, n;
    int r, g, b;
    FILE *f;

    palette = malloc(768);
    if (!palette)
        error("Cannot malloc 768");
    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("hose!");
    sprintf(extension, ".map");
    f = openFile("fog", s, "rb");
    if (!f) {
        createQuickColorMap();
        f = openFile("fog", s, "wb");
        if (!f)
            error("Unable to write quick map!");
        fwrite(colorTable, 1, 32768, f);
        fclose(f);
    } else {
        fread(colorTable, 1, 32768, f);
        fclose(f);
    }
    f = openFile("art", "vga.act", "rb");
    if (!f)
        error("vga.act hose");
    fread(palette, 1, 768, f);
    fclose(f);
    n = 0;
    for (i = 0; i < 768; i++)
        if (((unsigned char *)currentPalette)[i] == palette[i])
            n++;
    if (n == 768)
        plainPalette = 1;
    else {
        plainPalette = 0;
        for (i = 0; i < 256; i++) {
            r = palette[i * 3];
            g = palette[i * 3 + 1];
            b = palette[i * 3 + 2];
            colorMap[i] = nearestColor(r, g, b, 0, 239);
        }
    }
    free(palette);
}

void setGameMode(void)
{
    if (!setScreenSize(gamePIXX, gamePIXY)) {
        gamePIXX = 320;
        gamePIXY = 200;
        if (!setScreenSize(320, 200))
            error("FB frag 1");
    }
    setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
    setVideoMode();
    resizeWindow();
}

void setMenuMode(void)
{
    if (!setScreenSize(320, 200))
        error("FB frag 2");
    setWindowSize(0, 0, 319, 199);
    setVideoMode();
}

void resizeWindow(void)
{
    int width, height, left, top, right;

    setWindowSize(0, 0, screenWidth, screenHeight);
    clearFrame();
    flipFrame();
    if (boomZoom == 0xf000) {
        width = gamePIXX;
        height = gamePIXY * 3 / 5;
    } else {
        width = fixMul(gamePIXX - 1, boomZoom);
        height = fixMul(gamePIXY - 1, boomZoom);
    }
    left = (gamePIXX - width) / 2;
    right = gamePIXX - left;
    top = (gamePIXY - height) / 2;
    setWindowSize(left, top, right, gamePIXY - top);
    computeMapSize();
}
