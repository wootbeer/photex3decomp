#include "game.h"

/* declared by address */
extern int D_682f8, D_7cfb8;
int sub_13d40();
int sub_2f920();

extern struct { int start, end; } D_e2e84[];
extern unsigned char D_dde84[], *D_7cfd0;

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
