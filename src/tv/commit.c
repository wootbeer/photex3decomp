#include "game.h"

/* declared by address */
extern int consolePlayer, commitPlayers, packetFrom, packetSize, packetBad, commitReady, argCount;

/* What COMMIT, which starts the game on every computer of the network, shares with it */
typedef struct { short vector, command, other, size, player, players, unusedWords[2]; char data[2048]; } COMMIT;
extern COMMIT *commit;
extern union REGS commitRegs;
extern char **gameArgv;
extern void *receivedPacket;
extern unsigned short crcTable[256];
typedef struct { unsigned short selector, segment; } DOSMEMORY;
unsigned short checksum(unsigned char *p, unsigned n);

/* The number of the word on the command line */
signed char findArgument(char *name)
{
    char *p, separators[3] = { '\\', '-', '/' };
    signed char i;

    for (i = 1; i < argCount; i++) {
        p = strtok(gameArgv[i], separators);
        if (p && !stricmp(name, p))
            return i;
    }
    return 0;
}

/* COMMIT, which starts the game on every computer, passes the address of what it shares */
int initCommit(void)
{
    int n;

    if (commitReady == 1)
        return 1;
    n = findArgument("net");
    if (n) {
        commitReady = 1;
        n++;
        commit = (COMMIT *)atol(gameArgv[n]);
        printf("COMMIT: Communicating on vector %ld\n", commit->vector);
        printf("COMMIT: consoleplayer=%ld\n", commit->player);
        receivedPacket = malloc(2048);
        commitPlayers = commit->players;
        consolePlayer = commit->player - 1;
        return 1;
    }
    return 0;
}

/* Is there a packet? */
int receivePacket(void)
{
    int n;

    commit->command = 2;
    int386(commit->vector, &commitRegs, &commitRegs);
    if (commit->other != -1) {
        n = commit->size - 2;
        packetBad = checksum(commit->data, n) != *(unsigned short *)(commit->data + n);
        packetSize = n;
        packetFrom = commit->other - 1;
        memcpy(receivedPacket, commit->data, n);
        return 1;
    }
    return 0;
}

int sendPacket(void *packet, unsigned size, int to)
{
    commit->command = 1;
    commit->other = to + 1;
    if (size > 2046)
        return 0;
    memcpy(commit->data, packet, size);
    *(unsigned short *)&commit->data[size] = checksum(packet, size);
    commit->size = size + 2;
    int386(commit->vector, &commitRegs, &commitRegs);
    return 1;
}

unsigned short checksum(unsigned char *p, unsigned n)
{
    int sum = 0, c;
    unsigned i;

    for (i = 0; i < n; i++) {
        c = (*p++ ^ sum) & 255;
        sum >>= 8;
        sum ^= crcTable[c];
    }
    return sum;
}

/* Memory below 1 MB, for the network's driver: 0 if there is none */
DOSMEMORY allocDosMemory(int size)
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
void writePcxLine(int row, FILE *f)
{
    int i;
    unsigned char *p = rows[row];

    for (i = 0; i < screenWidth; i++) {
        if (*p >= 0xc0)
            putc(0xc1, f);
        putc(*p, f);
        p++;
    }
}
