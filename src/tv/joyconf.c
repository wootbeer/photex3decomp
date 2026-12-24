#include "game.h"

/* declared by address */
extern int D_7cf60, D_7cf68, D_7cf70, D_7cf74;
int drawText();
int textWidth();

#pragma function(strlen);

void drawCentered(char *s, int y)
{
    int x = (D_64da0 - textWidth(s)) / 2;

    drawText(s, x, y);
}

void showJoystickValues(void)
{
    char s[80];
    int i, c, x;

    sprintf(s, "%4d,%4d,%4d,%4x", D_7cf68, D_7cf60, D_7cf74, D_7cf70);
    for (i = 0; i < (int)strlen(s); i++) {
        c = s[i];
        if (c == ' ')
            s[i] = '0';
    }
    x = (D_64da0 - textWidth(s)) / 2;
    drawText(s, x, 128);
    flipFrame();
}
