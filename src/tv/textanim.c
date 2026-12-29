#include "game.h"
#include "double.h"

/* Animated textures: the names the ground or the tunnel uses are changed in time */
typedef struct { char name[16]; int count, time, clock; char frames[8][16]; int texture; } TEXTUREANIM;
TEXTUREANIM textureAnims[64];
int textureAnimCount, unusedAnim[35];
typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern GROUNDTEXTURE tunnelTextureList[], groundTextureTable[];
extern int tunnelTextureCount, groundTextureCount, levelKind;

/* Finds the texture each of them changes */
void findAnimatedTextures(void)
{
    int i;
    GROUNDTEXTURE *texture;
    int j, found, *count;

    if (levelKind == 1) {
        texture = tunnelTextureList;
        count = &tunnelTextureCount;
    } else {
        texture = groundTextureTable;
        count = &groundTextureCount;
    }
    for (i = 0; i < textureAnimCount; i++) {
        found = -1;
        for (j = 0; j < *count; j++)
            if (strcmp(texture[j].name, textureAnims[i].name) == 0) {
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
        error("Unable to open tanim file");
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
        error("Unable to open tanim file");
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
    GROUNDTEXTURE *texture;

    if (levelKind == 1)
        texture = tunnelTextureList;
    else
        texture = groundTextureTable;
    for (i = 0; i < textureAnimCount; i++) {
        n = textureAnims[i].texture;
        if (n != -1)
            strcpy(texture[n].name, textureAnims[i].name);
    }
}

void animateTextures(void)
{
    int i, n, cycle;
    GROUNDTEXTURE *texture;
    TEXTUREANIM *anim;

    if (levelKind == 1)
        texture = tunnelTextureList;
    else
        texture = groundTextureTable;
    for (i = 0; i < textureAnimCount; i++) {
        anim = &textureAnims[i];
        n = anim->texture;
        if (n != -1) {
            cycle = anim->count * anim->time;
            anim->clock += frameTime;
            if (cycle < anim->clock)
                anim->clock -= cycle;
            strcpy(texture[n].name, anim->frames[anim->clock / anim->time]);
            texture[n].changed = 0;
        }
    }
}
