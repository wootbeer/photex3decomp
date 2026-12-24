#include "game.h"

/* declared by address */
extern int D_1050c0;

typedef struct { int unknown[10]; } SHADOW;
extern SHADOW D_104e34[];

SHADOW *sub_3e840(int n, SHADOW *not)
{
    int i;
    SHADOW *p = D_104e34;

    for (i = 0; i < D_1050c0; i++, p++)
        if (n == p->unknown[0] && p != not)
            return p;
    return 0;
}
