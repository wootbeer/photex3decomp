#include "game.h"

/* declared by address */
extern int D_114398, D_11439c, D_1143a0, D_1143a4, D_1143a8, D_68aa0, D_68ccc;

/* What COMMIT, which starts the game on every computer of the network, shares with it */
typedef struct { short vector, command, other, size, player, players, unknown[2]; char data[2048]; } COMMIT;
extern COMMIT *D_1143b0;
extern union REGS D_1143b4;
extern char **D_68cd0;
extern void *D_1143ac;
extern unsigned short D_68aa4[256];
typedef struct { unsigned short selector, segment; } DOSMEMORY;
unsigned short sub_501f0(unsigned char *p, unsigned n);

/* The number of the word on the command line */
signed char sub_4fd00(char *name)
{
    char *p, separators[3] = { '\\', '-', '/' };
    signed char i;

    for (i = 1; i < D_68ccc; i++) {
        p = strtok(D_68cd0[i], separators);
        if (p && !stricmp(name, p))
            return i;
    }
    return 0;
}

/* COMMIT, which starts the game on every computer, passes the address of what it shares */
int sub_4fd70(void)
{
    int n;

    if (D_68aa0 == 1)
        return 1;
    n = sub_4fd00("net");
    if (n) {
        D_68aa0 = 1;
        n++;
        D_1143b0 = (COMMIT *)atol(D_68cd0[n]);
        printf("COMMIT: Communicating on vector %ld\n", D_1143b0->vector);
        printf("COMMIT: consoleplayer=%ld\n", D_1143b0->player);
        D_1143ac = malloc(2048);
        D_11439c = D_1143b0->players;
        D_114398 = D_1143b0->player - 1;
        return 1;
    }
    return 0;
}

/* Is there a packet? */
int sub_4fe20(void)
{
    int n;

    D_1143b0->command = 2;
    int386(D_1143b0->vector, &D_1143b4, &D_1143b4);
    if (D_1143b0->other != -1) {
        n = D_1143b0->size - 2;
        D_1143a8 = sub_501f0(D_1143b0->data, n) != *(unsigned short *)(D_1143b0->data + n);
        D_1143a4 = n;
        D_1143a0 = D_1143b0->other - 1;
        memcpy(D_1143ac, D_1143b0->data, n);
        return 1;
    }
    return 0;
}

int sub_4fed0(void *packet, unsigned size, int to)
{
    D_1143b0->command = 1;
    D_1143b0->other = to + 1;
    if (size > 2046)
        return 0;
    memcpy(D_1143b0->data, packet, size);
    *(unsigned short *)&D_1143b0->data[size] = sub_501f0(packet, size);
    D_1143b0->size = size + 2;
    int386(D_1143b0->vector, &D_1143b4, &D_1143b4);
    return 1;
}

unsigned short sub_501f0(unsigned char *p, unsigned n)
{
    int sum = 0, c;
    unsigned i;

    for (i = 0; i < n; i++) {
        c = (*p++ ^ sum) & 255;
        sum >>= 8;
        sum ^= D_68aa4[c];
    }
    return sum;
}

/* Memory below 1 MB, for the network's driver: 0 if there is none */
DOSMEMORY sub_50230(int size)
{
    union REGS r;
    struct SREGS s;
    DOSMEMORY m;

    memset(&s, 0, sizeof s);
    r.w.ax = 0x100;
    r.w.bx = size / 16 + 1;
    int386(0x31, &r, &r);
    if (!r.x.cflag) {
        m.segment = r.x.eax;
        m.selector = r.x.edx;
    } else {
        m.segment = 0;
        m.selector = 0;
    }
    return m;
}

/* A line of the screen, as a PCX file has it, but without runs */
void sub_502b0(int row, FILE *f)
{
    int i;
    unsigned char *p = rows[row];

    for (i = 0; i < D_64da0; i++) {
        if (*p >= 0xc0)
            putc(0xc1, f);
        putc(*p, f);
        p++;
    }
}
