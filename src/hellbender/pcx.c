#include "game.h"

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

    for (i = 0; screenWidth > i; i++) {
        if (*pixel >= 0xc0)
            putc(0xc1, f);
        putc(*pixel, f);
        pixel++;
    }
}

/* Writes the screen to a file; one of 640 x 240 gets every line twice */
void writePcx(char *name)
{
    PCX head;
    int i;
    FILE *f;

    memset(&head, 0, sizeof head);
    head.maker = 10;
    head.version = 5;
    head.encoding = 1;
    head.bits = 8;
    head.left = 0;
    head.top = 0;
    head.right = screenWidth - 1;
    head.bottom = screenHeight - 1;
    head.planes = 1;
    head.lineSize = screenWidth;
    head.paletteKind = 1;
    head.width = screenWidth;
    head.height = screenHeight;
    if (screenWidth == 640 && screenHeight == 240) {
        head.height = screenHeight * 2;
        head.bottom = screenHeight * 2 - 1;
    }
    f = fopen(name, "wb");
    if (!f)
        error("Cannot write .PCX");
    fwrite(&head, 1, 128, f);
    for (i = 0; i < screenHeight; i++) {
        writePcxLine(i, f);
        if (screenWidth == 640 && screenHeight == 240)
            writePcxLine(i, f);
    }
    putc(12, f);
    for (i = 0; i < 768; i++)
        putc(((unsigned char *)currentPalette)[i], f);
    fclose(f);
}
