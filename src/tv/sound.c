/* wcc386 /4s /oe=20 /onatx /fpi87 /fp3 */
#include "game.h"

/* declared by address */
extern int D_64d44, D_64d9c, D_64e1c, D_680c4, D_680c8, D_680cc, D_7cec4, D_7ced0, D_bd364, D_bd368, D_bd388, D_bd394,
    D_bd39c, D_bd3a8, D_bd3ac;
int drawText();
int editLine();
int loadMod();
int showModRow();
int soundDebugMenu();
int sub_20100();
int sub_21870();
int sub_218b0();
int sub_22140();
int sub_22a80();
int testSamples();
int waitKey();
void sub_22840();
void sub_22a70();

extern struct { short at, segment, size, unknown6, unknown8, speed; } *D_bd38c;
extern char *D_bd3b0;
extern char *D_680d0[10], *D_bd398;
extern int D_680f8[10], D_68120[10];
extern short *D_bd3a0;

extern char D_7ce44[128];

#pragma function(memset);

typedef struct { unsigned short selector, segment; } DOSBLOCK;
extern DOSBLOCK D_bd390, D_bd3a4, D_bd3b4;
DOSBLOCK sub_50230(int size);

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
    sub_218e0(&r);
}

void sub_21970(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x688;
    r.x.esi = n;
    sub_218e0(&r);
}

int sub_219d0(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x695;
    r.x.esi = n;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

int sub_21a30(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68c;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

int sub_21a90(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68a;
    r.x.esi = n;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

int sub_21af0(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x69d;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

int sub_21b50(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x699;
    sub_218e0(&r);
    return (r.x.eax & 0xffff) + ((r.x.edx & 0xffff) << 4);
}

int sub_21bc0(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x699;
    sub_218e0(&r);
    return (r.x.ebx & 0xffff) + ((r.x.edx & 0xffff) << 4);
}

int sub_21c30(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x69c;
    r.x.edx = n;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

void sub_21c90(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x68f;
    sub_218e0(&r);
}

int sub_21ce0(void)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x696;
    sub_218e0(&r);
    return r.x.eax & 0xffff;
}

void sub_21d40(int n)
{
    union REGS r;

    memset(&r, 0, sizeof r);
    r.x.eax = 0x698;
    r.x.edx = n;
    sub_218e0(&r);
}

void loadSoundDriver(void)
{
    char s[80];
    int i, found = 9;
    FILE *f = fopen("soundrv.com", "rb");

    fseek(f, 12, 0);
    fread(s, 1, 79, f);
    fclose(f);
    for (i = 0; 10 > i; i++)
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
    D_7ced0 = D_680f8[found];
    D_bd3a8 = found;
    D_7cec4 = D_68120[found];
}

/* Starts the sound */
void initSound(void)
{
    int n;

    if (!*(int *)0x198 || *(int *)0x198 == -1)
        fatalError("Sound driver not loaded!");
    sub_21910();
    loadSoundDriver();
    if (D_bd3a8 == 1)
        D_64d9c = 1;
    D_bd390 = sub_50230(12);
    D_bd38c = (void *)(D_bd390.segment << 4);
    D_bd3a4 = sub_50230(0x20000);
    D_bd3a4.segment = (D_bd3a4.segment + 0x1000) & 0xf000;
    D_bd3b0 = (char *)(D_bd3a4.segment << 4);
    D_bd3b4 = sub_50230(44100);
    D_bd398 = (char *)(D_bd3b4.segment << 4);
    if (!D_bd398) {
        D_bd398 = malloc(44100);
        if (!D_bd398)
            fatalError("Out of mixBuffer memory!");
    }
    D_680c4 = 0;
    D_bd38c->speed = mixSpeed;
    D_bd38c->segment = D_bd3a4.segment;
    D_bd38c->at = 0;
    *(int *)&D_bd38c->unknown6 = 0;
    D_bd388 = sub_21b50();
    D_bd3a0 = (short *)sub_21bc0();
    D_bd39c = mixSpeed / 8;
    n = sub_21a30();
    switch ((unsigned)stereoFlag) {
    case 0:
        printf("Setting mono playback mode!\n");
        break;
    case 1:
        printf("Setting <<< STEREO >>> playback mode!\n");
        break;
    case 2:
        printf("Setting <<< Surround >>> playback mode\n");
        break;
    }
    sub_22840();
    if (n & 0x200) {
        if (sub_21c30(1) != 1) {
            printf("Unable to set backfill mode!\n");
            printf("Using polled audio mode!\n");
            D_680c8 = 0;
        }
    } else {
        printf("Using polled audio mode!\n");
        D_680c8 = 0;
    }
}

void sub_22130(void)
{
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

/* Keeps the sound card's buffer filled, half after half */
void sub_221e0(void)
{
    switch ((unsigned)D_680c4) {
    case 0:
        showModRow();
        D_bd3ac = 0;
        D_bd394 = 0;
        sub_22140(D_bd3b0);
        sub_22140(D_bd3b0 + D_bd39c);
        D_bd38c->at = 0;
        D_bd38c->size = D_bd39c * 2;
        D_680c4 = 1;
        sub_21c30(1);
        sub_21a90((int)D_bd38c);
        sub_21970((int)D_bd38c);
        break;
    case 1:
        if (sub_21af0() < D_bd39c) {
            sub_22140(D_bd3b0);
            D_bd38c->at = 0;
            sub_21a90((int)D_bd38c);
            sub_219d0((int)D_bd38c);
            D_680c4 = 2;
        }
        break;
    case 2:
        if (sub_21af0() > D_bd39c) {
            sub_22140(D_bd3b0 + D_bd39c);
            D_bd38c->at = D_bd39c;
            sub_21a90((int)D_bd38c);
            sub_219d0((int)D_bd38c);
            D_680c4 = 1;
        }
        break;
    }
}

/* The same for a card without a buffer that goes round */
void sub_22750(void)
{
    switch ((unsigned)D_680c4) {
    case 0:
        showModRow();
        D_bd3ac = 0;
        D_bd394 = 0;
        sub_22140(D_bd3b0);
        D_bd38c->at = 0;
        D_bd38c->size = D_bd39c;
        D_680c4 = 2;
        sub_21a90((int)D_bd38c);
        sub_219d0((int)D_bd38c);
        break;
    case 1:
        if (sub_21ce0() != 2) {
            sub_22140(D_bd3b0);
            D_bd38c->at = 0;
            sub_21a90((int)D_bd38c);
            sub_219d0((int)D_bd38c);
            D_680c4 = 2;
        }
        break;
    case 2:
        if (sub_21ce0() != 2) {
            sub_22140(D_bd3b0 + D_bd39c);
            D_bd38c->at = D_bd39c;
            sub_21a90((int)D_bd38c);
            sub_219d0((int)D_bd38c);
            D_680c4 = 1;
        }
        break;
    }
}

void sub_22740(void)
{
    if (D_680c8)
        sub_221e0();
    else
        sub_22750();
}

void sub_22790(void)
{
    D_680cc++;
    sub_218b0();
    D_680c4 = 0;
    sub_21c90();
    D_bd368 = 0;
    D_bd364 = 0;
    D_64e1c = 0;
    D_680cc--;
}

void sub_227f0(int speed)
{
    mixSpeed = speed;
    D_bd39c = speed / 8;
    D_bd38c->speed = mixSpeed;
    if (stereoFlag)
        D_bd39c *= 2;
    if (D_bd3a8 == 1)
        D_bd39c = 320;
}

/* Sets the speed of the sound again */
void sub_22840(void)
{
    if (!(sub_21a30() & 0x80))
        stereoFlag = 0;
    sub_22790();
    if (stereoFlag)
        sub_21d40(1);
    else
        sub_21d40(0);
    sub_227f0(mixSpeed);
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
    sub_22790();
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
