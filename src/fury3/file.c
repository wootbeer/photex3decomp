#include <windows.h>
#include "game.h"

/* declared by address */
int stopTimer();
void waitNoKey();
void freeSoundDriver();
void quitWindow();

FILE *openInPod(char *path, char *mode);

void fatalError(char *format, ...)
{
    waitNoKey();
    textMode(format);
    freeSoundDriver();
    quitWindow();
    stopTimer();
    ExitProcess(1);
}

/* In the .POD, or on the disk */
FILE *openFile(char *directory, char *name, char *mode)
{
    char path[80];
    FILE *f;

    if (strlen(directory) == 0)
        strcpy(path, name);
    else
        sprintf(path, "%s\\%s", directory, name);
    if (*mode != 'w') {
        f = openInPod(path, mode);
        if (!f)
            f = fopen(path, mode);
    } else
        f = fopen(path, mode);
    return f;
}
