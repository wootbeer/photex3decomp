#include "game.h"

/* declared by address */
extern int D_682f8, D_7cfb8;
int sub_13d40();

extern struct { int start, end; } D_e2e84[];
extern unsigned char D_dde84[], *D_7cfd0;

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
    for (; y1 <= y2; y1++)
        memset(rows[y1] + x1, D_93574[color], x2 - x1 + 1);
}

void sub_2f9d0(int x1, int y1, int x2, int y2, int color, int border)
{
    sub_2f920(x1, y1, x2, y2, color);
    D_7cfb8 = border;
    y1--;
    sub_13d40(x1, y1, x2, y1);
    y2++;
    sub_13d40(x1, y2, x2, y2);
    sub_13d40(x1 - 1, y1, x1 - 1, y2);
    sub_13d40(x2 + 1, y1, x2 + 1, y2);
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
