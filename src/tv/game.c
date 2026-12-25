/* wcc386 /4s /oatx /oe=20 /fpi87 /fp3 /zq */
#include "game.h"

/* declared by address */
extern int D_1065f8, D_64cd0, D_64cd4, D_64ce8, D_64cf0, D_64cfc, D_64d00, D_64d04, D_64d30, D_64d34, D_64db8,
    D_64e10, D_67770, D_680c4, D_682c4, D_682c8, D_682d0, D_682f0, D_682f4, D_68a80, D_7ced4, D_7cedc, D_7cee0,
    D_7cee4, D_7cef0, D_7cef4, D_7cef8, D_7cf64, D_7cf84, D_7cf88, D_7cf98, D_7cf9c, D_7cfa8, D_7cfac, D_7cfb8,
    D_7cfd0, D_bd364, D_bd368, D_bd39c, D_bd3b0, D_ddde4, D_ddde8, D_dddec, D_dddf0, D_dddf8, D_dddfc, D_dde00,
    D_dde04, D_dde08;
void drawText();
void loadLevel();
void loadMod();
void showOrderInfo();
int gameKeys();
int sub_1371a();
void sub_13cb0();
int sub_13d00();
void sub_13d40();
void sub_14c90();
void sub_153f0();
void sub_155d0();
void sub_15650();
void sub_20100();
void sub_22790();
void sub_2b9c0();
void sub_2e870();
void sub_2f9d0();
void sub_401a0();
int sub_4b750();
void sub_4c820();
int sub_51ee4();
int textWidth();
void waitKey();
void sub_2ed50();
void sub_2f700();

extern char D_dc3e4[];
extern int D_64cd8, D_64cdc, D_64ce0, D_64ce4, D_64d48, D_64d7c, D_64d8c, D_64d90, D_64d94, D_64e08, D_64e14,
    D_64e2c, D_64e30, D_64e38, D_67888, D_682c0, D_68578, D_68a7c, D_7ced8, D_7cf30;
extern char D_e3548[], **D_68cd0;
void sub_2f6f0(void);
int gameKeys(char *name);
int askRetryMission();
void restoreGame(int quick), saveGame(int quick);
void clearObjects(), drawTargetView(), loadExplosionTextures(), pickPlace(), processPowerup(), readCheatKeys();
void screenShot(), showGameOver(), showInstructions(), showLoadingLevel(), showObjectiveMessage(), showStatus();
void sub_110e0(), sub_11890(), sub_12fe0(), sub_13500(), sub_18a90(), sub_18d30(), sub_1bab0(), sub_1c020();
void sub_1cbc0(), sub_1f23e(), sub_241c0(), sub_2a040(), sub_2aae0(), sub_2ab80(), sub_339a0(), sub_38600();
void sub_3c5b0(), sub_3fa50(), sub_3fad0(), sub_41820(), sub_41be0(), sub_41c20(), sub_42130(), sub_42bf0();
void sub_4a130(), sub_4a1f0(), sub_4a690(), sub_4a8f0(), sub_4bb20(), sub_4bbb0(), sub_4bbf0(), sub_4bc30();
void sub_4e0c0(), sub_4e9e0(), sub_4edb0();
extern char D_dde10[30];
extern int D_682e4[];
extern char D_dc3bc[], D_dc394[], D_6925c[];
extern unsigned char D_95d24[256];
extern FILE *D_dde0c;

/* What a saved game starts with */
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
extern SAVE D_dc54c;
typedef struct { char name[20], call[20]; int air, ground, green, score; } SCORE;
extern SCORE D_dc434[5];
extern int D_dc5bc[], D_ddbe4[];
extern char D_69234[40], D_dc7bc[][40];
unsigned char *sub_2db10(void);

extern unsigned char D_7cb44[256][3], D_95e24[];
extern char D_dc7bc[][40], D_81ccc[];

extern char D_e36b0[], D_ddbbc[];

extern char *D_682d4[4];
extern char D_7ce44[128];

extern char D_dc294[16][16], D_dbd94[16][80];

extern char D_dc448[], D_dde10[];

/* Draws the sound that is playing, between three lines */
void sub_2c860(void)
{
    int i, y, last, step, at;
    unsigned char *p;

    if (D_680c4 == 2)
        at = D_bd39c;
    else
        at = 0;
    step = (D_bd39c << 8) / D_7cf88;
    D_7cfb8 = 56;
    sub_13d40(0, D_64da4 / 2 - 64, D_64da0 - 1, D_64da4 / 2 - 64);
    sub_13d40(0, D_64da4 / 2, D_64da0 - 1, D_64da4 / 2);
    sub_13d40(0, D_64da4 / 2 + 64, D_64da0 - 1, D_64da4 / 2 + 64);
    at <<= 8;
    D_7cfb8 = 63;
    for (i = 0; i < D_7cf88; i++) {
        p = D_bd3b0 + (at / 256 & 0xfffe);
        y = ((p[0] - 128) + (p[1] - 128)) / 4 + D_64da4 / 2;
        if (i)
            sub_13d40(D_7cfac + i - 1, last, D_7cfac + i, y);
        last = y;
        at += step;
    }
}

void showFloat(int n)
{
    char s[80];

    sprintf(s, " %f", 65536. / n);
    drawText(s, D_7cfa8 - 80, D_7cf98 - 16);
}

/* What the map shows for the makers of the game */
void drawLongRangeRadar(int n)
{
    char s[80];

    if (D_64cf0) {
        showFloat(n);
        sprintf(s, "Zoom : %f", 65536.0 / D_64cd0);
        drawText(s, D_7cfa8 - 120, D_7cf9c);
        sprintf(s, "Sector : %d,%d", D_7cb04.x / 0x100000, D_7cb04.z / 0x100000);
        drawText(s, D_7cfac, D_7cf9c + 8);
        sprintf(s, "Level : %s", D_dc7bc[D_dde00]);
        drawText(s, D_7cfac, D_7cf9c);
        sprintf(s, "Stage %d-%d", D_dde00 + 1, D_1065f8 + 1);
        drawText(s, D_7cfac, D_7cf98 - 16);
        sprintf(s, "Music: %d %d", D_bd364, D_bd368);
        drawText(s, D_7cfac, D_7cf98 - 24);
        drawText(D_81ccc, D_7cfac, D_7cf9c + 16);
    }
}

void sub_2cbe0(char *s, int time)
{
    if (strlen(s) != strlen(D_dc3e4) && D_682d0)
        sub_2f6f0();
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
            sub_2f6f0();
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

/* Plays a level; 1 if the next is to follow */
int gameKeys(char *name)
{
    int now, last;
    char s[80], t[80];
    int paused = 0, ended, frame = 0;

    if (D_64e10)
        sub_155d0();
    else {
        D_1065f8 = 0;
        showLoadingLevel();
        sub_2cd70();
        sub_22790();
        D_682d0 = 0;
        sub_401a0(0);
        D_1065f8 = 0;
        loadLevel(name);
        D_7cef8 = 0;
        D_7cedc = 0;
        D_7cef4 = 0;
        D_7ced8 = 0;
        if (D_dde0c) {
            sub_4c820(D_dde0c);
            fclose(D_dde0c);
            D_dde0c = 0;
            sub_155d0();
            sub_20100();
        } else {
            sub_20100();
            if (!D_7ced4 && !D_64d90 && strcmp(D_ddbbc, D_e3548)) {
                sub_4bbf0();
                sub_4a130();
                sub_4bb20();
            }
            sub_155d0();
            sub_41be0();
            loadExplosionTextures();
            if (!D_7ced4)
                sub_4a690();
            clearFrame();
        }
    }
    if (D_7ced4) {
        sub_4edb0();
        sub_2cd70();
        if (D_64e10) {
            sub_20100();
            sub_11890();
        }
    }
    D_64e10 = 0;
    D_64e14 = 0;
    last = sub_1371a();
    D_64cd8 = 0x20000;
    D_64cdc = 0;
    D_64ce0 = 0;
    D_64ce4 = 0;
    strcpy(D_ddbbc, D_e3548);
    if (!strcmp(D_68cd0[1], "-hyper"))
        D_682c0 = 0x20000;
    if (!strcmp(D_68cd0[1], "-turbo"))
        D_682c0 = 0x18000;
    D_682f0 = -1;
    D_682f4 = 0x2000;
    for (;;) {
        D_64e2c = 1;
        if (D_682c8) {
            D_682c8 = 0;
            clearFrame();
        }
        clearObjects();
        sub_42130();
        if (D_64d90 && !D_68578)
            break;
        if (D_64d90 && D_68578 && sub_137c1()) {
            D_7ce44[1] = 1;
            break;
        }
        readCheatKeys();
        sub_339a0();
        drawTargetView();
        sub_1bab0();
        sub_1c020();
        sub_241c0();
        sub_3fad0();
        processPowerup();
        if (D_7ced4)
            sub_4e9e0();
        sub_41820();
        if (!D_7ced4)
            sub_3fa50();
        sub_18a90();
        if (!D_7ced4)
            sub_13500();
        if (D_64d48 != 1) {
            if (D_64d8c || !D_7cf30 || D_7cfe8 < D_67888)
                sub_3c5b0();
        } else
            sub_38600();
        if (D_682f0 != -1) {
            sub_2f700(D_7cfd0, D_682e4[D_682f0]);
            D_682f4 -= frameTime;
            if (D_682f4 < 0) {
                D_682f4 = 0;
                D_682f0 = -1;
            }
        }
        sub_12fe0();
        sub_18d30();
        if (D_7ced4)
            sub_4e0c0();
        if (!D_7ced4)
            showObjectiveMessage();
        sub_2a040();
        pickPlace();
        showStatus();
        if (D_7ce44[1]) {
            if (D_64d90 || !D_7cf64)
                break;
            if (D_68a80 > 1 && !D_68a7c)
                sprintf(s, "End the network game? (Y/N)");
            else
                sprintf(s, "Return to Menu (Y/N)");
            sub_2cc50(s);
            flipFrame();
            waitKey();
            if (toupper(sub_137ab() & 255) == 'Y') {
                D_7ce44[1] = 1;
                if (D_7cf64 > 0)
                    D_64e14 = 1;
                break;
            }
            waitKey();
        }
        if (D_68a80 == 1) {
            if (D_7ce44[0x44]) {
                if (D_64d90)
                    break;
                D_7ce44[0x44] = 0;
                sprintf(s, "Quit Game (Y/N)");
                sub_2cc50(s);
                flipFrame();
                waitKey();
                if (toupper(sub_137ab() & 255) == 'Y') {
                    D_64d94 = 1;
                    D_7ce44[1] = 1;
                    sub_22790();
                    break;
                }
                waitKey();
            }
            if (D_7ce44[0x42] && !D_64cf0) {
                if (D_64d90)
                    break;
                D_7ce44[0x42] = 0;
                sprintf(s, "End Game (Y/N)");
                sub_2cc50(s);
                flipFrame();
                waitKey();
                if (toupper(sub_137ab() & 255) == 'Y') {
                    D_7ce44[1] = 1;
                    break;
                }
                waitKey();
            }
            if (D_7ce44[0x43]) {
                D_7ce44[0x43] = 0;
                sprintf(s, "Quick Restore (Y/N)");
                sub_2cc50(s);
                flipFrame();
                waitKey();
                if (toupper(sub_137ab() & 255) == 'Y')
                    restoreGame(1);
                waitKey();
            }
            if (D_7ce44[0x3f] && !D_64cf0) {
                D_7ce44[0x3f] = 0;
                musicFlag = 1 - musicFlag;
                soundFlag = musicFlag;
                if (musicFlag)
                    sub_20100();
                else {
                    sub_2cbe0("Sound Muted", 65536);
                    sub_22790();
                }
            }
            if (D_7ce44[0x40]) {
                D_7ce44[0x40] = 0;
                if (D_64d48 == 1)
                    sub_2cbe0("Cannot save in tunnel!", 0x20000);
                else {
                    sprintf(s, "Quick Save (Y/N)");
                    sub_2cc50(s);
                    flipFrame();
                    waitKey();
                    if (toupper(sub_137ab() & 255) == 'Y')
                        saveGame(1);
                    waitKey();
                }
            }
            if (D_7ce44[0x3e]) {
                D_7ce44[0x3e] = 0;
                screenShot();
                sub_2cbe0("Screen Shot", 65536);
            }
            if (D_7ce44[0x3b] && !D_64cf0) {
                D_7ce44[0x3b] = 0;
                sub_15650();
                showInstructions();
                sub_155d0();
            }
            if (D_7ce44[0x3c]) {
                D_7ce44[0x3c] = 0;
                if (D_64d48 != 1)
                    saveGame(0);
                else
                    sub_2cbe0("Cannot save in tunnel!", 0x20000);
            }
            if (D_7ce44[0x3d]) {
                D_7ce44[0x3d] = 0;
                restoreGame(0);
            }
        }
        sub_2cd20();
        drawLongRangeRadar(frame);
        if (D_64e30)
            sub_2c860();
        if (D_64e38)
            showFloat(frame);
        if (mouseControl) {
            sub_2aae0();
            if (!mouseMotion)
                sub_2ab80();
        }
        sub_1f23e();
        now = sub_1371a();
        frameTime = (now - last) / 18;
        frame = frameTime;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        if (D_682c0 != 65536)
            frameTime = fixMul(frameTime, D_682c0);
        D_64e08 += frameTime;
        if (paused) {
            frameTime = 0;
            sub_22790();
        }
        sub_110e0();
        sub_42bf0();
        if (D_7ce44[0x3b] && D_64cf0)
            D_64d34 = 1;
        if (D_7ce44[0x19] && !D_7ced4) {
            D_7ce44[0x19] = 0;
            paused = 1 - paused;
            if (!paused)
                sub_20100();
            if (paused && !D_7ce44[0x1d]) {
                sprintf(t, "Paused %d-%d", D_dc5bc[D_dde00], D_ddbe4[D_dde00]);
                sub_2cbe0(t, 65536);
            } else
                D_682d0 = 0;
        }
        if (D_64d34) {
            sub_1cbc0();
            if (!D_64d90) {
                sub_4a1f0();
                sub_4a8f0();
                sub_4bbb0();
                sub_4bc30();
            }
            break;
        }
        if (D_7cf64 <= 0 && D_64d7c > 0x50000 && !D_64cf0)
            break;
        if (D_64d94)
            return 0;
    }
    sub_1cbc0();
    D_64e2c = 0;
    ended = D_7ce44[1];
    sub_15650();
    if (D_7ce44[0x3b]) {
        D_7ce44[0x3b] = 0;
        sub_22790();
        return 1;
    }
    if (D_64d90) {
        sub_22790();
        sub_41c20();
        return 0;
    }
    sub_22790();
    sub_41c20();
    if (!ended && !D_7ced4) {
        if (D_7cf64 > 0)
            return 1;
        loadMod("sex.mod");
        sub_20100();
        showGameOver();
        if (askRetryMission()) {
            D_dde00--;
            sub_22790();
            return 1;
        }
        sub_22790();
    }
    return 0;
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

/* Lets the player choose one of eight saved games: -1 if none */
int selectSaveSlot(char *title, int canDelete, int first)
{
    SAVE slot;
    char s[80];
    void *picture;
    int hint, chosen, i, n, x, y, row, key;
    FILE *f;

    chosen = 0;
    picture = sub_2db10();
    waitKey();
    if (first != -1)
        chosen = first;
    do {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        x = (D_64da0 - D_64da0 / 2) / 2;
        x += D_64da0 / 8;
        y = (D_64da4 - 64) / 2;
        row = y - 8;
        n = textWidth(title);
        drawText(title, (D_64da0 - n) / 2, y - 40);
        y -= 24;
        drawText("Name", x - D_64da0 / 4, y);
        drawText("Description", x, y);
        drawText("Stage", D_64da0 - D_64da0 / 4, y);
        if (canDelete) {
            n = textWidth("Press DEL to erase");
            hint = row + 72;
            drawText("Press DEL to erase", (D_64da0 - n) / 2, hint);
        }
        D_dddec = x;
        D_dddf0 = row;
        for (i = 0; i < 8; i++) {
            sprintf(s, "save%d.dat", i);
            f = fopen(s, "rb");
            if (!f) {
                sprintf(slot.pilot, "- Empty -");
                slot.name[0] = 0;
                sprintf(slot.mission, "- No mission -");
                sprintf(slot.text, "- No description -");
                slot.next = 0;
                slot.kind = 0;
                slot.level = 0;
            } else {
                fread(&slot, 1, 112, f);
                fclose(f);
            }
            sprintf(s, "(%d-%d)", slot.kind, slot.next);
            if (i == chosen) {
                sub_14c90(slot.pilot, x - D_64da0 / 4, row);
                sub_14c90(slot.text, x, row);
                sub_14c90(s, D_64da0 - D_64da0 / 4, row);
            } else {
                drawText(slot.pilot, x - D_64da0 / 4, row);
                drawText(slot.text, x, row);
                drawText(s, D_64da0 - D_64da0 / 4, row);
            }
            row += 8;
        }
        flipFrame();
        key = toupper(sub_137ab() & 255);
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= 8)
                chosen = 0;
        }
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = 7;
        }
        if (D_7ce44[83] && canDelete) {
            D_7ce44[83] = 0;
            sprintf(s, "Delete this slot (Y/N) ?");
            n = textWidth(s);
            drawText(s, (D_64da0 - n) / 2, hint);
            flipFrame();
            waitKey();
            key = toupper(sub_137ab() & 255);
            if (key == 'Y') {
                sprintf(s, "save%d.dat", chosen);
                sub_51ee4(s);
            }
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
    } while (key != 13);
    waitKey();
    if (picture)
        free(picture);
    return chosen;
}

/* Lets the player choose an episode: 0 if none */
int loadMissionList(void)
{
    char s[40];
    int dummy, count, i, j, x, y, key, chosen;
    char *picture;
    FILE *f, *g;

    picture = sub_2db10();
    waitKey();
    chosen = 0;
    f = fopen("mission.ini", "rt");
    if (!f) {
        count = 3;
        D_ddde4 = 3;
        sprintf(D_dc294[0], "share.vox");
        sprintf(D_dc294[1], "retail1.vox");
        sprintf(D_dc294[2], "retail2.vox");
        sprintf(D_dbd94[0], "Episode One: Tactical Strike");
        sprintf(D_dbd94[1], "Episode Two: Heavy Fire");
        sprintf(D_dbd94[2], "Episode Three: The Mad God");
    }
    if (f) {
        dummy = 0;
        fscanf(f, "%d\n", &count);
        D_ddde8 = 0;
        D_ddde4 = count;
        if (count < 1)
            fatalError("Bad mission file");
        if (count > 16)
            fatalError("Too many missions!");
        for (j = 0; j < count; j++)
            fscanf(f, "%s\n", D_dc294[j]);
        fclose(f);
        for (i = 0; i < count; i++) {
            g = fopen(D_dc294[i], "rt");
            if (!g)
                fatalError("Unable to find mission");
            fscanf(g, "%d\n", &dummy);
            fgets(D_dbd94[i], 79, g);
            fclose(g);
        }
    }
    for (;;) {
        if (!picture)
            clearFrame();
        else
            memcpy(D_7cfd0, picture, 64000);
        y = (200 - (count * 8 + 16)) / 2;
        sprintf(s, "Select Mission");
        x = (320 - textWidth(s)) / 2;
        y -= 16;
        drawText(s, x, y);
        y += 16;
        for (j = 0; j < count; j++) {
            x = (320 - textWidth(D_dbd94[j])) / 2;
            if (j == chosen)
                sub_14c90(D_dbd94[j], x, y);
            else
                drawText(D_dbd94[j], x, y);
            y += 8;
        }
        flipFrame();
        if (sub_137c1())
            key = toupper(sub_137ab() & 255);
        else
            key = 0;
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = count - 1;
        }
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= count)
                chosen = 0;
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
        if (key == 13)
            break;
    }
    if (chosen == -1)
        D_6925c[0] = 0;
    else {
        strcpy(D_6925c, D_dc294[chosen]);
        D_ddde8 = chosen;
    }
    if (picture)
        free(picture);
    return key != 27;
}

int selectDifficulty(void)
{
    char s[40];
    int last, y, i, x, key, chosen;
    char *picture;

    picture = sub_2db10();
    chosen = 1;
    y = 76;
    waitKey();
    last = 3;
    for (;;) {
        if (picture)
            memcpy(D_7cfd0, picture, 64000);
        else
            clearFrame();
        sprintf(s, "Select Difficulty Level");
        x = (320 - textWidth(s)) / 2;
        y -= 16;
        drawText(s, x, y);
        y += 16;
        for (i = 0; i < 4; i++) {
            x = (320 - textWidth(D_682d4[i])) / 2;
            if (i == chosen)
                sub_14c90(D_682d4[i], x, y + i * 8);
            else
                drawText(D_682d4[i], x, y + i * 8);
        }
        flipFrame();
        key = sub_137c1();
        if (key)
            key = toupper(sub_137ab() & 255);
        if (D_7ce44[72]) {
            D_7ce44[72] = 0;
            chosen--;
            if (chosen < 0)
                chosen = last;
        }
        if (D_7ce44[80]) {
            D_7ce44[80] = 0;
            chosen++;
            if (chosen >= 4)
                chosen = 0;
        }
        if (key == 27) {
            chosen = -1;
            break;
        }
        if (key == 13)
            break;
    }
    if (chosen == -1)
        return 0;
    if (picture)
        free(picture);
    difficulty = chosen;
    return 1;
}

/* A new game. The pilot "Terminal", "Reality" gets the missions of geiger.vox */
void newLevel(void)
{
    FILE *f;

    D_7cee4 = 0;
    D_7cef0 = 0;
    D_7cee0 = 0;
    D_7ced4 = 0;
    if (!loadMissionList())
        return;
    loadMission(D_6925c);
    if (!D_dde04)
        return;
    if (!selectDifficulty())
        return;
    if (!sub_4b750())
        return;
    if (!strcmp(D_dc3bc, "Terminal") && !strcmp(D_dc394, "Reality")) {
        sprintf(D_6925c, "geiger.vox");
        D_ddde8 = D_ddde4;
        f = fopen("geiger.vox", "rb");
        if (!f)
            return;
        fclose(f);
    }
    sub_22790();
    D_dde00 = 0;
    D_dde0c = 0;
    if (D_6925c[0]) {
        sub_401a0(1);
        sub_2ed50();
    }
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
        c = (unsigned char)sub_137ab();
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

/* Plays the levels one after the other */
void sub_2ed30(void)
{
    D_64e10 = 1;
    loadMod(D_e36b0);
    sub_20100();
    sub_2ed50();
}

void sub_2ed50(void)
{
    int i;

    if (!D_64e10) {
        D_ddbbc[0] = 0;
        loadMission(D_6925c);
    }
    for (i = 0; D_dde00 < D_dde04; i++) {
        if (!gameKeys(D_dc7bc[D_dde00]))
            break;
        D_7cee4 += D_7cedc;
        D_7cef0 += D_7cef8;
        D_7cee0 += D_7cef4;
        D_dde00++;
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
        int p = D_682e4[D_682f0];

        sub_2f700(D_7cfd0, p);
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
            D_dc434[i].air = 5 - i;
            D_dc434[i].ground = 5 - i;
            D_dc434[i].green = 5 - i;
            D_dc434[i].score = 5 - i;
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

/* Is this one of the best five? */
void sub_2f010(void)
{
    int i, rank, score;

    loadScores();
    rank = -1;
    D_dddf8 = 0;
    score = D_7cee4 + D_7cef0 - D_7cee0;
    for (i = 0; i < 5; i++)
        if (score > D_dc434[i].score) {
            rank = i;
            break;
        }
    if (rank != -1) {
        if (rank == 0)
            D_dddf8 = 1;
        for (i = 4; i > rank; i--)
            D_dc434[i] = D_dc434[i - 1];
        strcpy(D_dc434[rank].name, D_dc3bc);
        strcpy(D_dc434[rank].call, D_dc394);
        D_dc434[rank].air = D_7cee4;
        D_dc434[rank].ground = D_7cef0;
        D_dc434[rank].green = D_7cee0;
        D_dc434[rank].score = score;
        saveScores();
    }
    D_dddfc = rank;
}

/* The five best pilots */
void showScores(void)
{
    char s[80];
    void *p;
    int i, x, y;

    p = sub_2db10();
    waitKey();
    loadScores();
    if (!p)
        clearFrame();
    else
        memcpy(D_7cfd0, p, 64000);
    sprintf(s, "Top Aces");
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 32);
    sprintf(s, "Words of Wisdom from %s", D_dc448);
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 48);
    sprintf(s, "\"%s\"", D_dde10);
    x = (320 - textWidth(s)) / 2;
    drawText(s, x, 64);
    drawText("Callsign", 32, 80);
    drawText("Air", 112, 80);
    drawText("Ground", 152, 80);
    sub_14c90("Green", 200, 80);
    drawText("Score", 248, 80);
    y = 96;
    for (i = 0; i < 5; i++) {
        sprintf(s, "%s", D_dc434[i].call);
        if (i == D_dddfc)
            sub_14c90(s, 32, y);
        else
            drawText(s, 32, y);
        sprintf(s, "%d", D_dc434[i].air);
        if (i == D_dddfc)
            sub_14c90(s, 120, y);
        else
            drawText(s, 120, y);
        sprintf(s, "%d", D_dc434[i].ground);
        if (i == D_dddfc)
            sub_14c90(s, 168, y);
        else
            drawText(s, 168, y);
        sprintf(s, "%d", D_dc434[i].green);
        if (i == D_dddfc)
            sub_14c90(s, 216, y);
        else
            drawText(s, 216, y);
        sprintf(s, "%d", D_dc434[i].score);
        if (i == D_dddfc)
            sub_14c90(s, 264, y);
        else
            drawText(s, 264, y);
        y += 8;
    }
    flipFrame();
    waitKey();
    sub_2b9c0(0x1e0000);
    if (p)
        free(p);
}

/* Lets the player type a line, for 30 seconds */
void sub_2f450(char *s, int max, int x, int y, char *question)
{
    char t[256];
    int n, c, last, now, time;

    *s = 0;
    waitKey();
    last = sub_1371a();
    time = 0;
    n = 0;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, x, y);
        flipFrame();
        now = sub_1371a();
        frameTime = (now - last) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        last = now;
        time += frameTime;
        if (time > 30 << 16) {
            *s = 0;
            break;
        }
        if (sub_137c1())
            c = sub_137ab() & 255;
        else
            c = 0;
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
        if ((c > 31) & (c < 128) & (n < max)) {
            n++;
            s[n - 1] = c;
            s[n] = 0;
        }
    }
    flipFrame();
    waitKey();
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

/* A picture in shades of one colour */
void sub_2f700(void *picture, int color)
{
    unsigned char *p = picture, t[256];
    int i, v, r, g, b;

    for (i = 0; i < 256; i++) {
        v = D_7cb44[i][0] * D_7cb44[i][0] + D_7cb44[i][1] * D_7cb44[i][1] + D_7cb44[i][2] * D_7cb44[i][2];
        if (v > 0) {
            v = fixSqrt(v);
            if (v > 255)
                v = 255;
        } else
            v = 0;
        r = D_7cb44[color][0] * v / 256;
        g = D_7cb44[color][1] * v / 256;
        b = D_7cb44[color][2] * v / 256;
        r /= 16;
        g /= 16;
        b /= 16;
        t[i] = D_93574[D_95e24[(r << 10) + (g << 5) + b]];
    }
    for (i = 0; i < D_64da0 * D_64da4; i++) {
        *p = t[*p];
        p++;
    }
}
