#include "game.h"

/* declared by address */
void drawText();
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
