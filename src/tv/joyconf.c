#include "game.h"

/* declared by address */
int drawText();
int textWidth();

void drawCentered(char *s, int y)
{
    int x = (D_64da0 - textWidth(s)) / 2;

    drawText(s, x, y);
}
