#include "game.h"

/* declared by address */
extern int D_64d08, D_64d3c, D_68190, D_68194, D_68198, D_6819c, D_7cee8;
int sub_29f00();
int sub_2a240();
int sub_2a4c0();
int sub_40550();
void sub_2a7b0();

extern int *D_db184;

void loadNavTarget(void)
{
    D_db184 = loadModel("navtarg.bin");
}

void sub_29ef0(void)
{
    sub_40550(D_db184);
}

void sub_2a040(void)
{
    switch (D_64d3c) {
    default:
        if (!D_64d08) {
            sub_2a4c0(D_7cee8);
            sub_29f00();
            sub_2a240();
            return;
        }
    case 1:
        sub_29f00();
        sub_2a240();
        sub_2a4c0(D_7cee8);
    case 2:
        break;
    }
}

void sub_2a460(int color)
{
    int i;
    unsigned char *p;

    for (i = 0; i < D_6819c; i++) {
        p = rows[D_68194 + i] + D_68190;
        memset(p, D_93574[color], D_68198);
    }
}

void sub_2a7a0(int n)
{
    sub_2a4c0(n);
    sub_2a7b0();
}

void sub_2a7b0(void)
{
}
