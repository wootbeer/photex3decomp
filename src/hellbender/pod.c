#include <windows.h>
#include "game.h"
#undef toupper

typedef struct { char name[32]; int size, offset; } PODFILE;
typedef struct { char name[80]; int count; char title[80]; PODFILE *files; } VOLUME;

int toupper(int);

VOLUME pods[16];
int podCount = 0;

/* A volume: files packed together */
void mountPod(char *name)
{
    VOLUME *v;
    FILE *f;
    int n;

    f = fopen(name, "rb");
    if (!f)
        noPodFile();
    v = &pods[podCount];
    podCount++;
    if (podCount >= 16)
        fatalError("Too many .POD files at once!");
    strcpy(v->name, name);
    fread(&v->count, 1, 84, f);
    n = v->count;
    v->files = malloc(n * sizeof(PODFILE));
    fread(v->files, n, sizeof(PODFILE), f);
    fclose(f);
}

void unmountPod(char *name)
{
    int i;

    for (i = 0; i < podCount; i++)
        if (strcmp(pods[i].name, name) == 0)
            break;
    if (i != podCount) {
        free(pods[i].files);
        pods[i].files = 0;
        for (; i < podCount - 1; i++)
            pods[i] = pods[i + 1];
        podCount--;
        forgetTextures();
    }
}

void mountPods(void)
{
    if (!podCount)
        mountPodList();
}

void unmountPods(void)
{
    int i;

    for (i = 0; i < podCount; i++) {
        free(pods[i].files);
        pods[i].files = 0;
    }
}

/* Opens a file inside a volume */
FILE *openPodFile(char *name, char *mode)
{
    int j;
    FILE *f;
    int found;
    int i;

    for (i = 0; i < strlen(name); i++)
        name[i] = toupper(name[i]);
    found = -1;
    for (j = 0; j < podCount; j++) {
        for (i = 0; i < pods[j].count; i++)
            if (!strcmp(pods[j].files[i].name, name)) {
                found = pods[j].files[i].offset;
                break;
            }
        if (found != -1)
            break;
    }
    if (found == -1)
        f = 0;
    else {
        f = fopen(pods[j].name, mode);
        if (!f) {
            char s[256];

            sprintf(s, "Unable to open POD file : %s", pods[j].name);
            fatalError(s);
        }
        fseek(f, found, 0);
    }
    return f;
}

/* The size of a file inside a volume */
int podFileSize(char *name)
{
    int i, j, found;

    for (j = 0; j < strlen(name); j++)
        name[j] = toupper(name[j]);
    found = -1;
    for (j = 0; j < podCount; j++) {
        for (i = 0; i < pods[j].count; i++)
            if (!strcmp(pods[j].files[i].name, name)) {
                found = pods[j].files[i].offset;
                break;
            }
        if (found != -1)
            break;
    }
    if (found == -1)
        return -1;
    return pods[j].files[i].size;
}

/* Puts the names of all files with this ending into a list, each in size characters. Returns how many */
int listPodFiles(char *ending, char *list, int most, int size)
{
    int i, j, k, n, count;
    char s[32];

    count = 0;
    n = strlen(ending);
    for (i = 0; i < n; i++)
        ending[i] = toupper(ending[i]);
    for (j = 0; j < podCount; j++)
        for (k = 0; k < pods[j].count; k++) {
            strcpy(s, pods[j].files[k].name + strlen(pods[j].files[k].name) - n);
            if (strcmp(s, ending) == 0) {
                count++;
                if (count <= most)
                    strncpy(list + (count - 1) * size, pods[j].files[k].name, size - 1);
            }
        }
    return count;
}
