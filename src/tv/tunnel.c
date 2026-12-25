#include "game.h"

/* declared by address */
extern int D_101360, D_101364, D_101374, D_101380, D_104e20, D_1065f8, D_64d60, D_64e08, D_7cf10;
void loadTunnelTextures();
void popMatrix();
int sub_107a0();
int sub_157c0();
void sub_158e0();
int sub_158f0();
int sub_15a80();
int sub_15b50();
int sub_16200();
int sub_16350();
int sub_16510();
int sub_16560();
int sub_16f30();
void sub_17270();
int sub_19860();
int sub_1a7a0();
void sub_1d220();
void sub_1e410();
void sub_1e7d0();
void sub_29730();
int sub_3c940();
void sub_42c30();
int sub_42fc4();

typedef struct { int kind, scale; } SCALE;
typedef struct { int kind, count; VEC normal; int distance, v[4]; } FACE;
extern struct { int u, v, unknown[6]; } D_69290[];
typedef struct {
    int x, y, unknown[2], count, unknown14, turn, unknown1c, unknown20, unknown24, spin, size, height, unknown34[2], end, unknown40, texture;
    int wall, textures[8];
    VEC corners[8], outer[8];
    VEC normal[8];
    int distance[8];
    VEC normal2[8];
    int distance2[8], phase, open, blink, clock, level, light;
} SECTION;
extern SECTION D_f2d34[];
extern struct { VEC at; int unknown[9]; int box[6]; } objects[];
extern int *D_101368, *D_10136c, *D_101370, *D_101378, *D_10137c, *D_101384;

VEC sub_38820(VEC *, int);

typedef struct {
    char name[48];
    VEC from, to;
    char unknown48[16], unknown58[16], unknown68[16], unknown78[16];
    SECTION start[5], finish[5];
    int hasStart, hasFinish, unknown1738;
} TUNNEL;
extern TUNNEL D_e44dc[10];

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern GROUNDTEXTURE D_e38b4[128], D_ff91c[];

void drawElectric(SECTION *);
void worldToView(int, VEC *);

extern int D_64d40;

typedef struct { int unknown; VEC at; } CAMERA;
typedef struct { VEC at; int pitch, bank, heading, unknown18, m[9]; } AIMED;
extern SECTION D_10111c;
extern VEC D_104bac[10];
extern GROUNDTEXTURE D_104c24[10];
extern struct { int unknown, unknown2[40]; } D_105130[];
VEC sub_3e5f0(int x, int z);
VEC sub_3e3b0(int z, int x);
void drawElectric(SECTION *);
#define PI 3.1415926535

/* The direction a wall faces */
VEC sub_33dc0(VEC *a, VEC *b, VEC *c)
{
    VEC out;
    float ax, ay, az, bx, by, bz, length, x, y, z;

    ax = b->x - a->x;
    ay = b->y - a->y;
    az = b->z - a->z;
    bx = c->x - b->x;
    by = c->y - b->y;
    bz = c->z - b->z;
    x = ay * bz - by * az;
    y = bx * az - bz * ax;
    z = ax * by - ay * bx;
    length = sqrt(x * x + y * y + z * z);
    if (length == 0)
        length = 1;
    x = -x / length * 65535.0;
    y = -y / length * 65535.0;
    z = -z / length * 65535.0;
    out.x = x;
    out.y = y;
    out.z = z;
    return out;
}

/* Works out the shape of a section */
void sub_33f00(SECTION *s)
{
    int i, j, angle, step, first, c, d, x, y;

    angle = 0;
    step = (s->unknown1c - s->turn) / (s->count - s->unknown14);
    first = s->turn;
    for (i = 0; i < s->count - s->unknown14; i++) {
        d = fixSin(angle + first);
        c = fixCos(angle + first);
        x = fixMul(s->size, c);
        y = fixMul(s->height, d);
        s->corners[i].x = x;
        s->corners[i].y = y;
        s->corners[i].z = 0;
        angle += step;
    }
    angle = 0;
    step = (s->unknown24 - s->unknown20) / (s->count - s->unknown14);
    first = s->unknown20;
    for (i = 0; i < s->count - s->unknown14; i++) {
        d = fixSin(angle + first);
        c = fixCos(angle + first);
        x = fixMul(s->unknown34[0], c);
        y = fixMul(s->unknown34[1], d);
        s->outer[i].x = s->unknown[0] + x - s->x;
        s->outer[i].y = s->unknown[1] + y - s->y;
        s->outer[i].z = 0x1000;
        angle += step;
    }
    if (s->unknown14) {
        i = s->count - s->unknown14;
        s->corners[i].x = 0;
        s->corners[i].y = 0;
        s->corners[i].z = 0;
        s->outer[i].x = 0;
        s->outer[i].y = 0;
        s->outer[i].z = 0x1000;
    }
    for (i = 0; i < s->count; i++) {
        j = i + 1;
        if (j >= s->count)
            j = 0;
        s->normal[i] = sub_33dc0(&s->corners[i], &s->corners[j], &s->outer[j]);
        s->distance[i] = s->normal[i].x * s->corners[i].x + s->normal[i].y * s->corners[i].y + s->normal[i].z * s->corners[i].z;
    }
    for (i = 0; i < s->count; i++) {
        j = i + 1;
        if (j >= s->count)
            j = 0;
        s->normal2[i] = sub_33dc0(&s->outer[j], &s->outer[i], &s->corners[i]);
        s->distance2[i] = s->normal2[i].x * s->corners[i].x + s->normal[i].y * s->corners[i].y + s->normal[i].z * s->corners[i].z;
    }
}

void loadTunnelModels(void)
{
    SCALE scale;

    D_101368 = loadModel("jaw1.bin");
    D_101370 = loadModel("jaw2.bin");
    D_10136c = loadModel("beam.bin");
    D_101378 = loadModel("iris.bin");
    D_10137c = loadModel("blade.bin");
    D_101384 = loadModel("fanbody.bin");
    scale.kind = 20;
    scale.scale = 65536;
    *(SCALE *)D_101368 = scale;
    *(SCALE *)D_101370 = scale;
    *(SCALE *)D_10136c = scale;
    *(SCALE *)D_10137c = scale;
    *(SCALE *)D_101384 = scale;
}

void sub_342f0(void)
{
}

/* Makes up a tunnel */
void loadTunnelTextures(void)
{
    int i, j, x, y, kind, n, turn, texture;

    D_101380 = 8;
    kind = 0;
    sprintf(D_ff91c[0].name, "DOOR1X.RAW");
    for (i = 1; i < 8; i++)
        sprintf(D_ff91c[i].name, "TUNNEL%d.RAW", i);
    D_64d60 = 127;
    D_f2d34[0].x = 0x2000;
    D_f2d34[0].y = 0x1000;
    D_f2d34[0].unknown[0] = 0x2000;
    D_f2d34[0].unknown[1] = 0x1000;
    D_f2d34[0].size = 0x1000;
    D_f2d34[0].height = 0x1000;
    D_f2d34[0].turn = 0x2000;
    D_f2d34[0].unknown1c = 0x12000;
    D_f2d34[0].count = 4;
    D_f2d34[0].unknown14 = 0;
    D_f2d34[0].spin = 0;
    for (i = 0; i < 4; i++)
        D_f2d34[0].textures[i] = 0;
    for (i = 1; i < D_64d60; i++) {
        D_f2d34[i].end = 0;
        D_f2d34[i].unknown40 = 65535;
        D_f2d34[i].spin = 0;
        D_f2d34[i].unknown14 = 0;
        D_f2d34[i].blink = 0;
        D_f2d34[i].wall = 0;
        D_f2d34[i].level = 65535;
        D_f2d34[i].light = 0x8000;
    }
    for (i = 1; i < D_64d60; i++) {
        x = fixMul(0x400, rand() - 0x4000);
        y = fixMul(0x400, rand() - 0x4000);
        if (!kind) {
            x = 0;
            y = 0;
        }
        D_f2d34[i].x = D_f2d34[i - 1].unknown[0];
        D_f2d34[i].y = D_f2d34[i - 1].unknown[1];
        D_f2d34[i].unknown[0] = D_f2d34[i].x + x * 2;
        D_f2d34[i].unknown[1] = D_f2d34[i].y + y * 2;
        if (!(i & 15)) {
            kind = rand() / 0x2000;
            D_f2d34[i].end = 2;
            turn = 0x2000;
        }
        if (!D_f2d34[i].end) {
            n = rand() / 0x800;
            if (n == 1 && i < D_64d60 - 4) {
                D_f2d34[i].end = 4;
                D_f2d34[i + 1].end = 5;
                D_f2d34[i + 2].end = 4;
                D_f2d34[i + 3].end = 5;
            }
            if (n == 2 && i < D_64d60 - 4) {
                D_f2d34[i].end = 6;
                D_f2d34[i + 1].end = 7;
                D_f2d34[i + 2].end = 6;
                D_f2d34[i + 3].end = 7;
            }
            if (n == 3)
                D_f2d34[i].end = 9;
            if (n == 4)
                D_f2d34[i].end = 8;
            if (n == 5)
                D_f2d34[i].end = 10;
            if (n == 6)
                D_f2d34[i].end = 11;
        }
        switch ((unsigned)kind) {
        case 0:
            D_f2d34[i].count = 4;
            turn += 0x1000;
            break;
        case 1:
            D_f2d34[i].count = 4;
            turn = 0x2000;
            break;
        case 2:
            D_f2d34[i].count = 6;
            turn = 0;
            break;
        case 3:
            D_f2d34[i].count = 8;
            turn = 0x1000;
            break;
        }
        D_f2d34[i].turn = turn;
        D_f2d34[i].unknown1c = turn + 0x10000;
    }
    for (i = 0; i < D_64d60; i++) {
        D_f2d34[i].size = 0x400;
        D_f2d34[i].height = 0x400;
        D_f2d34[i].unknown34[0] = 0x400;
        D_f2d34[i].unknown34[1] = 0x400;
        D_f2d34[i].unknown20 = D_f2d34[i].turn;
        D_f2d34[i].unknown24 = D_f2d34[i].unknown1c;
        if (!(i & 15))
            texture = rand() * 7 / 32768 + 1;
        for (j = 0; j < D_f2d34[i].count; j++)
            D_f2d34[i].textures[j] = texture;
        sub_33f00(&D_f2d34[i]);
    }
}

void readTunnel(char *name, char *textures)
{
    FILE *f;
    SECTION *s;
    int i, j;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open save tunnel file");
    fscanf(f, "%d\n", &D_64d60);
    if (D_64d60 > 90)
        fatalError("Tunnel is too big!");
    for (i = 0; i < D_64d60; i++) {
        s = &D_f2d34[i];
        fscanf(f, "%d,%d,%d,%d,%d\n", &s->x, &s->y, &s->unknown[0], &s->unknown[1], &s->count);
        fscanf(f, "%d,%d,%d\n", &s->turn, &s->unknown1c, &s->spin);
        fscanf(f, "%d,%d\n", &s->size, &s->height);
        fscanf(f, "%d,%d\n", &s->unknown20, &s->unknown24);
        fscanf(f, "%d,%d\n", &s->unknown34[0], &s->unknown34[1]);
        fscanf(f, "%d\n", &s->unknown40);
        fscanf(f, "%d\n", &s->wall);
        fscanf(f, "%d\n", &s->unknown14);
        fscanf(f, "%d\n", &s->end);
        fscanf(f, "%d\n", &s->texture);
        for (j = 0; j < s->count; j++)
            fscanf(f, "%d\n", &s->textures[j]);
        fscanf(f, "%d\n", &s->blink);
        fscanf(f, "%d\n", &s->level);
        fscanf(f, "%d\n", &s->light);
        sub_33f00(s);
        s->phase = rand() & 0xffff;
        s->open = rand() & 0xffff;
    }
    fclose(f);
    if (D_64d60 < 89)
        D_f2d34[D_64d60] = D_f2d34[D_64d60 - 1];
    f = openFile("data", textures, "rt");
    if (!f)
        fatalError("Unable to open tunnel texture");
    fscanf(f, "%d\n", &D_101380);
    for (i = 0; i < D_101380; i++) {
        D_ff91c[i].changed = 0;
        fscanf(f, "%s\n", D_ff91c[i].name);
        for (j = 0; j < strlen(D_ff91c[i].name); j++)
            D_ff91c[i].name[j] = toupper(D_ff91c[i].name[j]);
    }
    fclose(f);
}

void writeTunnel(char *name, char *textures)
{
    FILE *f;
    SECTION *s;
    int i, j;

    f = openFile("data", name, "wt");
    if (!f)
        fatalError("Unable to open save tunnel file");
    fprintf(f, "%d\n", D_64d60);
    for (i = 0; i < D_64d60; i++) {
        s = &D_f2d34[i];
        fprintf(f, "%d,%d,%d,%d,%d\n", s->x, s->y, s->unknown[0], s->unknown[1], s->count);
        fprintf(f, "%d,%d,%d\n", s->turn, s->unknown1c, s->spin);
        fprintf(f, "%d,%d\n", s->size, s->height);
        fprintf(f, "%d,%d\n", s->unknown20, s->unknown24);
        fprintf(f, "%d,%d\n", s->unknown34[0], s->unknown34[1]);
        fprintf(f, "%d\n", s->unknown40);
        fprintf(f, "%d\n", s->wall);
        fprintf(f, "%d\n", s->unknown14);
        fprintf(f, "%d\n", s->end);
        fprintf(f, "%d\n", s->texture);
        for (j = 0; j < s->count; j++)
            fprintf(f, "%d\n", s->textures[j]);
        fprintf(f, "%d\n", s->blink);
        fprintf(f, "%d\n", s->level);
        fprintf(f, "%d\n", s->light);
    }
    fclose(f);
    f = openFile("data", textures, "wt");
    if (!f)
        fatalError("Unable to open tunnel texture write");
    fprintf(f, "%d\n", D_101380);
    for (i = 0; i < D_101380; i++) {
        D_ff91c[i].changed = 0;
        fprintf(f, "%s\n", D_ff91c[i].name);
    }
    fclose(f);
}

/* The middle of a tunnel's section */
VEC sub_34ee0(SECTION *p)
{
    VEC v;
    int i;

    v.x = 0;
    v.y = 0;
    v.z = 0;
    for (i = 0; i < p->count; i++) {
        v.x += p->corners[i].x << 8;
        v.y += p->corners[i].y << 8;
    }
    v.x = v.x / p->count + (p->x << 8);
    v.y = v.y / p->count + (p->y << 8);
    return v;
}

void sub_34f70(void)
{
    VEC v;

    v = sub_34ee0(D_f2d34);
    D_7cb04.x = v.x;
    D_7cb04.y = v.y;
    D_7cb04.z = v.z;
}

/* An end that sticks out */
void sub_34fc0(SECTION *s)
{
    FACE face;
    VEC p;
    SCALE scale;

    p.x = s->size / 2;
    p.y = s->height / 2;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y * 2;
    p.x = p.x * 2;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    scale.scale = 1;
    sub_16200(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    sub_15a80(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    sub_15a80(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    sub_15a80(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    sub_15a80(&face);
}

/* The rim between two sections of different sizes */
void sub_351a0(SECTION *s, int n)
{
    int i;
    FACE face;
    VEC p;
    SCALE scale;

    for (i = 0; i < 4; i++) {
        p.x = s[n].corners[i].x;
        p.y = s[n].corners[i].y;
        p.z = 0;
        worldToView(i, &p);
    }
    for (i = 0; i < 4; i++) {
        p.x = fixMul(s[n].corners[i].x, 0x14000);
        p.y = fixMul(s[n].corners[i].y, 0x14000);
        p.z = 0;
        worldToView(4 + i, &p);
    }
    scale.scale = 1;
    sub_16200(&scale);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 5;
    face.v[3] = 4;
    sub_15a80(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 6;
    face.v[3] = 5;
    sub_15a80(&face);
    face.v[0] = 2;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 6;
    sub_15a80(&face);
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 7;
    face.v[3] = 4;
    sub_15a80(&face);
}

/* A wall across the tunnel */
void sub_35330(SECTION *s, int clear)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x7f0000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x7f0000;
    D_69290[2].v = 0x7f0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0x7f0000;
    if (clear) {
        D_69290[0].u = 0x810000;
        D_69290[1].u = 0xff0000;
        D_69290[2].u = 0xff0000;
        D_69290[3].u = 0x810000;
    }
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (!clear) {
        if (D_101374)
            sub_16560(&face);
        else
            sub_15b50(&face);
    } else
        sub_16350(&face);
}

/* A wall over the upper part */
void sub_35480(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = s->height / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The lower part */
void sub_35680(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = -s->height / 8;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = -s->height / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The right part */
void sub_35880(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size / 8;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = s->size / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->size * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The left part */
void sub_35a80(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = -s->size / 8;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -s->size / 8;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = -(s->size * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The upper half */
void sub_35c80(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The lower half */
void sub_35e40(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    D_69290[4].u = 0xff0000;
    D_69290[4].v = 0x100000;
    D_69290[5].u = 0x10000;
    D_69290[5].v = 0x100000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = -(s->height * 32767) / 8;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The right half */
void sub_36020(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* The left half */
void sub_361f0(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = 0;
    p.y = s->height;
    p.y = -p.y;
    p.z = 0;
    worldToView(0, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = 0;
    worldToView(3, &p);
    p.z = 0x200;
    worldToView(4, &p);
    p.y = -p.y;
    worldToView(5, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x800000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0x800000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.count = 4;
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 3;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

/* A half that turns */
void sub_363c0(SECTION *s)
{
    FACE face;
    VEC p;

    sub_1d220(0, s->turn, 0, 0, 0, 0);
    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.y = s->height;
    p.y = -p.y;
    worldToView(1, &p);
    p.x = -p.x;
    worldToView(2, &p);
    p.y = 0;
    worldToView(3, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0x10000;
    D_69290[1].v = 0x800000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0x800000;
    D_69290[3].u = 0xff0000;
    D_69290[3].v = 0x10000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    popMatrix();
}

/* Three quarters that turn */
void sub_36500(SECTION *s)
{
    FACE face;
    VEC p;

    sub_1d220(0, s->turn, 0, 0, 0, 0);
    p.x = s->size;
    p.y = 0;
    p.z = 0;
    worldToView(0, &p);
    p.x = 0;
    worldToView(1, &p);
    p.y = s->height;
    worldToView(2, &p);
    p.x = s->size;
    p.x = -p.x;
    worldToView(3, &p);
    p.y = -p.y;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.x = -p.x;
    p.y = 0;
    worldToView(6, &p);
    p.x = s->size;
    p.y = 0;
    p.z = 0x200;
    worldToView(7, &p);
    p.x = 0;
    worldToView(8, &p);
    p.y = s->height;
    worldToView(9, &p);
    D_69290[0].u = 0xff0000;
    D_69290[0].v = 0x7f0000;
    D_69290[1].u = 0x7f0000;
    D_69290[1].v = 0x7f0000;
    D_69290[2].u = 0x7f0000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    D_69290[4].u = 0x10000;
    D_69290[4].v = 0x10000;
    D_69290[5].u = 0xff0000;
    D_69290[5].v = 0x10000;
    D_69290[6].u = 0x10000;
    D_69290[6].v = 0x7f0000;
    D_69290[7].u = 0xff0000;
    D_69290[7].v = 0x7f0000;
    D_69290[8].u = 0x7f0000;
    D_69290[8].v = 0x7f0000;
    D_69290[9].u = 0x7f0000;
    D_69290[9].v = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 7;
    face.v[2] = 8;
    face.v[3] = 1;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = 0;
    face.v[0] = 1;
    face.v[1] = 8;
    face.v[2] = 9;
    face.v[3] = 2;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 6;
    face.v[2] = 4;
    face.v[3] = 5;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.v[0] = 1;
    face.v[1] = 2;
    face.v[2] = 3;
    face.v[3] = 6;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    popMatrix();
}

/* A box across the whole tunnel */
void sub_36800(SECTION *s)
{
    FACE face;
    VEC p;

    p.x = s->size;
    p.y = s->height;
    p.z = 0;
    worldToView(0, &p);
    p.x = -p.x;
    worldToView(1, &p);
    p.y = -p.y;
    worldToView(2, &p);
    p.x = -p.x;
    worldToView(3, &p);
    p.x = s->size;
    p.y = s->height;
    p.z = 0x200;
    worldToView(4, &p);
    p.x = -p.x;
    worldToView(5, &p);
    p.y = -p.y;
    worldToView(6, &p);
    p.x = -p.x;
    worldToView(7, &p);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0xff0000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->size * 32767;
    face.v[0] = 0;
    face.v[1] = 4;
    face.v[2] = 7;
    face.v[3] = 3;
    D_69290[0].u = -0x100000;
    D_69290[0].v = 0x10000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0x10000;
    D_69290[7].u = 0x100000;
    D_69290[7].v = 0xff0000;
    D_69290[3].u = -0x100000;
    D_69290[3].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = -32767;
    face.normal.y = 0;
    face.normal.z = 0;
    face.distance = s->size * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 6;
    face.v[3] = 2;
    D_69290[1].u = -0x100000;
    D_69290[1].v = 0x10000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    D_69290[6].u = 0x100000;
    D_69290[6].v = 0xff0000;
    D_69290[2].u = -0x100000;
    D_69290[2].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = 32767;
    face.normal.z = 0;
    face.distance = s->height * 32767;
    face.v[0] = 1;
    face.v[1] = 5;
    face.v[2] = 4;
    face.v[3] = 0;
    D_69290[1].u = -0x100000;
    D_69290[1].v = 0x10000;
    D_69290[5].u = 0x100000;
    D_69290[5].v = 0x10000;
    D_69290[4].u = 0x100000;
    D_69290[4].v = 0xff0000;
    D_69290[0].u = -0x100000;
    D_69290[0].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
    face.normal.x = 0;
    face.normal.y = -32767;
    face.normal.z = 0;
    face.distance = s->height * 32767;
    face.v[0] = 2;
    face.v[1] = 6;
    face.v[2] = 7;
    face.v[3] = 3;
    D_69290[2].u = -0x100000;
    D_69290[2].v = 0x10000;
    D_69290[6].u = 0x100000;
    D_69290[6].v = 0x10000;
    D_69290[7].u = 0x100000;
    D_69290[7].v = 0xff0000;
    D_69290[3].u = -0x100000;
    D_69290[3].v = 0xff0000;
    if (D_101374)
        sub_16560(&face);
    else
        sub_15b50(&face);
}

void sub_36c20(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->size);
    viewX += p->open;
    sub_36800(p);
}

void sub_36c90(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->size);
    viewX -= p->open;
    sub_36800(p);
}

void sub_36d00(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->height);
    viewY += p->open;
    sub_36800(p);
}

void sub_36d70(SECTION *p)
{
    int n;

    p->phase += frameTime / 4;
    n = p->phase & 65535;
    if (n > 32768)
        n = 65536 - n;
    p->open = fixMul(n * 4, p->height);
    viewY -= p->open;
    sub_36800(p);
}

/* A fan */
void sub_36de0(SECTION *p)
{
    SCALE scale;

    p->phase += frameTime / 4;
    scale.scale = 0x7fffffff / (p->height << 8) * 2;
    scale.scale = fixMul(scale.scale, 0x12000);
    sub_16510(&scale);
    sub_17270(D_101384);
    scale.scale = 0x14000;
    sub_16510(&scale);
    sub_1d220(0, p->phase, 0, 0, 0, 0);
    sub_17270(D_10137c);
    popMatrix();
}

/* Jaws that close from above and below */
void sub_36ea0(SECTION *s)
{
    int a, x, y, z;
    SCALE scale;

    sub_42fc4();
    s->phase += frameTime / 4;
    a = s->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    s->open = fixMul(a * 2, s->height);
    scale.scale = 0x7fffffff / (s->height << 8) * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewY = y + s->open;
    sub_16510(&scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    sub_17270(D_101370);
    popMatrix();
    viewX = x;
    viewY = y - s->open;
    viewZ = z;
    sub_16510(&scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    sub_17270(D_101368);
    popMatrix();
    viewX = x;
    viewY = y;
    viewZ = z;
}

/* The two jaws of a door */
void sub_36fe0(SECTION *p)
{
    int a, x, y, z;
    SCALE scale;

    sub_42fc4();
    p->phase += frameTime / 4;
    a = p->phase & 65535;
    if (a > 32768)
        a = 65536 - a;
    p->open = fixMul(a * 2, p->size);
    scale.scale = 0x7fffffff / (p->size << 8) * 2;
    x = viewX;
    y = viewY;
    z = viewZ;
    viewX = x + p->open;
    sub_16510(&scale);
    sub_17270(D_101370);
    viewX = x - p->open;
    viewY = y;
    viewZ = z;
    sub_16510(&scale);
    sub_17270(D_101368);
    viewX = x;
    viewY = y;
    viewZ = z;
}

void sub_370f0(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
    sub_17270(D_10136c);
}

void sub_37130(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->size << 8) * 2;
    sub_16510(&scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    sub_17270(D_10136c);
    popMatrix();
}

void sub_37190(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->height << 8) * 2;
    sub_16510(&scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    sub_17270(D_10136c);
    popMatrix();
}

void sub_371f0(SECTION *s)
{
    SCALE scale;

    scale.scale = 0x7fffffff / (s->height << 8) * 2;
    sub_16510(&scale);
    sub_1d220(0, 0xc000, 0, 0, 0, 0);
    sub_17270(D_10136c);
    popMatrix();
}

/* The electric barrier across a tunnel */
void drawElectric(SECTION *s)
{
    int n;
    FACE face;
    GROUNDTEXTURE texture;
    VEC v;

    s->phase += frameTime;
    if (s->phase > 0x10000) {
        s->phase &= 0xffff;
        sub_29730("electric.wav");
    }
    n = s->phase / 0x2000 & 7;
    texture.changed = 0;
    switch ((unsigned)n) {
    case 0:
        strcpy(texture.name, "electri3.raw");
        break;
    case 1:
        strcpy(texture.name, "electri2.raw");
        break;
    case 2:
        strcpy(texture.name, "electri1.raw");
        break;
    case 3:
        strcpy(texture.name, "electri0.raw");
        break;
    default:
        return;
    }
    sub_107a0(&texture);
    v.x = s->size;
    v.y = s->height;
    v.z = 0;
    worldToView(0, &v);
    v.x = -v.x;
    worldToView(1, &v);
    v.y = -v.y;
    worldToView(2, &v);
    v.x = -v.x;
    worldToView(3, &v);
    D_69290[0].u = 0x10000;
    D_69290[0].v = 0x10000;
    D_69290[1].u = 0xff0000;
    D_69290[1].v = 0x10000;
    D_69290[2].u = 0xff0000;
    D_69290[2].v = 0xff0000;
    D_69290[3].u = 0x10000;
    D_69290[3].v = 0xff0000;
    face.count = 4;
    face.normal.x = 0;
    face.normal.y = 0;
    face.normal.z = -32767;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_16f30(&face);
}

void sub_37410(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
}

void sub_37440(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->size << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x8000, 0, 0, 0, 0);
    popMatrix();
}

void sub_37490(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->height << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0x4000, 0, 0, 0, 0);
    popMatrix();
}

void sub_374e0(SECTION *p)
{
    int scale[2];

    scale[1] = 0x7fffffff / (p->height << 8) * 2;
    sub_16510(scale);
    sub_1d220(0, 0xc000, 0, 0, 0, 0);
    popMatrix();
}

/* The iris */
void sub_37530(SECTION *s)
{
    SCALE scale;

    s->phase = fixDiv(D_101378[4], D_101378[2] * D_101378[3]);
    scale.scale = mulDiv(0x10000, 0x400, s->size);
    sub_16510(&scale);
    sub_17270(D_101378);
}

/* What is at the end of a section */
void sub_37620(SECTION *s)
{
    switch (s->end) {
    case 1:
        sub_34fc0(s);
        break;
    case 2:
        sub_35330(s, 0);
        break;
    case 3:
        sub_35330(s, 1);
        break;
    case 4:
        sub_35480(s);
        break;
    case 5:
        sub_35680(s);
        break;
    case 6:
        sub_35a80(s);
        break;
    case 7:
        sub_35880(s);
        break;
    case 8:
        sub_36c20(s);
        break;
    case 9:
        sub_36c90(s);
        break;
    case 10:
        sub_36d00(s);
        break;
    case 11:
        sub_36d70(s);
        break;
    case 12:
        sub_35c80(s);
        break;
    case 13:
        sub_35e40(s);
        break;
    case 14:
        sub_361f0(s);
        break;
    case 15:
        sub_36020(s);
        break;
    case 16:
        sub_363c0(s);
        break;
    case 17:
        sub_36500(s);
        break;
    case 18:
        sub_36de0(s);
        break;
    case 19:
        sub_36ea0(s);
        break;
    case 20:
        sub_36fe0(s);
        break;
    case 21:
        sub_370f0(s);
        break;
    case 22:
        sub_37130(s);
        break;
    case 23:
        sub_37190(s);
        break;
    case 24:
        sub_371f0(s);
        break;
    case 25:
        drawElectric(s);
        break;
    case 26:
        sub_37410(s);
        break;
    case 27:
        sub_37440(s);
        break;
    case 28:
        sub_37490(s);
        break;
    case 29:
        sub_374e0(s);
        break;
    case 30:
        sub_37530(s);
        break;
    }
}

/* The walls of a section */
void sub_37bd0(SECTION *s, int n, GROUNDTEXTURE *textures)
{
    int j, i, flash;
    SECTION *next;
    int light;
    FACE face;

    flash = 0;
    light = s->light + sub_1a7a0(n);
    if (s->end == 25 && s->phase < 0x8000)
        light += rand() & 0x1fff;
    if (n < 127) {
        next = s + 1;
        if (next->end == 25 && next->phase < 0x8000)
            light += rand() & 0x1fff;
    }
    if (light > 65535)
        light = 65535;
    sub_158e0(light);
    if (s->wall != -1) {
        viewA = fixMul((s->normal + s->wall)->x, s->level);
        viewB = fixMul((s->normal + s->wall)->y, s->level);
        viewC = fixMul((s->normal + s->wall)->z, s->level);
    } else {
        viewA = 0;
        viewB = 0;
        viewC = 0;
    }
    if (s->blink) {
        s->clock += frameTime;
        flash = 1;
        switch (s->blink) {
        case 1:
            if (s->clock & 0x10000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 2:
            if (!(s->clock & 0x18000)) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 3:
            if (s->clock & 0x18000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        case 4:
            s->clock ^= 0x100000;
            if (s->clock & 0x100000) {
                viewA = viewB = viewC = 0;
                flash = 2;
            }
            break;
        }
    }
    if (s->spin && !D_64d40) {
        s->turn += fixMul(s->spin, frameTime);
        s->unknown1c += fixMul(s->spin, frameTime);
        s->unknown20 += fixMul(s->spin, frameTime);
        s->unknown24 += fixMul(s->spin, frameTime);
        sub_33f00(s);
    }
    for (i = 0; i < s->count; i++) {
        worldToView(i, &s->corners[i]);
        worldToView(100 + i, &s->outer[i]);
    }
    for (i = 0; i < s->count; i++) {
        sub_107a0(&textures[s->textures[i]]);
        j = i + 1;
        if (j >= s->count)
            j = 0;
        if (!flash || i != s->wall) {
            D_69290[i].u = 0x10000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0xff0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0xff0000;
            D_69290[100 + j].v = 0xff0000;
            D_69290[100 + i].u = 0x10000;
            D_69290[100 + i].v = 0xff0000;
        } else if (flash == 1) {
            D_69290[i].u = 0x10000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0x7f0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0x7f0000;
            D_69290[100 + j].v = 0x7f0000;
            D_69290[100 + i].u = 0x10000;
            D_69290[100 + i].v = 0x7f0000;
        } else {
            D_69290[i].u = 0x810000;
            D_69290[i].v = 0x10000;
            D_69290[j].u = 0xff0000;
            D_69290[j].v = 0x10000;
            D_69290[100 + j].u = 0xff0000;
            D_69290[100 + j].v = 0x7f0000;
            D_69290[100 + i].u = 0x810000;
            D_69290[100 + i].v = 0x7f0000;
        }
        if (s->normal[i].x == s->normal2[i].x && s->normal[i].y == s->normal2[i].y) {
            face.count = 4;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            face.v[3] = 100 + i;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
        } else {
            face.count = 3;
            face.normal.x = s->normal[i].x;
            face.normal.y = s->normal[i].y;
            face.normal.z = s->normal[i].z;
            face.distance = s->distance[i];
            face.v[0] = i;
            face.v[1] = j;
            face.v[2] = 100 + j;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
            face.normal.x = s->normal2[i].x;
            face.normal.y = s->normal2[i].y;
            face.normal.z = s->normal2[i].z;
            face.distance = s->distance2[i];
            face.v[0] = 100 + j;
            face.v[1] = 100 + i;
            face.v[2] = i;
            if (D_101374)
                sub_16560(&face);
            else
                sub_15b50(&face);
        }
    }
}

void sub_38160(int n)
{
    int i, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < objectCount; i++)
        if (objects[i].at.z + objects[i].box[2] > from && objects[i].at.z + objects[i].box[2] <= to)
            sub_1e410(&objects[i]);
}

/* Draws a section of a tunnel */
void sub_381c0(int n)
{
    int at[4];
    SCALE scale;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    at[1] = D_f2d34[n].x << 8;
    at[2] = D_f2d34[n].y << 8;
    at[3] = n << 20;
    sub_157c0(at);
    scale.scale = 256;
    sub_16510(&scale);
    if (D_f2d34[n].end != 2)
        sub_37bd0(&D_f2d34[n], n, D_ff91c);
    if (n > 0 && D_f2d34[n].count == D_f2d34[n - 1].count && D_f2d34[n].turn != D_f2d34[n - 1].unknown1c
        && D_f2d34[n].count == 4 && D_f2d34[n - 1].count == 4)
        sub_351a0(D_f2d34, n);
    sub_38160(n);
    if (D_f2d34[n].end) {
        sub_157c0(at);
        sub_16510(&scale);
        sub_107a0(&D_ff91c[D_f2d34[n].texture]);
        sub_37620(&D_f2d34[n]);
    }
}

/* How far a point is outside the tunnel's walls */
VEC sub_38340(VEC *p)
{
    int x, edge, i, ny, nx;
    SECTION *s;
    int d, y, z, nz;
    VEC out;
    int n;

    out.x = 0;
    out.y = 0;
    out.z = 0;
    n = p->z / 0x100000;
    if (n >= D_64d60 || n < 0)
        return out;
    {
        s = &D_f2d34[n];
        x = p->x / 256 - s->x;
        y = p->y / 256 - s->y;
        z = p->z / 256 - (n << 12);
        for (i = 0; i < s->count; i++) {
            nx = s->normal[i].x;
            ny = s->normal[i].y;
            nz = s->normal[i].z;
            d = x * nx + y * ny;
            d += z * nz;
            edge = s->distance[i];
            if (edge > d) {
                edge -= d;
                out.x += fixMul(edge, nx) / 256;
                out.y += fixMul(edge, ny) / 256;
                out.z += fixMul(edge, nz) / 256;
            }
        }
    }
    return out;
}

void sub_38500(int n)
{
    int i;
    SCALE scale;
    SCALE a;
    int at[4];
    int face[22];
    SECTION *p;

    at[1] = D_f2d34[n].x << 8;
    at[2] = D_f2d34[n].y << 8;
    at[3] = n << 20;
    sub_157c0(at);
    a.scale = 256;
    sub_16510(&a);
    p = &D_f2d34[n];
    for (i = 0; i < p->count; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
    sub_16200(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->count;
    for (i = 0; i < p->count; i++)
        face[6 + i] = 100 + i;
    sub_15a80(face);
}

/* Draws the tunnel, the farthest sections first */
void sub_38600(void)
{
    int i, found, n, to, from;

    n = D_7cfec / 0x100000;
    from = n;
    if (from < 0)
        from = 0;
    to = n + 5;
    if (to > D_64d60 - 1) {
        to = D_64d60 - 1;
        sub_42c30();
    } else {
        found = 0;
        for (i = to; i > from; i--)
            if (D_f2d34[i].end == 2) {
                found = 1;
                to = i;
            }
        if (!found)
            sub_38500(to);
    }
    if (n < 0 || n > 127 || from >= D_64d60)
        return;
    sub_1e7d0();
    for (i = to; i > from; i--) {
        if (perspectiveFlag)
            D_101374 = 1;
        else if (i <= from + 2)
            D_101374 = 1;
        else
            D_101374 = 0;
        D_7cf10 = 0;
        sub_381c0(i);
    }
    i = from - 1;
    if (i >= 0) {
        if (perspectiveFlag)
            D_101374 = 1;
        else if (i <= from + 2)
            D_101374 = 1;
        else
            D_101374 = 0;
        D_7cf10 = 0;
        sub_381c0(i);
    }
    i = from;
    if (perspectiveFlag)
        D_101374 = 1;
    else if (i <= from + 2)
        D_101374 = 1;
    else
        D_101374 = 0;
    D_7cf10 = 0;
    sub_381c0(i);
}

int sub_38780(float x, float y)
{
    int d = sqrt(x * x + y * y);

    return d;
}

/* How far what blocks the tunnel pushes something back */
VEC sub_38820(VEC *p, int damage)
{
    VEC at;
    AIMED v;
    int n, x, y, z, side, up, along, dx, dy, t, a, r, d, sinA, cosA;
    SECTION *s;
    float fx, fy;

    n = p->z / 0x100000;
    if (n >= D_64d60) {
        at.x = at.y = at.z = 0;
        return at;
    }
    at = *p;
    z = at.z / 256 - (n << 12);
    if (z > 0 && z < 0x200) {
        s = &D_f2d34[n];
        x = s->x << 8;
        dx = x - at.x;
        y = s->y << 8;
        dy = y - at.y;
        switch (s->end) {
        case 2:
            at.x = p->x + 1;
            at.y = p->y + 1;
            s->unknown40 -= damage * 4;
            if (s->unknown40 <= 0) {
                s->end = 3;
                v.at.x = at.x;
                v.at.y = at.y;
                v.at.z = at.z;
                sub_19860(&v, s->size << 8, 1, 1);
            }
            break;
        case 4:
            if (-s->height / 8 * 256 > dy)
                at.y = s->y << 8;
            break;
        case 5:
            if (s->height / 8 * 256 < dy)
                at.y = s->y << 8;
            break;
        case 6:
            if (s->size / 8 * 256 < dx)
                at.x = s->x << 8;
            break;
        case 7:
            if (-s->size / 8 * 256 > dx)
                at.x = s->x << 8;
            break;
        case 8:
            t = (s->x - s->open + s->size) << 8;
            if (t > at.x)
                at.x = t;
            break;
        case 9:
            t = (s->x + s->open - s->size) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 10:
            t = (s->y - s->open + s->height) << 8;
            if (t > at.y)
                at.y = t;
            break;
        case 11:
            t = (s->y + s->open - s->height) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 12:
            if (dy < 0)
                at.y = s->y << 8;
            break;
        case 13:
            if (dy > 0)
                at.y = s->y << 8;
            break;
        case 14:
            if (dx > 0)
                at.x = s->x << 8;
            break;
        case 15:
            if (dx < 0)
                at.x = s->x << 8;
            break;
        case 1:
        case 3:
        case 16:
        case 17:
            break;
        case 18:
            sinA = fixSin(-s->phase);
            cosA = fixCos(-s->phase);
            side = dx;
            side = -side;
            up = dy;
            up = -up;
            a = fixMul(cosA, side) - fixMul(sinA, up);
            along = fixMul(sinA, side) + fixMul(cosA, up);
            if (a >= 0 && a < s->size / 8 * 256)
                a = s->size / 8 * 256;
            if (a < 0 && a > -s->size / 8 * 256)
                a = -s->size / 8 * 256;
            sinA = fixSin(s->phase);
            cosA = fixCos(s->phase);
            at.x = (s->x << 8) + (fixMul(cosA, a) - fixMul(sinA, along));
            at.y = (s->y << 8) + (fixMul(sinA, a) + fixMul(cosA, along));
            break;
        case 19:
            t = (s->y - s->open) << 8;
            if (t > at.y)
                at.y = t;
            t = (s->y + s->open) << 8;
            if (t < at.y)
                at.y = t;
            break;
        case 20:
            t = (s->x - s->open) << 8;
            if (t > at.x)
                at.x = t;
            t = (s->x + s->open) << 8;
            if (t < at.x)
                at.x = t;
            break;
        case 21:
            if (-s->height / 8 * 256 > dy)
                at.y = y;
            break;
        case 22:
            if (s->height / 8 * 256 < dy)
                at.y = y;
            break;
        case 23:
            if (s->size / 8 * 256 < dx)
                at.x = x;
            break;
        case 24:
            if (-s->size / 8 * 256 > dx)
                at.x = x;
            break;
        case 25:
            if (s->phase < 0x8000) {
                at.x = x;
                at.y = y;
            }
            break;
        case 26:
            if (-s->height / 8 * 256 > dy)
                at.y = y;
            break;
        case 27:
            if (s->height / 8 * 256 < dy)
                at.y = y;
            break;
        case 28:
            if (s->size / 8 * 256 < dx)
                at.x = x;
            break;
        case 29:
            if (-s->size / 8 * 256 > dx)
                at.x = x;
            break;
        case 30:
            fx = dx;
            fy = dy;
            d = sqrt(fx * fx + fy * fy);
            a = s->phase & 0xffff;
            if (a > 0x8000)
                a = 0x10000 - a;
            r = fixMul(s->size << 8, a);
            if (d > r) {
                at.x = (s->x << 8) - mulDiv(dx, r, d);
                at.y = (s->y << 8) - mulDiv(dy, r, d);
            }
            break;
        }
    }
    at.x -= p->x;
    at.y -= p->y;
    at.z -= p->z;
    return at;
}

VEC sub_38f00(VEC *p, int section)
{
    VEC a, b;

    a = sub_38820(p, section);
    b = sub_38340(p);
    b.x += a.x;
    b.y += a.y;
    b.z += a.z;
    return b;
}

/* Keeps the player's ship inside the tunnel */
int sub_38f90(void)
{
    VEC at;
    int hit = 0;

    {
        VEC a, b;

        at.x = D_7cb04.x + 0x8000;
        at.y = D_7cb04.y + 0x8000;
        at.z = D_7cb04.z - 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x - 0x8000;
        at.y = D_7cb04.y + 0x8000;
        at.z = D_7cb04.z - 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x - 0x8000;
        at.y = D_7cb04.y - 0x8000;
        at.z = D_7cb04.z - 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x + 0x8000;
        at.y = D_7cb04.y - 0x8000;
        at.z = D_7cb04.z - 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x + 0x8000;
        at.y = D_7cb04.y + 0x8000;
        at.z = D_7cb04.z + 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x - 0x8000;
        at.y = D_7cb04.y + 0x8000;
        at.z = D_7cb04.z + 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x - 0x8000;
        at.y = D_7cb04.y - 0x8000;
        at.z = D_7cb04.z + 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    {
        VEC a, b;

        at.x = D_7cb04.x + 0x8000;
        at.y = D_7cb04.y - 0x8000;
        at.z = D_7cb04.z + 0x8000;
        a = sub_38820(&at, 0x10000);
        b = sub_38340(&at);
        b.x += a.x;
        b.y += a.y;
        b.z += a.z;
        at = b;
        D_7cb04.x += at.x;
        D_7cb04.y += at.y;
        D_7cb04.z += at.z;
        if (at.x || at.y || at.z)
            hit = 1;
    }
    return hit;
}

/* Whether it touches the wall of the tunnel */
int sub_39820(VEC *p, int section)
{
    VEC b, a, sum;

    a = sub_38820(p, section);
    b = sub_38340(p);
    b.x += a.x;
    b.y += a.y;
    b.z += a.z;
    sum = b;
    if (sum.x || sum.y || sum.z)
        return 1;
    return 0;
}

/* Draws the end of a tunnel */
void sub_398c0(SECTION *sections, int n, GROUNDTEXTURE *textures)
{
    int i, face[22];
    SCALE scale;
    SECTION *p = &sections[n];

    for (i = 0; i < p->count; i++)
        worldToView(100 + i, &p->outer[i]);
    scale.scale = 14;
    sub_16200(&scale);
    face[2] = 0;
    face[3] = 0;
    face[4] = 0;
    face[5] = 0;
    face[1] = p->count;
    for (i = 0; i < p->count; i++)
        face[6 + i] = 100 + i;
    sub_15a80(face);
}

void sub_39970(SECTION *p, int n, GROUNDTEXTURE *textures)
{
    SECTION *a, *b;

    if (n < 0 || n > 127)
        fatalError("Bad tunnel draw");
    if (p[n].end != 2)
        sub_37bd0(&p[n], n, textures);
    if (n > 0) {
        if (p[n].count == p[n - 1].count && p[n].turn != p[n - 1].unknown1c && p[n].count == 4 && p[n - 1].count == 4)
            sub_351a0(p, n);
    }
    b = &p[n];
    if (b->end) {
        sub_107a0(&textures[b->texture]);
        sub_37620(b);
    }
}

/* The mouth of a tunnel in the ground */
void sub_39a70(VEC *p, SECTION *sections, GROUNDTEXTURE *textures)
{
    CAMERA camera;
    SCALE scale;
    VEC v;
    int i, d, heading, pitch;
    float length;

    v = sub_3e3b0(p->z, p->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    d = 0x400000;
    for (i = 4; i >= 0; i--) {
        D_101374 = i == 0;
        camera.at.x = p->x + fixMul(v.x, d);
        camera.at.y = p->y + fixMul(v.y, d);
        camera.at.z = p->z + fixMul(v.z, d);
        sub_157c0(&camera);
        scale.scale = 256;
        sub_16510(&scale);
        sub_1d220(pitch, 0, heading, 0, 0, 0);
        viewX += sections->x - sections[i].x;
        viewY += sections->y - sections[i].y;
        if (i == 4)
            sub_398c0(sections, i, textures);
        sub_39970(sections, i, textures);
        d -= 0x100000;
        popMatrix();
    }
}

/* The number of a texture of the tunnel among those that are loaded */
int sub_39c20(int n)
{
    int i, found;

    if (n < 0 || n >= D_101380)
        fatalError("Bad texture index");
    found = -1;
    for (i = 0; i < D_101364; i++)
        if (!strcmp(D_e38b4[i].name, D_ff91c[n].name)) {
            found = i;
            break;
        }
    if (found == -1) {
        found = D_101364;
        strcpy(D_e38b4[found].name, D_ff91c[n].name);
        D_e38b4[found].changed = 0;
        sub_107a0(&D_e38b4[found]);
        D_101364++;
        if (D_101364 > 128)
            fatalError("tltc too big!");
    }
    return found;
}

void sub_39d30(int *a, int *b)
{
    int t = *a;

    *a = *b;
    *b = t;
}

void writeTunnelList(char *name)
{
    int i;
    FILE *f = openFile("data", name, "wt");

    if (!f)
        fatalError("Unable to open tunnel list");
    fprintf(f, "%d\n", D_101360);
    for (i = 0; i < D_101360; i++) {
        fprintf(f, "%s\n", D_e44dc[i].name);
        fprintf(f, "%d,%d,%d\n", D_e44dc[i].from.x, D_e44dc[i].from.y, D_e44dc[i].from.z);
        fprintf(f, "%d,%d,%d\n", D_e44dc[i].to.x, D_e44dc[i].to.y, D_e44dc[i].to.z);
        fprintf(f, "%d\n", D_e44dc[i].hasStart);
        fprintf(f, "%s\n", D_e44dc[i].unknown48);
        fprintf(f, "%s\n", D_e44dc[i].unknown58);
        fprintf(f, "%d\n", D_e44dc[i].hasFinish);
        fprintf(f, "%s\n", D_e44dc[i].unknown68);
        fprintf(f, "%s\n", D_e44dc[i].unknown78);
        fprintf(f, "%d\n", D_e44dc[i].unknown1738);
    }
    fclose(f);
}

void sub_3a710(VEC *p, SECTION *s)
{
    int heading, pitch;
    VEC v;
    CAMERA camera;
    float length;
    SCALE scale;

    v = sub_3e3b0(p->z, p->x);
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
    length = sqrt((float)v.x * (float)v.x + (float)v.z * (float)v.z);
    heading = atan2(v.x, v.z) / PI * 32768.0;
    pitch = -atan2(v.y, length) / PI * 32768.0;
    camera.at.x = p->x;
    camera.at.y = p->y;
    camera.at.z = p->z;
    sub_157c0(&camera);
    scale.scale = 256;
    sub_16510(&scale);
    sub_1d220(pitch, 0, heading, 0, 0, 0);
    D_10111c = *s;
    D_10111c.phase = (D_64e08 & 0x7fff) - frameTime;
    drawElectric(&D_10111c);
    popMatrix();
}

/* Draws the tunnels' mouths near a place on the map */
void addTunnel(int x, int z)
{
    VEC at, v;
    int i, a, b, c, state;
    signed char dx, dz;

    a = viewA;
    b = viewB;
    c = viewC;
    state = sub_158f0();
    D_104e20 = 0;
    if (D_105130[D_1065f8].unknown == 5)
        return;
    for (i = 0; i < D_101360; i++) {
        if (D_e44dc[i].hasStart) {
            at.x = D_e44dc[i].from.x;
            at.z = D_e44dc[i].from.z;
            v = sub_3e5f0(at.x, at.z);
            dx = v.x - x;
            dx = abs(dx);
            dz = v.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                D_104bac[D_104e20] = v;
                D_104c24[D_104e20].changed = 0;
                strcpy(D_104c24[D_104e20].name, D_e44dc[i].unknown58);
                D_104e20++;
                if (D_104e20 >= 10)
                    fatalError("Too many tunnels!");
                at.y = sub_3c940(at.z, at.x);
                sub_39a70(&at, D_e44dc[i].start, D_e38b4);
            }
        }
        if (D_e44dc[i].hasFinish) {
            at.x = D_e44dc[i].to.x;
            at.z = D_e44dc[i].to.z;
            v = sub_3e5f0(at.x, at.z);
            dx = v.x - x;
            dx = abs(dx);
            dz = v.z - z;
            dz = abs(dz);
            if (dx < 5 && dz < 5) {
                D_104bac[D_104e20] = v;
                D_104c24[D_104e20].changed = 0;
                strcpy(D_104c24[D_104e20].name, D_e44dc[i].unknown78);
                D_104e20++;
                if (D_104e20 >= 10)
                    fatalError("Too many tunnels!");
                at.y = sub_3c940(at.z, at.x);
                sub_39a70(&at, D_e44dc[i].finish, D_e38b4);
                at.x = D_e44dc[i].to.x;
                at.z = D_e44dc[i].to.z;
                at.y = sub_3c940(at.z, at.x);
                sub_3a710(&at, D_e44dc[i].finish);
            }
        }
    }
    viewA = a;
    viewB = b;
    viewC = c;
    sub_158e0(state);
}
