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

    printf("Mounting volume : %s\n", name);
    f = fopen(name, "rb");
    if (!f)
        fatalError("Unable to mount .POD");
    v = &D_112d64[D_68a08];
    D_68a08++;
    strcpy(v->name, name);
    fread(&v->count, 1, 84, f);
    v->files = malloc(v->count * sizeof(PODFILE));
    fread(v->files, v->count, sizeof(PODFILE), f);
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
