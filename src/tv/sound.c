#include "game.h"

/* declared by address */
extern int D_680cc, D_7cec4, D_7ced0, D_bd3a8;

extern struct { int unknown[2]; short unknown8, speed; } *D_bd38c;
extern char *D_680d0[10], *D_bd398;
extern int D_680f8[10], D_68120[10];
extern short *D_bd3a0;

extern char D_7ce44[128];

#pragma function(memset);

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
