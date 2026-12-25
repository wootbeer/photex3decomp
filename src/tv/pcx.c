#include "game.h"

extern unsigned char *rows[];

/* The screen as a PCX file */
extern unsigned char currentPalette[768];

typedef struct {
    char maker, version, encoding, bits;
    short left, top, right, bottom, dpiX, dpiY;
    unsigned char colors[48];
    char unknown, planes;
    short lineSize, paletteKind, width, height;
    char filler[54];
} PCX;

/* A line of the screen, as a PCX file has it, but without runs */
void writePcxLine(int row, FILE *f)
{
    int i;
    unsigned char *p = rows[row];

    for (i = 0; i < screenWidth; i++) {
        if (*p >= 0xc0)
            putc(0xc1, f);
        putc(*p, f);
        p++;
    }
}

/* Writes the screen to a file; one of 640 x 240 gets every line twice */
void writePcx(char *name)
{
    PCX h;
    int i;
    FILE *f;

    memset(&h, 0, sizeof h);
    h.maker = 10;
    h.version = 5;
    h.encoding = 1;
    h.bits = 8;
    h.left = 0;
    h.top = 0;
    h.right = screenWidth - 1;
    h.bottom = screenHeight - 1;
    h.planes = 1;
    h.lineSize = screenWidth;
    h.paletteKind = 1;
    h.width = screenWidth;
    h.height = screenHeight;
    if (screenWidth == 640 && screenHeight == 240) {
        h.height = screenHeight * 2;
        h.bottom = screenHeight * 2 - 1;
    }
    f = fopen(name, "wb");
    if (!f)
        fatalError("Cannot write .PCX");
    fwrite(&h, 1, 128, f);
    for (i = 0; i < screenHeight; i++) {
        writePcxLine(i, f);
        if (screenWidth == 640 && screenHeight == 240)
            writePcxLine(i, f);
    }
    putc(12, f);
    for (i = 0; i < 768; i++)
        putc(currentPalette[i], f);
    fclose(f);
}
