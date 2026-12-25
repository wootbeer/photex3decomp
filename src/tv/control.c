#include "game.h"

/* declared by address */
extern int D_64d00, D_64d7c, D_64f10, D_64f14, D_64f18, D_64f1c, D_64f20, D_64f24, D_81d4c, D_81d50, D_81d54, D_81d58,
    D_81d60, D_81d64;
void sub_2ac90();

void sub_11890(void)
{
    D_64f10 = 0;
    D_64f14 = 0;
    D_64f18 = 0;
    D_64f1c = 0;
    D_64f20 = 0;
    D_64f24 = 0;
    D_64d7c = 0;
    D_81d60 = 0;
    D_81d64 = 0;
    D_81d50 = 0;
    D_81d58 = 0;
    D_81d54 = 0;
    D_81d4c = 0;
    D_64d00 = 32768;
    if (mouseControl)
        sub_2ac90(D_64da0 / 2, D_64da4 / 2);
}
