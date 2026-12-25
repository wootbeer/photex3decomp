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

/* The song: its patterns' order and how many there are, the rows' period in ticks and what a row takes */
extern int D_64d44, D_67bb0, D_bd0bc[128], D_bd2d4, D_bd2d8, D_bd35c, D_bd360;
extern char D_bd2bc[], D_bd36c[20];
extern SAMPLE D_bc9e4[31];
void lowMemoryNoMusic();
void sub_22790();
enum { LOOP_LENGTH, TARGET, SLIDE, END };       /* in VOICE.unknown20 */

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

/* Reads a song, a .MOD with 4, 6 or 8 voices and 31 or 15 instruments */
void loadMod(char *name)
{
    char mark[5] = "";
    int start, i, size;
    FILE *f;

    strcpy(D_bd2bc, name);
    sub_22790();
    sub_1fbf0();
    D_bd35c = 1084;
    D_bd360 = 950;
    D_bd2d8 = 31;
    f = openFile("music", name, "rb");
    if (!f) {
        f = fopen(name, "rb");
        if (!f)
            fatalError("Unable to open MOD file");
    }
    start = ftell(f);
    fread(D_bd36c, 20, 1, f);
    fseek(f, start + 1080, 0);
    fread(mark, 4, 1, f);
    D_67bb0 = 4;
    if (!strcmp(mark, "6CHN"))
        D_67bb0 = 6;
    else if (!strcmp(mark, "8CHN"))
        D_67bb0 = 8;
    else if (!strcmp(mark, "FLT8"))
        D_67bb0 = 8;
    else if (!strcmp(mark, "FLT4"))
        D_67bb0 = 4;
    else if (strcmp(mark, "M.K.")) {
        D_bd360 = 470;
        D_bd35c = 600;
        D_bd2d8 = 15;
    }
    fseek(f, start + 20, 0);
    for (i = 0; i < D_bd2d8; i++)
        readModSample(f, &D_bc9e4[i]);
    fseek(f, D_bd360 + start, 0);
    D_bd2d0 = getc(f);
    fseek(f, D_bd360 + 2 + start, 0);
    for (i = 0; i < 128; i++)
        D_bd0bc[i] = getc(f);
    D_bd2d4 = 0;
    for (i = 0; i < 128; i++)
        if (D_bd0bc[i] > D_bd2d4)
            D_bd2d4 = D_bd0bc[i];
    D_bd2d4++;
    size = D_67bb0 * 256;
    fseek(f, D_bd35c + start, 0);
    for (i = 0; i < D_bd2d4; i++) {
        D_bcebc[i] = malloc(size);
        if (!D_bcebc[i]) {
            sub_1fbf0();
            lowMemoryNoMusic();
            fclose(f);
            return;
        }
        fread(D_bcebc[i], size, 1, f);
    }
    for (i = 0; i < D_bd2d8; i++)
        if (D_bc9e4[i].length > 0) {
            D_bd2e0[i] = malloc(D_bc9e4[i].length);
            if (!D_bd2e0[i]) {
                sub_1fbf0();
                lowMemoryNoMusic();
                fclose(f);
                return;
            }
            fread(D_bd2e0[i], D_bc9e4[i].length, 1, f);
        }
    fclose(f);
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

/* One tick of the song: what the row says for each voice */
int showModRow(void)
{
    char s[4];
    int i, note, sample, period, effect, command, n;
    VOICE *v;

    if (D_bd2d4) {
        if (D_bd364 >= D_bd2d0) {
            D_bd364 = 0;
            D_bd368 = 0;
            D_bd2dc = 0;
        }
        if (D_64d44 && !D_bd2dc)
            printf("T%3d P%3d S%2d : ", D_bd364, D_bd0bc[D_bd364], D_bd368);
        for (i = 0; i < D_67bb0; i++) {
            v = &D_b46e4[i];
            note = ((int *)D_bcebc[D_bd0bc[D_bd364]])[D_bd368 * D_67bb0 + i];
            sample = (note & 0xf0) + (note >> 20 & 15);
            period = (note >> 8 & 255) + ((note & 15) << 8);
            effect = (note >> 24 & 255) + ((note >> 16 & 15) << 8);
            if (sample > 31)
                sample = 0;
            if (D_64d44 && !D_bd2dc) {
                noteName(s, period);
                printf("%s %2d %3x   ", s, sample, effect);
            }
            command = effect >> 8 & 255;
            if (command == 3 || command == 5) {
                if (period && command == 3) {
                    v->unknown20[TARGET] = sub_201c0(period, D_bc9e4[v->instrument - 1].finetune);
                    period = 0;
                }
                if (effect & 255 && command == 3)
                    v->unknown20[SLIDE] = effect & 255;
                if (v->unknown20[SLIDE]) {
                    if (v->rate < v->unknown20[TARGET]) {
                        v->rate += v->unknown20[SLIDE];
                        if (v->rate > v->unknown20[TARGET]) {
                            v->unknown20[SLIDE] = 0;
                            v->rate = v->unknown20[TARGET];
                        }
                    }
                    if (v->rate > v->unknown20[TARGET]) {
                        v->rate -= v->unknown20[SLIDE];
                        if (v->rate < v->unknown20[TARGET]) {
                            v->unknown20[SLIDE] = 0;
                            v->rate = v->unknown20[TARGET];
                        }
                    }
                }
            }
            if (!period && sample && command != 3 && command != 5)
                period = v->rate;
            if (!sample && period && command != 3 && command != 5)
                sample = v->instrument;
            if (sample)
                v->instrument = sample;
            if (sample && period && !D_bd2dc) {
                v->used = D_bd2e0[sample - 1];
                v->volume = fixMul(musicVolume, D_bc9e4[sample - 1].volume);
                v->at = 0;
                v->rate = sub_201c0(period, D_bc9e4[sample - 1].finetune);
                v->size = D_bc9e4[sample - 1].length;
                v->unknown20[LOOP_LENGTH] = D_bc9e4[sample - 1].loopLength;
                v->loop = D_bc9e4[sample - 1].loop;
                v->unknown20[SLIDE] = 0;
                v->instrument = sample;
            }
            switch (effect >> 8 & 15) {
            case 1:
                v->rate -= effect & 255;
                break;
            case 2:
                v->rate += effect & 255;
                break;
            case 5:
                v->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 9:
                if (!D_bd2dc)
                    v->at = (effect & 255) << 16;
                break;
            case 10:
                v->volume += (effect >> 4 & 15) - (effect & 15);
                break;
            case 11:
                if (D_bd2dc >= D_67bac - 1) {
                    D_bd364 = (effect & 255) - 1;
                    D_bd368 = 63;
                    D_bd2dc = D_67bac;
                }
                break;
            case 12:
                v->volume = fixMul(musicVolume, effect & 255);
                break;
            case 13:
                D_bd368 = 63;
                break;
            case 15:
                n = effect & 255;
                if (n == 0)
                    n = 1;
                if (n < 32 && n > 0) {
                    D_67ba4 = 3000 / n;
                    D_67bac = n;
                } else {
                    D_67ba4 = n * 24 / 6;
                    D_67bac = 6;
                }
                break;
            }
            switch (effect >> 4 & 255) {
            case 0xe1:
                if (!D_bd2dc)
                    v->rate -= effect & 15;
                break;
            case 0xe2:
                if (!D_bd2dc)
                    v->rate += effect & 15;
                break;
            case 0xe5:
                v->rate = sub_201c0(v->rate, effect & 15);
                break;
            case 0xea:
                if (!D_bd2dc)
                    v->volume += effect & 15;
                break;
            case 0xeb:
                if (!D_bd2dc)
                    v->volume -= effect & 15;
                break;
            }
            if (v->rate > 856)
                v->rate = 856;
            if (v->rate < 113)
                v->rate = 113;
            if (v->volume < 0)
                v->volume = 0;
            if (v->volume > 63)
                v->volume = fixMul(musicVolume, 63);
        }
        D_bd2dc++;
        if (D_bd2dc >= D_67bac) {
            D_bd2dc = 0;
            D_bd368++;
            if (D_bd368 > 63) {
                D_bd368 = 0;
                D_bd364++;
                if (D_bd364 >= D_bd2d0)
                    D_bd364 = 0;
            }
        }
        if (D_64d44 && !D_bd2dc)
            printf("\n");
    }
    return 1;
}

/* How far each voice goes for a byte of the output: the song's by their period, the game's by their rate */
#define SET_STEPS \
    for (i = 0; i < D_67bb0; i++) { \
        if (D_b46e4[i].rate) \
            D_b46e4[i].step = 3536900 * 256 / D_b46e4[i].rate / mixSpeed; \
        else \
            D_b46e4[i].step = 0; \
        D_b46e4[i].unknown20[END] = D_b46e4[i].size << 8; \
    } \
    for (i = 8; i < 12; i++) { \
        D_b46e4[i].step = (D_b46e4[i].rate << 8) / mixSpeed; \
        D_b46e4[i].unknown20[END] = D_b46e4[i].size << 8; \
    }
#define NOW(v) ((unsigned char *)D_b46e4[v].used)[D_b46e4[v].at >> 8]
/* Adds a voice of the song */
#define MUSIC(to, v) \
    if (D_b46e4[v].used) { \
        to += D_b49e4[D_b46e4[v].volume][NOW(v)]; \
        D_b46e4[v].at += D_b46e4[v].step; \
        if (D_b46e4[v].at >= D_b46e4[v].unknown20[END]) \
            D_b46e4[v].used = 0; \
    }
/* and goes on with one of the game's */
#define NEXT(v) \
    D_b46e4[v].at += D_b46e4[v].step; \
    if (D_b46e4[v].at >= D_b46e4[v].unknown20[END]) { \
        if (D_b46e4[v].loop) \
            D_b46e4[v].at -= D_b46e4[v].unknown20[END]; \
        else \
            D_b46e4[v].used = 0; \
    }
#define LIMIT(n) \
    if (n > 8191) \
        n = 8191; \
    if (n < -8191) \
        n = -8191;

/* The sound until the next tick, for one loudspeaker */
int sub_20770(unsigned char *to)
{
    int count, n;
    unsigned c;
    int i;

    count = mixSpeed * 60 / D_67ba4 / D_67bac;
    SET_STEPS
    for (i = 0; i < count; i++) {
        n = 0;
        if (musicFlag) {
            MUSIC(n, 0)
            MUSIC(n, 1)
            MUSIC(n, 2)
            MUSIC(n, 3)
            MUSIC(n, 4)
            MUSIC(n, 5)
        }
#define SOUND(v) \
        if (D_b46e4[v].used) { \
            c = NOW(v) + 128 & 255; \
            n += D_b49e4[D_b46e4[v].volume][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        LIMIT(n)
        to[i] = (n >> 6) + 128;
    }
    return count;
}

/* The same for two */
int sub_20c80(unsigned char *to)
{
    int count;
    unsigned c;
    int i, left, right, a, b;

    count = mixSpeed * 60 / D_67ba4 / D_67bac;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        if (musicFlag) {
            a = 0;
            b = 0;
            MUSIC(a, 0)
            MUSIC(b, 1)
            MUSIC(a, 2)
            MUSIC(b, 3)
            MUSIC(a, 4)
            MUSIC(b, 5)
            left += b / 2 + a;
            right += a / 2 + b;
        }
#define SOUND(v) \
        if (D_b46e4[v].used) { \
            c = NOW(v) + 128 & 255; \
            left += D_b49e4[D_b46e4[v].volumes[0]][c]; \
            right += D_b49e4[D_b46e4[v].volumes[1]][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    return count * 2;
}

/* The same with surround: what comes from behind is added on the left and taken away on the right */
int sub_21240(unsigned char *to)
{
    int count, i, left, right, behind, a, b;
    unsigned c;

    count = mixSpeed * 60 / D_67ba4 / D_67bac;
    SET_STEPS
    for (i = 0; i < count; i++) {
        left = 0;
        right = 0;
        behind = 0;
        if (musicFlag) {
            a = 0;
            b = 0;
            MUSIC(a, 0)
            MUSIC(b, 1)
            MUSIC(a, 2)
            MUSIC(b, 3)
            MUSIC(a, 4)
            MUSIC(b, 5)
            left += b / 2 + a;
            right += a / 2 + b;
        }
#define SOUND(v) \
        if (D_b46e4[v].used) { \
            c = NOW(v) + 128 & 255; \
            left += D_b49e4[D_b46e4[v].volumes[0]][c]; \
            right += D_b49e4[D_b46e4[v].volumes[1]][c]; \
            behind += D_b49e4[D_b46e4[v].volumes[3]][c]; \
            NEXT(v) \
        }
        if (soundFlag) {
            SOUND(8)
            SOUND(9)
            SOUND(10)
            SOUND(11)
        }
#undef SOUND
        left += behind;
        right -= behind;
        LIMIT(left)
        LIMIT(right)
        left = (left >> 6) + 128;
        right = (right >> 6) + 128;
        to[i * 2] = left;
        to[i * 2 + 1] = right;
    }
    return count * 2;
}

void sub_21870(unsigned char *to)
{
    if (stereoFlag == 1)
        sub_20c80(to);
    if (stereoFlag == 2)
        sub_21240(to);
    if (stereoFlag == 0)
        sub_20770(to);
}

void sub_218b0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        D_b46e4[i].used = 0;
}
