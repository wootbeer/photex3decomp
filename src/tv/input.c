#include "game.h"

/* declared by address */
void drawText();
int sub_1371a();
void sub_2ac80();

extern char D_7ce44[128];

/* Until no key comes any more */
void waitKey(void)
{
    int i, time;

    sub_13792();
    sub_2ac80();
    for (i = 0; i < 128; i++)
        D_7ce44[i] = 0;
    time = sub_1371a() >> 16;
    while (time == sub_1371a() >> 16)
        sub_13792();
    sub_13792();
    sub_2ac80();
    for (i = 0; i < 128; i++)
        D_7ce44[i] = 0;
}

/* Shows a text */
void sub_2ad70(char *name)
{
    char line[80];
    int y = 0;
    FILE *f;

    waitKey();
    f = openFile("help", name, "rt");
    if (f) {
        clearFrame();
        while (fgets(line, 79, f)) {
            drawText(line, 0, y);
            y += 8;
            if (y > D_64da4 - 8) {
                flipFrame();
                sub_137ab();
                waitKey();
                clearFrame();
                y = 0;
            }
        }
        fclose(f);
        flipFrame();
        sub_137ab();
    }
    waitKey();
}
