#include "game.h"

extern int *targetModel;

#define LOAD_TEXTURE(file) \
    t.id = 0; \
    strcpy(t.name, file); \
    setTex(&t);

/* The textures that come with the ship */
void loadShadowTextures(void)
{
    TEXTURENAME t;

    loadModelTextures(shipModel);
    loadModelTextures(targetModel);
    LOAD_TEXTURE("SHADOW.RAW")
    LOAD_TEXTURE("sheild0.raw")
    LOAD_TEXTURE("sheild1.raw")
    LOAD_TEXTURE("sheild2.raw")
    LOAD_TEXTURE("sheild3.raw")
}

void initShadows(void)
{
}

void freeShadows(void)
{
}
