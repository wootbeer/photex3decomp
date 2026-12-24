#include "game.h"

/* declared by address */
extern int D_64d80, D_64d84, D_7cfdc, D_7cfe0, D_ad970;
int popMatrix();
int sub_157c0();
int sub_17270();
int sub_1d220();
int sub_40550();
void sub_401a0();

extern int *D_106f64[12];
extern char *D_68514[12];
extern struct { int have, unknown; } D_a7a10[23];

void sub_3fae0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        D_106f64[i] = loadModel(D_68514[i]);
    sub_401a0(1);
}

void sub_3fb20(void)
{
    int i;

    for (i = 0; i < 12; i++) {
        sub_40550(D_106f64[i]);
        D_106f64[i] = 0;
    }
}

void sub_3fd60(int *p)
{
    int at[4];

    at[1] = p[0];
    at[2] = p[1];
    at[3] = p[2];
    sub_157c0(at);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    sub_17270(D_106f64[p[3]]);
    popMatrix();
}

void sub_401a0(int all)
{
    int i;

    D_64d80 = 0;
    D_64d84 = 0;
    if (all) {
        for (i = 0; i < 23; i++) {
            D_a7a10[i].have = 0;
            D_a7a10[i].unknown = 1;
        }
        D_ad970 = 1;
        D_a7a10[1].have = -1;
    }
}
