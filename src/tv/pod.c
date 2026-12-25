#include "game.h"
#include <direct.h>

/* declared by address */
extern int D_68a08;

extern struct { void *data; int unknown[25]; } D_112dc8[];

typedef struct { char name[32]; int size, offset; } PODFILE;
typedef struct { char name[16]; int count; char title[80]; PODFILE *files; } VOLUME;
extern VOLUME D_112d64[];

/* A volume: files packed together */
void sub_49880(char *name)
{
    VOLUME *v;
    FILE *f;
    int n;

    printf("Mounting volume : %s\n", name);
    f = fopen(name, "rb");
    if (!f)
        fatalError("Unable to mount .POD");
    v = &D_112d64[D_68a08];
    D_68a08++;
    strcpy(v->name, name);
    fread(&v->count, 1, 84, f);
    n = v->count;
    v->files = malloc(n * sizeof(PODFILE));
    fread(v->files, n, sizeof(PODFILE), f);
    fclose(f);
}

void sub_49940(void)
{
    char s[80];
    int i, n;
    FILE *f;
    DIR *d;
    struct dirent *e;

    printf("Mounting .POD volumes...\n");
    D_68a08 = 0;
    f = fopen("pod.ini", "rt");
    if (f) {
        fscanf(f, "%d\n", &n);
        for (i = 0; i < n; i++) {
            fscanf(f, "%s\n", s);
            sub_49880(s);
        }
        fclose(f);
    } else {
        d = opendir("*.pod");
        if (d) {
            while ((e = readdir(d)) != 0)
                sub_49880(e->d_name);
            closedir(d);
        }
    }
}

void sub_49a00(void)
{
    int i;

    for (i = 0; i < D_68a08; i++) {
        free(D_112dc8[i].data);
        D_112dc8[i].data = 0;
    }
}

/* Opens a file inside a volume */
FILE *sub_49a40(char *name, char *mode)
{
    int j;
    FILE *f;
    int found;
    int i;

    for (i = 0; i < strlen(name); i++)
        name[i] = toupper(name[i]);
    found = -1;
    for (j = 0; j < D_68a08; j++) {
        for (i = 0; i < D_112d64[j].count; i++)
            if (!strcmp(D_112d64[j].files[i].name, name)) {
                found = D_112d64[j].files[i].offset;
                break;
            }
        if (found != -1)
            break;
    }
    if (found == -1)
        f = 0;
    else {
        f = fopen(D_112d64[j].name, mode);
        fseek(f, found, 0);
    }
    return f;
}

/* The size of a file inside a volume */
int sub_49b40(char *name)
{
    int i, j, found;

    for (i = 0; i < strlen(name); i++)
        name[i] = toupper(name[i]);
    found = -1;
    for (j = 0; j < D_68a08; j++) {
        for (i = 0; i < D_112d64[j].count; i++)
            if (!strcmp(D_112d64[j].files[i].name, name)) {
                found = D_112d64[j].files[i].offset;
                break;
            }
        if (found != -1)
            break;
    }
    if (found == -1)
        return -1;
    return D_112d64[j].files[i].size;
}
