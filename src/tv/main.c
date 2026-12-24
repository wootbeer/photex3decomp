#include "game.h"

/* declared by address */
extern int D_64e1c, D_67ba4, D_67bac, D_bd2d0, D_bd2dc, D_bd364, D_bd368;
int nullMatrix();
int sub_135d3();
int sub_13a80();
int sub_15790();
int sub_17bd0();
int sub_18ed0();
int sub_1e3f0();
int sub_20770();
int sub_20c80();
int sub_21240();
int sub_22130();
int sub_22ae0();
int sub_22bcb();
int sub_22c70();
int sub_29700();
int sub_29b50();
int sub_29ef0();
int sub_2aa70();
int sub_2fb50();
int sub_342f0();
int sub_3b6c0();
int sub_3ea90();
int sub_3fb20();
int sub_40430();
int sub_49a00();
int sub_4c7c0();
int sub_4cba0();
int writeVoxIni();
void sub_1fbf0();

extern short D_67c44[][36];
typedef struct { char name[20]; int length, finetune, volume, loop, loopLength; } SAMPLE;
extern void *D_bd2e0[31], *D_bcebc[128];
extern char D_67bb4[36][4];
extern short D_b49e4[64][256];

int checkMemory(void)
{
    int n = 65536;
    void *p;

    printf("Sizing available memory...");
    while ((p = malloc(n)) != 0) {
        free(p);
        n += 65536;
    }
    printf("%d bytes free\n", n);
    return n;
}

/* Ends the program */
void sub_1fa80(void)
{
    int i;
    FILE *f;

    nullMatrix();
    sub_135d3();
    sub_1f0c1();
    sub_22bcb();
    sub_13a80();
    sub_1e3f0();
    sub_17bd0();
    sub_18ed0();
    sub_15790();
    sub_1fbf0();
    sub_22130();
    sub_29700();
    sub_22c70();
    sub_29b50();
    sub_29ef0();
    sub_2aa70();
    sub_4cba0();
    sub_342f0();
    sub_3b6c0();
    sub_3ea90();
    sub_3fb20();
    sub_40430();
    sub_4c7c0();
    sub_2fb50();
    writeVoxIni();
    f = openFile("startup", "tvreg.bin", "rb");
    if (!f)
        printf("Terminal Velocity (c) 1995 Terminal Reality Inc., All rights reserved.\n");
    else {
        fread((void *)0xb8000, 1, 3680, f);
        fclose(f);
        for (i = 0; i < 22; i++)
            printf("\n");
    }
    sub_49a00();
}

/* The note a period stands for */
void noteName(char *s, int period)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (D_67c44[0][i] == period) {
            found = i;
            break;
        }
    if (found == -1) {
        sprintf(s, "...");
        return;
    }
    sprintf(s, "%s", D_67bb4[found]);
}

void sub_1fbf0(void)
{
    int i;

    for (i = 0; i < 31; i++)
        while (D_bd2e0[i]) {
            free(D_bd2e0[i]);
            D_bd2e0[i] = 0;
        }
    for (i = 0; i < 128; i++)
        while (D_bcebc[i]) {
            free(D_bcebc[i]);
            D_bcebc[i] = 0;
        }
    D_bd2d0 = 0;
}

/* An instrument of a .MOD: its numbers have the high byte first and count words */
void sub_1fc70(FILE *f, SAMPLE *p)
{
    unsigned char b[8];

    fread(p->name, 22, 1, f);
    fread(b, 8, 1, f);
    p->length = ((b[0] << 8) + b[1]) * 2;
    p->finetune = b[2] & 15;
    p->volume = b[3];
    p->loop = ((b[4] << 8) + b[5]) * 2;
    p->loopLength = ((b[6] << 8) + b[7]) * 2;
}

/* Starts the music */
void sub_20100(void)
{
    int i, j, n, two = 2;

    D_bd364 = 0;
    D_bd368 = 0;
    D_bd2dc = 0;
    for (i = 0; i < 8; i++) {
        D_b46e4[i].used = 0;
        D_b46e4[i].loop = 0;
        D_b46e4[i].unknown20[0] = 0;
    }
    D_67ba4 = 500;
    D_67bac = 6;
    for (i = 0; i < 64; i++)
        for (j = 0; j < 256; j++) {
            n = j;
            if (n > 127)
                n |= 0xffffff00;
            D_b49e4[i][j] = n * i / two;
        }
    D_64e1c = 1;
    sub_22ae0();
}

int sub_201c0(int key, int row)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (key == D_67c44[0][i]) {
            found = i;
            break;
        }
    if (found == -1)
        return key;
    return D_67c44[row][found];
}

void sub_21870(int n)
{
    if (stereoFlag == 1)
        sub_20c80(n);
    if (stereoFlag == 2)
        sub_21240(n);
    if (stereoFlag == 0)
        sub_20770(n);
}

void sub_218b0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        D_b46e4[i].used = 0;
}
