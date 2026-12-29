#include "game.h"
#include <ctype.h>

extern struct { struct { int size, width, height; } head; } frameInfo;

/* Two rows more than the file has: the first and the last once again */
unsigned char mixedColors[65536], fogTableNear[18][256], fogLightTable[18][256];
int bigWidths[256];
unsigned char *bigFontPictures[256];
void clipLine2D(int x1, int y1, int x2, int y2, int left, int top, int right, int bottom);
extern unsigned char smallFont[256][48];

/* The game's colors come in ramps. Windows keeps ten colors at each end of the palette for itself, so the ramps
   have to do with 20 colors less */
struct { int first, last; float room, size; } ramps[11];
unsigned char paletteMap[256], paletteUnmap[256];

int *depthLines[768];
extern int *depthBuffer, plainPalette;
extern void *bigFont, *depthMemory;
unsigned char colorTable[32][32][32], *rows[768], lightTable[18 * 256], colorMap[256];

unsigned short wideColors[256];
unsigned int reciprocals[1024];
static unsigned char mixedCopy[65536];

void initShadeRamps(void)
{
    int j, i;
    float place;

    ramps[0].first = 0;
    ramps[0].last = 31;
    ramps[1].first = 32;
    ramps[1].last = 63;
    ramps[2].first = 64;
    ramps[2].last = 95;
    ramps[3].first = 96;
    ramps[3].last = 127;
    ramps[4].first = 128;
    ramps[4].last = 143;
    ramps[5].first = 144;
    ramps[5].last = 159;
    ramps[6].first = 160;
    ramps[6].last = 175;
    ramps[7].first = 176;
    ramps[7].last = 191;
    ramps[8].first = 192;
    ramps[8].last = 223;
    ramps[9].first = 224;
    ramps[9].last = 239;
    ramps[10].first = 240;
    ramps[10].last = 255;
    for (i = 0; i < 11; i++) {
        ramps[i].room = ramps[i].last - ramps[i].first + 1;
        ramps[i].size = ramps[i].last - ramps[i].first + 1;
    }
    j = 0;
    for (i = 0; i < 20; i++) {
        ramps[j].room -= 1.0f;
        j++;
        if (j >= 11)
            j = 0;
    }
    place = 10.0f;
    for (i = 0; i < 11; i++)
        for (j = ramps[i].first; j <= ramps[i].last; j++) {
            paletteMap[j] = place;
            place += ramps[i].room / ramps[i].size;
        }
    for (i = 10; i < 246; i++)
        for (j = 0; j < 256; j++)
            if (paletteMap[j] == i) {
                paletteUnmap[i] = j;
                break;
            }
}

/* These lie behind the small font in the program. */
void *bigFont = 0;
int *depthBuffer = 0;
void *depthMemory = 0;
int plainPalette = 1, radarSpace = 0;
/* The palette's ranges of one color each, from dark to bright; not used */
/* The first and the last color of each range of the palette; nothing uses it */
int colorRanges[11][2] = {
    { 0, 31 }, { 32, 63 }, { 64, 95 }, { 96, 111 }, { 112, 127 }, { 128, 143 }, { 144, 159 }, { 160, 175 }, { 176, 191 },
    { 192, 207 }, { 208, 223 }
};

void translateMixTable(void)
{
    int i, j, k;

    for (i = 0; i < 256; i++) {
        int from = paletteUnmap[i];

        for (j = 0; j < 256; j++)
            mixedCopy[i * 256 + j] = paletteMap[mixedColors[from * 256 + j]];
    }
    memcpy(mixedColors, mixedCopy, 65536);
    for (k = 0; k < 256; k++)
        mixedColors[k * 256] = k;
}

void translateLightTable(void)
{
    int i, j;

    memcpy(fogLightTable, lightTable, 18 * 256);
    for (i = 0; i < 18; i++)
        for (j = 0; j < 256; j++)
            lightTable[i * 256 + j] = paletteMap[lightTable[i * 256 + j]];
}

void translateFogTable(void)
{
    int i, j;

    for (i = 0; i < 18; i++)
        for (j = 0; j < 256; j++)
            fogTableNear[i][j] = paletteMap[fogTableNear[i][j]];
}

int allocDepthBuffer(int width, int height)
{
    int ok;

    if (!svgaFlag)
        depthMemory = malloc(320 * 400 * 4 + 32);
    else
        depthMemory = malloc(640 * 480 * 4 + 32);
    if (!depthMemory)
        ok = 0;
    else {
        depthBuffer = (int *)((int)depthMemory + 16 & ~15);
        ok = 1;
    }
    return ok;
}

/* The frame buffer, the palette and the large letters */
void initGraphics(void)
{
    int i, n, at;
    unsigned j;
    FILE *f;

    screenWidth = 0;
    screenHeight = 0;
    if (!allocDepthBuffer(320, 200))
        error("No room for frame buffer.  Please run SETUP");
    if (!setScreenSize(320, 200))
        error("VRAM hose!");
    initShadeRamps();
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
    reciprocals[0] = 0xffffffff;
    for (j = 1; j < 1024; j++)
        reciprocals[j] = 0xffffffff / j;
}

void freeFont(void)
{
    free(bigFont);
    bigFont = 0;
    if (depthMemory) {
        free(depthMemory);
        depthBuffer = 0;
    }
}

/* Text with a new line at the right side, and where it says so */
void drawTextWrapped(char *text, int left, int y, int right, int bottom)
{
    int i, x = left, n = strlen(text);

    for (i = 0; i < n; i++) {
        if (text[i] == '\n') {
            x = left;
            y += 7;
            if (y > bottom)
                break;
        }
        if (text[i] == '\\' && text[i + 1] == 'n') {
            i++;
            x = left;
            y += 7;
            if (y > bottom)
                break;
        }
        if (text[i] >= 32 && text[i] < 256) {
            x += drawLetter(text[i], x, y);
            if (x > right) {
                x = left;
                y += 7;
                if (y > bottom)
                    break;
            }
        }
    }
}

/* Puts ends of lines where the text gets too wide */
void breakText(char *text, int width, char *to)
{
    char word[256], *p;
    int i, n, more = 1;

    if (!*text)
        *to = 0;
    else {
        strcpy(to, text);
        n = textWidth(to);
        if (n > width) {
            p = to;
            while (more) {
                if (!*p || isspace(*p) || *p == '\n') {
                    i = p - to;
                    memcpy(word, to, i);
                    word[i] = 0;
                    n = textWidth(word);
                    if (n > width) {
                        p--;
                        while (*p != '\n' && *p != ' ')
                            p--;
                        *p = '\n';
                    }
                    if (*p == '\n')
                        to = p + 1;
                    if (!*p)
                        more = 0;
                }
                p++;
            }
        }
    }
}

void drawTextInside(char *text, int left, int y, int right, int bottom, int color)
{
    int x = left, n = strlen(text), i;

    for (i = 0; i < n; i++) {
        if (text[i] == '\n') {
            x = left;
            y += 7;
            if (y > bottom)
                break;
        }
        if (text[i] == '\\' && text[i + 1] == 'n') {
            i++;
            x = left;
            y += 7;
            if (y > bottom)
                break;
        } else if (text[i] >= 32 && text[i] < 256) {
            x += drawColoredLetter(text[i], x, y, color);
            if (x > right) {
                x = left;
                y += 7;
                if (y > bottom)
                    break;
            }
        }
    }
}

void drawText(char *text, int x, int y)
{
    drawTextWrapped(text, x, y, screenWidth, screenHeight);
}

/* The black edge of a big letter */
void drawLetterEdge(int letter, int x, int y)
{
    unsigned char *below;
    int width;
    unsigned char *picture;
    int i, j;
    unsigned char *above, pixel, color;

    if (y >= 1 && y + 24 < screenHeight && x >= 1 && x + 23 < screenWidth) {
        color = lightTable[0];
        if (letter >= 32 && letter < 128) {
            unsigned char *line;

            width = bigWidths[letter];
            picture = bigFontPictures[letter];
            for (i = 0; i < 23; i++) {
                line = rows[y + i] + x - 1;
                below = rows[y + i + 1] + x - 1;
                above = rows[y + i - 1] + x - 1;
                for (j = 0; j < width; j++) {
                    pixel = *picture;
                    if (pixel) {
                        line[0] = color;
                        line[1] = color;
                        line[2] = color;
                        below[0] = color;
                        below[1] = color;
                        below[2] = color;
                        above[0] = color;
                        above[1] = color;
                        above[2] = color;
                    }
                    picture++;
                    line++;
                    below++;
                    above++;
                }
            }
        }
    }
}

/* A character with its shadow, darker by a shift */
int drawBigLetter(int letter, int x, int y, int shift)
{
    unsigned char *to, *from, pixel;
    int i, j, width;

    drawLetterEdge(letter, x, y);
    if (letter >= 32 && letter < 128) {
        width = bigWidths[letter];
        from = bigFontPictures[letter];
        for (j = 0; j < 23; j++) {
            to = rows[y + j] + x;
            for (i = 0; i < width; i++) {
                pixel = *from;
                if (pixel)
                    *to = lightTable[pixel >> shift];
                from++;
                to++;
            }
        }
        return width;
    }
    return 0;
}

void drawBigText(char *text, int x, int y, int shift)
{
    int i, n = strlen(text);

    for (i = 0; i < n; i++)
        x += drawBigLetter(text[i], x, y, shift);
}

int bigTextWidth(char *text)
{
    int n = 0;
    unsigned i;

    for (i = 0; i < strlen(text); i++)
        n += bigWidths[text[i]];
    return n;
}

void drawPixel(int x, int y)
{
    if (colorBits == 8)
        rows[y][x] = lightTable[penColor & 255];
    else
        ((unsigned short *)rows[y])[x] = wideColors[penColor & 255];
}

/* Unless something is in front of it */
void drawPixelBehind(int x, int y, int depth)
{
    if (depthLines[y][x] < depth)
        rows[y][x] = lightTable[penColor & 255];
}

void drawLine(int x1, int y1, int x2, int y2)
{
    int i, swap, error, dx, dy, step = 1;

    if (y1 > y2) {
        swap = x1;
        x1 = x2;
        x2 = swap;
        swap = y1;
        y1 = y2;
        y2 = swap;
    }
    dy = y2 - y1;
    dx = x2 - x1;
    if (dx < 0) {
        step = -1;
        dx = -dx;
    }
    if (dx > dy) {
        error = dy * 2 - dx;
        for (i = 0; i <= dx; i++) {
            drawPixel(x1, y1);
            if (error > 0) {
                y1++;
                error -= dx;
            }
            x1 += step;
            error += dy;
        }
    } else {
        error = dx * 2 - dy;
        for (i = 0; i <= dy; i++) {
            drawPixel(x1, y1);
            if (error > 0) {
                x1 += step;
                error -= dy;
            }
            y1++;
            error += dx;
        }
    }
}

/* The colour of the palette nearest to this one */
int nearestColor(int red, int green, int blue, int from, int to)
{
    int i, min, best;

    min = 9999999;

    for (i = from; i <= to; i++) {
        int redOff, greenOff, blueOff, distance;

        greenOff = abs(green - currentPalette[i][1]);
        blueOff = abs(blue - currentPalette[i][2]);
        redOff = abs(red - currentPalette[i][0]);
        distance = redOff * 29 + greenOff * 58 + blueOff * 15;
        if (distance < min) {
            min = distance;
            best = i;
        }
    }
    return best;
}

/* The table of what two colours make together, or the file it was once kept in */
void loadMixTable(char *name)
{
    char s[80], *extension;
    FILE *f;
    int i, j, r, g, b, green1, red1, blue1, red2, green2, blue2;

    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("hose!");
    sprintf(extension, ".mix");
    f = openFile("fog", s, "rb");
    if (f) {
        fread(mixedColors, 256, 256, f);
        fclose(f);
        translateMixTable();
    } else {
        for (i = 0; i < 256; i++)
            for (j = 0; j < 256; j++) {
                red1 = currentPalette[i][0];
                green1 = currentPalette[i][1];
                blue1 = currentPalette[i][2];
                red2 = currentPalette[j][0];
                green2 = currentPalette[j][1];
                blue2 = currentPalette[j][2];
                r = (red1 + red2) / 2;
                g = (green1 + green2) / 2;
                b = (blue1 + blue2) / 2;
                if (!(red1 | green1 | blue1)) {
                    r = red2;
                    g = green2;
                    b = blue2;
                }
                if (!(red2 | green2 | blue2)) {
                    r = red1;
                    g = green1;
                    b = blue1;
                }
                mixedColors[i * 256 + j] = nearestColor(r, g, b, 0, 256);
            }
        f = openFile("fog", s, "wb");
        if (!f)
            error("Unable to create mix file");
        fwrite(mixedColors, 256, 256, f);
        fclose(f);
        translateMixTable();
    }
}

/* The same with the quick table, for a level with its own palette */
void makeMixTable(char *name)
{
    int r, g, b, r1, g1, b1, r2, g2, b2, i, j;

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
    translateMixTable();
}

void loadPalette(char *name)
{
    FILE *f = openFile("art", name, "rb");

    if (!f)
        error("Unable to open VGA palette");
    fread(currentPalette, 768, 1, f);
    fclose(f);
}

int drawLetter(int letter, int x, int y)
{
    int i, j, width;
    unsigned char *pixel;
    unsigned short *q;
    char *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    from = smallFont[letter - 32];
    width = *from++;
    if (colorBits == 8) {
        for (j = 0; j < 7; j++) {
            pixel = rows[y + j] + x;
            for (i = 0; i < width; i++)
                *pixel++ = lightTable[*from++ * 16];
            *pixel = lightTable[0];
        }
    } else {
        for (j = 0; j < 7; j++) {
            q = (unsigned short *)rows[y + j] + x;
            for (i = 0; i < width; i++)
                *q++ = wideColors[*from++ * 16];
            *q = 0;
        }
    }
    return width + 1;
}

void drawPoint3D(int x, int y, int z)
{
    int screenX = mulDiv(x, scaleX, z) + centerX;
    int screenY = mulDiv(y, scaleY, z) + centerY;

    drawPixel(screenX >> 16, screenY >> 16);
}

void drawClippedPoint3D(int x, int y, int z)
{
    if (z > 0 && x <= z && x >= -z && y <= z && y >= -z)
        drawPoint3D(x, y, z);
}

/* The part of the screen the world is seen in */
void setWindowSize(int left, int top, int right, int bottom)
{
    int height, x, y, width;

    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right > screenWidth - 1)
        right = screenWidth - 1;
    if (bottom > screenHeight - 1)
        bottom = screenHeight - 1;
    viewWidth = width = right - left + 1;
    viewHeight = height = bottom - top + 1;
    x = (width / 2 & 0xfffe) - 1;
    y = (height / 2 & 0xfffe) - 1;
    scaleX = x << 16;
    scaleY = -(y << 16);
    centerX = left + x + 1 << 16;
    centerY = top + y + 1 << 16;
    viewLeft = (centerX - scaleX) / 65536;
    viewTop = (centerY + scaleY) / 65536;
    viewRight = (centerX + scaleX) / 65536;
    viewBottom = (centerY - scaleY) / 65536;
}

int textWidth(char *text)
{
    int letter, n = 0;
    unsigned i;

    for (i = 0; i < strlen(text); i++) {
        letter = text[i];
        if (letter >= 32 && letter < 256)
            n += smallFont[letter - 32][0] + 1;
    }
    return n;
}

int drawBrightLetter(int letter, int x, int y)
{
    int tmp;
    int i, j, width;
    unsigned char *pixel;
    unsigned short *q;
    char *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    tmp = smallFont[letter - 32];
    from = tmp;
    width = *from++;
    if (colorBits == 8) {
        for (j = 0; j < 7; j++) {
            pixel = rows[y + j] + x;
            for (i = 0; i < width; i++) {
                if (*from)
                    *pixel = lightTable[56];
                else
                    *pixel = lightTable[0];
                from++;
                pixel++;
            }
            *pixel = lightTable[0];
        }
    } else {
        for (j = 0; j < 7; j++) {
            q = (unsigned short *)rows[y + j] + x;
            for (i = 0; i < width; i++) {
                if (*from)
                    *q = wideColors[56];
                else
                    *q = wideColors[0];
                from++;
                q++;
            }
            *q = wideColors[0];
        }
    }
    return width + 1;
}

int drawColoredLetter(int letter, int x, int y, int color)
{
    int i, j, width;
    unsigned char *pixel;
    unsigned short *q;
    char *from, dot;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    from = smallFont[letter - 32];
    width = *from++;
    if (colorBits == 8) {
        for (j = 0; j < 7; j++) {
            pixel = rows[y + j] + x;
            for (i = 0; i < width; i++) {
                dot = *from;
                if (dot)
                    *pixel = lightTable[color];
                from++;
                pixel++;
            }
        }
    } else {
        for (j = 0; j < 7; j++) {
            q = (unsigned short *)rows[y + j] + x;
            for (i = 0; i < width; i++) {
                dot = *from;
                if (dot)
                    *q = wideColors[color];
                from++;
                q++;
            }
        }
    }
    return width + 1;
}

int drawClearLetter(int letter, int x, int y)
{
    int picture;
    int i, j, width;
    unsigned char *pixel;
    unsigned short *q;
    char *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    picture = smallFont[letter - 32];
    from = picture;
    width = *from++;
    if (colorBits == 8) {
        for (j = 0; j < 7; j++) {
            pixel = rows[y + j] + x;
            for (i = 0; i < width; i++) {
                if (*from)
                    *pixel = lightTable[16];
                from++;
                pixel++;
            }
        }
    } else {
        for (j = 0; j < 7; j++) {
            q = (unsigned short *)rows[y + j] + x;
            for (i = 0; i < width; i++) {
                if (*from)
                    *q = wideColors[16];
                from++;
                q++;
            }
        }
    }
    return width + 1;
}

void drawBrightText(char *text, int x, int y)
{
    int i, n = strlen(text);

    for (i = 0; i < n; i++) {
        if (text[i] >= 32 && text[i] < 256)
            x += drawBrightLetter(text[i], x, y);
    }
}

void drawColoredText(char *text, int x, int y, int color)
{
    int i, n = strlen(text);

    for (i = 0; i < n; i++) {
        if (text[i] >= 32 && text[i] < 256)
            x += drawColoredLetter(text[i], x, y, color);
    }
}

void drawClearText(char *text, int x, int y)
{
    int i, n = strlen(text);

    for (i = 0; i < n; i++) {
        if (text[i] >= 32 && text[i] < 256)
            x += drawClearLetter(text[i], x, y);
    }
}

/* Sixteen steps of every colour towards one of them */
void createFogTable(int color)
{
    float r, g, b, redStep, greenStep, blueStep, toR, toG, toB;
    int i, j;

    toR = currentPalette[color][0];
    toG = currentPalette[color][1];
    toB = currentPalette[color][2];
    for (i = 0; i < 256; i++) {
        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        redStep = (toR - r) / 15.0f;
        greenStep = (toG - g) / 15.0f;
        blueStep = (toB - b) / 15.0f;
        fogTableNear[1][i] = i;
        for (j = 1; j < 16; j++) {
            r += redStep;
            g += greenStep;
            b += blueStep;
            fogTableNear[j + 1][i] = nearestColor((int)r, (int)g, (int)b, 0, 255);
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
        f = openFile("fog", name, "rb");
    }
    if (f) {
        fread(fogTableNear[1], 256, 16, f);
        fclose(f);
    } else
        error("Unable to read fog table.");
    for (i = 0; i < 256; i++) {
        fogTableNear[0][i] = fogTableNear[1][i];
        fogTableNear[16][i] = currentLevel.fogColor;
        fogTableNear[17][i] = currentLevel.fogColor;
    }
    translateFogTable();
    setFogColor(currentLevel.fogColor);
}

void saveFogTable(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        error("Unable to write fog tab");
    fwrite(fogTableNear[1], 256, 16, f);
    fclose(f);
}

/* The same for the light table; the first 96 colours change, the others are always bright */
void createLightTable(int color)
{
    float toB, toR, toG, b, g, r, redStep, blueStep, greenStep;
    int i, j;

    toR = currentPalette[color][0];
    toG = currentPalette[color][1];
    toB = currentPalette[color][2];
    for (i = 0; i < 256; i++) {
        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        redStep = (toR - r) / 15.0f;
        greenStep = (toG - g) / 15.0f;
        blueStep = (toB - b) / 15.0f;
        lightTable[256 + i] = i;
        for (j = 1; j < 16; j++) {
            r += redStep;
            g += greenStep;
            b += blueStep;
            if (i < 240)
                lightTable[j * 256 + 256 + i] = nearestColor((int)r, (int)g, (int)b, 0, 239);
            else
                lightTable[j * 256 + 256 + i] = i;
        }
        penColor = i;
        drawPixel(i, screenHeight / 2);
        if (i & 31)
            flipFrame();
    }
}

void loadLightTable(char *name)
{
    int i, j;
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        createLightTable(0);
        saveLightTable(name);
    } else {
        fread(&lightTable[256], 256, 16, f);
        fclose(f);
    }
    for (i = 0; i < 256; i++) {
        lightTable[i] = lightTable[256 + i];
        lightTable[17 * 256 + i] = lightTable[16 * 256 + i];
    }
    for (j = 0; j < 18; j++) {              /* these stay as bright as they are */
        lightTable[j * 256 + 103] = 103;
        lightTable[j * 256 + 119] = 119;
        lightTable[j * 256 + 143] = 143;
        lightTable[j * 256 + 152] = 152;
        lightTable[j * 256 + 135] = 135;
        lightTable[j * 256 + 207] = 207;
    }
    translateLightTable();
}

void saveLightTable(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        error("Unable to write light tab");
    fwrite(&lightTable[256], 256, 16, f);
    fclose(f);
}

/* The size of the screen, and where its rows begin */
int setScreenSize(int width, int height)
{
    int y;

    screenWidth = width;
    screenHeight = height;
    for (y = 0; y < screenHeight; y++) {
        rows[y] = frameBuffer + y * frameInfo.head.width;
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
                colorTable[r][g][b] = nearestColor(r * 8, g * 8, b * 8, 0, 239);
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

/* The screen of the game and the window in it; there is room for the radar below when it is lower */
void setGameMode(void)
{
    int width, height, left, top, right, bottom;

    if (!setScreenSize(gamePIXX, gamePIXY))
        error("FB frag 1");
    setWindowSize(0, 0, gamePIXX - 1, gamePIXY - 1);
    renewBitmap();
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
    bottom = gamePIXY - top;
    if (boomZoom == 0xf000) {
        top -= radarSpace;
        bottom -= radarSpace;
    }
    setWindowSize(left, top, right, bottom);
    colorBits = 8;
    startGameColors();
    setGameDisplay();
}

void setMenuMode(void)
{
    startMenuColors();
    colorBits = 8;
    if (!setScreenSize(320, 200))
        error("FB frag 2");
    setWindowSize(0, 0, 319, 199);
    renewBitmap();
    setMenuDisplay();
}

void resizeWindow(void)
{
    int width, height, left, top, right, bottom;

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
    bottom = gamePIXY - top;
    if (boomZoom == 0xf000) {
        top -= radarSpace;
        bottom -= radarSpace;
    }
    setWindowSize(left, top, right, bottom);
}

/* A point as large as one of a screen of 320x200 */
void drawSizedDot(int x, int y, int z)
{
    if (z > 0 && x <= z && x >= -z && y <= z && y >= -z) {
        switch (screenHeight) {
        case 200:
            drawPoint3D(x, y, z);
            break;
        case 400: {
            int screenX = mulDiv(x, scaleX, z) + centerX >> 16;
            int screenY = mulDiv(y, scaleY, z) + centerY >> 16;

            if (screenX >= 0 && screenX <= 319 && screenY >= 0 && screenY <= 398) {
                drawPixel(screenX, screenY);
                drawPixel(screenX, screenY + 1);
            }
            break;
        }
        case 480: {
            int screenX = mulDiv(x, scaleX, z) + centerX >> 16;
            int screenY = mulDiv(y, scaleY, z) + centerY >> 16;

            if (screenX >= 0 && screenX <= 639 && screenY >= 0 && screenY <= 478) {
                drawPixel(screenX, screenY);
                drawPixel(screenX + 1, screenY);
                drawPixel(screenX + 1, screenY + 1);
                drawPixel(screenX, screenY + 1);
            }
            break;
        }
        default:
            error("draw320x200SizeDot: unknown graphics option");
            break;
        }
    }
}

void drawClippedLine(int x1, int y1, int x2, int y2)
{
    clipLine2D(x1, y1, x2, y2, viewLeft, viewTop, viewRight, viewBottom);
}

void clipLine2D(int x1, int y1, int x2, int y2, int left, int top, int right, int bottom)
{
    int dx = x2 - x1, dy = y2 - y1;
    int code1 = edgesPassed(x1, y1, left, top, right, bottom);
    int code2 = edgesPassed(x2, y2, left, top, right, bottom);
    int tries, code, x, y, seen, part;

    for (tries = 0; tries < 8; tries++) {
        if (!code1 && !code2) {
            seen = 1;
            break;
        }
        if (code1 & code2) {
            seen = 0;
            break;
        }
        code = code1;
        if (!code)
            code = code2;
        if (code & 1) {
            part = mulDiv(bottom - y1, 65536, dy);
            x = x1 + fixMul(dx, part);
            y = bottom;
        } else if (code & 2) {
            part = mulDiv(top - y1, 65536, dy);
            x = x1 + fixMul(dx, part);
            y = top;
        } else if (code & 4) {
            part = mulDiv(right - x1, 65536, dx);
            x = right;
            y = y1 + fixMul(dy, part);
        } else if (code & 8) {
            part = mulDiv(left - x1, 65536, dx);
            x = left;
            y = y1 + fixMul(dy, part);
        }
        if (code1) {
            x1 = x;
            y1 = y;
            code1 = edgesPassed(x1, y1, left, top, right, bottom);
        } else {
            x2 = x;
            y2 = y;
            code2 = edgesPassed(x2, y2, left, top, right, bottom);
        }
    }
    if (tries == 8)
        error("2d line clipping exceeded max iterations");
    if (seen)
        drawLine(x1, y1, x2, y2);
}

/* Which edges of the rectangle the point is outside of */
int edgesPassed(int x, int y, int left, int top, int right, int bottom)
{
    int code = 0;

    if (y > bottom)
        code = 1;
    if (y < top)
        code |= 2;
    if (x > right)
        code |= 4;
    if (x < left)
        code |= 8;
    return code;
}
