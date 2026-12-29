#include "game.h"
#include "double.h"
#include <direct.h>


typedef struct { char name[32]; int size, offset; } PODFILE;
typedef struct { char name[16]; int count; char title[80]; PODFILE *files; } VOLUME;
VOLUME pods[16];

int podCount = 0;
char *podNames[2] = { "startup.pod", "share.pod" };

/* A volume: files packed together */
void mountPod(char *name)
{
    VOLUME *volume;
    FILE *f;
    int n;

    printf("Mounting volume : %s\n", name);
    f = fopen(name, "rb");
    if (!f)
        error("Unable to mount .POD");
    volume = &pods[podCount];
    podCount++;
    strcpy(volume->name, name);
    fread(&volume->count, 1, 84, f);
    n = volume->count;
    volume->files = malloc(n * sizeof(PODFILE));
    fread(volume->files, n, sizeof(PODFILE), f);
    fclose(f);
}

void initPod(void)
{
    char s[80];
    int i, n;
    FILE *f;
    DIR *directory;
    struct dirent *entry;

    printf("Mounting .POD volumes...\n");
    podCount = 0;
    f = fopen("pod.ini", "rt");
    if (f) {
        fscanf(f, "%d\n", &n);
        for (i = 0; i < n; i++) {
            fscanf(f, "%s\n", s);
            mountPod(s);
        }
        fclose(f);
    } else {
        directory = opendir("*.pod");
        if (directory) {
            while ((entry = readdir(directory)) != 0)
                mountPod(entry->d_name);
            closedir(directory);
        }
    }
}

void killPod(void)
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
        fseek(f, found, 0);
    }
    return f;
}

/* The size of a file inside a volume */
int podFileLength(char *name)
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
