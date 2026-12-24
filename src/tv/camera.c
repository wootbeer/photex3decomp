#include "game.h"

/* declared by address */
extern int D_64cd8, D_64cdc, D_64ce4, D_7cb18, D_7cfd8, D_7cfdc, D_7cfe0;

/* The camera, D_64cd8 away from the player */
void sub_17560(void)
{
    int sinUp = fixSin(D_64cdc), cosUp = fixCos(D_64cdc);
    int sinTurn = fixSin(D_7cb18 + D_64ce4), cosTurn = fixCos(D_7cb18 + D_64ce4);

    D_7cfe4 = D_7cb04.x - fixMul(fixMul(sinTurn, D_64cd8), cosUp);
    D_7cfe8 = D_7cb04.y + fixMul(sinUp, D_64cd8);
    D_7cfec = D_7cb04.z - fixMul(fixMul(cosTurn, D_64cd8), cosUp);
    D_7cfe0 = D_64cdc;
    D_7cfd8 = 0;
    D_7cfdc = D_7cb18 + D_64ce4;
}
