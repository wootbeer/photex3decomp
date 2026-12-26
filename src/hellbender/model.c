#include "game.h"

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;

void initModel(void)
{
}

void killModel(void)
{
}

int *loadModel(char *name)
{
    int got;
    char s[80];
    int size;
    char *p;
    FILE *f;

    p = strchr(name, '.');
    if (p && toupper(p[1]) == 'T')
        return loadTextModel(name);
    size = fileSize("models", name);
    if (!size) {
        sprintf(s, "Unable to get lnth of: %s", name);
        fatalError(s);
    }
    f = openFile("models", name, "rb");
    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        fatalError(s);
    }
    p = malloc(size);
    if (!p) {
        lowMemoryNoMusic();
        p = malloc(size);
        if (!p) {
            sprintf(s, "Out of model mem : %s", name);
            fatalError(s);
        }
    }
    got = fread(p, 1, size, f);
    if (size != got)
        fatalError("Model read hose");
    fclose(f);
    if (*p != 20 && *p != 32)
        fatalError("Bad model!");
    return (int *)p;
}

void freeModel(int *p)
{
    int i, *q;

    if (p) {
        q = p;
        if (p[0] == 32) {
            freeModel((int *)p[5]);
            for (i = 0; i < q[2]; i++)
                freeModel((int *)q[70 + i]);
            free(p);
        } else if (p[0] == 38)
            freeTextModel(p);
        else
            free(p);
    }
}

BOX computeModelSize(int *model)
{
    int scale;
    float halfZ;
    int minZ, maxY;
    float x;
    int maxX, *c, i;
    BOX box;
    float halfY;
    int *m;
    float y;
    VEC *v;
    float halfX;
    int *p, maxZ;
    float z;
    int minX, minY;

    c = model;
    if (model[0] == 32) {
        m = loadModel((char *)(model + 6));
        box = computeModelSize(m);
        freeModel(m);
        return box;
    }
    if (model[0] == 38)
        return measureTextModel(model);
    p = model + 2;
    v = (VEC *)(p + 3);
    if (c[0] != 20)
        fatalError("Unable to read magnify!");
    scale = 0x7fffffff / c[1] * 2;
    if (p[0] != 2) {
        char s[80];

        sprintf(s, "Unable to read verticies in model!");
        fatalError(s);
    }
    maxZ = 0x80000000;
    maxY = 0x80000000;
    maxX = 0x80000000;
    minZ = 0x7fffffff;
    minY = 0x7fffffff;
    minX = 0x7fffffff;
    z = 0;
    y = 0;
    x = 0;
    for (i = 0; i < p[2]; i++) {
        if (v[i].x > maxX)
            maxX = v[i].x;
        if (v[i].y > maxY)
            maxY = v[i].y;
        if (v[i].z > maxZ)
            maxZ = v[i].z;
        if (v[i].x < minX)
            minX = v[i].x;
        if (v[i].y < minY)
            minY = v[i].y;
        if (v[i].z < minZ)
            minZ = v[i].z;
        x += v[i].x;
        y += v[i].y;
        z += v[i].z;
    }
    box.high.x = fixMul(maxX, scale);
    box.high.y = fixMul(maxY, scale);
    box.high.z = fixMul(maxZ, scale);
    box.low.x = fixMul(minX, scale);
    box.low.y = fixMul(minY, scale);
    box.low.z = fixMul(minZ, scale);
    x /= p[2];
    y /= p[2];
    z /= p[2];
    box.middle.x = fixMul(x, scale);
    box.middle.y = fixMul(y, scale);
    box.middle.z = fixMul(z, scale);
    box.half.x = abs(box.high.x);
    if (box.half.x < abs(box.low.x))
        box.half.x = abs(box.low.x);
    box.half.y = abs(box.high.y);
    if (box.half.y < abs(box.low.y))
        box.half.y = abs(box.low.y);
    box.half.z = abs(box.high.z);
    if (box.half.z < abs(box.low.z))
        box.half.z = abs(box.low.z);
    halfX = box.half.x;
    halfY = box.half.y;
    halfZ = box.half.z;
    box.size = sqrt(halfX * halfX + halfY * halfY + halfZ * halfZ);
    return box;
}

/* How long a command of a model is */
unsigned modelStructSize(int *p)
{
    switch (p[0]) {
    case 0:
        return 4;
    case 1:
        return 16;
    case 2:
        return p[2] * 12 + 12;
    case 3:
        return p[2] * 4 + 12;
    case 4:
        return p[2] * 8 + 12;
    case 5:
    case 6:
    case 7:
    case 8:
    case 15:
    case 21:
    case 25:
    case 26:
    case 27:
    case 33:
        return p[1] * 4 + 24;
    case 9:
        return 32;
    case 10:
        return 8;
    case 11:
        return 8;
    case 12:
        return 28;
    case 13:
        return 24;
    case 14:
    case 17:
    case 24:
    case 30:
    case 34:
        return p[1] * 12 + 24;
    case 16:
        return 20;
    case 18:
        return 8;
    case 20:
        return 8;
    case 22:
        return p[1] * 4 + 8;
    case 23:
        return 12;
    case 29:
        return p[2] * 32 + 28;
    case 31:
        return p[2] * 4 + 12;
    case 32:
        return 344;
    case 38:
        return 15712;
    default:
        fatalError("Bad MRGL type");
        return 4;
    }
}

/* an animated texture's names */
typedef char FRAMENAME[32];

void loadTexturesOfModel(model)
int *model;
{
    TEXTURENAME texture;
    int *command, i;
    char *p;

    if (model[0] == 38) {
        loadTextModelTextures(model);
        return;
    }
    p = (char *)model;
    while (*(command = (int *)p)) {
        if (*command == 13)
            setTex((int *)p);
        else if (*command == 29)
            for (i = 0; i < ((int *)p)[2]; i++) {
                texture.id = 0;
                strcpy(texture.name, p + 28 + i * sizeof(FRAMENAME));
                setTex((int *)&texture);
            }
        p += modelStructSize((int *)p);
    }
}

void loadModelTextures(int *model)
{
    if (model[0] == 32) {
        loadKeyframes(model);
        loadTexturesOfModel((int *)model[5]);
    } else
        loadTexturesOfModel(model);
}

/* The first bytes of a model: enough to show it */
int *loadPartialModel(char *name, int size)
{
    char *p;
    char s[80];
    FILE *f = openFile("models", name, "rb");

    if (!f) {
        sprintf(s, "Unable to open model: %s", name);
        fatalError(s);
    }
    p = malloc(size + 4);
    if (!p) {
        lowMemoryNoMusic();
        p = malloc(size + 4);
        if (!p) {
            sprintf(s, "Out of partial model mem : %s", name);
            fatalError(s);
        }
    }
    if (size != fread(p, 1, size, f))
        fatalError("Model read hose");
    fclose(f);
    if (*p != 20 && *p != 32)
        fatalError("Bad model!");
    *(int *)(p + size) = 0;
    return (int *)p;
}
