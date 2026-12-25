#include "game.h"

/* declared by address */
extern int D_1134f4, D_1134f8, D_64e08, D_7cf40;
void drawText();
void editLine();
void showTitle();
int sub_1371a();
int sub_137d2();
void sub_14d40();
void sub_153f0();
void sub_15650();
void sub_20100();
void sub_22790();
void sub_29a90();
int sub_2af10();
void sub_339a0();
void sub_4beb0();
int textWidth();
void waitKey();
int sub_4c2b0();

extern char *D_1134fc, *D_113500, *D_68a1c;

unsigned char sub_137ab(void);
#pragma aux sub_137ab parm caller [] value [al] modify [eax ebx ecx edx];
extern unsigned char D_7cb44[768], D_95e24[], D_1133e4[256];
extern char D_e383c[], D_e37ec[];

extern char *D_68a18, *D_68a20;

extern char D_691e4[];

extern unsigned char *D_7cfd0;
extern char D_7ce44[128];

/* Changes the screen's colours to those of the game's palette */
void sub_4b880(unsigned char *to)
{
    int i, n = 0, r, g, b;
    unsigned c;

    for (i = 0; i < 256; i++) {
        r = D_7cb44[n] / 16;
        g = D_7cb44[n + 1] / 16;
        b = D_7cb44[n + 2] / 16;
        c = D_95e24[r * 1024 + g * 32 + b];
        n += 3;
        D_1133e4[i] = D_93574[c];
    }
    for (i = 0; i < D_64da0 * D_64da4; i++) {
        c = to[i];
        to[i] = D_1133e4[c];
    }
}

/* Shows a text, letter by letter, on a picture */
void sub_4b930(char *name, char *picture, int noFade)
{
    char s[20];
    int last, size, now, x, y, c;
    FILE *f;

    f = openFile("data", name, "rb");
    if (!f) {
        f = openFile(D_691e4, name, "rb");
        if (!f)
            return;
    }
    size = sub_2af10("data", name);
    showTitle(picture);
    if (!noFade)
        sub_4b880(D_7cfd0);
    last = sub_1371a();
    x = y = 8;
    now = 0;
    D_64e08 = 0;
    for (;;) {
        sub_137d2();
        sub_339a0();
        if (now != -1) {
            c = getc(f);
            size--;
            if (size < 0)
                c = -1;
            if (c != 10) {
                sprintf(s, "%c", c);
                sub_14d40(s, x, y);
                x += textWidth(s);
            } else {
                x = 8;
                y += 8;
            }
        }
        flipFrame();
        now = sub_1371a();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        D_64e08 += frameTime;
        last = now;
        if (D_7ce44[1])
            break;
        if (D_7ce44[fireKey])
            break;
        if (D_7cf40 == 1) {
            D_7cf40 = -1;
            break;
        }
        if (D_7ce44[28])
            break;
        if (noFade) {
            if (D_64e08 > 10 << 16)
                break;
        } else if (D_64e08 > 45 << 16)
            break;
    }
    fclose(f);
    waitKey();
}

/* The films before a mission */
void sub_4bb20(void)
{
    int music;

    if (cinemaFlag) {
        if (strcmp(D_e383c, "null")) {
            sub_22790();
            music = musicFlag;
            musicFlag = 0;
            sub_20100();
            sub_4c2b0("", D_e383c);
            sub_22790();
            musicFlag = music;
            sub_20100();
        }
        if (strcmp(D_e37ec, "null"))
            sub_4c2b0("", D_e37ec);
    }
}

/* Room for the pictures and the sound of a film */
int sub_4bc70(void)
{
    D_68a18 = malloc(64000);
    if (!D_68a18)
        return 0;
    D_68a1c = malloc(39000);
    if (!D_68a1c) {
        free(D_68a18);
        D_68a18 = 0;
        return 0;
    }
    D_68a20 = malloc(16384);
    if (!D_68a20) {
        free(D_68a18);
        free(D_68a1c);
        D_68a18 = 0;
        D_68a1c = 0;
        return 0;
    }
    D_1134fc = malloc(22050);
    if (!D_1134fc) {
        free(D_68a18);
        free(D_68a1c);
        free(D_68a20);
        D_68a18 = 0;
        D_68a1c = 0;
        D_68a20 = 0;
        return 0;
    }
    D_113500 = malloc(11025);
    if (!D_113500) {
        free(D_68a18);
        free(D_68a1c);
        free(D_68a20);
        free(D_1134fc);
        D_68a18 = 0;
        D_68a1c = 0;
        D_68a20 = 0;
        D_1134fc = 0;
        return 0;
    }
    memset(D_113500, 0, 11025);
    return 1;
}

void sub_4be00(void)
{
    if (D_68a18) {
        free(D_68a18);
        D_68a18 = 0;
    }
    if (D_68a1c) {
        free(D_68a1c);
        D_68a1c = 0;
    }
    if (D_68a20) {
        free(D_68a20);
        D_68a20 = 0;
    }
    if (D_1134fc) {
        free(D_1134fc);
        D_1134fc = 0;
    }
    if (D_113500) {
        free(D_113500);
        D_113500 = 0;
    }
}

/* Draws the picture that was read: 40 x 15 squares of 8 x 8, each kept in one of four ways */
void sub_4beb0(void)
{
    unsigned char *p = D_68a1c, *to, *colours;
    int x;
    int i;
    int j;
    int run;
    unsigned b;
    int total;
    unsigned c;
    unsigned r;
    int y;
    unsigned g;

    for (y = 40; y < 160; y += 8)
        for (x = 0; x < 320; x += 8)
            switch (*p++) {
            case 0:                             /* as in the last picture */
                break;
            case 1:                             /* as it is */
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        c = *p++;
                        *to++ = D_93574[c];
                    }
                }
                break;
            case 2:                             /* 255, a count and a colour for equal ones */
                run = 0;
                total = 0;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    for (j = 0; j < 8; j++) {
                        if (!run) {
                            c = *p;
                            if (c == 255) {
                                p++;
                                c = *p++;
                                run = *p++;
                            } else {
                                p++;
                                run = 1;
                            }
                            total += run;
                        }
                        run--;
                        *to++ = D_93574[c];
                    }
                }
                if (total != 64)
                    fatalError("Bad size");
                break;
            case 4:                             /* eight colours, three bits for each */
                colours = p;
                p += 8;
                for (i = y; i < y + 8; i++) {
                    to = rows[i] + x;
                    r = *p++;
                    g = *p++;
                    b = *p++;
                    for (j = 7; j >= 0; j--) {
                        c = colours[(r >> j & 1) | (g >> j & 1) << 1 | (b >> j & 1) << 2];
                        *to++ = D_93574[c];
                    }
                }
                break;
            default:
                fatalError("Bad token!");
            }
    flipFrame();
}

void sub_4c0f0(int size)
{
    if (soundFlag) {
        if (size > 11026) {
            memcpy(D_1134fc, D_68a1c + 1, 22050);
            sub_29a90(D_1134fc, 22050, 11025);
            D_1134f4 = 0;
        } else
            memcpy(D_113500, D_68a1c + 1, 11025);
    }
}

/* The sound of a film: half of the buffer is filled while the other is played */
void sub_4c170(void)
{
    int at = D_b46e4[11].at / 256;

    if (!D_1134f4) {
        if (at > 11025) {
            memcpy(D_1134fc, D_113500, 11025);
            D_1134f4 = 1;
        }
    } else if (at < 11025) {
        memcpy(D_1134fc + 11025, D_113500, 11025);
        D_1134f4 = 0;
    }
}

/* Reads the next picture; pieces that start with 3 are sound */
int sub_4c200(FILE *f, int count)
{
    int size;

    *D_68a1c = 13;
    if (D_1134f8 >= count)
        return 0;
again:
    if (!fread(&size, 1, 4, f))
        return 0;
    *D_68a1c = 0;
    if (!fread(D_68a1c, 1, size, f))
        return 0;
    if ((*D_68a1c & 255) == 3) {
        sub_4c0f0(size);
        goto again;
    }
    D_1134f8++;
    if (D_1134f8 >= count)
        return 0;
    return size;
}

/* Plays a film; it can also be on the CD */
int sub_4c2b0(char *directory, char *name)
{
    char s[80];
    int i, count, last, now;
    FILE *f;

    sub_15650();
    clearFrame();
    flipFrame();
    f = openFile(directory, name, "rb");
    i = 0;
    if (!f) {
        sprintf(s, "%s\\%s", D_691e4, name);
        f = fopen(s, "rb");
        if (!f)
            return 0;
    }
    fread(&count, 1, 4, f);
    sub_4bc70();
    fread(D_68a20, count, 4, f);
    D_1134f8 = 0;
    sub_4c200(f, count);
    waitKey();
    last = sub_1371a();
    while (i < count) {
        if (sub_137c1())
            break;
        sub_339a0();
        if (D_7cf40 == 1) {
            D_7cf40 = -1;
            break;
        }
        flipFrame();
        sub_4beb0();
        if (!sub_4c200(f, count))
            break;
        sub_4c170();
        i++;
        frameTime = 0;
        do {
            now = sub_1371a();
            frameTime = (now - last) * 10 / 182;
        } while (frameTime < 0x1111);
        last = now;
    }
    fclose(f);
    sub_29a90(0, 0, 0);
    sub_4be00();
    return 1;
}

/* A menu to play films */
void sub_4c450(void)
{
    char s[80];
    int music, key;

    waitKey();
    music = musicFlag;
    musicFlag = 0;
    sub_20100();
    sub_153f0("vga.act");
    do {
        clearFrame();
        drawText("Terminal Video Interface", 0, 0);
        drawText("2. Playback a .TVI file", 0, 24);
        flipFrame();
        key = sub_137ab();
        if (key == '2') {
            clearFrame();
            editLine(s, 40, 0, 0, "Video to play : ");
            sub_4c2b0("", s);
            waitKey();
        }
    } while (key != 27);
    waitKey();
    sub_22790();
    musicFlag = music;
    sub_20100();
}
