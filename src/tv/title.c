/* wcc386 /4s /oe=20 /onatx /fpi87 /fp3 */
#include "game.h"

/* declared by address */
extern int D_64d40, D_64d90, D_682bc, D_7ced4, D_dde00;
int drawText();
int loadPalette();
int showTitle();
int sub_1371a();
int sub_137d2();
int sub_13cb0();
int sub_13d00();
int sub_15220();
int sub_1fbf0();
int sub_20100();
int sub_22790();
int sub_4c2b0();
int waitKey();
int writePcx();
void sub_2af00();
int sub_2c560();

extern unsigned char *D_7cfd0;
extern char D_7ce44[128];
extern int D_dc5bc[], D_ddbe4[];

extern unsigned char D_7cb44[768];

/* Lets the player type a line of at most max characters after the question */
void editLine(char *s, int max, int x, int y, char *question)
{
    char t[256];
    int n, c;

    *s = 0;
    waitKey();
    n = 0;
    for (;;) {
        sprintf(t, "%s%s_    ", question, s);
        drawText(t, x, y);
        flipFrame();
        c = sub_137ab() & 255;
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
    sub_2af00();
}

void sub_2af00(void)
{
}

void showTitle(char *name)
{
    char s[80];
    int i;
    unsigned c;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open title: %s", name);
        fatalError(s);
    }
    fread(D_7cfd0, 320, 200, f);
    fclose(f);
    for (i = 0; i < 64000; i++) {
        c = D_7cfd0[i];
        D_7cfd0[i] = D_93574[c];
    }
}

void sub_2b040(char *name, int time)
{
    int end;

    sub_22790();
    loadPalette("vga.act");
    sub_15220("vga.lte");
    setPalette();
    showTitle(name);
    flipFrame();
    end = time + sub_1371a();
    sub_13792();
    while (sub_1371a() < end) {
        flipFrame();
        if (sub_137c1())
            break;
        sub_137d2();
    }
    sub_13792();
    waitKey();
}

void showEpilogue(void)
{
    int end;
    FILE *f = openFile("art", "epil.raw", "rb");

    if (!f)
        fatalError("Unable to open epil.raw");
    fread(D_7cfd0, D_64da0, D_64da4, f);
    fclose(f);
    loadPalette("vga.act");
    setPalette();
    flipFrame();
    end = sub_1371a() + 0x21c0000;
    sub_13792();
    while (sub_1371a() < end && !sub_137c1())
        ;
    sub_13792();
}

void showGameOver(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "GAME OVER");
    sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
    flipFrame();
    end = sub_1371a() + 0x240000;
    sub_13792();
    while (sub_1371a() < end && !sub_137c1())
        ;
    sub_13792();
}

void showWinner(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "Winner!");
    sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
    flipFrame();
    end = sub_1371a() + 0x240000;
    sub_13792();
    while (sub_1371a() < end && !sub_137c1())
        ;
    sub_13792();
}

/* Is the mission to be flown again? No, after a minute */
int askRetryMission(void)
{
    char s[40];
    int time, last, now, c;

    waitKey();
    last = sub_1371a();
    time = 60 << 16;
    do {
        clearFrame();
        sprintf(s, "Retry Mission (Y/N)");
        sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
        flipFrame();
        now = sub_1371a();
        frameTime = (now - last) / 18;
        last = now;
        if (sub_137c1()) {
            c = toupper(sub_137ab() & 255);
            if (c == 'Y')
                return 1;
            if (c == 'N' || c == 27)
                return 0;
        }
        time -= frameTime;
    } while (time > 0);
    return 0;
}

void showLevelComplete(void)
{
    char s[20];
    int end;

    clearFrame();
    sprintf(s, "Level Complete");
    sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
    flipFrame();
    end = sub_1371a() + 0x240000;
    sub_13792();
    while (sub_1371a() < end && !sub_137c1())
        sub_137d2();
    sub_13792();
}

void showMissionComplete(void)
{
    char s[20];
    int end, music = musicFlag;

    musicFlag = 0;
    sub_20100();
    clearFrame();
    sprintf(s, "Mission Complete");
    sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
    flipFrame();
    end = sub_1371a() + 0x240000;
    while (sub_1371a() < end)
        sub_13792();
    sub_20100();
    sub_4c2b0("", "endg.tvi");
    sub_22790();
    musicFlag = music;
}

void sub_2b8b0(int seconds)
{
    int now, end = sub_1371a() / 18 + seconds;

    do {
        flipFrame();
        now = sub_1371a() / 18;
        sub_137d2();
        if (sub_137c1())
            break;
    } while (now < end);
}

void showLoadingLevel(void)
{
    char s[80];

    clearFrame();
    if (D_64d40)
        sprintf(s, "Loading level");
    else if (D_64d90)
        sprintf(s, "Demo");
    else if (!D_7ced4)
        sprintf(s, "Stage %d-%d", D_dc5bc[D_dde00], D_ddbe4[D_dde00]);
    else
        sprintf(s, "GET READY!");
    sub_13cb0(s, (D_64da0 - sub_13d00(s)) / 2, (D_64da4 - 23) / 2, 3);
    flipFrame();
}

void sub_2b9c0(int seconds)
{
    int now, end = sub_1371a() / 18 + seconds;

    do {
        flipFrame();
        sub_137d2();
        now = sub_1371a() / 18;
        if (sub_137c1())
            break;
    } while (now < end);
}

int showLogos(void)
{
    return sub_2c560("trilogo.raw", "trilogo.act", 0x20000);
}

void screenShot(void)
{
    char name[80], number[80];

    D_682bc++;
    sprintf(number, "0000%d", D_682bc);
    sprintf(name, "vel%s.pcx", number + strlen(number) - 4);
    writePcx(name);
}

void showHelpPage(char *name)
{
    unsigned char line[256], *p;
    char s[80];
    int i;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open help: %s", name);
        fatalError(s);
    }
    for (i = 0; i < 108; i++) {
        p = rows[i + 30] + 34;
        fread(line, 1, 256, f);
        memcpy(p, line, 256);
    }
    fclose(f);
}

void sub_2c480(char *name, int pages, int page)
{
    char s[80];
    int key, n;

    waitKey();
    n = page;
    do {
        sprintf(s, "%s%d.raw", name, n);
        showTitle("savesc.raw");
        showHelpPage(s);
        flipFrame();
        key = sub_137ab() & 255;
        if (D_7ce44[0x49] || D_7ce44[0x4b]) {
            n--;
            if (n < 1)
                n = 1;
        }
        if (D_7ce44[0x51] || D_7ce44[0x4d]) {
            n++;
            if (n > pages)
                n = pages;
        }
    } while (key != 27);
    waitKey();
}

void showOrderInfo(void)
{
    sub_2c480("order", 7, 1);
}

void showInstructions(void)
{
    sub_2c480("help", 7, 1);
}

/* A picture that appears out of the dark, stays for a while and goes again */
int sub_2c560(char *raw, char *act, int time)
{
    unsigned char *palette;
    FILE *f;
    int i, j;

    palette = malloc(768);
    if (!palette)
        fatalError("SPL hose");
    f = openFile("art", raw, "rb");
    if (!f)
        fatalError("fade in raw missing");
    fread(D_7cfd0, 320, 200, f);
    fclose(f);
    f = openFile("art", act, "rb");
    if (!f)
        fatalError("Publish.act missing");
    fread(palette, 256, 3, f);
    fclose(f);
    waitKey();
    for (i = 0; i < 16; i++) {
        for (j = 0; j < 768; j++)
            D_7cb44[j] = palette[j] * i / 15;
        setPalette();
        sub_2b8b0(4369);
        if (sub_137c1())
            break;
    }
    sub_2b8b0(time);
    for (i = 15; i >= 0; i--) {
        for (j = 0; j < 768; j++)
            D_7cb44[j] = palette[j] * i / 15;
        setPalette();
        sub_2b8b0(4369);
        if (sub_137c1())
            break;
    }
    free(palette);
    waitKey();
}

void showPublisher(void)
{
    sub_2c560("publish.raw", "publish.act", 131072);
}

void showModifiedWarning(void)
{
    printf("==============================================================================\n");
    printf("ATTENTION: This version of TV has been modified.  If you would like to get\n");
    printf("a copy of the original game, call 1-800-APOGEE1 or run TVHELP.EXE.\n");
    printf("      You will not receive technical support for this modified version.\n");
    printf("                        Press any key to continue\n");
    printf("==============================================================================\n");
    waitKey();
    sub_137ab();
}

void lowMemoryNoMusic(void)
{
    sub_1fbf0();
    if (musicFlag) {
        musicFlag = 0;
        clearFrame();
        drawText("Low on memory.  Turning off music.", 0, 0);
        drawText("Press any key to continue...", 0, 8);
        flipFrame();
        sub_137ab();
    }
}
