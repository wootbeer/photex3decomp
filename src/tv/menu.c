#include "game.h"

/* declared by address */
extern int D_67bb0, D_bd2d0, D_bd2d8, D_e3510;
int drawText();
int showTitle();
int sub_137d2();
int sub_14c90();
int sub_22790();
int sub_2c860();
int waitKey();
int writeVoxIni();

extern char D_7ce44[128];
extern char *D_7cfd0, *D_e3504;

extern unsigned char D_82974[];

extern char *D_68304[10], *D_68354[128];
extern int *D_6832c[10];
extern struct { char name[20]; int size, unknown[4]; } D_bc9e4[];
extern void *D_bd2e0[];
char *sub_2db10(void);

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

void customizeKeyboard(void)
{
    char s[80];
    char *picture;
    int i, x, x2, y, key, chosen;

    chosen = 0;
    picture = sub_2db10();
    waitKey();
    for (;;) {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        x = D_64da0 / 8 - 8;
        x2 = D_64da0 / 8 + 40;
        sprintf(s, "Use UP and DOWN to select.  ENTER to change");
        drawText(s, x, 28);
        y = 44;
        for (i = 0; i < 10; i++) {
            sprintf(s, "%s : %s", D_68304[i], D_68354[*D_6832c[i]]);
            if (i == chosen)
                sub_14c90(s, x2, y);
            else
                drawText(s, x2, y);
            y += 8;
        }
        flipFrame();
        key = sub_137c1();
        if (key)
            key = toupper(sub_137ab() & 255);
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= 10)
                chosen = 0;
        }
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = 9;
        }
        if (key == 27)
            break;
        if (key == 13) {
            sprintf(s, "Press %s key, or ESC to cancel", D_68304[chosen]);
            y += 8;
            drawText(s, x, y);
            flipFrame();
            waitKey();
            key = sub_30360();
            if (key != 1)
                *D_6832c[chosen] = key;
            waitKey();
        }
    }
    waitKey();
    if (picture)
        free(picture);
    writeVoxIni();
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

/* A list of the samples of the music, to hear them */
void testSamples(void)
{
    char s[80];
    char *letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";
    int x, i, y, key, n, any;

    clearFrame();
    drawText("Press letter/number for sample", 0, 0);
    x = 0;
    y = 16;
    for (i = 0; i < D_bd2d8; i++) {
        sprintf(s, "%c : %s", letters[i], D_bc9e4[i].name);
        drawText(s, x, y);
        y += 8;
        if (y >= D_64da4 - 8) {
            y = 16;
            x = D_64da0 / 2;
        }
    }
    flipFrame();
    do {
        n = -1;
        key = toupper(sub_137ab() & 255);
        for (i = 0; i < D_bd2d8; i++)
            if (key == letters[i]) {
                n = i;
                break;
            }
        waitKey();
        if (n != -1) {
            sub_22790();
            D_bd2d0 = 0;
            D_b46e4[4].used = D_bd2e0[n];
            D_b46e4[4].at = 0;
            D_b46e4[4].loop = 0;
            D_b46e4[4].unknown20[0] = 0;
            musicFlag = 1;
            soundFlag = 1;
            D_67bb0 = 8;
            D_b46e4[4].rate = 428;
            D_b46e4[4].volume = 63;
            D_b46e4[4].size = D_bc9e4[n].size;
            do {
                sub_13792();
                any = 0;
                for (i = 0; i < 128; i++)
                    if (D_7ce44[i])
                        any = 1;
            } while (!any);
            sub_22790();
        }
    } while (key != 27);
    waitKey();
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
