#include "game.h"
/* declared by address */
extern int videoStarted, plainPalette, freeMemory, textureV, textureU, clippedCornerCount;

typedef struct { int part; char name[16]; void *data; int u, v; } TEXTURE;
TEXTURE textures[576];
int smallTexture;
extern void *texturePage;

extern VERTEX clippedFace[];
typedef struct { int part, name[4]; unsigned char *data; int u, v; } PICTURE;
extern unsigned char colorMap[256];
extern unsigned char colorTable[32][32][32], currentPalette[256][3];

int fileSize(char *, char *);

int bigMemory = 0, largeCacheSize = 64, smallCacheSize = 512;
void *largeCacheMemory = 0;
void *smallCacheMemory = 0;
unsigned char *largeCache = 0;
unsigned char *smallCache = 0;
int nextSmall = 1, nextLarge = 0, unusedTexture = 0;

unsigned char textureRows[1024];
int cacheSize;

void initTexture(void)
{
    int i;

    if (freeMemory < 2150000)
        smallCacheSize = 96;
    else if (freeMemory < 3150000)
        smallCacheSize = 128;
    else if (freeMemory < 4150000)
        smallCacheSize = 256;
    else
        smallCacheSize = 512;
    while ((smallCacheMemory = malloc((smallCacheSize << 12) + 65536)) == 0) {
        smallCacheSize /= 2;
        if (smallCacheSize < 128)
            error("No memory for texture maps!");
    }
    if (!videoStarted)
        printf("Texture cache size : %d\n", smallCacheSize);
    if (!smallCacheMemory)
        error("Out of memory for texture maps!");
    smallCache = (unsigned char *)((int)smallCacheMemory + 65536 & 0xffff0000);
    largeCacheSize = 0;
    if (textureResolution && bigMemory) {
        largeCacheSize = 64;
        largeCacheMemory = malloc(0x410000);
        if (largeCacheMemory) {
            largeCache = (unsigned char *)((int)largeCacheMemory + 65536 & 0xffff0000);
            if (!videoStarted)
                printf("High resolution texture mapping enabled.\n");
        } else {
            if (!videoStarted)
                printf("Low resolution texture mapping enabled\n");
            bigMemory = 0;
            textureResolution = 0;
        }
    }
    if (!videoStarted)
        printf("%x,%x\n", smallCache, largeCache);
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
    char s[80], *extension;
    unsigned char *to, *pixel;
    int i, j, x, y;
    FILE *f;

    if (!plainPalette && strcmp(name, "sky.raw")) {
        strcpy(s, name);
        extension = strchr(s, '.');
        if (!extension)
            error("hose!");
        sprintf(extension, ".act");
        f = openFile("art", s, "rb");
        if (!f) {
            to = picture->data;
            if (picture->part) {
                x = picture->u / 65536;
                y = picture->v / 65536;
                for (i = 0; i < 64; i++)
                    for (j = 0; j < 64; j++) {
                        pixel = &to[(i + y) * 256 + j + x];
                        *pixel = colorMap[*pixel];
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
    int y, g, size;
    unsigned char *q;
    int b, i, r, j, row;
    char s[80];
    FILE *f;
    int n;
    unsigned char *to;
    int x;

    size = fileSize("art", name);
    f = openFile("art", name, "rb");
    if (!f) {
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
        textures[n].part = 1;
        textures[n].v = (n >> 2 & 3) << 22;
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
            q = to;
            for (x = 0; x < 64; x++) {
                b = 0;
                g = 0;
                r = 0;
                for (j = 0; j < 4; j++)
                    for (i = 0; i < 4; i++) {
                        r += currentPalette[textureRows[x * 4 + i + j * 256]][0];
                        g += currentPalette[textureRows[x * 4 + i + j * 256]][1];
                        b += currentPalette[textureRows[x * 4 + i + 256 * j]][2];
                    }
                *q++ = colorTable[r / 128][g / 128][b / 128];
            }
            to += 256;
        }
        nextSmall++;
        if (nextSmall >= smallCacheSize)
            nextSmall = 1;
        textures[n].data = smallCache + (n >> 4 << 16);
        textures[n].u = (n & 3) << 22;
        textures[n].part = 1;
        textures[n].v = (n >> 2 & 3) << 22;
    }
    fclose(f);
    strcpy(textures[n].name, name);
    recolorTexture(name, (PICTURE *)&textures[n]);
    return n;
}

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *setTex(int *command)
{
    int i;

    if (command[1] == -1) {
        nextSmall = 0;
        command[1] = loadTexture((char *)(command + 2)) + 1;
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
        for (i = 0; i < clippedCornerCount; i++, corner++) {
            corner->texture[0] = corner->texture[0] / 4 + textureU;
            corner->texture[1] = corner->texture[1] / 4 + textureV;
        }
    }
}
