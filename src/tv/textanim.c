#include "game.h"

/* Animated textures: the names the ground or the tunnel uses are changed in time */
typedef struct { char name[16]; int count, time, clock; char frames[8][16]; int texture; } TEXTUREANIM;
extern TEXTUREANIM D_107104[64];
typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern GROUNDTEXTURE D_ff91c[], D_1033ac[];
extern int D_101380, D_104e18, D_109904, D_64d48;

/* Finds the texture each of them changes */
void sub_41490(void)
{
    int i, j, found, *count;
    GROUNDTEXTURE *p;

    if (D_64d48 == 1) {
        p = D_ff91c;
        count = &D_101380;
    } else {
        p = D_1033ac;
        count = &D_104e18;
    }
    for (i = 0; i < D_109904; i++) {
        found = -1;
        for (j = 0; j < *count; j++)
            if (strcmp(p[j].name, D_107104[i].name) == 0) {
                found = j;
                break;
            }
        D_107104[i].texture = found;
    }
}

/* Puts the first names back */
void sub_417b0(void)
{
    int i;
    GROUNDTEXTURE *p;

    if (D_64d48 == 1)
        p = D_ff91c;
    else
        p = D_1033ac;
    for (i = 0; i < D_109904; i++)
        if (D_107104[i].texture != -1)
            strcpy(p[D_107104[i].texture].name, D_107104[i].name);
}

void sub_41820(void)
{
    int i, all, frame;
    GROUNDTEXTURE *p;
    TEXTUREANIM *t;

    if (D_64d48 == 1)
        p = D_ff91c;
    else
        p = D_1033ac;
    for (i = 0; i < D_109904; i++) {
        t = &D_107104[i];
        if (t->texture != -1) {
            all = t->count * t->time;
            t->clock += frameTime;
            if (t->clock > all)
                t->clock -= all;
            frame = t->clock / t->time;
            strcpy(p[t->texture].name, t->frames[frame]);
            p[t->texture].changed = 0;
        }
    }
}
