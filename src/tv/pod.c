#include "game.h"

/* declared by address */
extern int D_68a08;

extern struct { void *data; int unknown[25]; } D_112dc8[];

void sub_49a00(void)
{
    int i;

    for (i = 0; i < D_68a08; i++) {
        free(D_112dc8[i].data);
        D_112dc8[i].data = 0;
    }
}
