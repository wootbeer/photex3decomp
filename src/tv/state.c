#include "game.h"

/* declared by address */
extern int D_1065a4, D_1065f8, D_106604, D_1070f4, D_113704, D_64cd8, D_64cdc, D_64ce0, D_64ce4, D_64ce8, D_64d00,
    D_64d3c, D_64d48, D_64d7c, D_64d8c, D_64e20, D_64f30, D_7cedc, D_7cee0, D_7cee4, D_7cef0, D_7cef4, D_7cef8,
    D_7cf64, D_81d5c, D_a6030, D_a68d0, D_a6c10, D_a7a10, D_a7af8, D_a7d40, D_ad970, D_c50c4, D_db060, D_dde00,
    D_e3544, D_e44b4;
void loadMod();
void sub_12570();
void sub_4c7d0();

/* What a saved game holds: every variable that has to be in it is registered here */
extern struct { void *data; int size; } D_113504[64];
extern int puffs;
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
    if (64 <= D_113704)
        fatalError("Need more states!");
}

/* Everything that a saved game keeps */
void sub_4c550(void)
{
    D_113704 = 0;
    sub_4c510(&D_c50c4, 90000);
    sub_4c510(&D_a7d40, 23552);
    sub_4c510(&D_a7af8, 512);
    sub_4c510(&D_a68d0, 832);
    sub_4c510(&D_a6c10, 3584);
    sub_4c510(&D_a7a10, 184);
    sub_4c510(&puffs, 160);
    sub_4c510(&D_a6030, 2048);
    sub_4c510(&D_106604, 2400);
    sub_4c510(&D_7cb04, 64);
    sub_4c510(&D_64ce8, 4);
    sub_4c510(&D_ad970, 4);
    sub_4c510(&D_7cf64, 4);
    sub_4c510(&D_1065f8, 4);
    sub_4c510(&D_64cdc, 4);
    sub_4c510(&D_64ce0, 4);
    sub_4c510(&D_64ce4, 4);
    sub_4c510(&D_64cd8, 4);
    sub_4c510(&D_64d00, 4);
    sub_4c510(&difficulty, 4);
    sub_4c510(&D_db060, 4);
    sub_4c510(&D_1070f4, 4);
    sub_4c510(&D_64f30, 4);
    sub_4c510(&D_81d5c, 4);
    sub_4c510(&D_64d7c, 4);
    sub_4c510(&D_64d8c, 4);
    sub_4c510(&D_e3544, 880);
    sub_4c510(&D_1065a4, 20);
    sub_4c510(&D_64d48, 4);
    sub_4c510(&D_7cee4, 4);
    sub_4c510(&D_7cef0, 4);
    sub_4c510(&D_7cee0, 4);
    sub_4c510(&D_7cedc, 4);
    sub_4c510(&D_7cef8, 4);
    sub_4c510(&D_7cef4, 4);
    sub_4c510(&D_e44b4, 40);
    sub_4c510(&D_64e20, 4);
    sub_4c510(&D_64d3c, 4);
    sub_4c510(&D_dde00, 4);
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
