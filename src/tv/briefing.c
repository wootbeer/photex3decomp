#include "game.h"

/* declared by address */
extern int D_67770;
int sub_4b930();
int sub_4c2b0();

extern unsigned char *D_7cfd0, D_95d24[256];
extern char D_dc394[], D_e3814[], D_e3864[], D_e388c[];

void sub_49c40(void)
{
    int i;
    unsigned c;

    if (!D_67770) {
        for (i = 0; i < 64000; i++) {
            c = D_7cfd0[i];
            c = D_95d24[c];
            D_7cfd0[i] = D_93574[c];
        }
    } else {
        for (i = 0; i < 64000; i++) {
            c = D_7cfd0[i];
            D_7cfd0[i] = D_93574[c];
        }
    }
}

void sub_4ae60(void)
{
    int i;

    for (i = 148; i < 180; i++)
        memcpy(rows[i] + 62, rows[i + 1] + 62, 193);
}

void sub_4aeb0(char *s)
{
    s = strchr(s, '$');
    if (s)
        sprintf(s, "%s", D_dc394);
}

void sub_4bbb0(void)
{
    if (cinemaFlag && strcmp(D_e3814, "null"))
        sub_4c2b0("", D_e3814);
}

void sub_4bbf0(void)
{
    if (cinemaFlag && strcmp(D_e3864, "null"))
        sub_4b930(D_e3864, "vel2.raw", 0);
}

void sub_4bc30(void)
{
    if (cinemaFlag && strcmp(D_e388c, "null"))
        sub_4b930(D_e388c, "planet.raw", 1);
}
