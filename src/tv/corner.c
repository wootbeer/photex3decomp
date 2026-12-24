#include "game.h"

/* declared by address */
extern int D_102b9c, D_7ceec, D_7cf0c, D_81c38;

typedef struct { int x, y, z, u, v, scale, unknown[2]; } CORNER;
extern CORNER D_102794[];

/* Pictures of 64 x 64 in one of 256 x 256: D_7cf0c and D_7ceec say which */
void sub_10880(void)
{
    int i;
    CORNER *p;

    if (D_81c38) {
        p = D_102794;
        for (i = 0; i < D_102b9c; i++, p++) {
            p->u = p->u / 4 + D_7cf0c;
            p->v = p->v / 4 + D_7ceec;
        }
    }
}
