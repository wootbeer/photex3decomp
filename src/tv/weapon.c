#include "game.h"

/* declared by address */
extern int D_64d48, D_67888, D_67b3c, D_67b40, D_67b44, D_68a7c, D_68a80, D_7cb20, D_7cb24, D_7cb28, D_7cb2c, D_7cb30,
    D_7cb34, D_7cb38, D_7cb3c, D_7cb40, D_7ced4, D_7cfdc, D_7cfe0, D_ad970, D_db060;
int addObject();
int playSoundAt();
int popMatrix();
int sub_107a0();
int sub_133b0();
int sub_157c0();
int sub_16350();
int sub_16510();
int sub_19330();
int sub_1a190();
int sub_29290();
int sub_2edf0();
int sub_3c940();
int sub_40550();
int sub_40ae0();
int sub_4eae0();
void sub_1c040();
void sub_1c0b0();
void sub_1c470();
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

typedef struct { int unknown0, unknown4, used, owner, model; VEC at; int turn[3], m[9], unknown50, unknown54, unknown58; } SHOT;
extern SHOT D_a7d40[256];
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
extern BLAST D_a7af8[16];
BLAST *sub_19860(VEC *p, int size, int kind, int flags);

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

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int unknown00, count, vertex, flag, unknown10, unknown14, v[4]; } FACE;
typedef struct { int unknown; VEC at; } CAMERA;
extern struct { int u, v, unknown[6]; } D_69290[4];
int worldToView(int, VEC *);
int sub_1d220(int, int, int, int, int, int);

typedef struct { VEC at; int pitch, bank, heading, speed, owner, hit, gravity, vx, vy, vz, time; } BOMB;
extern BOMB D_a6c10[64];
/* A part of something that exploded */
typedef struct { int time; VEC at, speed; int gravity; VEC turn, spin; int unknown38, model; } PART;
extern PART D_a6030[32];
VEC sub_3e3b0(int, int), sub_38f00(VEC *, int), unitVectorFloat(VEC *);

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
        D_a7af8[i].kind = 0;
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
        D_a7af8[i].kind = 0;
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

/* Starts an explosion: kind 0 and 3 on the ground, 1 in the air, 2 the same and not as fast.
   flags: 1 parts fly away, 2 no sound, and faster */
BLAST *sub_19860(VEC *p, int size, int kind, int flags)
{
    int i;
    int n;
    int quiet;
    int slot;
    VEC at;

    quiet = flags & 2;
    flags &= 1;
    slot = 0;
    for (i = 0; i < 16; i++)
        if (!D_a7af8[i].end) {
            slot = i;
            break;
        }
    D_a7af8[slot].speed = 65536;
    if (kind == 2) {
        kind = 1;
        D_a7af8[slot].speed = rand() + 0x4000;
    }
    D_a7af8[slot].at.x = p->x;
    D_a7af8[slot].at.z = p->z;
    if (kind == 0 || kind == 3) {
        D_a7af8[slot].at.y = sub_3c940(p->z, p->x);
        D_a7af8[slot].size = size * 2;
        n = rand() * 8U / 32767 + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                sub_1c0b0(p, 0);
    } else {
        D_a7af8[slot].at.y = p->y;
        D_a7af8[slot].size = size;
        n = rand() * 8U / 32767 + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                sub_1c0b0(p, 1);
    }
    D_a7af8[slot].end = 0x20000;
    D_a7af8[slot].time = 0;
    D_a7af8[slot].kind = kind;
    if (!quiet) {
        at.x = p->x;
        at.y = p->y;
        at.z = p->z;
        playExplosionSound(&at);
    } else
        D_a7af8[slot].speed *= 2;
    return &D_a7af8[slot];
}

void sub_19a30(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 4096;
    if (n > 15) {
        p->end = 0;
        return;
    }
    if (n < 0) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "blast%d.raw", n + 1);
    sub_107a0(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    sub_157c0(&camera);
    D_69290[0].u = 0x40000;
    D_69290[0].v = 0x40000;
    D_69290[1].u = 0xfb0000;
    D_69290[1].v = 0x40000;
    D_69290[2].u = 0xfb0000;
    D_69290[2].v = 0xfb0000;
    D_69290[3].u = 0x40000;
    D_69290[3].v = 0xfb0000;
    light.scale = 256;
    sub_16510(&light);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    v.x = -p->size / 256;
    v.y = -p->size / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->size / 256;
    v.y = -p->size / 256;
    worldToView(1, &v);
    v.x = p->size / 256;
    v.y = p->size / 256;
    worldToView(2, &v);
    v.x = -p->size / 256;
    v.y = p->size / 256;
    worldToView(3, &v);
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = -65535;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_16350(&face);
    popMatrix();
}

void sub_19c40(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 4096;
    if (n > 15) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "billow%d.raw", n + 1);
    sub_107a0(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    sub_157c0(&camera);
    D_69290[0].u = 0x40000;
    D_69290[0].v = 0x40000;
    D_69290[1].u = 0xfb0000;
    D_69290[1].v = 0x40000;
    D_69290[2].u = 0xfb0000;
    D_69290[2].v = 0xfb0000;
    D_69290[3].u = 0x40000;
    D_69290[3].v = 0xfb0000;
    light.scale = 256;
    sub_16510(&light);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    w = p->size / 256;
    v.x = -w;
    v.y = w + w / 2;
    v.z = 0;
    worldToView(0, &v);
    v.x = w;
    v.y = w + w / 2;
    worldToView(1, &v);
    v.x = w;
    v.y = w / 2 - w;
    worldToView(2, &v);
    v.x = -w;
    v.y = w / 2 - w;
    worldToView(3, &v);
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = -65535;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_16350(&face);
    popMatrix();
}

void sub_19e00(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 6144;
    if (n > 15) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "bigex%d.raw", n + 1);
    sub_107a0(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    sub_157c0(&camera);
    D_69290[0].u = 0x40000;
    D_69290[0].v = 0xfb0000;
    D_69290[1].u = 0xfb0000;
    D_69290[1].v = 0xfb0000;
    D_69290[2].u = 0xfb0000;
    D_69290[2].v = 0x40000;
    D_69290[3].u = 0x40000;
    D_69290[3].v = 0x40000;
    light.scale = 256;
    sub_16510(&light);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    v.x = -p->size / 512;
    v.y = 0;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->size / 512;
    v.y = 0;
    worldToView(1, &v);
    v.x = p->size / 512;
    v.y = p->size / 256;
    worldToView(2, &v);
    v.x = -p->size / 512;
    v.y = p->size / 256;
    worldToView(3, &v);
    face.count = 4;
    face.vertex = 0;
    face.flag = 0;
    face.unknown10 = -65535;
    face.unknown14 = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    sub_16350(&face);
    popMatrix();
}

void sub_1a000(BLAST *p)
{
    switch ((unsigned)p->kind) {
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
                sub_1e720(sub_1a000, &p[i], &at, p[i].size);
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
        if (q[i].kind)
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

/* A shot from under a wing, the left one and the right one in turn */
void sub_1b490(int a, int b, int c)
{
    PLACE p;
    int d;

    p = *(PLACE *)&D_7cb04;
    d = fixMul(frameTime, 0x200000);
    p.at.x -= fixMul(D_7cb28, d);
    p.at.y -= fixMul(D_7cb34, d);
    p.at.z -= fixMul(D_7cb40, d);
    p.at.x += D_7cb28 / 2;
    p.at.y += D_7cb34 / 2;
    p.at.z += D_7cb40 / 2;
    D_67b40 = 1 - D_67b40;
    if (D_67b40) {
        p.at.x += D_7cb20;
        p.at.y += D_7cb2c;
        p.at.z += D_7cb38;
    } else {
        p.at.x -= D_7cb20;
        p.at.y -= D_7cb2c;
        p.at.z -= D_7cb38;
    }
    p.at.x -= D_7cb24;
    p.at.y -= D_7cb30;
    p.at.z -= D_7cb3c;
    sub_1a0c0(&p, a, b, 0x400000, 0, c + 1);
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

/* Throws something so that it comes down at a place */
BOMB *sub_1bd70(VEC *from, VEC *to, int hit, int owner, int speed)
{
    int i, s, c;
    BOMB *p;
    float x, z, d, v, t, y, y2, vy;

    p = 0;
    for (i = 0; i < 64; i++)
        if (!D_a6c10[i].speed) {
            p = &D_a6c10[i];
            break;
        }
    if (!p)
        p = D_a6c10;
    x = (to->x - from->x) * (1 / 256.0);
    z = (to->z - from->z) * (1 / 256.0);
    d = sqrt(x * x + z * z);
    v = speed * (1 / 256.0);
    t = d / v;
    p->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    vy = (y2 - y - -4096.0f * t * t * 0.5) / t;
    p->vx = v * 256.0;
    p->gravity = -0x100000;
    p->vz = p->vx;
    s = fixSin(p->heading);
    c = fixCos(p->heading);
    p->vx = fixMul(s, p->vx);
    p->vz = fixMul(c, p->vz);
    p->vy = vy * 256.0;
    p->at.x = from->x;
    p->at.y = from->y;
    p->at.z = from->z;
    p->bank = 0;
    p->time = 0x80000;
    p->speed = speed;
    p->owner = owner;
    p->hit = hit;
    return p;
}

/* What was thrown */
void sub_1bee0(void)
{
    BOMB *p;
    int i;
    PLACE place;
    VEC at;

    for (i = 0; i < 64; i++) {
        p = &D_a6c10[i];
        if (p->speed) {
            p->vy += fixMul(frameTime, p->gravity);
            p->at.x += fixMul(frameTime, p->vx);
            p->at.y += fixMul(frameTime, p->vy);
            p->at.z += fixMul(frameTime, p->vz);
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            if (sub_133b0(&at, p->hit))
                p->speed = 0;
            p->pitch = -atan2(p->vy, p->speed) / 3.1415926535 * 32768.0;
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.unknown[0] = D_7cfe0;
            place.unknown[1] = 0;
            place.unknown[2] = D_7cfdc;
            addObject(&place, D_ad964, 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->speed = 0;
        }
    }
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

/* A part flies away */
void sub_1c0b0(VEC *at, unsigned kind)
{
    int i, a, b, c;
    PART *p;

    if (partsFlag) {
        i = D_67b44;
        D_67b44++;
        if (D_67b44 >= 32)
            D_67b44 = 0;
        p = &D_a6030[i];
        p->gravity = -0x100000;
        p->at.x = at->x;
        p->at.y = at->y;
        p->at.z = at->z;
        switch (kind) {
        case 0:
            a = rand() / 4 + 0x2000;
            break;
        case 1:
            a = rand() - 0x4000;
            break;
        }
        b = rand() * 2;
        p->speed.x = fixMul(fixCos(b), 1000000);
        p->speed.z = fixMul(fixSin(b), 1000000);
        p->speed.y = fixMul(fixSin(a), 1000000);
        c = fixCos(a);
        p->speed.x = fixMul(c, p->speed.x);
        p->speed.z = fixMul(c, p->speed.z);
        p->turn.x = p->turn.y = p->turn.z = 0;
        p->spin.x = rand() * 4 - 65536;
        p->spin.y = rand() * 4 - 65536;
        p->spin.z = rand() * 4 - 65536;
        p->model = rand() * 4U / 32767;
        p->time = 0x30000;
    }
}

/* It bounces on the ground, or in a tunnel on the walls */
void sub_1c220(PART *p)
{
    VEC n, v, at, r;
    int d, y;

    if (D_64d48 != 1) {
        if (D_7cfe8 > D_67888 && D_67888 > p->at.y) {
            p->time = 0;
            return;
        }
        y = sub_3c940(p->at.z, p->at.x);
        if (y > p->at.y) {
            p->at.y = y;
            n = sub_3e3b0(p->at.z, p->at.x);
            v.x = p->speed.x;
            v.y = p->speed.y;
            v.z = p->speed.z;
            v.x = -v.x;
            v.y = -v.y;
            v.z = -v.z;
            d = fixMul(v.x, n.x) + fixMul(v.y, n.y) + fixMul(v.z, n.z);
            d *= 2;
            r.x = fixMul(n.x, d) - v.x;
            r.y = fixMul(n.y, d) - v.y;
            r.z = fixMul(n.z, d) - v.z;
            p->speed.x = r.x;
            p->speed.y = r.y;
            p->speed.z = r.z;
        }
    } else {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        n = sub_38f00(&at, 0);
        if (n.x | n.y | n.z) {
            n = unitVectorFloat(&n);
            p->at.x += n.x;
            p->at.y += n.y;
            p->at.z += n.z;
            v.x = p->speed.x;
            v.y = p->speed.y;
            v.z = p->speed.z;
            v.x = -v.x;
            v.y = -v.y;
            v.z = -v.z;
            d = fixMul(v.x, n.x) + fixMul(v.y, n.y) + fixMul(v.z, n.z);
            d *= 2;
            r.x = fixMul(n.x, d) - v.x;
            r.y = fixMul(n.y, d) - v.y;
            r.z = fixMul(n.z, d) - v.z;
            p->speed.x = r.x;
            p->speed.y = r.y;
            p->speed.z = r.z;
        }
    }
}

/* The parts */
void sub_1c470(void)
{
    int i;
    PART *p;
    PLACE place;

    p = D_a6030;
    for (i = 0; i < 32; i++, p++)
        if (p->time) {
            p->speed.y += fixMul(frameTime, p->gravity);
            p->at.x += fixMul(frameTime, p->speed.x);
            p->at.y += fixMul(frameTime, p->speed.y);
            p->at.z += fixMul(frameTime, p->speed.z);
            p->turn.x += fixMul(frameTime, p->spin.x);
            p->turn.y += fixMul(frameTime, p->spin.y);
            p->turn.z += fixMul(frameTime, p->spin.z);
            sub_1c220(p);
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.unknown[0] = p->turn.x;
            place.unknown[1] = p->turn.y;
            place.unknown[2] = p->turn.z;
            addObject(&place, D_ad950[p->model], 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

/* A puff of smoke, if there is room for one */
void sub_1c5a0(VEC *at, int model)
{
    int i, slot;
    PUFF *p;

    slot = -1;
    for (i = 0; i < 8; i++)
        if (!puffs[i].time) {
            slot = i;
            break;
        }
    if (slot != -1) {
        p = &puffs[slot];
        p->at.x = at->x;
        p->at.y = at->y;
        p->at.z = at->z;
        p->time = 0x8000;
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
    sub_19860(&p.at, 60000, 1, 2);
}

void sub_1cb00(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(rand() - 16384, size * 4);
        p.at.y = at->y + fixMul(rand() - 16384, size * 4);
        p.at.z = at->z + fixMul(rand() - 16384, size * 4);
        sub_19860(&p.at, size * 2, 2, 0);
    }
    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    sub_19860(&p.at, size * 4, 2, 1);
}

void sub_1cbc0(void)
{
    if (D_ad948) {
        D_ad948 = 0;
        D_b46e4[D_ad94c].used = 0;
    }
}
