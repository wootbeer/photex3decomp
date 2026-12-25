#include "game.h"

/* declared by address */
void drawText();
void emptyTool();
int readTimer();
void clearMouseButtons();

extern char keys[128];

/* Until no key comes any more */
void waitNoKey(void)
{
    int i, time;

    clearKeyBuffer();
    clearMouseButtons();
    for (i = 0; i < 128; i++)
        keys[i] = 0;
    time = readTimer() >> 16;
    while (time == readTimer() >> 16)
        clearKeyBuffer();
    clearKeyBuffer();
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
                readKey();
                waitNoKey();
                clearFrame();
                y = 0;
            }
        }
        fclose(f);
        flipFrame();
        readKey();
    }
    waitNoKey();
}

/* Lets the player type a line of at most max characters after the question */
void editLine(char *s, int max, int x, int y, char *question)
{
    char t[256];
    int n, c;

    *s = 0;
    waitNoKey();
    n = 0;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, x, y);
        flipFrame();
        c = (unsigned char)readKey();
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
        if (c > 31 & c < 128 & n < max) {
            s[n] = c;
            n++;
            s[n] = 0;
        }
    }
    flipFrame();
    waitNoKey();
    emptyTool();
}

void emptyTool(void)
{
}
