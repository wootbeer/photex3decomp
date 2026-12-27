#include "game.h"

extern int *targetModel;

#define LOAD_TEXTURE(file) \
    texture.id = 0; \
    strcpy(texture.name, file); \
    setTex(&texture);

/* The textures that come with the ship */
void loadShadowTextures(void)
{
    TEXTURENAME texture;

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
