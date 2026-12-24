#include "game.h"

/* declared by address */
extern int D_64d44, D_64e1c, D_680c4, D_680c8, D_680cc, D_7cec4, D_7ced0, D_bd364, D_bd368, D_bd394, D_bd39c, D_bd3a8,
    D_bd3ac;
int drawText();
int editLine();
int loadMod();
int showModRow();
int soundDebugMenu();
int sub_20100();
int sub_21870();
int sub_218b0();
int sub_221e0();
int sub_22750();
int sub_22a80();
int testSamples();
int waitKey();
void sub_22a70();

extern struct { int unknown[2]; short unknown8, speed; } *D_bd38c;
extern char *D_680d0[10], *D_bd398;
extern int D_680f8[10], D_68120[10];
extern short *D_bd3a0;

extern char D_7ce44[128];

void sub_218e0(union REGS *r)
{
    D_680cc++;
    int386(0x66, r, r);
    D_680cc--;
}

void sub_21910(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x6a0;
    r.x.edx = 1;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

void sub_21970(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x688;
    r.x.esi = n;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

int sub_219d0(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x695;
    r.x.esi = n;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
    return r.x.eax & 65535;
}

void sub_21c90(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68f;
    D_680cc++;
    int386(0x66, &r, &r);
    D_680cc--;
}

void loadSoundDriver(void)
{
    char s[80];
    int i, found = 9;
    FILE *f = fopen("soundrv.com", "rb");

    fseek(f, 12, 0);
    fread(s, 1, 79, f);
    fclose(f);
    for (i = 0; i < 10; i++)
        if (strcmp(s, D_680d0[i]) == 0) {
            found = i;
            break;
        }
    printf("DIGPAK : %s\n", s);
    printf("TVOS has determined card to be : %s\n", D_680d0[found]);
    if (found == 2) {
        soundFlag = 0;
        musicFlag = 0;
    }
    D_bd3a8 = found;
    D_7ced0 = D_680f8[found];
    D_7cec4 = D_68120[found];
}

/* Fills a buffer with the music, row after row */
void sub_22140(char *to)
{
    int n, room, done = 0;

    do {
        if (D_bd394 >= D_bd3ac) {
            showModRow();
            D_bd394 = 0;
            D_bd3ac = sub_21870(D_bd398);
        }
        room = D_bd39c - done;
        n = D_bd3ac - D_bd394;
        if (room < n)
            n = room;
        memcpy(to + done, D_bd398 + D_bd394, n);
        done += n;
        D_bd394 += n;
    } while (done < D_bd39c);
}

void sub_22740(void)
{
    if (D_680c8)
        sub_221e0();
}

void sub_22790(void)
{
    union REGS r;

    D_680cc++;
    sub_218b0();
    D_680c4 = 0;
    memset(&r, 0, sizeof r);
    r.x.eax = 0x68f;
    sub_218e0(&r);
    D_bd368 = 0;
    D_bd364 = 0;
    D_64e1c = 0;
    D_680cc--;
}

void sub_227f0(int speed)
{
    int n;

    n = speed / 8;
    mixSpeed = speed;
    D_bd38c->speed = mixSpeed;
    if (stereoFlag)
        n *= 2;
    if (D_bd3a8 == 1)
        n = 320;
    D_bd39c = n;
}

/* Plays the songs one after another, and + and - go through them */
void sub_22980(void)
{
    musicFlag = 1;
    D_64d44 = 1;
    sub_20100();
    do {
        sub_13792();
        if (D_7ce44[13]) {
            D_bd364++;
            D_bd368 = 0;
            D_7ce44[13] = 0;
        }
        if (D_7ce44[12]) {
            D_bd364--;
            D_bd368 = 0;
            if (D_bd364 < 0)
                D_bd364 = 0;
            D_7ce44[12] = 0;
        }
    } while (!D_7ce44[1]);
    D_7ce44[1] = 0;
    D_680cc++;
    D_64d44 = 0;
    sub_218b0();
    D_680c4 = 0;
    sub_21c90();
    D_64e1c = 0;
    D_bd364 = 0;
    D_bd368 = 0;
    D_680cc--;
    fflush(stdout);
    sub_22a70();
}

void sub_22a70(void)
{
}

void sub_22a80(void)
{
    if (D_64e1c && !*D_bd3a0) {
        D_680cc++;
        if (D_680cc == 1) {
            if (musicFlag || soundFlag) {
                if (D_680c8)
                    sub_221e0();
                else
                    sub_22750();
            } else
                sub_21c90();
        }
        D_680cc--;
    }
}

void sub_22ae0(void)
{
}

void soundDebugMenu(void)
{
    char s[80];
    int music = musicFlag, sound = soundFlag;

    waitKey();
    clearFrame();
    do {
        clearFrame();
        drawText("Module/Sound debug menu", 0, 0);
        drawText("1. Load Module", 0, 16);
        drawText("2. Sample testing", 0, 24);
        flipFrame();
        switch (sub_137ab() & 255) {
        case '1':
            clearFrame();
            editLine(s, 40, 0, 0, "Mod file : ");
            loadMod(s);
            sub_20100();
            break;
        case '2':
            testSamples();
            break;
        }
    } while (!D_7ce44[1]);
    waitKey();
    musicFlag = music;
    soundFlag = sound;
}
