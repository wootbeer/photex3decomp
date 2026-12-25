#include "game.h"
#include <direct.h>

/* declared by address */
extern int podCount;

extern struct { void *data; int unknown[25]; } podFiles[];

typedef struct { char name[32]; int size, offset; } PODFILE;
typedef struct { char name[16]; int count; char title[80]; PODFILE *files; } VOLUME;
extern VOLUME pods[];

/* A volume: files packed together */
void mountPod(char *name)
{
    VOLUME *v;
    FILE *f;
    int n;

    printf("Mounting volume : %s\n", name);
    f = fopen(name, "rb");
    if (!f)
        fatalError("Unable to mount .POD");
    v = &pods[podCount];
    podCount++;
    strcpy(v->name, name);
    fread(&v->count, 1, 84, f);
    n = v->count;
    v->files = malloc(n * sizeof(PODFILE));
    fread(v->files, n, sizeof(PODFILE), f);
    fclose(f);
}

void mountPods(void)
{
    char s[80];
    int i, n;
    FILE *f;
    DIR *d;
    struct dirent *e;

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
        d = opendir("*.pod");
        if (d) {
            while ((e = readdir(d)) != 0)
                mountPod(e->d_name);
            closedir(d);
        }
    }
}

void unmountPods(void)
{
    int i;

    for (i = 0; i < podCount; i++) {
        free(podFiles[i].data);
        podFiles[i].data = 0;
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
