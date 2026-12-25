#include "game.h"

/* declared by address */
extern int D_102b9c;
void sub_3e880();

/* A corner of a face, cut off at the edges of the view */
typedef struct { int x, y, z, u, v, scale, unknown[2]; } CORNER;
extern CORNER D_102794[];

void sub_3b390(void)
{
    int i;
    CORNER *p;

    for (i = 0; i < D_102b9c; i++) {
        p = &D_102794[i];
        if (p->z == 0) {
            p->x = 0;
            p->y = 0;
            p->z = 1;
        } else if (p->x > p->z)
            p->x = p->z;
        else if (p->x < -p->z)
            p->x = -p->z;
        else if (p->y > p->z)
            p->y = p->z;
        else if (p->y < -p->z)
            p->y = -p->z;
    }
}

void sub_3b520(CORNER *p)
{
    int z = p->z >> 8;

    if (z)
        p->scale = 0x7fffffff / z;
    else
        p->scale = 0x7fffffff;
    p->u = fixMul(p->u >> 8, p->scale);
    p->v = fixMul(p->v >> 8, p->scale);
}

void sub_3b570(void)
{
    int i;

    for (i = 0; i < D_102b9c; i++)
        sub_3b520(&D_102794[i]);
}

void sub_3b5a0(void)
{
    int i, z;

    for (i = 0; i < D_102b9c; i++) {
        z = D_102794[i].z >> 8;
        if (z)
            D_102794[i].scale = 0x7fffffff / z;
        else
            D_102794[i].scale = 0x7fffffff;
    }
}

void sub_3b5f0(void)
{
    if (D_102b9c > 2)
        sub_3e880(D_102794, D_102b9c);
}
