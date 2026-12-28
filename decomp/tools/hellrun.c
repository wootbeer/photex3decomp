/* The debugger's half of hellrun.py: starts a program, stops it where it is told to and does what the lines on its input say.

   hellrun PROGRAM
   b AT             stop there each time               o AT             note once that it came there (told with the next stop)
   r AT SIZE        SIZE bytes of its memory           w AT BYTES       the bytes in hexadecimal go there
   j AT N           on from AT, N bytes off the stack  a                4096 bytes of new memory: its address
   m MESSAGE W L    the message to its window          d ID             the button ID of the dialog in front
   s ID MESSAGE W L the message to the control ID of the dialog in front, however deep; ID 0: to the dialog itself
   c                on, until something happens. Answer: "stop AT ESP", "error CODE AT", "quiet" (for a while nothing), "end CODE"
   k                ends it
   What the answer to r is has no line around it; all others are lines. */
#include <windows.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct { unsigned at; unsigned char first; char once, put; } stops[8000];
int stopCount, onceCount;
unsigned once[8000];
HANDLE program, threads[64], thread;
DWORD threadIds[64], programId;
int threadCount;
unsigned char memory[0x100000];

void setByte(unsigned at, int v)
{
    unsigned char c = v;
    DWORD n;

    WriteProcessMemory(program, (void *)at, &c, 1, &n);
    FlushInstructionCache(program, (void *)at, 1);
}

void addStop(unsigned at, int once)
{
    DWORD n;
    int i;

    for (i = 0; i < stopCount; i++)
        if (stops[i].at == at) {                     /* one that is known already */
            stops[i].once = once;
            stops[i].put = 1;
            setByte(at, 0xcc);
            return;
        }
    stops[stopCount].at = at;
    stops[stopCount].once = once;
    stops[stopCount].put = 1;
    ReadProcessMemory(program, (void *)at, &stops[stopCount++].first, 1, &n);
    setByte(at, 0xcc);
}

BOOL CALLBACK findWindow(HWND window, LPARAM found)
{
    DWORD id;
    char name[40];

    GetWindowThreadProcessId(window, &id);
    GetClassName(window, name, sizeof name);
    if (id == programId && IsWindowVisible(window) && !strcmp(name, "#32770")) {
        if (!((HWND *)found)[0] && IsWindowEnabled(window))      /* from the front to the back */
            ((HWND *)found)[0] = window;
    }
    else if (id == programId && GetMenu(window))
        ((HWND *)found)[1] = window;
    return TRUE;
}

int wantedId;

BOOL CALLBACK findControl(HWND window, LPARAM found)
{
    if (GetDlgCtrlID(window) == wantedId && IsWindowVisible(window))
        *(HWND *)found = window;
    return TRUE;
}

/* Until c or k. 0: end */
int serve(void)
{
    static char line[70000];
    unsigned at, size, v;
    int a, b, i;
    DWORD n;
    HWND found[2];
    CONTEXT c;
    LPVOID (WINAPI *allocate)(HANDLE, LPVOID, DWORD, DWORD, DWORD);

    fflush(stdout);
    while (fgets(line, sizeof line, stdin)) {
        switch (line[0]) {
        case 'b':
        case 'o':
            sscanf(line + 1, "%x", &at);
            addStop(at, line[0] == 'o');
            break;
        case 'r':
            sscanf(line + 1, "%x %x", &at, &size);
            while (size) {
                v = size < sizeof memory ? size : sizeof memory;
                memset(memory, 0, v);
                ReadProcessMemory(program, (void *)at, memory, v, &n);
                fwrite(memory, 1, v, stdout);
                at += v;
                size -= v;
            }
            fflush(stdout);
            break;
        case 'w':
            sscanf(line + 1, "%x %n", &at, &i);
            for (size = 0; sscanf(line + 1 + i + 2 * size, "%2x", &v) == 1; size++)
                memory[size] = v;
            WriteProcessMemory(program, (void *)at, memory, size, &n);
            break;
        case 'a':                                    /* Visual C++ 2.2 does not know it */
            allocate = (void *)GetProcAddress(GetModuleHandle("KERNEL32.DLL"), "VirtualAllocEx");
            printf("%x\n", allocate(program, 0, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            fflush(stdout);
            break;
        case 'j':
            sscanf(line + 1, "%x %x", &at, &size);
            c.ContextFlags = CONTEXT_CONTROL;
            GetThreadContext(thread, &c);
            c.Eip = at;
            c.Esp += size;
            SetThreadContext(thread, &c);
            break;
        case 'm':
        case 'd':
            found[0] = found[1] = 0;
            EnumWindows(findWindow, (LPARAM)found);
            sscanf(line + 1, "%x %x %x", &v, &a, &b);
            if (line[0] == 'd')
                PostMessage(found[0], WM_COMMAND, v, (LPARAM)GetDlgItem(found[0], v));
            else
                PostMessage(found[1], v, a, b);
            break;
        case 's':
            found[0] = found[1] = 0;
            EnumWindows(findWindow, (LPARAM)found);
            sscanf(line + 1, "%x %x %x %x", &wantedId, &v, &a, &b);
            found[1] = 0;
            if (wantedId)
                EnumChildWindows(found[0], findControl, (LPARAM)&found[1]);
            else
                found[1] = found[0];
            if (found[0] && found[1])
                PostMessage(found[1], v, a, b);
            break;
        case 'c':
            return 1;
        case 'k':
            TerminateProcess(program, 0);
            return 1;
        }
    }
    TerminateProcess(program, 0);
    return 0;
}

int main(int argc, char **argv)
{
    STARTUPINFO start;
    PROCESS_INFORMATION process;
    DEBUG_EVENT event;
    CONTEXT c;
    DWORD answer;
    EXCEPTION_RECORD *r;
    unsigned at;
    int i, begun = 0, again = -1;

    _setmode(1, 0x8000);
    memset(&start, 0, sizeof start);
    start.cb = sizeof start;
    if (!CreateProcess(0, argv[1], 0, 0, FALSE, DEBUG_PROCESS | DEBUG_ONLY_THIS_PROCESS, 0, 0, &start, &process)) {
        printf("end %d\n", GetLastError());
        return 1;
    }
    program = process.hProcess;
    programId = process.dwProcessId;
    for (;;) {
        if (!WaitForDebugEvent(&event, 1500)) {
            printf("quiet\n");
            if (!serve())
                return 0;
            continue;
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
            for (i = 0; i < onceCount; i++)
                printf("once %x\n", once[i]);
            printf("end %x\n", event.u.ExitProcess.dwExitCode);
            fflush(stdout);
            return 0;
        case EXCEPTION_DEBUG_EVENT:
            r = &event.u.Exception.ExceptionRecord;
            at = (unsigned)r->ExceptionAddress;
            thread = 0;
            for (i = 0; i < threadCount; i++)
                if (threadIds[i] == event.dwThreadId)
                    thread = threads[i];
            if (r->ExceptionCode == EXCEPTION_SINGLE_STEP) {
                if (again >= 0)
                    setByte(stops[again].at, 0xcc);
                again = -1;
                break;
            }
            for (i = 0; i < stopCount && stops[i].at != at; i++)
                ;
            if (r->ExceptionCode == EXCEPTION_BREAKPOINT && (!begun || i < stopCount)) {
                c.ContextFlags = CONTEXT_CONTROL;
                GetThreadContext(thread, &c);
                if (begun) {
                    c.Eip = at;
                    if (stops[i].put)
                        setByte(at, stops[i].first);
                    if (!stops[i].once) {            /* one instruction, and then the stop is there again */
                        c.EFlags |= 0x100;
                        again = i;
                    } else
                        stops[i].put = 0;
                    SetThreadContext(thread, &c);
                    if (stops[i].once) {
                        once[onceCount++] = at;
                        break;
                    }
                }
                begun = 1;
            } else
                answer = DBG_EXCEPTION_NOT_HANDLED;
            for (i = 0; i < onceCount; i++)
                printf("once %x\n", once[i]);
            onceCount = 0;
            if (answer == DBG_CONTINUE)
                printf("stop %x %x\n", at, c.Esp);
            else
                printf("error %x %x\n", r->ExceptionCode, at);
            if (!serve())
                return 0;
        }
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, answer);
    }
}
