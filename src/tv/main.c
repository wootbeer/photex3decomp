#include "game.h"

/* declared by address */
extern int D_64d9c, D_64e1c, D_64e3c, D_64e6c, D_64e70, D_67ba4, D_67bac, D_7cecc, D_bd2d0, D_bd2dc, D_bd364, D_bd368;
void allocGround();
void init3D();
void initMouse();
void initSinTables();
void initSound();
void loadCockpit();
void loadJumpPoint();
void loadNavTarget();
void loadShipModel();
void loadTunnelModels();
void loadWeaponModels();
void nullMatrix();
void readVoxIni();
int sub_13530();
int sub_135d3();
void sub_138a0();
void sub_13a80();
void sub_15790();
void sub_17b40();
void sub_17bd0();
void sub_18ed0();
void sub_1e3f0();
int sub_1efd0();
int sub_20770();
int sub_20c80();
int sub_21240();
void sub_22130();
void sub_22ae0();
int sub_22ba7();
int sub_22bcb();
void sub_22c60();
void sub_22c70();
void sub_296f0();
void sub_29700();
void sub_29b50();
void sub_29ef0();
void sub_2aa70();
void sub_2b040();
void sub_2bcf0();
void sub_2fb50();
void sub_31d70();
void sub_342f0();
void sub_3b6c0();
void sub_3ea90();
void sub_3fae0();
void sub_3fb20();
void sub_40430();
void sub_49940();
void sub_49a00();
void sub_4c550();
void sub_4c7c0();
void sub_4c9e0();
void sub_4cba0();
void writeVoxIni();
void sub_1fa80();
void sub_1fbf0();

extern short D_67c44[][36];
typedef struct { char name[20]; int length, finetune, volume, loop, loopLength; } SAMPLE;
extern void *D_bd2e0[31], *D_bcebc[128];
extern char D_67bb4[36][4];
extern short D_b49e4[64][256];

extern char D_6925c[];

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

int main(int argc, char **argv)
{
    if (getenv("windir"))
        D_64d9c = 1;
    readVoxIni();
    D_7cecc = checkMemory();
    if (D_7cecc < 1600000) {
        printf("\nNot enough free memory.\n\n");
        printf("You need %d more bytes to run the game.\n\n", 1600000 - D_7cecc);
        printf("Please consult the file TVHELP.EXE for additional information on freeing up\n");
        printf("memory or creating a boot disk.\n");
        exit(1);
    }
    if (D_7cecc < 2150000) {
        printf("          WARNING, TERMINAL VELOCITY REQUIRES 8 MEGS!\n");
        printf("You do not have enough memory and Terminal Velocity is \"officially\" an\n");
        printf("8 meg game.  It will run under 4 megs, but performance will be less than\n");
        printf("perfect.  You will experience music/sound loss, lost of disk caching and\n");
        printf("occasional drops to DOS.  These problems are all due to low memory and that\n");
        printf("is why Terminal Velocity requires 8 megs to run properly.  You will be\n");
        printf("allowed to preview the game and see if you like it, but we strongly suggest\n");
        printf("you upgrade your computer's memory to 8 megs or higher.  We kept the\n");
        printf("ability to run under 4 megs in this version only to provide backward\n");
        printf("compatability with version 1.0.\n\n");
        printf("Please run TVHELP.EXE for more information\n\n");
        printf("Press any key to continue...\n");
        sub_137ab();
    }
    if (D_7cecc > 3000000) {
        D_64e6c = 1;
        printf("SVGA enabled!\n");
    } else {
        printf("Not enough memory for SVGA\n");
        gamePIXX = 320;
        gamePIXY = 200;
    }
    if (D_7cecc > 8000000)
        D_64e70 = 1;
    sub_40430();
    sub_49940();
    initSinTables();
    sub_1e3f0();
    sub_138a0();
    init3D();
    sub_4c9e0();
    loadWeaponModels();
    initSound();
    sub_22c60();
    sub_296f0();
    loadNavTarget();
    initMouse();
    allocGround();
    if (argc > 1 && (!strcmp(argv[1], "-pause") || !strcmp(argv[1], "/pause"))) {
        printf("Press any key to continue...\n");
        sub_137ab();
    }
    D_64e3c = 1;
    sub_1efd0();
    sub_22ba7();
    setPalette();
    sub_13530();
    sub_17b40();
    sub_29b50();
    loadTunnelModels();
    loadJumpPoint();
    loadShipModel();
    sub_3fae0();
    sub_4c550();
    loadCockpit();
    sub_2bcf0();
    sub_2b040("title.raw", 0x480000);
    if (argc == 2)
        strcpy(D_6925c, argv[1]);
    else
        sprintf(D_6925c, "cyberdem.vox");
    sub_31d70();
    sub_1fa80();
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
void readModSample(FILE *f, SAMPLE *p)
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
    int i, j, n;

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
            D_b49e4[i][j] = n * i / 2;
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
