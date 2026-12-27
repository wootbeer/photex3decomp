#include "game.h"

/* Animated textures: the names the ground or the tunnel uses are changed in time */
typedef struct { char name[16]; int count, time, clock; char frames[8][16]; int texture; } TEXTUREANIM;

TEXTUREANIM textureAnims[64];
int textureAnimCount;

/* Finds the texture each of them changes */
void findAnimatedTextures(void)
{
    int i;
    GROUNDTEXTURE *p = groundTextures;
    int j, found, *count = &groundTextureCount;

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
    TEXTURENAME texture;
    int j, i;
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
    for (i = 0; i < textureAnimCount; i++)
        for (j = 0; j < textureAnims[i].count; j++) {
            strcpy(texture.name, textureAnims[i].frames[j]);
            texture.id = 0;
            setTex(&texture);
        }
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
    GROUNDTEXTURE *p = groundTextures;

    for (i = 0; i < textureAnimCount; i++) {
        n = textureAnims[i].texture;
        if (n != -1)
            strcpy(p[n].name, textureAnims[i].name);
    }
}

void animateTextures(void)
{
    int i, n, all;
    TEXTUREANIM *anim;

    for (i = 0; i < textureAnimCount; i++) {
        anim = &textureAnims[i];
        n = anim->texture;
        if (n != -1) {
            all = anim->count * anim->time;
            anim->clock += frameTime;
            if (all <= anim->clock)
                anim->clock -= all;
            all = anim->clock / anim->time;
            if (anim->count)
                all %= anim->count;
            strcpy(groundTextures[n].name, anim->frames[all]);
            groundTextures[n].changed = 0;
        }
    }
}

/* All pictures of them in the texture cache */
void loadAnimatedTextures(void)
{
    int i, j;
    TEXTUREANIM *anim;
    TEXTURENAME texture;

    for (i = 0; i < textureAnimCount; i++) {
        anim = &textureAnims[i];
        for (j = 0; j < anim->count; j++) {
            texture.id = 0;
            strcpy(texture.name, anim->frames[j]);
            setTex(&texture);
        }
    }
}
