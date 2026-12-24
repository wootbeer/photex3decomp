#include "game.h"

typedef struct { char name[16]; void *data; int unknown[3]; } TEXTURE;
extern TEXTURE D_7d438[576];
extern void *D_64e80, *D_64e7c;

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
        D_7d438[i].name[0] = 0;
        D_7d438[i].data = 0;
    }
}
