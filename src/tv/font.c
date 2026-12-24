#include "game.h"

/* declared by address */
extern int D_64d64, D_7cfb8;
int sub_13c10();
int sub_14910();
int sub_14a80();
int sub_14b30();
int sub_14be0();
int sub_15040();
int sub_152d0();
int sub_1f0d9();
void sub_15280();

extern unsigned char D_95b74[256], D_65770[][64], D_7cb44[768], D_94674[4096];
extern void *D_9e22c;
extern int D_95774[256];

void sub_137e0(void)
{
    int i;

    for (i = 0; i < 256; i++)
        D_95b74[i] = i;
}

void sub_13a80(void)
{
    free(D_9e22c);
    D_9e22c = 0;
}

void sub_13cb0(unsigned char *s, int x, int y, int c)
{
    int i, n = strlen(s);

    for (i = 0; i < n; i++)
        x += sub_13c10(*s++, x, y, c);
}

int sub_13d00(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0;
    unsigned i;

    for (i = 0; i < strlen(s); i++)
        n += D_95774[*p++];
    return n;
}

void loadPalette(char *name)
{
    FILE *f = openFile("art", name, "rb");

    if (!f)
        fatalError("Unable to open VGA palette");
    fread(D_7cb44, 768, 1, f);
    fclose(f);
}

void sub_147e0(int x, int y)
{
    unsigned char *p;

    p = rows[y] + x;
    *p = D_93574[D_7cfb8 & 255];
}

void sub_14810(int x, int y, int z)
{
    int sx = mulDiv(x, scaleX, z) + centerX;
    int sy = mulDiv(y, scaleY, z) + centerY;
    unsigned char *p = rows[sy >> 16] + (sx >> 16);

    *p = D_93574[D_7cfb8 & 255];
}

void sub_148e0(int y)
{
    memset(rows[y], D_64d64, D_64da0);
}

int textWidth(unsigned char *s)
{
    unsigned char *p = s;
    int n = 0, c;
    unsigned i;

    for (i = 0; i < strlen(s); i++) {
        c = *p;
        if (c >= 32 && c < 128)
            n += D_65770[c][0] + 1;
        p++;
    }
    return n;
}

void sub_14c90(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14a80(c, x, y);
        s++;
    }
}

void sub_14ce0(unsigned char *s, int x, int y, int color)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14b30(c, x, y, color);
        s++;
    }
}

void sub_14d40(unsigned char *s, int x, int y)
{
    int i, c, n = strlen(s);

    for (i = 0; i < n; i++) {
        c = *s;
        if (c >= 32 && c < 128)
            x += sub_14be0(c, x, y);
        s++;
    }
}

void sub_14ff0(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        fatalError("Unable to write fog tab");
    fwrite(D_94674, 256, 16, f);
    fclose(f);
}

void sub_15220(char *name)
{
    FILE *f = openFile("fog", name, "rb");

    if (!f) {
        sub_15040(0);
        sub_15280(name);
        return;
    }
    fread(D_93574, 256, 16, f);
    fclose(f);
}

void sub_15280(char *name)
{
    FILE *f = openFile("fog", name, "wb");

    if (!f)
        fatalError("Unable to write light tab");
    fwrite(D_93574, 256, 16, f);
    fclose(f);
}

void sub_15650(void)
{
    if (!sub_152d0(320, 200))
        fatalError("FB frag 2");
    sub_14910(0, 0, 319, 199);
    sub_1f0d9();
}
