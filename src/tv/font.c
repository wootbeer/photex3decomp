#include "game.h"

/* declared by address */
extern int D_64d64, D_64e6c, D_67770, D_7cf84, D_7cf88, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8, D_e37e8;
int sub_13810();
void buildFadeTable();
void sub_29f00();
int sub_2af10();
void loadPalette();
void sub_13800();
void sub_13ea0();
int sub_14720();
void sub_14910();
void sub_14ff0();
void sub_15280();
int sub_152d0();
void sub_156a0();

extern unsigned char D_95b74[256], D_65770[][64], D_7cb44[256][3], D_94674[4096];
extern void *D_9e22c;
extern int D_95774[256];
extern unsigned char D_65f70[][64], D_94574[256], D_95574[256], D_95674[256], D_95e24[32][32][32];
extern unsigned char *D_7cfd0;
extern int *D_9e228;
typedef struct { unsigned short offset, segment; } DOSMEM;
extern DOSMEM D_9e224;
DOSMEM sub_50230(int size);

extern unsigned char *D_9de24[256];

extern int *D_92974[];

extern unsigned char D_82974[65536], D_95d24[256];

void sub_137e0(void)
{
    int i;

    for (i = 0; i < 256; i++)
        D_95b74[i] = i;
    sub_13800();
}

void sub_13800(void)
{
}

int sub_13810(int width, int height)
{
    printf("Allocating frame buffer from DOS memory pool\n");
    if (!D_9e224.segment) {
        D_9e224 = sub_50230(153600);
        if (!D_9e224.segment)
            return 0;
    }
    D_7cfd0 = (unsigned char *)(D_9e224.segment << 4);
    if (D_64e6c)
        D_9e228 = malloc(614400);
    else
        D_9e228 = malloc(256000);
    if (!D_9e228)
        return 0;
    return 1;
}

/* The frame buffer, the palette and the large letters */
void sub_138a0(void)
{
    int i, n, at;
    FILE *f;

    D_64da0 = 0;
    D_64da4 = 0;
    if (!sub_13810(gamePIXX, gamePIXY))
        fatalError("No room for frame buffer.  Please run SETUP");
    if (!sub_152d0(320, 200))
        fatalError("VRAM hose!");
    for (i = 0; i < 256; i++)
        D_95b74[i] = i;
    sub_14910(0, 0, D_64da0, D_64da4);
    loadPalette("vga.act");
    sub_13ea0("vga.act");
    f = openFile("startup", "font.ndx", "rb");
    if (!f)
        fatalError("Unable to open font.ndx");
    for (i = 32; i < 128; i++)
        fscanf(f, "%d\n", &D_95774[i]);
    fclose(f);
    n = sub_2af10("startup", "font.bin");
    D_9e22c = malloc(n);
    if (!D_9e22c)
        fatalError("Unable to malloc font memory");
    f = openFile("startup", "font.bin", "rb");
    if (!f)
        fatalError("Unable to open font.bin");
    fread(D_9e22c, n, 1, f);
    fclose(f);
    at = 0;
    for (i = 32; i < 128; i++) {
        D_9de24[i] = (unsigned char *)D_9e22c + at;
        at += D_95774[i] * 23;
    }
}

void sub_13a80(void)
{
    free(D_9e22c);
    D_9e22c = 0;
}

void drawText(unsigned char *s, int left, int y)
{
    int i, c, x = left, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128) {
            x += sub_14720(c, x, y);
            if (x > D_64da0) {
                x = left;
                y += 8;
            }
        }
    }
}

/* The black edge of a big letter */
void sub_13b10(int c, int x, int y)
{
    int j, width;
    unsigned char *p, *b, *d, pixel, *a, color;

    if (y >= 1 && y + 24 < D_64da4 && x >= 1 && x + 23 < D_64da0) {
        color = D_93574[0];
        if (c >= 32 && c < 128) {
            a = rows[y] + x - 1;
            b = rows[y + 1] + x - 1;
            d = rows[y - 1] + x - 1;
            width = D_95774[c];
            p = D_9de24[c];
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
                a += D_64da0 - width;
                b += D_64da0 - width;
                d += D_64da0 - width;
            }
        }
    }
}

/* A character with its shadow, darker by a shift */
int sub_13c10(int c, int x, int y, int shift)
{
    int i, width;
    unsigned char *p, *from, pixel;

    sub_13b10(c, x, y);
    if (c >= 32 && c < 128) {
        width = D_95774[c];
        from = D_9de24[c];
        p = D_7cfd0 + (y * D_64da0 + x);
        for (y = 0; y < 23; y++) {
            for (i = 0; i < width; i++) {
                pixel = *from;
                if (pixel)
                    *p = D_93574[pixel >> shift];
                from++;
                p++;
            }
            p += D_64da0 - width;
        }
        i = width;
    } else
        i = 0;
    return i;
}

void sub_13cb0(unsigned char *s, int x, int y, int c)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++)
        x += sub_13c10(*s++, x, y, c);
}

int sub_13d00(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0;
    unsigned i;

    for (i = 0; i < strlen(s); i++)
        n += D_95774[*p++];
    return n;
}

/* A line, in the colour D_7cfb8 */
void sub_13d40(int x1, int y1, int x2, int y2)
{
    int i, t, d, dx, dy, step = 1;
    unsigned char *p, color = D_93574[D_7cfb8 & 255];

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
    p = rows[y1] + x1;
    if (dx > dy) {
        d = dy * 2 - dx;
        for (i = 0; i <= dx; i++) {
            *p = color;
            if (d > 0) {
                p += D_64da0;
                d -= dx;
            }
            p += step;
            d += dy;
        }
    } else {
        d = dx * 2 - dy;
        for (i = 0; i <= dy; i++) {
            *p = color;
            if (d > 0) {
                p += step;
                d -= dy;
            }
            p += D_64da0;
            d += dx;
        }
    }
}

/* The colour of the palette nearest to this one */
int sub_13e00(int r, int g, int b, int from, int to)
{
    int i, dr, dg, db, d, best, min = 9999999;

    for (i = from; i <= to; i++) {
        dr = abs(r - D_7cb44[i][0]);
        dg = abs(g - D_7cb44[i][1]);
        db = abs(b - D_7cb44[i][2]);
        d = dr * 30 + dg * 59 + db * 11;
        if (d < min) {
            min = d;
            best = i;
        }
    }
    return best;
}

/* The table of what two colours make together, or the file it was once kept in */
void sub_13ea0(char *name)
{
    int b1;
    char *p;
    int g1, i, g2, b;
    FILE *f;
    int j;
    char s[80];
    int r2, b2, r1, r, g;

    strcpy(s, name);
    p = strchr(s, '.');
    if (!p)
        fatalError("hose!");
    sprintf(p, ".mix");
    f = openFile("fog", s, "rb");
    if (f) {
        fread(D_82974, 256, 256, f);
        fclose(f);
    } else {
        for (i = 0; i < 256; i++)
            for (j = 0; j < 256; j++) {
                r1 = D_7cb44[i][0];
                g1 = D_7cb44[i][1];
                b1 = D_7cb44[i][2];
                r2 = D_7cb44[j][0];
                g2 = D_7cb44[j][1];
                b2 = D_7cb44[j][2];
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
                D_82974[i * 256 + j] = sub_13e00(r, g, b, 0, 256);
            }
        f = openFile("fog", s, "wb");
        if (!f)
            fatalError("Unable to create mix file");
        fwrite(D_82974, 256, 256, f);
        fclose(f);
    }
}

void loadPalette(char *name)
{
    FILE *f = openFile("art", name, "rb");

    if (!f)
        fatalError("Unable to open VGA palette");
    fread(D_7cb44, 768, 1, f);
    fclose(f);
}

int sub_14720(int c, int x, int y)
{
    int i, j, width;
    unsigned char *p, *from;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > D_64da0 - 8)
        return 0;
    if (y > D_64da4 - 8)
        return 0;
    p = rows[y] + x;
    from = D_65f70[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++)
            *p++ = D_93574[*from++];
        *p = 0;
        p += D_64da0 - width;
    }
    return width + 1;
}

void sub_147e0(int x, int y)
{
    unsigned char *p;

    p = rows[y] + x;
    *p = D_93574[D_7cfb8 & 255];
}

void sub_14810(int x, int y, int z)
{
    int sx = mulDiv(x, scaleX, z) + centerX;
    int sy = mulDiv(y, scaleY, z) + centerY;
    unsigned char *p = rows[sy >> 16] + (sx >> 16);

    *p = D_93574[D_7cfb8 & 255];
}

void sub_14870(int x, int y, int z)
{
    int v768, sy, sx;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        sx = centerX + mulDiv(x, scaleX, z);
        v768 = mulDiv(y, scaleY, z);
        sy = centerY + v768;
        sub_147e0(sx >> 16, sy >> 16);
    }
}

void sub_148e0(int y)
{
    memset(rows[y], D_64d64, D_64da0);
}

/* The part of the screen the world is seen in */
void sub_14910(int left, int top, int right, int bottom)
{
    int width, height, x, y;

    if (left < 0)
        left = 0;
    if (top < 0)
        top = 0;
    if (right > D_64da0 - 1)
        right = D_64da0 - 1;
    if (bottom > D_64da4 - 1)
        bottom = D_64da4 - 1;
    width = right - left + 1;
    height = bottom - top + 1;
    x = (width / 2 & 0xfffe) - 1;
    y = (height / 2 & 0xfffe) - 1;
    scaleX = x << 16;
    scaleY = -y << 16;
    centerX = left + x + 1 << 16;
    centerY = top + y + 1 << 16;
    D_7cfac = (centerX - scaleX) / 65536;
    D_7cf9c = (centerY + scaleY) / 65536;
    D_7cfa8 = (centerX + scaleX) / 65536;
    D_7cf98 = (centerY - scaleY) / 65536;
    D_7cf88 = width;
    D_7cf84 = height;
}

int textWidth(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0, c;
    unsigned i;

    for (i = 0; i < strlen(s); i++) {
        c = *p;
        if (c >= 32 && c < 128)
            n += D_65770[c][0] + 1;
        p++;
    }
    return n;
}

int sub_14a80(int c, int x, int y)
{
    int i, j, width;
    unsigned char *p, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > D_64da0 - 8)
        return 0;
    if (y > D_64da4 - 8)
        return 0;
    p = rows[y] + x;
    from = D_65f70[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, p++) {
            b = *from;
            if (b)
                *p = D_93574[b + 32];
            from++;
        }
        p += D_64da0 - width;
    }
    return width + 1;
}

int sub_14b30(int c, int x, int y)
{
    int i, j, width;
    unsigned char *p, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > D_64da0 - 8)
        return 0;
    if (y > D_64da4 - 8)
        return 0;
    p = rows[y] + x;
    from = D_65f70[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, p++) {
            b = *from;
            if (b)
                *p = D_93574[b + 32];
            from++;
        }
        p += D_64da0 - width;
    }
    return width + 1;
}

int sub_14be0(int c, int x, int y)
{
    int i, j, width;
    unsigned char *p, *from, b;

    if (x < 0)
        return 0;
    if (y < 0)
        return 0;
    if (x > D_64da0 - 8)
        return 0;
    if (y > D_64da4 - 8)
        return 0;
    p = rows[y] + x;
    from = D_65f70[c - 32];
    width = *from++;
    for (j = 0; j < 8; j++) {
        for (i = 0; i < width; i++, p++) {
            b = *from;
            if (b)
                *p = D_93574[b];
            from++;
        }
        p += D_64da0 - width;
    }
    return width + 1;
}

void sub_14c90(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += sub_14a80(c, x, y);
    }
}

void sub_14ce0(unsigned char *s, int x, int y, int color)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += sub_14b30(c, x, y, color);
    }
}

void sub_14d40(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = s[i];
        if (c >= 32 && c < 128)
            x += sub_14be0(c, x, y);
    }
}

/* Sixteen steps of every colour towards one of them */
void sub_14d90(int color)
{
    float dr, toR, r, toG, g;
    int j;
    float b, toB, db;
    int i;
    float dg;

    toR = D_7cb44[color][0];
    toG = D_7cb44[color][1];
    toB = D_7cb44[color][2];
    for (i = 0; i < 256; i++) {
        r = D_7cb44[i][0];
        g = D_7cb44[i][1];
        b = D_7cb44[i][2];
        dr = (toR - r) / 15.0f;
        dg = (toG - g) / 15.0f;
        db = (toB - b) / 15.0f;
        D_94674[i] = i;
        for (j = 1; j < 16; j++) {
            r += dr;
            g += dg;
            b += db;
            D_94674[j * 256 + i] = sub_13e00((int)r, (int)g, (int)b, 0, 255);
        }
        D_7cfb8 = i;
        sub_147e0(i, D_64da4 / 2);
        if (i & 31)
            flipFrame();
    }
}

void sub_14f60(char *name)
{
    int i;
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        sub_14d90(D_e37e8);
        sub_14ff0(name);
    }
    fread(D_94674, 256, 16, f);
    fclose(f);
    for (i = 0; i < 256; i++) {
        D_94574[i] = D_94674[i];
        D_95674[i] = D_95574[i];
    }
}

void sub_14ff0(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        fatalError("Unable to write fog tab");
    fwrite(D_94674, 256, 16, f);
    fclose(f);
}

/* The same for the light table; the first 96 colours change, the others are always bright */
void buildFadeTable(int color)
{
    float toB, toR, toG, b, g, r, dr, db, dg;
    int i, j;

    toR = D_7cb44[color][0];
    toG = D_7cb44[color][1];
    toB = D_7cb44[color][2];
    for (i = 0; i < 256; i++) {
        r = D_7cb44[i][0];
        g = D_7cb44[i][1];
        b = D_7cb44[i][2];
        dr = (toR - r) / 15.0f;
        dg = (toG - g) / 15.0f;
        db = (toB - b) / 15.0f;
        D_93574[i] = i;
        for (j = 1; j < 16; j++) {
            r += dr;
            g += dg;
            b += db;
            if (i < 96)
                D_93574[j * 256 + i] = sub_13e00((int)r, (int)g, (int)b, 0, 239);
            else
                D_93574[j * 256 + i] = i;
        }
        D_7cfb8 = i;
        sub_147e0(i, D_64da4 / 2);
        if (i & 31)
            flipFrame();
    }
}

void sub_15220(char *name)
{
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        buildFadeTable(0);
        sub_15280(name);
        return;
    }
    fread(D_93574, 256, 16, f);
    fclose(f);
}

void sub_15280(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        fatalError("Unable to write light tab");
    fwrite(D_93574, 256, 16, f);
    fclose(f);
}

/* The size of the screen, and where its rows begin */
int sub_152d0(int w, int h)
{
    int y;

    D_64da0 = w;
    D_64da4 = h;
    for (y = 0; y < D_64da4; y++) {
        rows[y] = D_7cfd0 + y * D_64da0;
        D_92974[y] = D_9e228 + y * D_64da0;
    }
    return 1;
}

void sub_15340(void)
{
    int r, g, b;

    for (r = 0; r < 32; r++)
        for (g = 0; g < 32; g++)
            for (b = 0; b < 32; b++)
                D_95e24[r][g][b] = sub_13e00(r * 8, g * 8, b * 8, 0, 240);
}

/* Which colour of the palette is nearest to every other, and how its first one becomes this one */
void sub_153f0(char *name)
{
    char s[80], *p;
    unsigned char *palette;
    int i, n;
    int r, g, b;
    FILE *f;

    palette = malloc(768);
    if (!palette)
        fatalError("Cannot malloc 768");
    strcpy(s, name);
    p = strchr(s, '.');
    if (!p)
        fatalError("hose!");
    sprintf(p, ".map");
    f = openFile("fog", s, "rb");
    if (!f) {
        sub_15340();
        f = openFile("fog", s, "wb");
        if (!f)
            fatalError("Unable to write quick map!");
        fwrite(D_95e24, 1, 32768, f);
        fclose(f);
    } else {
        fread(D_95e24, 1, 32768, f);
        fclose(f);
    }
    f = openFile("art", "vga.act", "rb");
    if (!f)
        fatalError("vga.act hose");
    fread(palette, 1, 768, f);
    fclose(f);
    n = 0;
    for (i = 0; i < 768; i++)
        if (((unsigned char *)D_7cb44)[i] == palette[i])
            n++;
    if (n == 768)
        D_67770 = 1;
    else {
        D_67770 = 0;
        for (i = 0; i < 256; i++) {
            r = palette[i * 3];
            g = palette[i * 3 + 1];
            b = palette[i * 3 + 2];
            D_95d24[i] = sub_13e00(r, g, b, 0, 239);
        }
    }
    free(palette);
}

void sub_155d0(void)
{
    if (!sub_152d0(gamePIXX, gamePIXY)) {
        gamePIXX = 320;
        gamePIXY = 200;
        if (!sub_152d0(320, 200))
            fatalError("FB frag 1");
    }
    sub_14910(0, 0, gamePIXX - 1, gamePIXY - 1);
    sub_1f0d9();
    sub_156a0();
}

void sub_15650(void)
{
    if (!sub_152d0(320, 200))
        fatalError("FB frag 2");
    sub_14910(0, 0, 319, 199);
    sub_1f0d9();
}

void sub_156a0(void)
{
    int width, height, left, top, right;

    sub_14910(0, 0, D_64da0, D_64da4);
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
    sub_14910(left, top, right, gamePIXY - top);
    sub_29f00();
}
