#include "game.h"

/* declared by address */
extern int D_67b3c, D_68a7c, D_68a80, D_7ced4, D_ad970, D_db060;
int playSoundAt();
int sub_107a0();
int sub_19330();
int sub_19a30();
int sub_19c40();
int sub_19e00();
int sub_1a190();
int sub_1bee0();
int sub_1c470();
int sub_29290();
int sub_2edf0();
int sub_40550();
int sub_40ae0();
int sub_4eae0();
void sub_1c040();
void sub_1c830();

typedef struct {
    int time;
    VEC at;
    int model;
} PUFF;

/* The start of an enemy, or something made to look like one. */
typedef struct {
    VEC at;
    int unknown[13];
} PLACE;

extern PUFF puffs[8];

extern int D_ad948, D_ad94c;

void sub_1c610(PUFF *p);
void sub_1c8e0();
void sub_1e720(void (*draw)(), void *p, VEC *at, int size);
void sub_19860(PLACE *p, int size, int a, int b);

typedef struct { int unknown0, unknown4, used, owner, model; VEC at; int turn[3], m[9], unknown50, unknown54, unknown58; } SHOT;
extern SHOT D_a7d40[256];
/* An explosion */
typedef struct { int size; VEC at; int unknown10, time, end, speed; } BLAST;
extern BLAST D_a7af8[16];
extern int *D_a7cf8[18], *D_ad964, *D_ad968;
typedef struct { VEC at; int unknown[22], model, unknown2[7], alive, unknown3[11]; } TARGET;
extern TARGET *D_68158;
typedef struct { int time; VEC at; int model; } FLASH;
extern FLASH D_a5f90[8];
typedef struct { int unknown0, clock, used, owner, model; VEC at; int turn[3], target, speed; } TRAIL;
extern TRAIL D_a68d0[16];
extern int D_679c4[23];

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern char *D_678ec[18], *D_67ae0[4], D_a7ad0[24], D_a7ae8[16];
extern int D_6797c[18], *D_ad950[4], partsFlag;

VEC sub_29050(TARGET *);

void loadWeaponModels(void)
{
    int i;

    sprintf(D_a7ad0, "exp1.raw");
    sprintf(D_a7ae8, "exp2.raw");
    for (i = 0; i < 18; i++)
        D_a7cf8[i] = loadModel(D_678ec[i]);
    for (i = 0; i < 256; i++)
        D_a7d40[i].used = 0;
    for (i = 0; i < 16; i++)
        D_a7af8[i].size = 0;
    D_ad968 = loadModel("bradmis.bin");
    for (i = 0; i < 16; i++)
        D_a68d0[i].used = 0;
    D_ad964 = loadModel("fireball.bin");
    for (i = 0; i < 4; i++)
        D_ad950[i] = loadModel(D_67ae0[i]);
    if (D_68a80 > 1)
        for (i = 0; i < 18; i++)
            D_6797c[i] *= 2;
}

void sub_18ed0(void)
{
    int i;

    for (i = 0; i < 18; i++) {
        sub_40550(D_a7cf8[i]);
        D_a7cf8[i] = 0;
    }
    sub_40550(D_ad968);
    D_ad968 = 0;
    sub_40550(D_ad964);
    D_ad964 = 0;
}

/* The pictures of the explosions are loaded before they are wanted */
void loadExplosionTextures(void)
{
    int i;
    GROUNDTEXTURE t;

    for (i = 0; i < 256; i++)
        D_a7d40[i].used = 0;
    for (i = 0; i < 16; i++)
        D_a68d0[i].used = 0;
    for (i = 0; i < 16; i++)
        D_a7af8[i].size = 0;
    for (i = 0; i < 16; i++) {
        t.changed = 0;
        sprintf(t.name, "blast%d.raw", i + 1);
        sub_107a0(&t);
        t.changed = 0;
        sprintf(t.name, "bigex%d.raw", i + 1);
        sub_107a0(&t);
        t.changed = 0;
        sprintf(t.name, "billow%d.raw", i + 1);
        sub_107a0(&t);
    }
    for (i = 0; i < 4; i++) {
        t.changed = 0;
        sprintf(t.name, "puff%d.raw", i + 1);
        sub_107a0(&t);
    }
    if (partsFlag)
        for (i = 0; i < 4; i++)
            sub_40ae0(D_ad950[i]);
}

/* Fires: b is whose shot it is */
SHOT *sub_19070(PLACE *from, int a, int b, int owner, int model)
{
    int i, found;
    SHOT *p;

    if (!owner)
        found = 0;
    else
        found = 128;
    for (i = found; i < found + 128; i++)
        if (!D_a7d40[i].used) {
            found = i;
            break;
        }
    p = &D_a7d40[found];
    p->at.x = from->at.x;
    p->at.y = from->at.y;
    p->at.z = from->at.z;
    p->turn[0] = from->unknown[0];
    p->turn[1] = from->unknown[1];
    p->turn[2] = from->unknown[2];
    p->m[0] = from->unknown[4];
    p->m[1] = from->unknown[5];
    p->m[2] = from->unknown[6];
    p->m[3] = from->unknown[7];
    p->m[4] = from->unknown[8];
    p->m[5] = from->unknown[9];
    p->m[6] = from->unknown[10];
    p->m[7] = from->unknown[11];
    p->m[8] = from->unknown[12];
    p->unknown4 = 0x20000;
    p->owner = owner;
    p->unknown0 = a;
    p->used = b;
    if (!owner && !D_7ced4)
        p->unknown58 = 1;
    else
        p->unknown58 = 0;
    p->model = model;
    if (D_7ced4 && owner == D_68a7c)
        sub_4eae0(p);
    p->unknown54 = 0;
    p->unknown50 = 0x7fffffff;
    return p;
}

void playExplosionSound(VEC *at)
{
    switch (rand() * 5U / 32767) {
    case 0:
        playSoundAt("exp1.wav", 0, at);
        break;
    case 1:
        playSoundAt("exp2.wav", 0, at);
        break;
    case 2:
        playSoundAt("exp3.wav", 0, at);
        break;
    case 3:
        playSoundAt("exp4.wav", 0, at);
        break;
    case 4:
        playSoundAt("exp5.wav", 0, at);
        break;
    }
}

void sub_1a000(unsigned *p)
{
    switch (*p) {
    case 0:
        sub_19e00(p);
        break;
    case 3:
        sub_19c40(p);
        break;
    default:
        sub_19a30(p);
        break;
    }
}

void sub_1a030(void)
{
    BLAST *p = D_a7af8;
    VEC at;
    int i;

    for (i = 0; i < 16; i++) {
        if (p[i].end > 0) {
            at.x = p[i].at.x;
            at.y = p[i].at.y;
            at.z = p[i].at.z;
            p[i].time += fixMul(p[i].speed, frameTime);
            if (p[i].time > p[i].end)
                p[i].end = 0;
            else
                sub_1e720(sub_1a000, &p[i], &at, p[i].unknown10);
        }
    }
}

/* A missile leaves */
TRAIL *sub_1a0c0(PLACE *from, int model, int a, int target, int owner, int time)
{
    int i, found;
    VEC at;
    TRAIL *p;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!D_a68d0[i].used) {
            found = i;
            break;
        }
    p = &D_a68d0[found];
    p->at.x = from->at.x;
    p->at.y = from->at.y;
    p->at.z = from->at.z;
    p->turn[0] = from->unknown[0];
    p->turn[1] = from->unknown[1];
    p->turn[2] = from->unknown[2];
    p->clock = 0x30000;
    p->speed = 0x4000;
    p->unknown0 = a;
    p->used = time;
    p->target = target;
    p->owner = owner;
    p->model = model;
    if (!owner) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        playSoundAt("missile.wav", 2, &at);
    }
    return p;
}

/* How much light a piece of the tunnel gets from shots and explosions */
int sub_1a7a0(int n)
{
    SHOT *p = D_a7d40;
    BLAST *q;
    int i, light = 0, from = n << 20, to = (n + 1) << 20;

    for (i = 0; i < 256; i++)
        if (p[i].used && from < p[i].at.z && to > p[i].at.z)
            light += 4096;
    q = D_a7af8;
    for (i = 0; i < 16; i++)
        if (q[i].size && from < q[i].at.z && to > q[i].at.z)
            light += 16384;
    return light;
}

int sub_1a820(void)
{
    SHOT *p = D_a7d40;
    BLAST *q;
    int i, light = 0;

    for (i = 0; i < 256; i++)
        if (p[i].used)
            light += 4096;
    q = D_a7af8;
    for (i = 0; i < 16; i++)
        if (q[i].size)
            light += 16384;
    return light;
}

int sub_1b3d0(int model)
{
    TRAIL *p = D_a68d0;
    int found = 0, i;

    for (i = 0; i < 16; i++, p++)
        if (p->used && model == p->model) {
            found = 1;
            break;
        }
    return found;
}

/* The next enemy to aim at, or -1 */
int sub_1b400(void)
{
    int i, n = D_67b3c, found = -1;
    TARGET *p;

    for (i = 0; i < D_db060; i++) {
        p = D_68158 + n;
        if (p->alive && p->model != 301 && sub_1e500(p->at.x, p->at.y, p->at.z, 0)) {
            found = n;
            break;
        }
        n++;
        if (n >= D_db060)
            n = 0;
    }
    n++;
    if (n >= D_db060)
        n = 0;
    D_67b3c = n;
    return found;
}

/* Everybody is hit */
void sub_1b600(void)
{
    int i;
    TARGET *p;
    VEC at;

    for (i = 0; i < D_db060; i++) {
        p = &D_68158[i];
        if (p->alive) {
            at = sub_29050(p);
            sub_29290(&at, 65536);
        }
    }
    sub_2edf0(2);
}

int sub_1ba60(void)
{
    int n = 0;

    do {
        D_ad970++;
        if (D_ad970 >= 23)
            D_ad970 = 0;
        n++;
        if (D_679c4[D_ad970])
            return D_ad970;
    } while (n < 23);
    fatalError("Weapon hose");
    return D_ad970;
}

void sub_1c020(void)
{
    sub_19330();
    sub_1a030();
    sub_1a190();
    sub_1bee0();
    sub_1c470();
    sub_1c830();
    sub_1c040();
}

void sub_1c040(void)
{
    int i;
    FLASH *p;
    VEC at;

    for (i = 0, p = D_a5f90; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            sub_1e720(sub_1c8e0, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void sub_1c5a0(VEC *at, int model)
{
    PUFF *p;
    int i, found = -1;

    for (i = 0; i < 8; i++)
        if (puffs[i].time == 0) {
            found = i;
            break;
        }
    if (found != -1) {
        p = &puffs[found];
        p->at.x = at->x;
        p->at.y = at->y;
        p->at.z = at->z;
        p->time = 32768;
        p->model = model;
    }
}

void sub_1c830(void)
{
    PUFF *p;
    int i;
    VEC at;

    for (i = 0, p = puffs; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            sub_1e720(sub_1c610, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void sub_1c8a0(VEC *at)
{
    PLACE p;

    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p, 60000, 1, 2);
}

void sub_1cb00(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(rand() - 16384, size * 4);
        p.at.y = at->y + fixMul(rand() - 16384, size * 4);
        p.at.z = at->z + fixMul(rand() - 16384, size * 4);
        sub_19860(&p, size * 2, 2, 0);
    }
    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p, size * 4, 2, 1);
}

void sub_1cbc0(void)
{
    if (D_ad948) {
        D_ad948 = 0;
        D_b46e4[D_ad94c].used = 0;
    }
}
