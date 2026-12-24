#include "game.h"

/* declared by address */
extern int D_64cd0, D_64cd4, D_64ce8, D_64cfc, D_64d00, D_64d04, D_64d30, D_64d34, D_64db8, D_682c4, D_682c8, D_682d0,
    D_682f0, D_682f4, D_7ced4, D_7cf64, D_7cf98, D_7cfa8, D_7cfd0, D_dde08;
int drawText();
int selectSaveSlot();
int sub_153f0();
int sub_22790();
int sub_2cc50();
int sub_2e740();
int sub_2f700();

extern char D_dc3e4[];
extern char D_dde10[30], D_dc434[280];
extern int D_682e4[];

void showFloat(int n)
{
    char s[80];

    sprintf(s, " %f", 65536. / n);
    drawText(s, D_7cfa8 - 80, D_7cf98 - 16);
}

void sub_2cbe0(char *s, int time)
{
    if (strlen(s) != strlen(D_dc3e4) && D_682d0)
        D_682c8 = 1;
    D_682d0 = time;
    strcpy(D_dc3e4, s);
}

void sub_2cd20(void)
{
    if (D_682d0 > 0) {
        sub_2cc50(D_dc3e4);
        D_682d0 -= frameTime;
        if (D_682d0 < 0) {
            D_682d0 = 0;
            D_682c8 = 1;
        }
    }
}

void sub_2cd70(void)
{
    D_64cd0 = 65536;
    D_64cd4 = 1;
    D_64d04 = 1;
    D_64d00 = 0;
    D_64cfc = 1;
    D_64ce8 = 0;
    D_7cf64 = 65535;
    D_dde08 = 0;
    D_64d30 = 0;
    D_64d34 = 0;
    D_64db8 = 0;
}

void deleteSave(void)
{
    char s[80];
    int n;

    D_7ced4 = 0;
    sub_22790();
    sub_153f0("vga.act");
    n = selectSaveSlot("Select Restore Game", 0, D_682c4);
    if (n != -1) {
        sprintf(s, "save%d.dat", n);
        sub_2e740(s);
        D_682c4 = -1;
    }
}

void sub_2edf0(int n)
{
    D_682f0 = n;
    D_682f4 = 8192;
}

void sub_2ee10(void)
{
    if (D_682f0 != -1) {
        sub_2f700(D_7cfd0, D_682e4[D_682f0]);
        D_682f4 -= frameTime;
        if (D_682f4 < 0) {
            D_682f4 = 0;
            D_682f0 = -1;
        }
    }
}

void saveScores(void)
{
    FILE *f = fopen("score.dat", "wb");

    if (!f)
        fatalError("Unable to write score.dat");
    fwrite(D_dde10, 1, 30, f);
    fwrite(D_dc434, 1, 280, f);
    fclose(f);
}

void sub_2f6f0(void)
{
    D_682c8 = 1;
}
