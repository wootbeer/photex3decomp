#include "game.h"

/* declared by address */
extern int D_113704;
int loadMod();
int sub_12570();

/* What a saved game holds: every variable that has to be in it is registered here */
extern struct { void *data; int size; } D_113504[64];
extern char D_e36b0[];

void sub_4c510(void *data, int size)
{
    D_113504[D_113704].data = data;
    D_113504[D_113704].size = size;
    D_113704++;
    if (D_113704 >= 64)
        fatalError("Need more states!");
}

void sub_4c7d0(FILE *f)
{
    int i;

    for (i = 0; i < D_113704; i++)
        fwrite(D_113504[i].data, 1, D_113504[i].size, f);
}

void sub_4c820(FILE *f)
{
    int i;

    for (i = 0; i < D_113704; i++)
        fread(D_113504[i].data, 1, D_113504[i].size, f);
    sub_12570();
    loadMod(D_e36b0);
}
