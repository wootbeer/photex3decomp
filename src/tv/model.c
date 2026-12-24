#include "game.h"

void sub_40550(int *p)
{
    int i, *q;

    if (p) {
        q = p;
        if (p[0] == 32) {
            sub_40550(p[5]);
            for (i = 0; i < q[2]; i++)
                sub_40550(q[70 + i]);
        }
        free(p);
    }
}
