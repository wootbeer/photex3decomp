#include "game.h"
#include <sys/types.h>
#include <sys/stat.h>

/* declared by address */
int sub_49b40();

/* A file's size, in the .POD or on the disk */
int sub_2af10(char *directory, char *name)
{
    char path[80];
    struct stat st;
    int size;

    if (directory)
        sprintf(path, "%s\\%s", directory, name);
    else
        strcpy(path, name);
    size = sub_49b40(path);
    if (size != -1)
        return size;
    stat(path, &st);
    return st.st_size;
}
