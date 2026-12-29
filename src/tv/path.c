#include "game.h"
#include <sys/types.h>
#include <sys/stat.h>

/* declared by address */
int podFileLength();

/* A file's size, in the .POD or on the disk */
int fileSize(char *directory, char *name)
{
    char path[80];
    struct stat status;
    int size;

    if (directory)
        sprintf(path, "%s\\%s", directory, name);
    else
        strcpy(path, name);
    size = podFileLength(path);
    if (size != -1)
        return size;
    stat(path, &status);
    return status.st_size;
}
