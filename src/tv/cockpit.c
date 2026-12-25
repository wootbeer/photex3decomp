#include "game.h"

/* declared by address */
extern int D_1065b8, D_1065f8, D_682f8, D_682fc, D_68a80, D_7cfb8, D_ad970;
void loadPalette();
void sub_13d40();
void sub_14c90();
void sub_15220();
void sub_2f6f0();
void sub_2fb60();
int textWidth();
void sub_2fb50();

extern struct { int start, end; } D_e2e84[];
extern unsigned char D_dde84[], *D_7cfd0;

extern char D_7ce44[128], D_1050d4[], D_dde34[], *D_67890[], *D_67a7c[];
extern struct { VEC at; int kind, unknown[37]; } D_105124[];

/* A bar that goes from one colour to another */
void sub_2f870(int x, int y, int n, int color, int to)
{
    int i, step;
    unsigned char *p;

    if (n) {
        p = rows[y] + x;
        step = (to - color) / n;
        if (y & 1) {
            for (i = 0; i < n; i += 2) {
                *p++ = D_93574[color >> 16];
                color += step;
                *p++ = D_93574[color + 32768 >> 16];
                color += step;
            }
        } else {
            for (i = 0; i < n; i += 2) {
                *p++ = D_93574[color + 32768 >> 16];
                color += step;
                *p++ = D_93574[color >> 16];
                color += step;
            }
        }
    }
}

void sub_2f920(int x1, int y1, int x2, int y2, int color)
{
    int i;
    unsigned char *p;

    if (x1 < 0)
        x1 = 0;
    if (x1 >= D_64da0)
        x1 = D_64da0 - 1;
    if (x2 < 0)
        x2 = 0;
    if (x2 >= D_64da0)
        x2 = D_64da0 - 1;
    if (y1 < 0)
        y1 = 0;
    if (y1 >= D_64da4)
        y1 = D_64da4 - 1;
    if (y2 < 0)
        y2 = 0;
    if (y2 >= D_64da4)
        y2 = D_64da4 - 1;
    for (i = y1; i <= y2; i++) {
        p = rows[i] + x1;
        memset(p, D_93574[color], x2 - x1 + 1);
    }
}

void sub_2f9d0(int x1, int y1, int x2, int y2, int color, int border)
{
    sub_2f920(x1, y1, x2, y2, color);
    D_7cfb8 = border;
    sub_13d40(x1, y1 - 1, x2, y1 - 1);
    sub_13d40(x1, y2 + 1, x2, y2 + 1);
    sub_13d40(x1 - 1, y1 - 1, x1 - 1, y2 + 1);
    sub_13d40(x2 + 1, y1 - 1, x2 + 1, y2 + 1);
}

/* The cockpit is drawn as spans, which leave out what is seen through it */
void loadCockpit(void)
{
    int i, from, to, n;
    FILE *f = openFile("art", "statbar.raw", "rb");

    if (!f)
        fatalError("Statbar missing");
    fread(D_dde84, 320, 64, f);
    n = 20480;
    fclose(f);
    i = 0;
    do {
        from = i;
        while (D_dde84[i] != 0 && i < 20480)
            i++;
        to = i;
        while (D_dde84[i] == 0 && i < 20480)
            i++;
        D_e2e84[D_682f8].start = from;
        D_e2e84[D_682f8].end = to;
        D_682f8++;
        if (D_682f8 >= 200)
            fatalError("Too many spans!");
    } while (i < 20480);
    loadPalette("vga.act");
    sub_15220("vga.lte");
    for (i = 0; i < n; i++)
        D_dde84[i] = D_93574[D_dde84[i]];
    sub_2fb50();
}

void sub_2fb50(void)
{
}

void sub_2fb60(void)
{
    int i, start, n;

    for (i = 0; i < D_682f8; i++) {
        start = D_e2e84[i].start;
        n = D_e2e84[i].end - start;
        if (n)
            memcpy(D_7cfd0 + start, D_dde84 + start, n);
    }
}

void sub_2fbd0(void)
{
    int i, n;
    unsigned char *from;
    unsigned short *to, c;

    for (i = 0; i < D_682f8; i++) {
        n = D_e2e84[i].end - D_e2e84[i].start;
        if (n) {
            from = D_dde84 + D_e2e84[i].start;
            to = (unsigned short *)(D_7cfd0 + D_e2e84[i].start * 2);
            while (n > 0) {
                c = *from++;
                *to++ = c + (c << 8);
                n--;
            }
        }
    }
}

/* A text in the middle, with places for a screen of 320 by 200 */
void sub_2fc40(char *s, int x, int y, int width)
{
    if (D_64da0 != 320) {
        x *= 2;
        width *= 2;
    }
    x += (width - textWidth(s)) / 2;
    sub_14c90(s, x, y);
}

/* The F1 window: the weapon and what to do. 5 seconds */
void showStatus(void)
{
    char s[80], *t;
    int x, y, x2, y2, n;

    if (D_68a80 <= 1) {
        if (D_7ce44[14]) {
            D_7ce44[14] = 0;
            if (D_682fc)
                D_682fc = 0;
            else
                D_682fc = 5 << 16;
        }
        if (D_682fc) {
            D_682fc -= frameTime;
            if (D_682fc < 0) {
                D_682fc = 0;
                sub_2f6f0();
            } else {
                x = 16;
                y = D_64da4 - 32;
                x2 = D_64da0 - x;
                y2 = D_64da4 - 8;
                sub_2f9d0(x, y, x2, y2, 8, 16);
                sprintf(s, "Weapon : %s (%s)", D_67890[D_ad970], D_67a7c[D_ad970]);
                sub_14c90(s, x + 8, y);
                sprintf(s, "Current objective : %s (%s)", D_1050d4, D_dde34);
                sub_14c90(s, x + 8, y + 8);
                n = D_1065f8 + 1;
                t = "";
                if (n >= D_1065b8)
                    t = "New mission";
                else
                    switch (D_105124[n].kind) {
                    case 0:
                        t = "Destroy target(s)";
                        break;
                    case 1:
                        t = "Enter tunnel";
                        break;
                    case 2:
                        t = "Fly to checkpoint";
                        break;
                    case 3:
                        t = "Jump zone";
                        break;
                    case 4:
                        t = "Exit tunnel";
                        break;
                    case 5:
                        t = "Mission goal";
                        break;
                    }
                sprintf(s, "Next objective : %s", t);
                sub_14c90(s, x + 8, y + 16);
            }
        }
    }
}
