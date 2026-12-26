#include <windows.h>
#include <direct.h>
#include "game.h"
#undef toupper

typedef struct { char name[32]; int size, offset; } PODFILE;
typedef struct { char name[80]; int count; char title[80]; PODFILE *files; } VOLUME;

int toupper(int);
extern HWND window;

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
        fatalError("Unable to open .POD file.  Verify that the Fury3 CD is inserted in the drive.  Or try re-installing Fury3.");
    v = &pods[podCount];
    podCount++;
    strcpy(v->name, name);
    fread(&v->count, 1, 84, f);
    n = v->count;
    v->files = malloc(n * sizeof(PODFILE));
    fread(v->files, n, sizeof(PODFILE), f);
    fclose(f);
}

void initPod(void)
{
    char s[80];
    int i, n;
    FILE *f;

    f = fopen("pod.ini", "rt");
    if (!f) {
        mountPod(startupPodName);
        mountPod(gamePodName);
    } else {
        fscanf(f, "%d\n", &n);
        for (i = 0; i < n; i++) {
            fscanf(f, "%s\n", s);
            mountPod(s);
        }
        fclose(f);
    }
    mkdir("data");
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
    char *p;
    int found;
    FILE *f;
    int j;
    int i;

    p = name;
    for (i = 0; i < strlen(p); i++)
        p[i] = toupper(p[i]);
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
        while (!(f = fopen(pods[j].name, mode))) {
            if (fullScreen)
                toggleFullScreenMode();
            if (MessageBox(window, "The Fury3 CD is not correctly inserted.  Press OK to try again.  Press Cancel to quit.",
                programName, MB_OKCANCEL | MB_ICONEXCLAMATION | MB_SYSTEMMODAL) != IDOK)
                fatalError("Unable to open .POD file.  Check to make sure that the CD is in.  Or try re-installing.");
        }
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
