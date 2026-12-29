/* wcc386 /4s /oatx /oe=17 /fpi /fp3 /zq */
#include "game.h"
#include <time.h>
/* declared by address */
extern int consolePlayer, commitPlayers, packetFrom;

/* What COMMIT, which starts the game on every computer of the network, shares with it */
typedef struct { short vector, command, other, size, player, players, unusedWords[2]; char data[2048]; } COMMIT;
void *receivedData;
COMMIT *commit;
union REGS commitRegs;
int unusedAnswer;
/* The library keeps them for every program */
extern int _argc;
extern char **_argv;
unsigned short checksum(unsigned char *p, unsigned n);

int commitReady = 0;

signed char findArgument();
int initCommit(), receivePacket(), sendPacket(), receiveSync();
void sendSync(), waitForSync(), syncWithFirst(), dropPackets(), syncPlayers();

/* The number of the word on the command line */
signed char findArgument(char *name)
{
    char *word, separators[3] = { '\\', '-', '/' };
    signed char i;

    for (i = 1; i < _argc; i++) {
        word = strtok(_argv[i], separators);
        if (word && !stricmp(name, word))
            return i;
    }
    return 0;
}

int packetBytes, packetBad;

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
        commit = (COMMIT *)atol(_argv[n]);
        printf("COMMIT: Communicating on vector %ld\n", commit->vector);
        printf("COMMIT: consoleplayer=%ld\n", commit->player);
        receivedData = malloc(2048);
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
    unsigned short sum, good;

    commit->command = 2;
    int386(commit->vector, &commitRegs, &commitRegs);
    if (commit->other != -1) {
        n = commit->size - 2;
        sum = checksum(commit->data, n);
        good = *(unsigned short *)(commit->data + n);
        packetBad = sum != good;
        packetBytes = n;
        packetFrom = commit->other - 1;
        memcpy(receivedData, commit->data, n);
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

/* The players find each other before a game: the first waits until all others have sent 1, and answers with 2.
   Nothing calls this any more. */
int receiveSync(int *stage)
{
    if (receivePacket() && !packetBad && ((int *)receivedData)[0] == 0x12345678) {
        *stage = ((int *)receivedData)[1];
        return 1;
    }
    return 0;
}

void sendSync(int stage, int to)
{
    int packet[2], size = sizeof packet;

    packet[0] = 0x12345678;
    packet[1] = stage;
    sendPacket(packet, size, to);
}

void waitForSync(int from)
{
    int stage;

    do {
        while (!receiveSync(&stage))
            ;
    } while (stage != 1 || packetFrom != from);
}

void syncWithFirst(void)
{
    int stage, answered = 0;
    unsigned now, last = -1;

    clock();
    do {
        if (receiveSync(&stage) == 1 && packetFrom == 0 && stage == 2)
            answered = 1;
        now = clock() / CLOCKS_PER_SEC;
        if (now != last) {
            last = now;
            sendSync(1, 0);
        }
    } while (!answered);
}

void dropPackets(void)
{
    unsigned now, end;

    now = clock() / CLOCKS_PER_SEC;
    end = now + 1;
    while (end > now) {
        receivePacket();
        now = clock() / CLOCKS_PER_SEC;
    }
}

void syncPlayers(void)
{
    int i;

    if (consolePlayer == 0) {
        for (i = 1; i < commitPlayers; i++)
            waitForSync(i);
        for (i = 1; i < commitPlayers; i++) {
            sendSync(2, i);
            sendSync(2, i);
        }
    } else
        syncWithFirst();
    dropPackets();
}
