#include "game.h"

/* declared by address */
extern int D_64d40, D_64d90, D_682bc, D_68a80, D_7ced4, D_dbd84, D_dde00;
void drawText();
void loadPalette();
void showTitle();
int sub_1371a();
int sub_137d2();
void sub_13cb0();
int sub_13d00();
void sub_14c90();
void sub_14d40();
void sub_15220();
void sub_153f0();
void sub_1fbf0();
void sub_20100();
void sub_22790();
void sub_4b880();
int sub_4c2b0();
int textWidth();
void waitKey();
int writePcx();
int showLogos();
void sub_2c340();
void showPublisher();
void sub_2af00();
void sub_2bd00();
int sub_2c560();

extern unsigned char *D_7cfd0;
extern char D_7ce44[128];
extern int D_dc5bc[], D_ddbe4[];

extern unsigned char D_7cb44[768];

extern char D_691e4[], D_db424[][60], *D_681e4[54];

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

/* The credits roll. A line can begin with i for a bright one, or give a name and what it is between quotes */
void sub_2b4c0(void)
{
    char s[80], name[40], nick[40];
    int top, time, passed, speed, now, i, x, y;
    char *p;
    unsigned char *picture;
    FILE *f;

    passed = 0;
    speed = 0x2000;
    clearFrame();
    waitKey();
    picture = malloc(64000);
    if (!picture)
        return;
    f = openFile("art", "vel2.raw", "rb");
    if (!f)
        fatalError("Unable to load credits");
    fread(picture, 320, 200, f);
    fclose(f);
    sub_153f0("vga.map");
    sub_4b880(picture);
    clearFrame();
    time = sub_1371a();
    top = D_64da4;
    for (;;) {
        memcpy(D_7cfd0, picture, 64000);
        y = top;
        for (i = 0; i < 54; i++) {
            x = (D_64da0 - textWidth(D_681e4[i])) / 2;
            strcpy(s, D_681e4[i]);
            p = strchr(s, '^');
            if (p) {
                *p = 0;
                p++;
                strcpy(name, s);
                sprintf(nick, "\"%s\"", p);
                sub_14d40(name, D_64da0 / 4 - D_64da0 / 8, y);
                sub_14d40(nick, D_64da0 - D_64da0 / 4 - D_64da0 / 8, y);
            } else if ((int)*D_681e4[i] == 'i')
                sub_14c90(D_681e4[i] + 1, x, y);
            else
                sub_14d40(D_681e4[i], x, y);
            y += 16;
        }
        memcpy(D_7cfd0, picture, 2560);
        memcpy(D_7cfd0 + 61440, picture + 61440, 2560);
        passed += frameTime;
        if (passed > speed) {
            passed -= speed;
            top--;
        }
        flipFrame();
        now = sub_1371a();
        frameTime = (now - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = now;
        if (sub_137c1())
            sub_137ab();
        if (D_7ce44[1] || top < -864)
            break;
        if (D_7ce44[75]) {
            D_7ce44[75] = 0;
            speed -= 2048;
            if (speed < 2048)
                speed = 2048;
        }
        if (D_7ce44[77]) {
            D_7ce44[77] = 0;
            speed += 2048;
            if (speed > 0x10000)
                speed = 0x10000;
        }
    }
    flipFrame();
    waitKey();
    free(picture);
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

/* Rolls the lines of a text file over the picture */
void sub_2ba10(char *name)
{
    unsigned char *picture;
    int time, top, passed, speed, now, i, y;
    FILE *f;

    passed = 0;
    speed = 0x2000;
    f = openFile("data", name, "rt");
    if (!f) {
        f = openFile(D_691e4, name, "rt");
        if (!f)
            return;
    }
    D_dbd84 = 0;
    while (fgets(D_db424[D_dbd84], 59, f))
        D_dbd84++;
    fclose(f);
    clearFrame();
    waitKey();
    picture = malloc(64000);
    if (!picture)
        return;
    f = openFile("art", "vel2.raw", "rb");
    if (!f)
        fatalError("Unable to load credits");
    fread(picture, 320, 200, f);
    fclose(f);
    for (i = 0; i < 64000; i++)
        picture[i] = D_93574[picture[i]];
    clearFrame();
    time = sub_1371a();
    top = D_64da4;
    for (;;) {
        memcpy(D_7cfd0, picture, 64000);
        y = top;
        for (i = 0; i < D_dbd84; i++) {
            sub_14d40(D_db424[i], 8, y);
            y += 8;
        }
        memcpy(D_7cfd0, picture, 2560);
        memcpy(D_7cfd0 + 61440, picture + 61440, 2560);
        passed += frameTime;
        if (passed > speed) {
            passed -= speed;
            top--;
        }
        flipFrame();
        now = sub_1371a();
        frameTime = (now - time) / 18;
        if (frameTime > 0x4000)
            frameTime = 0x4000;
        time = now;
        if (sub_137c1())
            sub_137ab();
        if (D_7ce44[1] || D_7ce44[28] || -(D_dbd84 * 8) > top)
            break;
        if (D_7ce44[75]) {
            D_7ce44[75] = 0;
            speed -= 2048;
            if (speed < 2048)
                speed = 2048;
        }
        if (D_7ce44[77]) {
            D_7ce44[77] = 0;
            speed += 2048;
            if (speed > 0x10000)
                speed = 0x10000;
        }
    }
    flipFrame();
    waitKey();
    free(picture);
}

void sub_2bcf0(void)
{
    showPublisher();
    sub_2bd00();
}

int showLogos(void)
{
    return sub_2c560("trilogo.raw", "trilogo.act", 0x20000);
}

void sub_2bd00(void)
{
    int music, end, now;

    if (D_68a80 > 1) {
        showLogos();
        return;
    }
    sub_22790();
    music = musicFlag;
    musicFlag = 0;
    sub_20100();
    loadPalette("vga.act");
    sub_15220("vga.lte");
    clearFrame();
    if (!sub_4c2b0("", "logo.tvi"))
        showLogos();
    end = sub_1371a() / 18 + 0x8000;
    do {
        flipFrame();
        now = sub_1371a() / 18;
        sub_137d2();
        if (sub_137c1())
            break;
    } while (now < end);
    sub_4c2b0("", "depa.tvi");
    sub_22790();
    musicFlag = music;
    sub_2c340();
}

/* The makers' films, or in a game over a network only their pictures */
void sub_2c340(void)
{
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
    int i, y;
    FILE *f = openFile("art", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open help: %s", name);
        fatalError(s);
    }
    y = 30;
    for (i = 0; i < 108; i++) {
        p = rows[y] + 34;
        y++;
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
