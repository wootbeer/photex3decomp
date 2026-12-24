#include "game.h"

/* declared by address */
extern int D_1134f4, D_1134f8;
int drawText();
int editLine();
int sub_153f0();
int sub_20100();
int sub_22790();
int sub_29a90();
int sub_4c2b0();
int waitKey();

extern char *D_1134fc, *D_113500, *D_68a1c;

unsigned char sub_137ab(void);
#pragma aux sub_137ab parm caller [] value [al] modify [eax ebx ecx edx];
extern unsigned char D_7cb44[768], D_95e24[], D_1133e4[256];
extern char D_e383c[], D_e37ec[];

extern char *D_68a18, *D_68a20;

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
    if (D_1134f8 < count)
        return size;
    return 0;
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
