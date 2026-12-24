#include "game.h"

/* declared by address */
extern int D_64cd0, D_64cd4, D_64ce8, D_64cfc, D_64d00, D_64d04, D_64d30, D_64d34, D_64db8, D_67770, D_682c4, D_682c8,
    D_682d0, D_682f0, D_682f4, D_68a80, D_7ced4, D_7cf64, D_7cf84, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfd0,
    D_dddec, D_dddf0, D_dddf8, D_dde00, D_dde04, D_dde08;
int drawText();
int loadLevel();
int selectSaveSlot();
int showOrderInfo();
int sub_13cb0();
int sub_13d00();
int sub_14c90();
int sub_153f0();
int sub_155d0();
int sub_15650();
int sub_20100();
int sub_22790();
int sub_2e870();
int sub_2ed50();
int sub_2f450();
int sub_2f700();
int sub_2f9d0();
int sub_4c820();
int textWidth();
int waitKey();
unsigned char * sub_2db10();

extern char D_dc3e4[];
extern char D_dde10[30];
extern int D_682e4[];
extern char D_dc3bc[], D_dc394[], D_6925c[];
extern unsigned char D_95d24[256];
extern FILE *D_dde0c;

/* What a saved game starts with */
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, unknown68[2]; } SAVE;
extern SAVE D_dc54c;
typedef struct { char name[20], call[20]; int score, unknown2c, unknown30, unknown34; } SCORE;
extern SCORE D_dc434[5];
extern int D_dc5bc[], D_ddbe4[];
extern char D_69234[40], D_dc7bc[][40];
void *sub_2db10(void);
unsigned char sub_137ab(void);
#pragma aux sub_137ab parm caller [] value [al] modify [eax ebx ecx edx];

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

/* A message on the screen, big if there is room */
void sub_2cc50(char *s)
{
    int x, y, left, right, top;

    y = D_7cf9c + D_7cf84 / 4;
    x = (D_64da0 - sub_13d00(s)) / 2;
    if (x < D_7cfac || D_68a80 > 1) {
        y = D_7cf98;
        x = (D_64da0 - textWidth(s)) / 2;
        left = x - 3;
        right = x + textWidth(s) + 1;
        top = y - 26;
        y -= 24;
        sub_2f9d0(left, top, right, y + 9, 8, 16);
        sub_14c90(s, x, y);
    } else
        sub_13cb0(s, x, y, 3);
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

/* Reads the list of the levels; a mission without any is one of the full game */
void loadMission(char *name)
{
    int i;
    void *p;
    FILE *f = fopen(name, "rt");

    if (!f)
        fatalError("Unable to open mission");
    else {
        fscanf(f, "%d\n", &D_dde04);
        fgets(D_69234, 40, f);
        for (i = 0; i < D_dde04; i++)
            fscanf(f, "%d,%d,%s\n", &D_dc5bc[i], &D_ddbe4[i], D_dc7bc[i]);
        fclose(f);
    }
    if (D_dde04 == 0) {
        p = sub_2db10();
        if (p)
            memcpy(D_7cfd0, p, 64000);
        else
            clearFrame();
        if (p)
            free(p);
        waitKey();
        drawText("This level is not included in the shareware", 32, 56);
        drawText("version.  Press any key for information on", 32, 64);
        drawText("how to order the rest of the game.", 32, 72);
        flipFrame();
        sub_137ab();
        showOrderInfo();
    }
}

/* The picture behind the menus */
unsigned char *sub_2db10(void)
{
    unsigned char *p = malloc(64000);
    int i;
    unsigned c;
    FILE *f;

    if (p) {
        f = openFile("art", "savesc.raw", "rb");
        if (!f)
            fatalError("Missing savesc");
        fread(p, 320, 200, f);
        fclose(f);
        if (!D_67770) {
            for (i = 0; i < 64000; i++) {
                c = p[i];
                c = D_95d24[c];
                p[i] = D_93574[c];
            }
        } else {
            for (i = 0; i < 64000; i++) {
                c = p[i];
                p[i] = D_93574[c];
            }
        }
    }
    return p;
}

void sub_2e740(char *name)
{
    struct { char player[20], name[40], mission[40]; int level, unknown[2]; } head;
    FILE *f = fopen(name, "rb");

    if (f) {
        fread(&head, 1, sizeof head, f);
        strcpy(D_6925c, head.mission);
        D_dde00 = head.level;
        strcpy(D_dc3bc, head.player);
        strcpy(D_dc394, head.name);
        D_dde0c = f;
        sub_2ed50();
    }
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

/* Lets the player type a line no wider than width, with prefix before it */
void editSaveName(char *s, int width, int x, int y, char *prefix)
{
    char t[256];
    int n, c, w, most;

    n = strlen(s);
    waitKey();
    most = width - 8;
    for (;;) {
        sprintf(t, "%s%s_   ", prefix, s);
        drawText(t, x, y);
        flipFrame();
        c = sub_137ab();
        if (c == 13)
            break;
        if (c == 27) {
            *s = 0;
            break;
        }
        if ((c == 8) & (n > 0)) {
            n--;
            s[n] = 0;
        }
        w = textWidth(s);
        if ((c > 31) & (c < 128) & (w < most)) {
            n++;
            s[n - 1] = c;
            s[n] = 0;
        }
    }
    flipFrame();
    waitKey();
}

/* Saves the game, in the same place as before without a question if quick is 1 */
void saveGame(int quick)
{
    char name[80];
    SAVE s;
    int slot;
    FILE *f;

    sub_22790();
    sub_15650();
    if (quick == 1 && D_682c4 != -1)
        slot = D_682c4;
    else {
        quick = 0;
        slot = selectSaveSlot("SAVE GAME", 1, D_682c4);
    }
    if (slot != -1) {
        sprintf(name, "save%d.dat", slot);
        f = fopen(name, "rb");
        if (!f)
            s.text[0] = 0;
        else {
            fread(&s, 1, sizeof s, f);
            fclose(f);
        }
        if (!quick) {
            drawText("                                     ", D_dddec, D_dddf0 + slot * 8);
            editSaveName(s.text, textWidth("- No description -"), D_dddec, D_dddf0 + slot * 8, "");
        } else
            s = D_dc54c;
        sub_2e870(name, s);
        D_682c4 = slot;
        D_dc54c = s;
    }
    sub_155d0();
    sub_20100();
}

void restoreGame(int quick)
{
    char name[80];
    SAVE s;
    int slot;
    FILE *f;

    sub_22790();
    sub_15650();
    if (quick == 1 && D_682c4 != -1)
        slot = D_682c4;
    else
        slot = selectSaveSlot("RESTORE GAME", 0, D_682c4);
    if (slot != -1) {
        sprintf(name, "save%d.dat", slot);
        f = fopen(name, "rb");
        if (f) {
            fread(&s, 1, sizeof s, f);
            strcpy(D_6925c, s.mission);
            D_dde00 = s.level;
            strcpy(D_dc3bc, s.pilot);
            strcpy(D_dc394, s.name);
            loadMission(D_6925c);
            loadLevel(D_dc7bc[D_dde00]);
            sub_4c820(f);
            fclose(f);
            D_682c4 = slot;
            D_dc54c = s;
        }
    }
    sub_155d0();
    sub_20100();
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

void loadScores(void)
{
    int i;
    FILE *f = fopen("score.dat", "rb");

    if (!f) {
        for (i = 0; i < 5; i++) {
            D_dc434[i].score = 5 - i;
            D_dc434[i].unknown2c = 5 - i;
            D_dc434[i].unknown30 = 5 - i;
            D_dc434[i].unknown34 = 5 - i;
        }
        sprintf(D_dc434[0].name, "Mark");
        sprintf(D_dc434[1].name, "Brett");
        sprintf(D_dc434[2].name, "Karl");
        sprintf(D_dc434[3].name, "Drew");
        sprintf(D_dc434[4].name, "Joe");
        sprintf(D_dc434[0].call, "Ice Man");
        sprintf(D_dc434[1].call, "Bandit");
        sprintf(D_dc434[2].call, "Maniac");
        sprintf(D_dc434[3].call, "Drewbie");
        sprintf(D_dc434[4].call, "Wolverine");
        sprintf(D_dde10, "Order your copy today!");
        return;
    }
    fread(D_dde10, 1, 30, f);
    fread(D_dc434, 1, 280, f);
    fclose(f);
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

/* The best player leaves a message */
void enterHighScore(void)
{
    char s[80];
    void *p;
    int x;

    if (D_dddf8) {
        D_dddf8 = 0;
        p = sub_2db10();
        if (!p)
            clearFrame();
        else
            memcpy(D_7cfd0, p, 64000);
        sprintf(s, "You have the high score.");
        x = (320 - textWidth(s)) / 2;
        drawText(s, x, 48);
        sprintf(s, "Please type some words of wisdom");
        x = (320 - textWidth(s)) / 2;
        drawText(s, x, 64);
        sub_2f450(D_dde10, 29, 64, 80, "");
        if (strlen(D_dde10) == 0)
            sprintf(D_dde10, "Order the game today!");
        saveScores();
        if (p)
            free(p);
    }
}

void sub_2f6f0(void)
{
    D_682c8 = 1;
}
