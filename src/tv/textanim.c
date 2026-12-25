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
    int i;
    GROUNDTEXTURE *p;
    int j, found, *count;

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

void readTextureAnim(char *name)
{
    int i, j;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        fatalError("Unable to open tanim file");
    fscanf(f, "%d\n", &D_109904);
    for (i = 0; i < D_109904; i++) {
        fscanf(f, "%s\n", D_107104[i].name);
        fscanf(f, "%d,%d\n", &D_107104[i].count, &D_107104[i].time);
        for (j = 0; j < D_107104[i].count; j++)
            fscanf(f, "%s\n", D_107104[i].frames[j]);
    }
    fclose(f);
    sub_41490();
}

void writeTextureAnim(char *name)
{
    int i, j;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to open tanim file");
    fprintf(f, "%d\n", D_109904);
    for (i = 0; i < D_109904; i++) {
        fprintf(f, "%s\n", D_107104[i].name);
        fprintf(f, "%d,%d\n", D_107104[i].count, D_107104[i].time);
        for (j = 0; j < D_107104[i].count; j++)
            fprintf(f, "%s\n", D_107104[i].frames[j]);
    }
    fclose(f);
}

/* Puts the first names back */
void sub_417b0(void)
{
    int i, n;
    GROUNDTEXTURE *p;

    if (D_64d48 == 1)
        p = D_ff91c;
    else
        p = D_1033ac;
    for (i = 0; i < D_109904; i++) {
        n = D_107104[i].texture;
        if (n != -1)
            strcpy(p[n].name, D_107104[i].name);
    }
}

void sub_41820(void)
{
    int i, n, all;
    GROUNDTEXTURE *p;
    TEXTUREANIM *t;

    if (D_64d48 == 1)
        p = D_ff91c;
    else
        p = D_1033ac;
    for (i = 0; i < D_109904; i++) {
        t = &D_107104[i];
        n = t->texture;
        if (n != -1) {
            all = t->count * t->time;
            t->clock += frameTime;
            if (all < t->clock)
                t->clock -= all;
            strcpy(p[n].name, t->frames[t->clock / t->time]);
            p[n].changed = 0;
        }
    }
}
