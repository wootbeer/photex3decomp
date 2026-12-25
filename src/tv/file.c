#include "game.h"
#include <malloc.h>

/* declared by address */
int stopTimer();
void waitNoKey();

FILE *openPodFile(char *path, char *mode);

void breakpoint(void);
#pragma aux breakpoint = "int 3";

void fatalError(char *format, ...)
{
    waitNoKey();
    textMode();
    stopTimer();
    printf("Performing heap check...");
    switch (_heapchk()) {
    case _HEAPOK:
        printf("Heap is ok\n");
        break;
    case _HEAPEMPTY:
        printf("Heap is empty\n");
        break;
    case _HEAPBADBEGIN:
        printf("Heap has bad begin\n");
        break;
    case _HEAPBADNODE:
        printf("Heap has bad node\n");
        break;
    }
    breakpoint();
    printf("ERROR : %s\n", format);
    printf("Press any key to return to caller...\n");
    readKey();
    exit(1);
}

/* In the .POD, or on the disk */
FILE *openFile(char *directory, char *name, char *mode)
{
    char path[80];
    FILE *f;
    int c;

    if (strlen(directory) == 0)
        strcpy(path, name);
    else
        sprintf(path, "%s\\%s", directory, name);
    c = *mode;
    if (c != 'w') {
        f = openPodFile(path, mode);
        if (f)
            return f;
    }
    return fopen(path, mode);
}
