#include "game.h"
#include <string.h>

/* Pictures of the cockpit with holes. A list tells for every line which parts are not empty, up to 8 */
typedef struct { int count, start[8], end[8]; } SPANS;

/* 256 colours to 65536: the picture's own numbers */
unsigned short wideColorsMapped[256];

void buildSpans(char *picture, SPANS *spans, int width, int height)
{
    char s[256];
    int x, y, n, inside;

    for (y = 0; y < height; y++) {
        char *row = picture + y * width;

        n = 0;
        inside = 0;
        for (x = 0; x < width; x++) {
            if (!inside) {
                if (row[x]) {
                    inside = 1;
                    spans[y].start[n] = x;
                }
            } else if (!row[x]) {
                inside = 0;
                spans[y].end[n] = x - 1;
                n++;
            }
        }
        if (n >= 8) {
            sprintf(s, "Too many spans: %d, scanline %d", n, y);
            error(s);
        }
        if (inside == 1) {
            spans[y].end[n] = width - 1;
            n++;
        }
        spans[y].count = n;
    }
}

/* All of a picture, or its spans if there are any */
void drawSpanPicture(unsigned char *picture, SPANS *spans, int left, int top, int width, int height)
{
    int i, y;

    if (picture) {
        if (colorBits == 8) {
            for (y = 0; y < height; y++) {
                unsigned char *p = rows[top + y] + left;
                unsigned char *from = picture + y * width;

                if (!spans)
                    memcpy(p, from, width);
                else
                    for (i = 0; i < spans[y].count; i++) {
                        int start = spans[y].start[i];

                        memcpy(p + start, from + start, spans[y].end[i] - start);
                    }
            }
        } else {
            for (y = 0; y < height; y++) {
                unsigned short *p = (unsigned short *)rows[top + y] + left;
                unsigned char *from = picture + y * width;

                if (spans) {
                    for (i = 0; i < spans[y].count; i++) {
                        int start = spans[y].start[i], n = spans[y].end[i] - start;
                        unsigned short *to = p + start;
                        unsigned char *q = from + start;

                        while (n > 0) {
                            *to++ = wideColorsMapped[*q++];
                            n--;
                        }
                    }
                } else {
                    for (i = 0; i < width; i++, p++, from++)
                        *p = wideColorsMapped[*from];
                }
            }
        }
    }
}

/* Reads a picture; makes room for it if there is none */
unsigned char *loadSpanPicture(char *name, int width, int height, SPANS *spans, unsigned char *picture)
{
    FILE *f;
    int i;
    unsigned char *p;

    if (!picture) {
        picture = malloc(height * width);
        if (!picture)
            return 0;
    }
    f = openFile("art", name, "rb");
    fread(picture, width, height, f);
    fclose(f);
    if (spans)
        buildSpans(picture, spans, width, height);
    p = picture;
    for (i = 0; i < height * width; i++) {
        if (*p)
            *p = lightTable[*p];
        p++;
    }
    return picture;
}

/* A part of a picture as large as the screen. Nothing calls it */
void drawPicturePart(unsigned char *picture, int unused, int left, int top, int right, int bottom)
{
    int y, x, width;

    width = right - left + 1;
    if (colorBits == 8) {
        for (y = top; y < bottom; y++)
            memcpy(rows[y] + left, picture + y * gamePIXX + left, width);
    } else {
        for (y = top; y < bottom; y++) {
            unsigned char *from = picture + y * gamePIXX + left;
            unsigned short *to = (unsigned short *)rows[y] + left;

            for (x = 0; x < width; x++)
                *to++ = wideColorsMapped[*from++];
        }
    }
}

void drawFullPicture(unsigned char *picture, SPANS *spans)
{
    drawSpanPicture(picture, spans, 0, 0, gamePIXX, gamePIXY);
}

/* Only the lines of the view: the others do not change */
void drawPictureOverView(unsigned char *picture, SPANS *spans)
{
    int i, y, start, n;

    if (colorBits == 8) {
        for (y = viewTop; y <= viewBottom; y++) {
            unsigned char *p = rows[y], *from = picture + y * gamePIXX;

            for (i = 0; i < spans[y].count; i++) {
                memcpy(p + spans[y].start[i], from + spans[y].start[i], spans[y].end[i] - spans[y].start[i]);
            }
        }
    } else {
        for (y = viewTop; y <= viewBottom; y++) {
            unsigned short *p = (unsigned short *)rows[y];
            unsigned char *from = picture + y * gamePIXX;

            for (i = 0; i < spans[y].count; i++) {
                unsigned char *q;
                unsigned short *to;

                start = spans[y].start[i];
                n = spans[y].end[i] - start;
                q = from + start;
                to = p + start;

                while (n > 0) {
                    *to++ = wideColorsMapped[*q++];
                    n--;
                }
            }
        }
    }
}

/* Puts what is behind a picture into its empty places */
void fillPictureHoles(char *picture, int width, int height, char *behind, int left, int top)
{
    int x, y;

    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++)
        {
            char *p = &picture[y * width + x], *q = (char *)((int)behind + (top + y) * gamePIXX + left + x);

            if (!*p)
                *p = *q;
        }
}

/* Copies a part of a picture as large as the screen */
void grabPicture(char *to, char *picture, int left, int top, int width, int height)
{
    char *p;
    int y;

    p = to;
    for (y = 0; y < height; y++) {
        memcpy(p, picture + (top + y) * gamePIXX + left, width);
        p += width;
    }
}
