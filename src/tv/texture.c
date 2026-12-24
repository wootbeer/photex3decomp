#include "game.h"

/* declared by address */
extern int D_64e8c, D_67770, D_7ceec, D_7cf0c, D_81c34, D_81c38;
int loadTexture();

typedef struct { int part; char name[16]; void *data; int u, v; } TEXTURE;
extern TEXTURE D_7d434[576];
extern void *D_7cfa4;
extern void *D_64e80, *D_64e7c;

typedef struct { int small, unknown[4]; unsigned char *data; int x, y; } PICTURE;
extern unsigned char D_95d24[256];

void freeTextureCache(void)
{
    int i;

    free(D_64e80);
    D_64e80 = 0;
    if (D_64e7c) {
        free(D_64e7c);
        D_64e7c = 0;
    }
    for (i = 0; i < 576; i++) {
        D_7d434[i].name[0] = 0;
        D_7d434[i].data = 0;
    }
}

/* A texture without a palette of its own is made from the first one */
void sub_10250(char *name, PICTURE *t)
{
    char s[80], *p;
    unsigned char *to;
    int i, j, x, y;
    FILE *f;

    if (!D_67770 && strcmp(name, "sky.raw")) {
        strcpy(s, name);
        p = strchr(s, '.');
        if (!p)
            fatalError("hose!");
        sprintf(p, ".act");
        f = openFile("art", s, "rb");
        if (!f) {
            to = t->data;
            if (t->small) {
                x = t->x / 65536;
                y = t->y / 65536;
                for (i = 0; i < 64; i++)
                    for (j = 0; j < 64; j++)
                        to[(i + y) * 256 + x + j] = D_95d24[to[(i + y) * 256 + x + j]];
            } else
                for (i = 0; i < 65536; i++)
                    to[i] = D_95d24[to[i]];
        } else
            fclose(f);
    }
}

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *sub_107a0(int *p)
{
    int i;

    if (p[1] == -1) {
        D_64e8c = 0;
        p[1] = loadTexture((char *)(p + 2)) + 1;
    }
again:
    if (p[1]) {
        if (strcmp((char *)(p + 2), D_7d434[p[1] - 1].name)) {
            p[1] = 0;
            goto again;
        }
    } else
        for (i = 0; i < D_81c34; i++)
            if (strcmp((char *)(p + 2), D_7d434[i].name) == 0) {
                p[1] = i + 1;
                break;
            }
    if (!p[1])
        p[1] = loadTexture((char *)(p + 2)) + 1;
    D_7cfa4 = D_7d434[p[1] - 1].data;
    D_7cf0c = D_7d434[p[1] - 1].u;
    D_7ceec = D_7d434[p[1] - 1].v;
    D_81c38 = D_7d434[p[1] - 1].part;
    return p + 6;
}
