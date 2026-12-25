#include "game.h"

/* Animated textures: the names the ground or the tunnel uses are changed in time */
typedef struct { char name[16]; int count, time, clock; char frames[8][16]; int texture; } TEXTUREANIM;
extern TEXTUREANIM textureAnims[64];
typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
void writeTextureAnim(char *name);
void restoreTextures(void);
void animateTextures(void);

extern GROUNDTEXTURE tunnelTextureList[], groundTextureTable[];
extern int tunnelTextureCount, groundTextureCount, textureAnimCount, inTunnel;

/* Finds the texture each of them changes */
void findAnimatedTextures(void)
{
    int i;
    GROUNDTEXTURE *p;
    int j, found, *count;

    if (inTunnel == 1) {
        p = tunnelTextureList;
        count = &tunnelTextureCount;
    } else {
        p = groundTextureTable;
        count = &groundTextureCount;
    }
    for (i = 0; i < textureAnimCount; i++) {
        found = -1;
        for (j = 0; j < *count; j++)
            if (strcmp(p[j].name, textureAnims[i].name) == 0) {
                found = j;
                break;
            }
        textureAnims[i].texture = found;
    }
}

void readTextureAnim(char *name)
{
    int i, j;
    FILE *f = openFile("data", name, "rt");

    if (!f)
        fatalError("Unable to open tanim file");
    fscanf(f, "%d\n", &textureAnimCount);
    for (i = 0; i < textureAnimCount; i++) {
        fscanf(f, "%s\n", textureAnims[i].name);
        fscanf(f, "%d,%d\n", &textureAnims[i].count, &textureAnims[i].time);
        for (j = 0; j < textureAnims[i].count; j++)
            fscanf(f, "%s\n", textureAnims[i].frames[j]);
    }
    fclose(f);
    findAnimatedTextures();
}

void writeTextureAnim(char *name)
{
    int i, j;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to open tanim file");
    fprintf(f, "%d\n", textureAnimCount);
    for (i = 0; i < textureAnimCount; i++) {
        fprintf(f, "%s\n", textureAnims[i].name);
        fprintf(f, "%d,%d\n", textureAnims[i].count, textureAnims[i].time);
        for (j = 0; j < textureAnims[i].count; j++)
            fprintf(f, "%s\n", textureAnims[i].frames[j]);
    }
    fclose(f);
}

/* Puts the first names back */
void restoreTextures(void)
{
    int i, n;
    GROUNDTEXTURE *p;

    if (inTunnel == 1)
        p = tunnelTextureList;
    else
        p = groundTextureTable;
    for (i = 0; i < textureAnimCount; i++) {
        n = textureAnims[i].texture;
        if (n != -1)
            strcpy(p[n].name, textureAnims[i].name);
    }
}

void animateTextures(void)
{
    int i, n, all;
    GROUNDTEXTURE *p;
    TEXTUREANIM *t;

    if (inTunnel == 1)
        p = tunnelTextureList;
    else
        p = groundTextureTable;
    for (i = 0; i < textureAnimCount; i++) {
        t = &textureAnims[i];
        n = t->texture;
        if (n != -1) {
            all = t->count * t->time;
            t->clock += frameTime;
            if (all < t->clock)
                t->clock -= all;
            strcpy(p[n].name, t->frames[t->clock / t->time]);
            p[n].changed = 0;
        }
    }
}
