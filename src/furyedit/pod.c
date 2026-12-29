/* As in Fury3, but the editor has its own list of pods, makes the directories it writes to, and can go through the files in the pods */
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

int podHasFile(char *name)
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
    return found >= 0 ? 1 : 0;
}

/* A volume: files packed together */
void mountPod(char *name)
{
    VOLUME *volume;
    FILE *f;
    int n;

    f = fopen(name, "rb");
    if (!f)
        error("Unable to open .POD file.  Verify that the Fury3 CD is inserted in the drive.  Or try re-installing Fury3.");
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

    f = fopen("editpod.ini", "rt");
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
    mkdir("custom");
    mkdir("fog");
    mkdir("levels");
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
    char *letters;
    int found;
    FILE *f;
    int j;
    int i;

    letters = name;
    for (i = 0; i < strlen(letters); i++)
        letters[i] = toupper(letters[i]);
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
                error("Unable to open .POD file.  Check to make sure that the CD is in.  Or try re-installing.");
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

/* Goes through the files of a directory with an extension. The place, 0 at first, holds the pod and the number of the next file */
int nextPodFile(char *name, char *directory, char *extension, unsigned *place)
{
    int i, pod, file, found, n;
    char ending[12], folder[20], whole[32], *part;

    found = 0;
    for (i = 0; i < strlen(directory); i++)
        directory[i] = toupper(directory[i]);
    for (i = 0; i < strlen(extension); i++)
        extension[i] = toupper(extension[i]);
    file = *place & 0xffff;
    pod = *place >> 16;
    for (; pod < podCount; pod++) {
        for (i = file; i < pods[pod].count; i++) {
            strcpy(whole, pods[pod].files[i].name);
            part = strchr(whole, '\\');
            if (part) {
                n = part - whole;
                strncpy(folder, whole, n);
                folder[n] = 0;
            } else
                folder[0] = 0;
            part = strrchr(whole, '.');
            if (part)
                strcpy(ending, part + 1);
            else
                ending[0] = 0;
            if (!strcmp(folder, directory) && !strcmp(ending, extension)) {
                found = 1;
                *place = (pod << 16) + i + 1;
                part = strchr(whole, '\\');
                if (part)
                    strcpy(name, part + 1);
                else
                    strcpy(name, whole);
                break;
            }
        }
        if (i >= pods[pod].count) {
            file = 0;
            *place = pod + 1 << 16;
        }
        if (found)
            break;
    }
    return found;
}
