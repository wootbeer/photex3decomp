#include "game.h"

/* declared by address */
extern int graphicsStarted, bigMemory, largeCacheSize, smallCacheSize, nextSmall, nextLarge, plainPalette, physicalMemory, textureV, textureU, cacheSize, smallTexture;

typedef struct { int part; char name[16]; void *data; int u, v; } TEXTURE;
extern TEXTURE textures[576];
extern void *smallCacheMemory, *largeCacheMemory;

typedef struct { int part, name[4]; unsigned char *data; int u, v; } PICTURE;
extern unsigned char colorMap[256];

extern unsigned char *largeCache, *smallCache, textureRows[1024], colorTable[32][32][32], currentPalette[256][3];

int fileSize(char *, char *);
int *setTexture(int *p);

void allocTextureCache(void)
{
    int i;

    if (physicalMemory < 9000000)
        smallCacheSize = 320;
    else
        smallCacheSize = 512;
    while ((smallCacheMemory = malloc((smallCacheSize << 12) + 65536)) == 0) {
        smallCacheSize /= 2;
        if (smallCacheSize < 128)
            fatalError("Insufficient memory for texture maps.   If you are using Windows for Workgroups 3.11, "
                "see README for information on creating a swap file.");
    }
    if (!graphicsStarted)
        printf("Texture cache size : %d\n", smallCacheSize);
    if (!smallCacheMemory)
        fatalError("Insufficient memory for texture maps.   If you are using Windows for Workgroups 3.11, "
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

void freeTextureCache(void)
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

void recolorTexture(char *name, PICTURE *t);

/* A texture without a palette of its own is made from the first one */
void recolorTexture(char *name, PICTURE *t)
{
    char s[80], *p;
    unsigned char *to, *q;
    int i, j, x, y;
    FILE *f;

    if (!plainPalette && strcmp(name, "sky.raw")) {
        strcpy(s, name);
        p = strchr(s, '.');
        if (!p)
            fatalError("hose!");
        sprintf(p, ".act");
        f = openFile("art", s, "rb");
        if (!f) {
            to = t->data;
            if (t->part) {
                x = t->u / 65536;
                y = t->v / 65536;
                for (i = 0; i < 64; i++)
                    for (j = 0; j < 64; j++) {
                        q = &to[(i + y) * 256 + j + x];
                        *q = colorMap[*q];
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
    int b, i, r, j, row;
    char s[80];
    FILE *f;
    int n;
    unsigned char *p;
    int x;

    size = fileSize("art", name);
    f = openFile("art", name, "rb");
    if (!f) {
        sprintf(s, "Unable to load texture : %s", name);
        fatalError(s);
    }
    if (size == 4096) {
        n = nextSmall;
        p = smallCache + ((n >> 2 << 14) + ((n & 3) << 6));
        for (row = 0; row < 64; row++) {
            fread(p, 1, 64, f);
            p += 256;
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
        p = largeCache + (nextLarge << 16);
        fread(p, 256, 256, f);
        nextLarge++;
        if (nextLarge >= largeCacheSize)
            nextLarge = 0;
        textures[n].data = p;
        textures[n].u = 0;
        textures[n].v = 0;
        textures[n].part = 0;
    } else {
        n = nextSmall;
        p = smallCache + (n >> 2 << 14) + ((n & 3) << 6);
        for (y = 0; y < 64; y++) {
            fread(textureRows, 256, 4, f);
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
                p[x] = colorTable[r / 128][g / 128][b / 128];
            }
            p += 256;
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

extern void *texturePage;

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *setTexture(int *p)
{
    int i;

    if (p[1] == -1) {
        i = nextSmall;
        nextSmall = 0;
        p[1] = loadTexture((char *)(p + 2)) + 1;
        nextSmall = i;
    }
again:
    if (!p[1]) {
        for (i = 0; i < cacheSize; i++)
            if (strcmp((char *)(p + 2), textures[i].name) == 0) {
                p[1] = i + 1;
                break;
            }
    } else if (strcmp((char *)(p + 2), textures[p[1] - 1].name)) {
        p[1] = 0;
        goto again;
    }
    if (!p[1])
        p[1] = loadTexture((char *)(p + 2)) + 1;
    texturePage = textures[p[1] - 1].data;
    textureU = textures[p[1] - 1].u;
    textureV = textures[p[1] - 1].v;
    smallTexture = textures[p[1] - 1].part;
    return p + 6;
}

extern int clippedCornerCount;
extern VERTEX clippedFace[];

/* Pictures of 64 x 64 in one of 256 x 256: textureU and textureV say which */
void scaleTextureCorners(void)
{
    int i;
    VERTEX *p;

    if (smallTexture) {
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->texture[0] = p->texture[0] / 4 + textureU;
            p->texture[1] = p->texture[1] / 4 + textureV;
            p++;
        }
    }
}

void resetLargeTextures(void)
{
    nextLarge = 0;
}
