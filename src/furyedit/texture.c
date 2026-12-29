/* Fury3's texture.c. Changed in the editor: room for 128 small textures at first */
#include "game.h"

typedef struct { int part; char name[16]; void *data; int u, v; } TEXTURE;
typedef struct { int part, name[4]; unsigned char *data; int u, v; } PICTURE;

int cacheSize;

TEXTURE textures[576];

unsigned char textureRows[1024];

int smallTexture;

int largeCacheSize = 64, smallCacheSize = 128;
void *largeCacheMemory = 0, *smallCacheMemory = 0;
unsigned char *largeCache = 0, *smallCache = 0;
int nextSmall = 1, nextLarge = 0, unusedTexture = 0;

void initTexture(void)
{
    int i;

    if (physicalMemory < 9000000)
        smallCacheSize = 320;
    else
        smallCacheSize = 512;
    while ((smallCacheMemory = malloc((smallCacheSize << 12) + 65536)) == 0) {
        smallCacheSize /= 2;
        if (smallCacheSize < 128)
            error("Insufficient memory for texture maps.   If you are using Windows for Workgroups 3.11, "
                "see README for information on creating a swap file.");
    }
    if (!videoStarted)
        printf("Texture cache size : %d\n", smallCacheSize);
    if (!smallCacheMemory)
        error("Insufficient memory for texture maps.   If you are using Windows for Workgroups 3.11, "
                "see README for information on creating a swap file.");
    smallCache = (unsigned char *)((int)smallCacheMemory + 65536 & 0xffff0000);
    largeCacheSize = 0;
    if (textureResolution && bigMemory) {
        if (physicalMemory < 9000000)
            largeCacheSize = 40;
        else
            largeCacheSize = 64;
        largeCacheMemory = malloc((largeCacheSize << 16) + 65536);
        if (largeCacheMemory)
            largeCache = (unsigned char *)((int)largeCacheMemory + 65536 & 0xffff0000);
        else {
            bigMemory = 0;
            textureResolution = 0;
        }
    }
    cacheSize = smallCacheSize + largeCacheSize;
    for (i = 0; i < cacheSize; i++) {
        textures[i].name[0] = 0;
        textures[i].data = 0;
    }
}

void killTexture(void)
{
    int i;

    free(smallCacheMemory);
    smallCacheMemory = 0;
    if (largeCacheMemory) {
        free(largeCacheMemory);
        largeCacheMemory = 0;
    }
    for (i = 0; i < 576; i++) {
        textures[i].name[0] = 0;
        textures[i].data = 0;
    }
}

/* A texture without a palette of its own is made from the first one */
void recolorTexture(char *name, PICTURE *picture)
{
    if (!plainPalette && strcmp(name, "sky.raw")) {
        char s[80], *extension;
        FILE *f;

        strcpy(s, name);
        extension = strchr(s, '.');
        if (!extension)
            error("hose!");
        sprintf(extension, ".act");
        f = openFile("art", s, "rb");
        if (!f) {
            int i, j, x, y;
            unsigned char *to;

            to = picture->data;
            if (picture->part) {

                x = picture->u / 65536;
                y = picture->v / 65536;
                for (i = 0; i < 64; i++)
                    for (j = 0; j < 64; j++) {
                        to[(i + y) * 256 + x + j] = colorMap[to[(i + y) * 256 + x + j]];
                    }
            } else
                for (i = 0; i < 65536; i++)
                    to[i] = colorMap[to[i]];
        } else
            fclose(f);
    }
}

/* Loads a texture of 64 x 64 or of 256 x 256; one of 256 is made smaller if there is no memory for the large ones.
   Sixteen small ones share 64K. */
int loadTexture(char *name)
{
    int g, size, y;
    int b, row, r, j, i;
    FILE *f;
    int n;
    unsigned char *to;
    int x;

    size = fileSize("art", name);
    f = openFile("art", name, "rb");
    if (!f) {
        char s[80];

        sprintf(s, "Unable to load texture : %s", name);
        error(s);
    }
    if (size == 4096) {
        n = nextSmall;
        to = smallCache + ((n >> 2 << 14) + ((n & 3) << 6));
        for (row = 0; row < 64; row++) {
            fread(to, 1, 64, f);
            to += 256;
        }
        nextSmall++;
        if (nextSmall >= smallCacheSize)
            nextSmall = 1;
        textures[n].data = smallCache + (n >> 4 << 16);
        textures[n].u = (n & 3) << 22;
        textures[n].v = (n >> 2 & 3) << 22;
        textures[n].part = 1;
    } else if (largeCacheMemory) {
        n = nextLarge + smallCacheSize;
        to = largeCache + (nextLarge << 16);
        fread(to, 256, 256, f);
        nextLarge++;
        if (nextLarge >= largeCacheSize)
            nextLarge = 0;
        textures[n].data = to;
        textures[n].u = 0;
        textures[n].v = 0;
        textures[n].part = 0;
    } else {
        n = nextSmall;
        to = smallCache + (n >> 2 << 14) + ((n & 3) << 6);
        for (y = 0; y < 64; y++) {
            fread(textureRows, 256, 4, f);
            for (x = 0; x < 64; x++) {
                b = 0;
                g = 0;
                r = 0;
                for (j = 0; j < 4; j++)
                    for (i = 0; i < 4; i++) {
                        int pixel = textureRows[x * 4 + i + j * 256] * 3;

                        r += currentPalette[0][pixel];
                        g += currentPalette[0][pixel + 1];
                        b += currentPalette[0][pixel + 2];
                    }
                to[x] = colorTable[r / 128][g / 128][b / 128];
            }
            to += 256;
        }
        nextSmall++;
        if (nextSmall >= smallCacheSize)
            nextSmall = 1;
        textures[n].data = smallCache + (n >> 4 << 16);
        textures[n].u = (n & 3) << 22;
        textures[n].v = (n >> 2 & 3) << 22;
        textures[n].part = 1;
    }
    fclose(f);
    strcpy(textures[n].name, name);
    recolorTexture(name, (PICTURE *)&textures[n]);
    return n;
}

void resetLargeTextures(void)
{
    nextLarge = 0;
}

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *setTex(int *command)
{
    int i;

    if (command[1] == -1) {
        i = nextSmall;
        nextSmall = 0;
        command[1] = loadTexture((char *)(command + 2)) + 1;
        nextSmall = i;
    }
again:
    if (!command[1]) {
        for (i = 0; i < cacheSize; i++)
            if (strcmp((char *)(command + 2), textures[i].name) == 0) {
                command[1] = i + 1;
                break;
            }
    } else if (strcmp((char *)(command + 2), textures[command[1] - 1].name)) {
        command[1] = 0;
        goto again;
    }
    if (!command[1])
        command[1] = loadTexture((char *)(command + 2)) + 1;
    texturePage = textures[command[1] - 1].data;
    textureU = textures[command[1] - 1].u;
    textureV = textures[command[1] - 1].v;
    smallTexture = textures[command[1] - 1].part;
    return command + 6;
}

/* Pictures of 64 x 64 in one of 256 x 256: textureU and textureV say which */
void scaleTextureCorners(void)
{
    int i;
    VERTEX *corner;

    if (smallTexture) {
        corner = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            corner->texture[0] = corner->texture[0] / 4 + textureU;
            corner->texture[1] = corner->texture[1] / 4 + textureV;
            corner++;
        }
    }
}
