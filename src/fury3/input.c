#include "game.h"

/* Until no key comes any more */
void waitNoKey(void)
{
    int i, time;

    initKeyBuffer();
    clearMouseButtons();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
    time = getTime() >> 16;
    while (time == getTime() >> 16)
        initKeyBuffer();
    initKeyBuffer();
    clearMouseButtons();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
}

/* Shows a text */
void showTextFile(char *name)
{
    char line[80];
    int y = 0;
    FILE *f;

    waitNoKey();
    f = openFile("help", name, "rt");
    if (f) {
        clearFrame();
        while (fgets(line, 79, f)) {
            drawText(line, 0, y);
            y += 8;
            if (y > screenHeight - 8) {
                flipFrame();
                getKey();
                waitNoKey();
                clearFrame();
                y = 0;
            }
        }
        fclose(f);
        flipFrame();
        getKey();
    }
    waitNoKey();
}

/* Lets the player type a line of at most max characters after the question */
void getString(char *s, int max, int x, int y, char *question)
{
    char shown[256];
    int n, c;

    *s = 0;
    waitNoKey();
    n = 0;
    for (;;) {
        sprintf(shown, "%s%s_    ", question, s);
        drawText(shown, x, y);
        flipFrame();
        c = (char)getKey();
        if (c == 13)
            break;
        if (c == 27) {
            *s = 0;
            break;
        }
        if ((c == 8) & (n > 0)) {
            n--;
            s[n] = 0;
        }
        if (n < max & c > 31 & c < 128) {
            s[n] = c;
            n++;
            s[n] = 0;
        }
    }
    flipFrame();
    waitNoKey();
}

void emptyTool(void)
{
}
