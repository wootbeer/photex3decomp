#include "game.h"

/* declared by address */
extern int D_64e3c, D_64e70, D_64e74, D_64e78, D_64e8c, D_64e90, D_67770, D_7cecc, D_7ceec, D_7cf0c, D_81c34, D_81c38;

typedef struct { int part; char name[16]; void *data; int u, v; } TEXTURE;
extern TEXTURE D_7d434[576];
extern void *D_7cfa4;
extern void *D_64e80, *D_64e7c;

typedef struct { int small, unknown[4]; unsigned char *data; int x, y; } PICTURE;
extern unsigned char D_95d24[256];

extern int textureResolution;
extern unsigned char *D_64e84, *D_64e88, D_7d034[1024], D_95e24[32][32][32], D_7cb44[256][3];

int sub_2af10(char *, char *);

void allocTextureCache(void)
{
    int i;

    if (D_7cecc < 2150000)
        D_64e78 = 96;
    else if (D_7cecc < 3150000)
        D_64e78 = 128;
    else if (D_7cecc < 4150000)
        D_64e78 = 256;
    else
        D_64e78 = 512;
    while ((D_64e80 = malloc((D_64e78 << 12) + 65536)) == 0) {
        D_64e78 /= 2;
        if (D_64e78 < 128)
            fatalError("No memory for texture maps!");
    }
    if (!D_64e3c)
        printf("Texture cache size : %d\n", D_64e78);
    if (!D_64e80)
        fatalError("Out of memory for texture maps!");
    D_64e88 = (unsigned char *)((int)D_64e80 + 65536 & 0xffff0000);
    D_64e74 = 0;
    if (textureResolution && D_64e70) {
        D_64e74 = 64;
        D_64e7c = malloc(0x410000);
        if (D_64e7c) {
            D_64e84 = (unsigned char *)((int)D_64e7c + 65536 & 0xffff0000);
            if (!D_64e3c)
                printf("High resolution texture mapping enabled.\n");
        } else {
            if (!D_64e3c)
                printf("Low resolution texture mapping enabled\n");
            D_64e70 = 0;
            textureResolution = 0;
        }
    }
    if (!D_64e3c)
        printf("%x,%x\n", D_64e88, D_64e84);
    D_81c34 = D_64e78 + D_64e74;
    for (i = 0; i < D_81c34; i++) {
        D_7d434[i].name[0] = 0;
        D_7d434[i].data = 0;
    }
}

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
        D_7d434[i].name[0] = 0;
        D_7d434[i].data = 0;
    }
}

/* A texture without a palette of its own is made from the first one */
void sub_10250(char *name, PICTURE *t)
{
    char s[80], *p;
    unsigned char *to;
    int i, j, x, y;
    FILE *f;

    if (!D_67770 && strcmp(name, "sky.raw")) {
        strcpy(s, name);
        p = strchr(s, '.');
        if (!p)
            fatalError("hose!");
        sprintf(p, ".act");
        f = openFile("art", s, "rb");
        if (!f) {
            to = t->data;
            if (t->small) {
                x = t->x / 65536;
                y = t->y / 65536;
                for (i = 0; i < 64; i++)
                    for (j = 0; j < 64; j++)
                        to[(i + y) * 256 + x + j] = D_95d24[to[(i + y) * 256 + x + j]];
            } else
                for (i = 0; i < 65536; i++)
                    to[i] = D_95d24[to[i]];
        } else
            fclose(f);
    }
}

/* Loads a texture of 64 x 64 or of 256 x 256; one of 256 is made smaller if there is no memory for the large ones.
   Sixteen small ones share 64K. */
int loadTexture(char *name)
{
    char s[80];
    int n, x, y, i, j, r, g, b, size;
    FILE *f;
    unsigned char *p, *q;

    size = sub_2af10("art", name);
    f = openFile("art", name, "rb");
    if (!f) {
        sprintf(s, "Unable to load texture : %s", name);
        fatalError(s);
    }
    if (size == 4096) {
        n = D_64e8c;
        p = D_64e88 + (n >> 2 << 14) + ((n & 3) << 6);
        for (i = 0; i < 64; i++) {
            fread(p, 1, 64, f);
            p += 256;
        }
        D_64e8c++;
        if (D_64e8c >= D_64e78)
            D_64e8c = 1;
        D_7d434[n].data = D_64e88 + (n >> 4 << 16);
        D_7d434[n].u = (n & 3) << 22;
        D_7d434[n].part = 1;
        D_7d434[n].v = (n >> 2 & 3) << 22;
    } else if (D_64e7c) {
        n = D_64e90 + D_64e78;
        p = D_64e84 + (D_64e90 << 16);
        fread(p, 256, 256, f);
        D_64e90++;
        if (D_64e90 >= D_64e74)
            D_64e90 = 0;
        D_7d434[n].data = p;
        D_7d434[n].u = 0;
        D_7d434[n].v = 0;
        D_7d434[n].part = 0;
    } else {
        n = D_64e8c;
        p = D_64e88 + (n >> 2 << 14) + ((n & 3) << 6);
        for (y = 0; y < 64; y++) {
            fread(D_7d034, 256, 4, f);
            q = p;
            for (x = 0; x < 64; x++) {
                r = 0;
                g = 0;
                b = 0;
                for (j = 0; j < 4; j++)
                    for (i = 0; i < 4; i++) {
                        r += D_7cb44[D_7d034[j * 256 + x * 4 + i]][0];
                        g += D_7cb44[D_7d034[j * 256 + x * 4 + i]][1];
                        b += D_7cb44[D_7d034[j * 256 + x * 4 + i]][2];
                    }
                r /= 128;
                g /= 128;
                b /= 128;
                *q++ = D_95e24[r][g][b];
            }
            p += 256;
        }
        D_64e8c++;
        if (D_64e8c >= D_64e78)
            D_64e8c = 1;
        D_7d434[n].data = D_64e88 + (n >> 4 << 16);
        D_7d434[n].u = (n & 3) << 22;
        D_7d434[n].part = 1;
        D_7d434[n].v = (n >> 2 & 3) << 22;
    }
    fclose(f);
    strcpy(D_7d434[n].name, name);
    sub_10250(name, (PICTURE *)&D_7d434[n]);
    return n;
}

/* Sets the texture: a command of a model. Its number is kept there, plus one */
int *sub_107a0(int *p)
{
    int i;

    if (p[1] == -1) {
        D_64e8c = 0;
        p[1] = loadTexture((char *)(p + 2)) + 1;
    }
again:
    if (p[1]) {
        if (strcmp((char *)(p + 2), D_7d434[p[1] - 1].name)) {
            p[1] = 0;
            goto again;
        }
    } else
        for (i = 0; i < D_81c34; i++)
            if (strcmp((char *)(p + 2), D_7d434[i].name) == 0) {
                p[1] = i + 1;
                break;
            }
    if (!p[1])
        p[1] = loadTexture((char *)(p + 2)) + 1;
    D_7cfa4 = D_7d434[p[1] - 1].data;
    D_7cf0c = D_7d434[p[1] - 1].u;
    D_7ceec = D_7d434[p[1] - 1].v;
    D_81c38 = D_7d434[p[1] - 1].part;
    return p + 6;
}
