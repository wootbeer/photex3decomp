#include "game.h"

/* A texture, in all sizes up to that of its level: 16, 32, 64 or 256 dots */
typedef struct {
    char name[16];
    int level;
    unsigned char *page[4];
    int u[4], v[4];
    int onlyLevel;
    int color;
} TEXTURE;

/* A cache has the textures of one size, in pages of 256 x 256 */
typedef struct { void *memory; unsigned char *data; int count; } CACHE;

TEXTURE textures[1024];
CACHE caches[4];

unsigned char texturePalette[256][3];
unsigned char textureRows[256][256];

int smoothTextures = 1;
int textureSizes[4] = { 16, 32, 64, 256 };
int nextSmall = 1, nextLarge = 1;
int currentTexture = 0, textureDetail = 65535;

int allocCache(CACHE *c, int level, int count)
{
    c->memory = malloc(textureSizes[level] * textureSizes[level] * count + 65536);
    if (!c->memory)
        return 0;
    c->count = count;
    c->data = (unsigned char *)((int)c->memory + 65536 & 0xffff0000);
    return 1;
}

void allocTextureCache(void)
{
    int ok;

    ok = allocCache(&caches[0], 0, 1024);
    if (!ok)
        fatalError("No 16x16 mem!");
    ok = allocCache(&caches[1], 1, 1024);
    if (!ok)
        fatalError("No 32x32 mem!");
    if (textureResolution > 0) {
        ok = allocCache(&caches[2], 2, 1024);
        if (!ok) {
            textureResolution = 0;
            return;
        }
    }
    if (textureResolution > 1) {
        ok = allocCache(&caches[3], 3, 128);
        if (!ok) {
            textureResolution = 1;
            return;
        }
    }
    forgetTextures();
}

void freeTextureCache(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        if (caches[i].memory)
            free(caches[i].memory);
        caches[i].memory = 0;
        caches[i].data = 0;
        caches[i].count = 0;
    }
}

/* Reads a square texture, or takes it from memory, and makes it smaller: the first dot of a square for texture 0,
   the mean colour of the square for all others */
void shrinkTexture(FILE *f, int size, int newSize, unsigned char *to, unsigned char *palette, int n,
    unsigned char *from)
{
    int i, j, x, y, step, r, g, b, c;

    if (n == 0 && newSize == 64 && f) {
        for (i = 0; i < 64; i++) {
            fread(to, 64, 1, f);
            to += 256;
        }
        return;
    }
    if (newSize == size && palette == (unsigned char *)currentPalette && f) {
        for (i = 0; i < size; i++) {
            fread(to, size, 1, f);
            to += 256;
        }
        return;
    }
    step = size / newSize;
    for (y = 0; y < newSize; y++) {
        if (f)
            for (i = 0; i < step; i++)
                fread(textureRows[i], 1, size, f);
        else
            for (i = 0; i < step; i++) {
                memcpy(textureRows[i], from, size);
                from += 256;
            }
        if (n == 0)
            for (x = 0; x < newSize; x++)
                to[x] = textureRows[0][x * step];
        else if (textureResolution == 0 && newSize == 32 && !smoothTextures)
            for (x = 0; x < newSize; x++) {
                c = textureRows[0][x * step];
                to[x] = colorTable[palette[c * 3] >> 3][palette[c * 3 + 1] >> 3][palette[c * 3 + 2] >> 3];
            }
        else
            for (x = 0; x < newSize; x++) {
                r = 0;
                g = 0;
                b = 0;
                for (j = 0; j < step; j++)
                    for (i = 0; i < step; i++) {
                        c = textureRows[j][x * step + i];
                        r += palette[c * 3];
                        g += palette[c * 3 + 1];
                        b += palette[c * 3 + 2];
                    }
                r /= step * step;
                g /= step * step;
                b /= step * step;
                to[x] = colorTable[r / 8][g / 8][b / 8];
            }
        to += 256;
    }
}

/* The mean colour of a square of dots */
int meanColor(unsigned char *p, int size)
{
    unsigned int r, g, b, n;
    int x, y;

    r = 0;
    g = 0;
    b = 0;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            r += currentPalette[p[x]][0];
            g += currentPalette[p[x]][1];
            b += currentPalette[p[x]][2];
        }
        p += 256;
    }
    n = size * size;
    r /= n;
    g /= n;
    b /= n;
    return colorTable[r >> 3][g >> 3][b >> 3];
}

/* Puts texture n into the cache of this level, from its file or from memory */
int storeTexture(char *name, unsigned char *palette, int size, int newSize, int level, int n, unsigned char *from)
{
    int x, y, page, count;
    unsigned char *to;
    FILE *f;
    char s[80];

    count = 256 / newSize;
    x = n % count * newSize;
    y = n / count * newSize;
    page = y / 256;
    y &= 255;
    to = caches[level].data + ((page << 8) + y << 8) + x;
    if (!from) {
        f = openFile("art", name, "rb");
        if (!f) {
            sprintf(s, "Unable to open : %s", name);
            fatalError(s);
        }
        shrinkTexture(f, size, newSize, to, palette, n, 0);
        fclose(f);
    } else
        shrinkTexture(0, size, newSize, to, palette, n, from);
    textures[n].u[level] = x << 16;
    textures[n].v[level] = y << 16;
    textures[n].page[level] = caches[level].data + (page << 16);
    return meanColor(to, newSize);
}

/* Loads a texture in the size that is wanted and all smaller ones. Without a palette of its own it has the current one */
int loadTexture(char *name)
{
    char s[80], *p;
    unsigned char *palette;
    FILE *f;
    int i, n, bytes, size, level;

    sprintf(lastTextureText, "Last texture : %s", name);
    bytes = fileSize("art", name);
    if (!bytes) {
        strcpy(name, "RUSTPLAT.RAW");
        bytes = fileSize("art", name);
    }
    strcpy(s, name);
    p = strchr(s, '.');
    if (!p)
        fatalError("hose!");
    sprintf(p, ".act");
    f = openFile("art", s, "rb");
    if (f) {
        fread(texturePalette, 256, 3, f);
        fclose(f);
        palette = (unsigned char *)texturePalette;
    } else
        palette = (unsigned char *)currentPalette;
    switch (bytes) {
    case 256:
        size = 16;
        level = 0;
        break;
    case 1024:
        size = 32;
        level = 1;
        break;
    case 4096:
        size = 64;
        level = 2;
        break;
    case 16384:
        size = 128;
        level = 2;
        break;
    case 65536:
        size = 256;
        level = 3;
        break;
    default: {
        char error[256];

        sprintf(error, "Bad texture size : %s", name);
        fatalError(error);
    }
    }
    switch (textureResolution) {
    case 0:
        if (level > 1)
            level = 1;
        break;
    case 1:
        if (level > 2)
            level = 2;
        break;
    case 2:
        if (level > 3)
            level = 3;
        break;
    }
    if (level == 3) {
        n = nextLarge;
        nextLarge++;
        if (nextLarge >= 128)
            nextLarge = 1;
    } else {
        n = nextSmall;
        nextSmall++;
        if (nextSmall >= 1024) {
            nextSmall = 128;
            if (textureResolution <= 1)
                nextSmall = 1;
        }
    }
    memset(&textures[n], 0, sizeof(TEXTURE));
    strcpy(textures[n].name, name);
    textures[n].level = level;
    textures[n].color = storeTexture(name, palette, size, textureSizes[level], level, n, 0);
    for (i = level - 1; i >= 0; i--)
        storeTexture(name, (unsigned char *)currentPalette, textureSizes[level], textureSizes[i], i, n,
            textures[n].page[level] + (textures[n].v[level] >> 16 << 8) + (textures[n].u[level] >> 16));
    return n;
}

/* Finds the size of the current texture for the detail that is wanted */
void useTexture(void)
{
    int level;

    level = textures[currentTexture].onlyLevel;
    if (!level)
        level = fixMul(textureDetail, textures[currentTexture].level + 1);
    texturePage = textures[currentTexture].page[level];
    textureU = textures[currentTexture].u[level];
    textureV = textures[currentTexture].v[level];
    textureSize = textureSizes[level];
    flatColor = -textures[currentTexture].color;
}

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *setTex(int *p)
{
    int i;

    if (drawingShadow)
        return p + 6;
    if (p[1] == -1) {
        nextSmall = 0;
        p[1] = loadTexture((char *)(p + 2)) + 1;
    }
again:
    if (!p[1]) {
        for (i = 0; i < 1024; i++)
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
    currentTexture = p[1] - 1;
    if (briefing || direct3DActive)
        textureDetail = 65535;
    useTexture();
    if (direct3DActive)
        setTexture3D(p);
    return p + 6;
}

/* Several textures are in one page of 256 x 256: textureU and textureV say where */
void scaleTextureCorners(void)
{
    int i;
    VERTEX *p;

    if (clippedCornerCount < 3)
        return;
    switch (textureSize) {
    case 16:
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->texture[0] = p->texture[0] / 16 + textureU;
            p->texture[1] = p->texture[1] / 16 + textureV;
            p++;
        }
        break;
    case 32:
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->texture[0] = p->texture[0] / 8 + textureU;
            p->texture[1] = p->texture[1] / 8 + textureV;
            p++;
        }
        break;
    case 64:
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->texture[0] = p->texture[0] / 4 + textureU;
            p->texture[1] = p->texture[1] / 4 + textureV;
            p++;
        }
        break;
    case 128:
        p = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            p->texture[0] = p->texture[0] / 2 + textureU;
            p->texture[1] = p->texture[1] / 2 + textureV;
            p++;
        }
        break;
    }
}

void forgetTextures(void)
{
    int i;

    for (i = 0; i < 1024; i++)
        textures[i].name[0] = 0;
    if (textureResolution > 1) {
        nextSmall = 128;
        nextLarge = 1;
    } else
        nextSmall = 1;
}

/* 0 to 65535: which of the sizes of a texture is used. Direct3D always takes the largest */
void setTextureDetail(int n)
{
    if (direct3DActive)
        n = 65535;
    if (n < 0)
        n = 0;
    if (n > 65535)
        n = 65535;
    textureDetail = n;
    useTexture();
}

/* The texture has been drawn over in its largest size: the others are of no use any more */
void textureChanged(int *p)
{
    setTex(p);
    textureChanged3D(p);
    textures[currentTexture].onlyLevel = textures[currentTexture].level;
}

void setSmoothTextures(int n)
{
    smoothTextures = n;
}
