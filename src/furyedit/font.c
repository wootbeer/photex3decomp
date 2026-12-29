/* As in Fury3, but with smaller letters, and after making a table that is missing the editor reads it back from its file */
#include "game.h"

/* Two rows more than the file has: the first and the last once again */
unsigned char mixedColors[65536], fogTableNear[18][256];
int bigWidths[256];
unsigned char *bigFontPictures[256];
void *bigFont;
extern int clearColor;
extern unsigned char smallFont[][48];

/* The game's colors come in ramps. Windows keeps ten colors at each end of the palette for itself, so the ramps
   have to do with 20 colors less */
struct { int first, last; float room, size; } ramps[11];
unsigned char paletteMap[256];

int *depthLines[768], *depthBuffer;
unsigned char colorTable[32][32][32], *rows[768], lightTable[4096], colorMap[256];

int plainPalette = 1;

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
    ramps[4].last = 159;
    ramps[5].first = 160;
    ramps[5].last = 167;
    ramps[6].first = 168;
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
}

void translateMixTable(void)
{
    int i, j, color;

    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++) {
            color = mixedColors[(i << 8) + j];
            mixedColors[(i << 8) + j] = paletteMap[color];
        }
    for (i = 0; i < 256; i++)
        for (j = 0; j < 256; j++)
            mixedColors[(i << 8) + j] = paletteMap[i];
}

void translateLightTable(void)
{
    int i, j;

    for (i = 0; i < 16; i++)
        for (j = 0; j < 256; j++)
            lightTable[(i << 8) + j] = paletteMap[lightTable[(i << 8) + j]];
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
    depthBuffer = malloc(width * height * 4);
    return depthBuffer != 0;
}

/* The frame buffer, the palette and the large letters */
void initGraphics(void)
{
    FILE *f;
    int i, n, at;

    screenWidth = 0;
    screenHeight = 0;
    if (!allocDepthBuffer(gamePIXX, gamePIXY))
        error("Out of memory. If you are using WFW 3.11, see README for information on creating a swap file.");
    if (!setScreenSize(320, 200))
        error("Video RAM error.");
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
        error("Unable to allocate font memory.");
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

void drawText(char *s, int left, int y)
{
    int i, x = left, n = strlen(s);

    for (i = 0; i < n; i++) {
        if (s[i] >= 32 && s[i] < 128) {
            x += drawLetter(s[i], x, y);
            if (x > screenWidth) {
                x = left;
                y += 7;
            }
        }
    }
}

/* The black edge of a big letter */
void drawLetterEdge(int letter, int x, int y)
{
    unsigned char *below, *picture, *above, pixel, color;
    int width, j;

    if (y >= 1 && y + 24 < screenHeight && x >= 1 && x + 23 < screenWidth) {
        color = lightTable[0];
        if (letter >= 32 && letter < 128) {
            unsigned char *line;

            line = rows[y] + x;
            line--;
            below = rows[y + 1] + x;
            below--;
            above = rows[y - 1] + x;
            above--;
            width = bigWidths[letter];
            picture = bigFontPictures[letter];
            for (y = 0; y < 23; y++) {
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
                line += screenWidth - width;
                below += screenWidth - width;
                above += screenWidth - width;
            }
        }
    }
}

/* A character with its shadow, darker by a shift */
int drawBigLetter(int letter, int x, int y, int shift)
{
    int i, width;
    unsigned char *to, *from, pixel;

    drawLetterEdge(letter, x, y);
    if (letter >= 32 && letter < 128) {
        to = frameBuffer + (y * screenWidth + x);
        width = bigWidths[letter];
        from = bigFontPictures[letter];
        for (y = 0; y < 23; y++) {
            for (i = 0; i < width; i++) {
                pixel = *from;
                if (pixel)
                    *to = lightTable[pixel >> shift];
                from++;
                to++;
            }
            to += screenWidth - width;
        }
        i = width;
    } else
        i = 0;
    return i;
}

void drawBigText(char *s, int x, int y, int shift)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++)
        x += drawBigLetter(s[i], x, y, shift);
}

int bigTextWidth(char *s)
{
    int n = 0;
    unsigned i;

    for (i = 0; i < strlen(s); i++)
        n += bigWidths[s[i]];
    return n;
}

/* A line, in the colour penColor */
void drawLine(int x1, int y1, int x2, int y2)
{
    int i, swap, error, dx, dy, step = 1;
    unsigned char *pixel, color = lightTable[penColor & 255];

    if (y1 > y2) {
        swap = x1;
        x1 = x2;
        x2 = swap;
        swap = y1;
        y1 = y2;
        y2 = swap;
    }
    dx = x2 - x1;
    dy = y2 - y1;
    if (dx < 0) {
        step = -1;
        dx = -dx;
    }
    pixel = rows[y1] + x1;
    if (dx > dy) {
        error = dy * 2 - dx;
        for (i = 0; i <= dx; i++) {
            *pixel = color;
            if (error > 0) {
                pixel += screenWidth;
                error -= dx;
            }
            pixel += step;
            error += dy;
        }
    } else {
        error = dx * 2 - dy;
        for (i = 0; i <= dy; i++) {
            *pixel = color;
            if (error > 0) {
                pixel += step;
                error -= dy;
            }
            pixel += screenWidth;
            error += dx;
        }
    }
}

/* The colour of the palette nearest to this one */
int nearestColor(int r, int g, int b, int from, int to)
{
    int i, best, min = 9999999;

    for (i = from; i <= to; i++) {
        int redOff, greenOff, blueOff, distance;

        redOff = abs(r - currentPalette[i][0]);
        greenOff = abs(g - currentPalette[i][1]);
        blueOff = abs(b - currentPalette[i][2]);
        distance = redOff * 30 + greenOff * 59 + blueOff * 11;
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
    int r, g, j, b, red1, green1, blue1, red2, green2, blue2;
    char *extension;
    int i;
    FILE *f;
    char s[80];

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

/* The table of a level's palette: with a plain palette all of it is worked out; else only the last 16 rows
   and columns, the others stay */
void loadLevelMixTable(char *name)
{
    FILE *f;
    char s[80], *extension;
    int r, g, b, red1, green1, blue1, red2, green2, blue2, i, j;

    if (!plainPalette) {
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
                mixedColors[i * 256 + j] = colorTable[r / 8][g / 8][b / 8];
            }
        translateMixTable();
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
        for (i = 240; i < 256; i++)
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

int drawLetter(int letter, int x, int y)
{
    int i, j, width;
    unsigned char *pixel;
    char *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[letter - 32];
    width = *from++;
    for (j = 0; j < 7; j++) {
        for (i = 0; i < width; i++)
            *pixel++ = lightTable[*from++ << 4];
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
    int width, height, y, x;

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

int textWidth(char *s)
{
    int n = 0, letter;
    unsigned i;

    for (i = 0; i < strlen(s); i++) {
        letter = s[i];
        if (letter >= 32 && letter < 128)
            n += smallFont[letter - 32][0] + 1;
    }
    return n;
}

int drawBrightLetter(int letter, int x, int y)
{
    int i, j, width;
    unsigned char *pixel;
    char *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[letter - 32];
    width = *from++;
    for (j = 0; j < 7; j++) {
        for (i = 0; i < width; i++, pixel++) {
            if (*from)
                *pixel = lightTable[146];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

int drawColoredLetter(int letter, int x, int y)
{
    int i, j, width;
    unsigned char *pixel;
    char *from, dot;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[letter - 32];
    width = *from++;
    for (j = 0; j < 7; j++) {
        for (i = 0; i < width; i++, pixel++) {
            dot = *from;
            if (dot)
                *pixel = lightTable[dot + 32];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

int drawClearLetter(int letter, int x, int y)
{
    int i, j, width;
    unsigned char *pixel;
    char *from, dot;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > screenWidth - 6)
        return 0;
    if (y > screenHeight - 7)
        return 0;
    pixel = rows[y] + x;
    from = smallFont[letter - 32];
    width = *from++;
    for (j = 0; j < 7; j++) {
        for (i = 0; i < width; i++, pixel++) {
            dot = *from;
            if (dot)
                *pixel = lightTable[dot];
            from++;
        }
        pixel += screenWidth - width;
    }
    return width + 1;
}

void drawBrightText(char *s, int x, int y)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++) {
        if (s[i] >= 32 && s[i] < 128)
            x += drawBrightLetter(s[i], x, y);
    }
}

void drawColoredText(char *s, int x, int y, int color)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++) {
        if (s[i] >= 32 && s[i] < 128)
            x += drawColoredLetter(s[i], x, y, color);
    }
}

void drawClearText(char *s, int x, int y)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++) {
        if (s[i] >= 32 && s[i] < 128)
            x += drawClearLetter(s[i], x, y);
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
    fread(fogTableNear[1], 256, 16, f);
    fclose(f);
    translateFogTable();
    for (i = 0; i < 256; i++) {
        fogTableNear[0][i] = fogTableNear[1][i];
        fogTableNear[17][i] = fogTableNear[16][i];
    }
}

void saveFogTable(char *name)
{
    char s[80];
    FILE *f = openFile("fog", name, "wb");

    if (!f) {
        sprintf(s, "Unable to write fog table (%s).", name);
        error(s);
    }
    fwrite(fogTableNear[1], 256, 16, f);
    fclose(f);
}

/* The same for the light table; the first 96 colours change, the others are always bright */
void createLightTable(int color)
{
    float toB, toR, toG;
    int i;

    toR = currentPalette[color][0];
    toG = currentPalette[color][1];
    toB = currentPalette[color][2];
    for (i = 0; i < 256; i++) {
        float b, g, r, redStep, blueStep, greenStep;
        int j;

        r = currentPalette[i][0];
        g = currentPalette[i][1];
        b = currentPalette[i][2];
        redStep = (toR - r) / 15.0f;
        greenStep = (toG - g) / 15.0f;
        blueStep = (toB - b) / 15.0f;
        lightTable[i] = i;
        for (j = 1; j < 16; j++) {
            r += redStep;
            g += greenStep;
            b += blueStep;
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
        f = openFile("fog", name, "rb");
    }
    fread(lightTable, 256, 16, f);
    fclose(f);
    translateLightTable();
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
int setScreenSize(int width, int height)
{
    int y;

    screenWidth = width;
    screenHeight = height;
    for (y = 0; y < screenHeight; y++) {
        rows[y] = frameBuffer + y * screenWidth;
        depthLines[y] = depthBuffer + y * screenWidth;
    }
    return 1;
}

void createQuickColorMap(void)
{
    int r, g, b, n;             /* n: a guess, something more was declared here */

    for (r = 0; r < 32; r++)
        for (g = 0; g < 32; g++)
            for (b = 0; b < 32; b++)
                colorTable[r][g][b] = nearestColor(r * 8, g * 8, b * 8, 0, 240);
}

/* Which colour of the palette is nearest to every other, and how its first one becomes this one */
void loadQuickColorMap(char *name)
{
    char *extension;
    unsigned char *palette;
    int i, n, r, g, b;
    FILE *f;
    char s[80];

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
}

void setMenuMode(void)
{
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
