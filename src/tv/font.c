#include "game.h"

/* declared by address */
extern int D_64d64, D_64e6c, D_7cf84, D_7cf88, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8, D_e37e8;
int sub_13810();
int sub_14d90();
int sub_15040();
int sub_29f00();
void sub_13800();
int sub_14720();
void sub_14ff0();
void sub_15280();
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

int sub_13810(void)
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
    int i, j, width;
    unsigned char *p, *a, *b, *d, color;

    if (y >= 1 && y + 24 < D_64da4 && x >= 1 && x + 23 < D_64da0) {
        color = D_93574[0];
        if (c >= 32 && c < 128) {
            a = rows[y] + x - 1;
            b = rows[y + 1] + x - 1;
            d = rows[y - 1] + x - 1;
            width = D_95774[c];
            p = D_9de24[c];
            for (i = 0; i < 23; i++) {
                for (j = 0; j < width; j++) {
                    if (*p) {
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
    int i, j, width;
    unsigned char *p, *from;

    sub_13b10(c, x, y);
    if (c < 32 || c >= 128)
        width = 0;
    else {
    p = D_7cfd0 + (y * D_64da0 + x);
    width = D_95774[c];
    from = D_9de24[c];
    for (j = 0; j < 23; j++) {
        for (i = 0; i < width; i++) {
            if (*from)
                *p = D_93574[*from >> shift];
            from++;
            p++;
        }
        p += D_64da0 - width;
    }
    }
    return width;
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
    int sx, sy;

    if (x <= z && x >= -z && y <= z && y >= -z) {
        sx = centerX + mulDiv(x, scaleX, z);
        sy = centerY + mulDiv(y, scaleY, z);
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
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14a80(c, x, y);
        s++;
    }
}

void sub_14ce0(unsigned char *s, int x, int y, int color)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14b30(c, x, y, color);
        s++;
    }
}

void sub_14d40(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14be0(c, x, y);
        s++;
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

void sub_15220(char *name)
{
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        sub_15040(0);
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
        D_92974[y] = D_9e228 + y * w;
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
