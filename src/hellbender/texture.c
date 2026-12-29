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

int smoothTextures = 1;
int textureSizes[4] = { 16, 32, 64, 256 };
int nextSmall = 1, nextLarge = 1;
int currentTexture = 0, textureDetail = 65535;

int textureSize;
static unsigned char texturePalette[256][3], textureRows[16][256];

int allocCache(CACHE *cache, int level, int count)
{
    int size = textureSizes[level];

    cache->memory = malloc(size * size * count + 65536);
    if (!cache->memory)
        return 0;
    cache->count = count;
    cache->data = (unsigned char *)((int)cache->memory + 65536 & 0xffff0000);
    return 1;
}

void initTexture(void)
{
    int ok;

    ok = allocCache(&caches[0], 0, 1024);
    if (!ok)
        error("No 16x16 mem!");
    ok = allocCache(&caches[1], 1, 1024);
    if (!ok)
        error("No 32x32 mem!");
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

void killTexture(void)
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
void shrinkTexture(FILE *f, int size, int newSize, unsigned char *to, unsigned char *palette, int number,
    unsigned char *from)
{
    int i, j, x, step, r, g, b, c, y;

    if (number == 0 && newSize == 64 && f) {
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
        if (number == 0)
            for (x = 0; x < newSize; x++)
                to[x] = textureRows[0][x * step];
        else if (textureResolution == 0 && newSize == 32 && !smoothTextures)
            for (x = 0; x < newSize; x++) {
                c = textureRows[0][x * step] * 3;
                to[x] = colorTable[palette[c] >> 3][palette[c + 1] >> 3][palette[c + 2] >> 3];
            }
        else
            for (x = 0; x < newSize; x++) {
                r = 0;
                g = b = 0;
                for (j = 0; j < step; j++)
                    for (i = 0; i < step; i++) {
                        c = textureRows[j][x * step + i] * 3;
                        r += palette[c];
                        g += palette[c + 1];
                        b += palette[c + 2];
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
int meanColor(unsigned char *from, int size)
{
    int x, y;
    unsigned int r, g, b, n;

    r = 0;
    g = 0;
    b = 0;
    for (y = 0; y < size; y++) {
        for (x = 0; x < size; x++) {
            r += currentPalette[from[x]][0];
            g += currentPalette[from[x]][1];
            b += currentPalette[from[x]][2];
        }
        from += 256;
    }
    n = size * size;
    r /= n;
    g /= n;
    b /= n;
    return colorTable[r >> 3][g >> 3][b >> 3];
}

/* Puts a texture into the cache of this level, from its file or from memory */
int storeTexture(char *name, unsigned char *palette, int size, int newSize, int level, int number, unsigned char *from)
{
    int x, y, page, count;
    unsigned char *to;
    FILE *f;
    char s[80];

    count = 256 / newSize;
    x = number % count * newSize;
    y = number / count * newSize;
    page = y / 256;
    y &= 255;
    to = caches[level].data + ((page << 8) + y << 8) + x;
    if (!from) {
        f = openFile("art", name, "rb");
        if (!f) {
            sprintf(s, "Unable to open : %s", name);
            error(s);
        }
        shrinkTexture(f, size, newSize, to, palette, number, 0);
        fclose(f);
    } else
        shrinkTexture(0, size, newSize, to, palette, number, from);
    textures[number].u[level] = x << 16;
    textures[number].v[level] = y << 16;
    textures[number].page[level] = caches[level].data + (page << 16);
    return meanColor(to, newSize);
}

/* Loads a texture in the size that is wanted and all smaller ones. Without a palette of its own it has the current one */
int loadTexture(char *name)
{
    char s[80], *extension;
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
    extension = strchr(s, '.');
    if (!extension)
        error("hose!");
    sprintf(extension, ".act");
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
        char message[256];

        sprintf(message, "Bad texture size : %s", name);
        error(message);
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
int *setTex(int *command)
{
    int i;

    if (drawingShadow)
        return command + 6;
    if (command[1] == -1) {
        nextSmall = 0;
        command[1] = loadTexture((char *)(command + 2)) + 1;
    }
again:
    if (!command[1]) {
        for (i = 0; i < 1024; i++)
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
    currentTexture = command[1] - 1;
    if (briefing || direct3DActive)
        textureDetail = 65535;
    useTexture();
    if (direct3DActive)
        setTexture3D(command);
    return command + 6;
}

/* Several textures are in one page of 256 x 256: textureU and textureV say where */
void scaleTextureCorners(void)
{
    int i;
    VERTEX *corner;

    if (clippedCornerCount < 3)
        return;
    switch (textureSize) {
    case 16:
        corner = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            corner->texture[0] = corner->texture[0] / 16 + textureU;
            corner->texture[1] = corner->texture[1] / 16 + textureV;
            corner++;
        }
        break;
    case 32:
        corner = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            corner->texture[0] = corner->texture[0] / 8 + textureU;
            corner->texture[1] = corner->texture[1] / 8 + textureV;
            corner++;
        }
        break;
    case 64:
        corner = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            corner->texture[0] = corner->texture[0] / 4 + textureU;
            corner->texture[1] = corner->texture[1] / 4 + textureV;
            corner++;
        }
        break;
    case 128:
        corner = clippedFace;
        for (i = 0; i < clippedCornerCount; i++) {
            corner->texture[0] = corner->texture[0] / 2 + textureU;
            corner->texture[1] = corner->texture[1] / 2 + textureV;
            corner++;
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
void setTextureDetail(int detail)
{
    if (direct3DActive)
        detail = 65535;
    if (detail < 0)
        detail = 0;
    if (detail > 65535)
        detail = 65535;
    textureDetail = detail;
    useTexture();
}

/* The texture has been drawn over in its largest size: the others are of no use any more */
void textureChanged(int *command)
{
    setTex(command);
    textureChanged3D(command);
    textures[currentTexture].onlyLevel = textures[currentTexture].level;
}

void setSmoothTextures(int smooth)
{
    smoothTextures = smooth;
}
