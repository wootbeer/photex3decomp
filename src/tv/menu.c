#include "game.h"

/* declared by address */
extern int D_e3510;
int drawText();
int showTitle();
int sub_137d2();
int sub_2c860();
int waitKey();

extern char D_7ce44[128];
extern char *D_7cfd0, *D_e3504;

extern unsigned char D_82974[];

int sub_30360(void)
{
    int i, key = -1;

    waitKey();
    do {
        for (i = 0; i < 128; i++)
            if (D_7ce44[i]) {
                key = i;
                break;
            }
        sub_137d2();
    } while (key == -1);
    return key;
}

/* A box with a frame, which makes darker or lighter what is under it */
void sub_30590(int x, int y, int w, int h, int light, int color)
{
    int i, j, c;
    unsigned char *p;

    for (j = 0; j <= h; j++) {
        p = rows[y + j] + x;
        for (i = 0; i <= w; i++) {
            *p = D_82974[(light << 8) + *p];
            p++;
        }
    }
    if (D_e3510) {
        for (i = 0; i < 25; i++)
            memset(rows[y + i] + x, 100, w + 1);
        memset(rows[y + 25] + x, D_93574[color], w + 1);
    }
    c = D_93574[color];
    memset(rows[y - 1] + x - 1, c, w + 2);
    memset(rows[y + h + 1] + x - 1, c, w + 2);
    for (j = y - 1; j <= y + h + 1; j++) {
        p = rows[j] + x;
        p[-1] = c;
        p[w + 1] = c;
    }
}

void showNoSvgaMemory(void)
{
    clearFrame();
    drawText("There is not enough memory available for", 0, 0);
    drawText("SVGA resolution.  Please consult the", 0, 8);
    drawText("TVHELP.EXE file for more information.", 0, 16);
    drawText("Note:  You need at least 8MB of memory available", 0, 32);
    drawText("and a VESA 1.0 or greater driver for this mode.", 0, 40);
    drawText("Press any key to continue...", 0, 56);
    flipFrame();
    waitKey();
    sub_137ab();
    waitKey();
}

void sub_31d10(char *name)
{
    if (!D_e3504) {
        D_e3504 = malloc(D_64da0 * D_64da4);
        if (!D_e3504)
            return;
    }
    showTitle(name);
    memcpy(D_e3504, D_7cfd0, 64000);
}

void sub_32540(void)
{
    int key;

    do {
        clearFrame();
        sub_2c860();
        flipFrame();
        key = sub_137c1();
        if (key)
            key = sub_137ab() & 255;
    } while (key != 27);
    waitKey();
}
