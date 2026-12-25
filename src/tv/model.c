#include "game.h"

/* declared by address */
extern int D_64cd0;
void lowMemoryNoMusic();
int sub_157c0();
void sub_17270();
void sub_1cd00();
int sub_2af10();

typedef struct { int unknown[9], size, unknown2[3]; } BOX;
BOX readModelVertices(int *);

typedef struct { int kind, count; VEC normal; int distance, v[12]; } POLYGON;

void sub_40430(void)
{
}

int *loadModel(char *name)
{
    char s[80];
    int size, c;
    char *p;
    FILE *f;

    size = sub_2af10("models", name);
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
    if (fread(p, 1, size, f) != size)
        fatalError("Model read hose");
    fclose(f);
    c = *(unsigned char *)p;
    if (c != 20 && c != 32)
        fatalError("Bad model!");
    return (int *)p;
}

void sub_40550(int *p)
{
    int i, *q;

    if (p) {
        q = p;
        if (p[0] == 32) {
            sub_40550((int *)p[5]);
            for (i = 0; i < q[2]; i++)
                sub_40550((int *)q[70 + i]);
        }
        free(p);
    }
}

/* How long a command of a model is */
int modelStructSize(int *p)
{
    switch (p[0]) {
    case 0:
        return 4;
    case 1:
        return 16;
    case 2:
        return p[2] * 12 + 12;
    case 3:
    case 31:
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
    case 11:
    case 18:
    case 20:
        return 8;
    case 12:
        return 28;
    case 13:
        return 24;
    case 14:
    case 17:
    case 24:
    case 30:
        return p[1] * 12 + 24;
    case 16:
        return 20;
    case 22:
        return p[1] * 4 + 8;
    case 23:
        return 12;
    case 29:
        return p[2] * 32 + 28;
    case 32:
        return 344;
    default:
        fatalError("Bad MRGL type");
        return 4;
    }
}

/* Draws a model alone, from a distance that suits its size */
void sub_40ae0(int *model)
{
    int at[4];
    BOX box, b;

    b = readModelVertices(model);
    box = b;
    sub_1cd00(0, 0, 0);
    D_64cd0 = 65536;
    D_7cfe4 = 0;
    D_7cfe8 = 0;
    D_7cfec = -box.size * 16;
    at[1] = 0;
    at[2] = 0;
    at[3] = 0;
    sub_157c0(at);
    sub_17270(model);
}

/* The first bytes of a model: enough to show it */
int *loadPartialModel(char *name, int size)
{
    char *p;
    char s[80];
    int c;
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
    if (fread(p, 1, size, f) != size)
        fatalError("Model read hose");
    fclose(f);
    c = *(unsigned char *)p;
    if (c != 20 && c != 32)
        fatalError("Bad model!");
    *(int *)(p + size) = 0;
    return (int *)p;
}

/* The direction a polygon faces */
void sub_40c60(VEC *vertices, POLYGON *f)
{
    int ax, ay, az, bx, by, bz, x, y, z, length;
    VEC *a, *b, *c;

    b = &vertices[f->v[1]];
    a = &vertices[f->v[0]];
    ax = b->x - a->x;
    ay = b->y - a->y;
    az = b->z - a->z;
    c = &vertices[f->v[2]];
    bx = c->x - b->x;
    by = c->y - b->y;
    bz = c->z - b->z;
    x = fixMul(ay, bz) - fixMul(by, az);
    y = fixMul(bx, az) - fixMul(ax, bz);
    z = fixMul(ax, by) - fixMul(bx, ay);
    length = x * x + y * y + z * z;
    if (length > 0)
        length = fixSqrt(length);
    else
        length = 1;
    x = (x << 15) / length * 2;
    y = (y << 15) / length * 2;
    z = (z << 15) / length * 2;
    a = &vertices[f->v[0]];
    f->normal.x = x;
    f->normal.y = y;
    f->normal.z = z;
    f->distance = a->x * x + a->y * y + a->z * z;
}

/* The same for one with a texture */
void sub_40de0(VEC *vertices, POLYGON *f)
{
    int ax, ay, az, bx, by, bz, x, y, z, length;
    VEC *a, *b, *c;

    b = &vertices[f->v[3]];
    a = &vertices[f->v[0]];
    ax = b->x - a->x;
    ay = b->y - a->y;
    az = b->z - a->z;
    c = &vertices[f->v[6]];
    bx = c->x - b->x;
    by = c->y - b->y;
    bz = c->z - b->z;
    x = fixMul(ay, bz) - fixMul(by, az);
    y = fixMul(bx, az) - fixMul(ax, bz);
    z = fixMul(ax, by) - fixMul(bx, ay);
    x >>= 2;
    y >>= 2;
    z >>= 2;
    length = x * x + y * y + z * z;
    if (length > 0)
        length = fixSqrt(length);
    else
        length = 1;
    x = (x << 15) / length * 2;
    y = (y << 15) / length * 2;
    z = (z << 15) / length * 2;
    a = &vertices[f->v[0]];
    f->normal.x = x;
    f->normal.y = y;
    f->normal.z = z;
    f->distance = a->x * x + a->y * y + a->z * z;
}
