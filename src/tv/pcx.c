#include "game.h"

extern unsigned char *rows[];

/* The screen as a PCX file */
extern unsigned char currentPalette[768];

typedef struct {
    char maker, version, encoding, bits;
    short left, top, right, bottom, dpiX, dpiY;
    unsigned char colors[48];
    char reserved, planes;
    short lineSize, paletteKind, width, height;
    char filler[54];
} PCX;

/* A line of the screen, as a PCX file has it, but without runs */
void writePcxLine(int row, FILE *f)
{
    int i;
    unsigned char *pixel = rows[row];

    for (i = 0; i < screenWidth; i++) {
        if (*pixel >= 0xc0)
            putc(0xc1, f);
        putc(*pixel, f);
        pixel++;
    }
}

/* Writes the screen to a file; one of 640 x 240 gets every line twice */
void writePcx(char *name)
{
    PCX header;
    int i;
    FILE *f;

    memset(&header, 0, sizeof header);
    header.maker = 10;
    header.version = 5;
    header.encoding = 1;
    header.bits = 8;
    header.left = 0;
    header.top = 0;
    header.right = screenWidth - 1;
    header.bottom = screenHeight - 1;
    header.planes = 1;
    header.lineSize = screenWidth;
    header.paletteKind = 1;
    header.width = screenWidth;
    header.height = screenHeight;
    if (screenWidth == 640 && screenHeight == 240) {
        header.height = screenHeight * 2;
        header.bottom = screenHeight * 2 - 1;
    }
    f = fopen(name, "wb");
    if (!f)
        error("Cannot write .PCX");
    fwrite(&header, 1, 128, f);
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
