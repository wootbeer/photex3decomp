/* Runs FURY3.EXE as a debugger does, for samerun.py, which explains it: the same clock, the same keys and the same places
   for the original and for ours, and at every picture (flipFrame) a number for each piece of the program's memory.

   samerun PROGRAM LIST LEVELS OUT PICTURES [STOP]
   LIST      "f NAME ADDRESS" for the functions, "v NAME ADDRESS" for the variables
   LEVELS    "WAY LEVEL" in each line, LEVEL is a file's name or - for the one of the demo
   PICTURES  so many of each level
   STOP      at this picture the whole memory goes into STOP.bin, and that is the end */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { FLIP, PLAY, KEY, SCORES, WISDOM };           /* the functions that it stops at every time, in this order in LIST */
enum { UNIT = 512, ENEMY = 180, TYPE = 580, TUNNEL = 5948 };   /* sizes of the game's own structures */
enum { AT_X = 0, AT_Y = 4, AT_Z = 8, PITCH = 12, BANK = 16, HEADING = 20 };

struct { char name[40]; unsigned at; unsigned char first; int seen; } functions[1000];
struct { char name[40]; unsigned at; } variables[2000];
struct { char way, name[40]; } levels[200];
int functionCount, variableCount, levelCount, level = -1;
struct { unsigned at, size; } parts[2];              /* .bss and .data */
HANDLE program, threads[64];
DWORD threadIds[64];
int threadCount;
unsigned clockAt, dice;
int pictures, inLevel, limit, stop = -1, enemy, tunnel, tunnelTime, waiting, held[4];
unsigned char *memory;
FILE *numbers, *report;

int get(unsigned at)
{
    int v = 0;
    DWORD n;

    ReadProcessMemory(program, (void *)at, &v, 4, &n);
    return v;
}

int getByte(unsigned at)
{
    return get(at) & 255;
}

void set(unsigned at, int v)
{
    DWORD n;

    WriteProcessMemory(program, (void *)at, &v, 4, &n);
}

void setByte(unsigned at, int v)
{
    unsigned char c = v;
    DWORD n;

    WriteProcessMemory(program, (void *)at, &c, 1, &n);
    FlushInstructionCache(program, (void *)at, 1);
}

unsigned find(char *name)
{
    int i;

    for (i = 0; i < variableCount; i++)
        if (!strcmp(variables[i].name, name))
            return variables[i].at;
    printf("no variable %s\n", name);
    exit(1);
    return 0;
}
/* Looks a name up once */
#define V(name) (known_##name ? known_##name : (known_##name = find(#name)))
#define KNOWN(name) static unsigned known_##name;
KNOWN(keys) KNOWN(attractMode) KNOWN(demoPlaying) KNOWN(levelFinished) KNOWN(shield) KNOWN(window) KNOWN(cheatCodes)
KNOWN(pressedKey) KNOWN(developerFlag) KNOWN(enemyTypeCount) KNOWN(enemyTypes) KNOWN(enemies) KNOWN(enemyCount) KNOWN(tunnelCount)
KNOWN(tunnelFiles) KNOWN(inTunnel) KNOWN(tunnelLength) KNOWN(invincibleTime) KNOWN(ship) KNOWN(levelRunning) KNOWN(frameBuffer)
KNOWN(frameTime) KNOWN(lastBriefing)

unsigned roll(void)
{
    dice = dice * 1103515245 + 12345;
    return dice >> 16 & 0x7fff;
}

unsigned number(unsigned char *p, int n)
{
    unsigned h = 2166136261u;

    for (; n >= 4; n -= 4, p += 4)
        h = (h ^ *(unsigned *)p) * 16777619u;
    return h;
}

void read(unsigned at, int size)
{
    DWORD n;

    memset(memory, 0, size);
    ReadProcessMemory(program, (void *)at, memory, size, &n);
}

void press(int key)
{
    setByte(V(keys) + key, 1);
}

void place(int x, int y, int z)
{
    set(V(ship) + AT_X, x);
    set(V(ship) + AT_Y, y);
    set(V(ship) + AT_Z, z);
}

/* Every kind of enemy gets another of the ways to act, one after the other */
void changeEnemies(int turn)
{
    static int needed[] = { 100, 104, 108, 536 };    /* the speeds, and how fast its shots are: it divides by them */
    int i, j, way, type, first = get(get(V(enemies)) + 24), nome = 0;

    for (i = 0; i < get(V(enemyTypeCount)); i++) {
        type = get(V(enemyTypes)) + TYPE * i;
        way = (turn + 7 * i) % 43;
        if (way == 9 || way == 42)                   /* a ruin and Anubis need a model of their own */
            way = 0;
        if (way == 21)
            nome = 1;
        set(type + 12, way);
        for (j = 0; j < 4; j++)
            if (!get(type + needed[j]))
                set(type + needed[j], needed[j] == 108 ? 0x8000 : 0x50000);
        if (way == 41)                               /* a factory: what it makes */
            set(type + 100, first);
    }
    if (nome)
        set(get(V(enemyTypes)) + TYPE * first + 12, 19);
}

/* What the player does in a picture of a level */
void play(char way)
{
    static int commands[] = { 32780, 40013, 32781, 40014, 32782, 40015, 40009, 40016, 40006, 32790, 57664, 40008, 32777, 32788,
        32782, 32783, 40009, 32783 };                /* the menu's lines that open no file and end nothing */
    int n = inLevel, i, k, count, own = way == 'b' || way == 'x';

    if (way == 'd')
        return;
    if (n == 1) {
        if (!own) {
            set(V(attractMode), 0);
            set(V(demoPlaying), 0);
        }
        dice = 777 + level;
        tunnel = enemy = tunnelTime = 0;
    }
    for (i = 0; i < 128; i++)
        setByte(V(keys) + i, 0);
    if (n >= limit) {
        if (n % 5 == 0)
            press(15);
        if (way == 'b' && n < limit + 300)
            set(V(levelFinished), 1);
        else if (way != 'x' || n >= limit + 1500)
            set(V(attractMode), 1);
        return;
    }
    if (way != 'x')
        set(V(shield), 65535);
    if (n % 25 == 0) {
        held[0] = roll() % 3;
        held[1] = roll() % 5;
        held[2] = roll() % 4;
        held[3] = roll() % 9 + 2;
    }
    if (held[0])
        press(held[0] == 1 ? 75 : 77);
    if (held[1] == 1 || held[1] == 2)
        press(held[1] == 1 ? 72 : 80);
    if (held[2])
        press(57);
    if (n % 25 == 3)
        press(held[3]);
    if (n % 3 == 0 && held[2] != 3)
        press(30);
    if (n % 40 == 7) {                               /* some key, but none that asks something or stops the game */
        k = roll() % 86 + 2;
        if (k != 0x19 && k != 0x1c && (k < 0x3b || k > 0x3e))
            press(k);
    }
    if (way == 'm' && n % 40 == 30)
        PostMessage((HWND)get(V(window)), WM_COMMAND, commands[n / 40 % 18], 0);
    if (way == 'c') {
        k = n / 9 % 28;                              /* the codes for cheating, without those that end the level */
        if (n % 9 < 7 && k != 2 && (k < 9 || k > 16) && !get(V(pressedKey)))
            set(V(pressedKey), getByte(get(V(cheatCodes) + 4 * k) + n % 9));
        if (n == limit / 2)
            set(V(developerFlag), 1);
    }
    if (way == 'l' && n % 100 == 50)
        changeEnemies(n / 100);
    count = get(V(enemyCount));
    if (get(V(inTunnel)) == 1) {
        if (++tunnelTime == 200) {                   /* to its end */
            set(V(ship) + AT_Z, (get(V(tunnelLength)) - 4) << 20);
            set(V(ship) + HEADING, 0);
            set(V(ship) + PITCH, 0);
        }
    } else if (n % 350 == 200 && get(V(tunnelCount)) && way != 'x') {
        i = V(tunnelFiles) + tunnel++ % get(V(tunnelCount)) * TUNNEL;
        place(get(i + 48), get(i + 52), get(i + 56));
        set(V(invincibleTime), 0x20000);             /* so it goes in from every side */
        tunnelTime = 0;
    } else if (n % 90 == 60 && count > 0) {          /* before an enemy that still lives */
        for (i = 0; i < count; i++) {
            enemy = (enemy + 7) % count;
            if (get(get(V(enemies)) + enemy * ENEMY + 28) > 0)
                break;
        }
        i = get(V(enemies)) + enemy * ENEMY;
        place(get(i + AT_X), get(i + AT_Y) + 0x60000, get(i + AT_Z) - 0x400000);
        set(V(ship) + PITCH, 0);
        set(V(ship) + BANK, 0);
        set(V(ship) + HEADING, 0);
    }
}

/* At each picture */
void picture(void)
{
    int i, j, running = get(V(levelRunning)), calls = get(clockAt), head[8], count = get(V(enemyCount)) * ENEMY;
    unsigned h;
    char way = level < 0 ? 'd' : levels[level].way;
    FILE *f;

    head[0] = pictures;
    head[1] = calls;
    head[2] = running;
    head[3] = level;
    head[4] = inLevel;
    read(get(V(frameBuffer)), 64000);
    head[5] = number(memory, 64000);
    read(get(V(enemies)), count);
    head[6] = number(memory, count);
    head[7] = get(V(frameTime));
    fwrite(head, 4, 8, numbers);
    f = pictures == stop ? fopen("STOP.bin", "wb") : 0;
    for (i = 0; i < 2; i++) {
        read(parts[i].at, parts[i].size);
        for (j = 0; j < (int)parts[i].size; j += UNIT) {
            h = number(memory + j, UNIT);
            fwrite(&h, 4, 1, numbers);
        }
        if (f)
            fwrite(memory, 1, parts[i].size, f);
    }
    if (f) {
        fclose(f);
        TerminateProcess(program, 0);
    }
    pictures++;
    if (running == 1) {
        inLevel++;
        play(way);
    } else if (running == 2 && (way == 'b' || way == 'x')) {
        if (++waiting % 80 == 79) {                  /* a story, a briefing: Enter now and then */
            press(28);
            set(V(pressedKey), 13);
        }
    } else if (!running)
        inLevel = 0;
    set(clockAt, calls + 25 + pictures * 7919 % 60);
}

/* The next level, instead of the demo's */
void nextLevel(CONTEXT *c)
{
    DWORD n;
    char *name;

    level++;
    inLevel = waiting = 0;
    if (level >= levelCount) {
        TerminateProcess(program, 0);
        return;
    }
    name = levels[level].name;
    if (levels[level].way == 'b' || levels[level].way == 'x') {
        set(V(attractMode), 0);
        set(V(demoPlaying), 0);
        set(V(lastBriefing), 0);
    }
    if (name[0] != '-')
        WriteProcessMemory(program, (void *)get(c->Esp + 4), name, strlen(name) + 1, &n);
    fprintf(report, "level %s %c from picture %d\n", name, levels[level].way, pictures);
    fflush(report);
}

void readLists(char **argv)
{
    char line[200], kind, name[40];
    unsigned at, size;
    FILE *f = fopen(argv[2], "r");

    while (fgets(line, sizeof line, f))
        if (sscanf(line, "%c %39s %x %x", &kind, name, &at, &size) >= 3)
            if (kind == 'f') {
                strcpy(functions[functionCount].name, name);
                functions[functionCount++].at = at;
            } else if (kind == 'v') {
                strcpy(variables[variableCount].name, name);
                variables[variableCount++].at = at;
            } else {
                parts[kind == 'd'].at = at;
                parts[kind == 'd'].size = size;
            }
    fclose(f);
    f = fopen(argv[3], "r");
    while (fgets(line, sizeof line, f))
        if (sscanf(line, " %c %39s", &levels[levelCount].way, levels[levelCount].name) == 2)
            levelCount++;
    fclose(f);
}

/* Instead of timeGetTime: one more at each call. And a stop at the start of every function */
void begin(void)
{
    static unsigned char counter[] = { 0xff, 5, 0, 0, 0, 0, 0xa1, 0, 0, 0, 0, 0xc3 };     /* inc [at]; mov eax,[at]; ret */
    LPVOID (WINAPI *allocate)(HANDLE, LPVOID, DWORD, DWORD, DWORD);
    DWORD n;
    int i;

    allocate = (void *)GetProcAddress(GetModuleHandle("KERNEL32.DLL"), "VirtualAllocEx");   /* Visual C++ 2.2 does not know it */
    clockAt = (unsigned)allocate(program, 0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    *(unsigned *)(counter + 2) = *(unsigned *)(counter + 7) = clockAt;
    WriteProcessMemory(program, (void *)(clockAt + 16), counter, sizeof counter, &n);
    set(clockAt, 1000);
    if (!getenv("REALCLOCK"))
        set(find("timeGetTime"), clockAt + 16);
    for (i = 0; i < functionCount; i++) {
        functions[i].first = getByte(functions[i].at);
        setByte(functions[i].at, 0xcc);
    }
}

int main(int argc, char **argv)
{
    STARTUPINFO start;
    PROCESS_INFORMATION process;
    DEBUG_EVENT event;
    CONTEXT c;
    DWORD answer;
    EXCEPTION_RECORD *r;
    HANDLE thread;
    HWND dialog;
    char line[200];
    unsigned at;
    int i, begun = 0, again = -1, strange = 0;

    readLists(argv);
    memory = malloc(0x200000);
    sprintf(line, "%s.bin", argv[4]);
    numbers = fopen(line, "wb");
    sprintf(line, "%s.txt", argv[4]);
    report = fopen(line, "w");
    limit = atoi(argv[5]);
    if (argc > 6)
        stop = atoi(argv[6]);
    memset(&start, 0, sizeof start);
    start.cb = sizeof start;
    if (!CreateProcess(0, argv[1], 0, 0, FALSE, DEBUG_PROCESS | DEBUG_ONLY_THIS_PROCESS, 0, 0, &start, &process)) {
        printf("%s does not start: error %d\n", argv[1], GetLastError());
        return 1;
    }
    program = process.hProcess;
    for (;;) {
        for (i = 0; i < 1200 && !WaitForDebugEvent(&event, 500); i++) {
            dialog = FindWindow("#32770", 0);        /* nothing happens: it waits for somebody to press OK */
            if (dialog)
                PostMessage(dialog, WM_COMMAND, IDOK, 0);
        }
        if (i == 1200) {
            fprintf(report, "it stands still\n");
            TerminateProcess(program, 1);
            break;
        }
        answer = DBG_CONTINUE;
        switch (event.dwDebugEventCode) {
        case CREATE_PROCESS_DEBUG_EVENT:
            threads[threadCount] = event.u.CreateProcessInfo.hThread;
            threadIds[threadCount++] = event.dwThreadId;
            break;
        case CREATE_THREAD_DEBUG_EVENT:
            if (threadCount < 64) {
                threads[threadCount] = event.u.CreateThread.hThread;
                threadIds[threadCount++] = event.dwThreadId;
            }
            break;
        case EXIT_PROCESS_DEBUG_EVENT:
            fprintf(report, "end with %d after %d levels and %d pictures\n", event.u.ExitProcess.dwExitCode, level, pictures);
            goto end;
        case EXCEPTION_DEBUG_EVENT:
            r = &event.u.Exception.ExceptionRecord;
            at = (unsigned)r->ExceptionAddress;
            thread = 0;
            for (i = 0; i < threadCount; i++)
                if (threadIds[i] == event.dwThreadId)
                    thread = threads[i];
            if (r->ExceptionCode == EXCEPTION_SINGLE_STEP) {
                if (again >= 0)
                    setByte(functions[again].at, 0xcc);
                again = -1;
            } else if (r->ExceptionCode == EXCEPTION_BREAKPOINT && !begun) {
                begin();
                begun = 1;
            } else {
                for (i = 0; i < functionCount && functions[i].at != at; i++)
                    ;
                if (r->ExceptionCode != EXCEPTION_BREAKPOINT || i == functionCount) {
                    fprintf(report, "error %x at %x, picture %d\n", r->ExceptionCode, at, pictures);
                    answer = DBG_EXCEPTION_NOT_HANDLED;
                    if (++strange > 20)
                        TerminateProcess(program, 1);
                    break;
                }
                c.ContextFlags = CONTEXT_CONTROL;
                GetThreadContext(thread, &c);
                c.Eip = at;
                setByte(at, functions[i].first);
                if (!functions[i].seen++)
                    fprintf(report, "first %s picture %d\n", functions[i].name, pictures);
                if (i == KEY && !get(V(pressedKey)))
                    set(V(pressedKey), 'N');
                if (i == WISDOM || (i == SCORES && levels[level < 0 ? 0 : level].way != 'm')) {   /* dialogs: not shown */
                    c.Eip = get(c.Esp);
                    c.Esp += 4;
                    setByte(at, 0xcc);
                }
                if (i == PLAY)
                    nextLevel(&c);
                if (i == FLIP)
                    picture();
                if (i <= KEY) {                      /* one instruction, and then the stop is there again */
                    c.EFlags |= 0x100;
                    again = i;
                }
                c.ContextFlags = CONTEXT_CONTROL;
                SetThreadContext(thread, &c);
            }
        }
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, answer);
    }
end:
    for (i = 0; i < functionCount; i++)
        if (!functions[i].seen)
            fprintf(report, "never %s\n", functions[i].name);
    fclose(report);
    fclose(numbers);
    return 0;
}
