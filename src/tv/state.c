#include "game.h"

/* declared by address */
extern int D_113704, D_dde00;
int loadMod();
int sub_12570();
int sub_4c7d0();

/* What a saved game holds: every variable that has to be in it is registered here */
extern struct { void *data; int size; } D_113504[64];
extern char D_e36b0[];

typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
extern int D_dc5bc[], D_ddbe4[];
extern char D_dc3bc[], D_dc394[], D_6925c[];

void sub_2e870(char *name, SAVE s)
{
    FILE *f = fopen(name, "wb");

    strcpy(s.mission, D_6925c);
    s.level = D_dde00;
    strcpy(s.pilot, D_dc3bc);
    strcpy(s.name, D_dc394);
    s.kind = D_dc5bc[D_dde00];
    s.next = D_ddbe4[D_dde00];
    fwrite(&s, 1, sizeof s, f);
    sub_4c7d0(f);
    fclose(f);
}

void sub_4c510(void *data, int size)
{
    D_113504[D_113704].data = data;
    D_113504[D_113704].size = size;
    D_113704++;
    if (D_113704 >= 64)
        fatalError("Need more states!");
}

void sub_4c7c0(void)
{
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
