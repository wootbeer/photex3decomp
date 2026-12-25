#include "game.h"

/* declared by address */
extern int D_64ce8, D_64cf0, D_64d48, D_64d8c, D_67888, D_67af8, D_67afc, D_67b3c, D_67b40, D_67b44, D_68574, D_68a24,
    D_68a7c, D_68a80, D_7cb10, D_7cb14, D_7cb18, D_7cb20, D_7cb24, D_7cb28, D_7cb2c, D_7cb30, D_7cb34, D_7cb38,
    D_7cb3c, D_7cb40, D_7ced4, D_7cf38, D_7cf40, D_7cf64, D_7cf8c, D_7cf90, D_7cf94, D_7cfdc, D_7cfe0, D_ad940,
    D_ad944, D_ad970, D_db060;
void addObject();
int playSoundAt();
void popMatrix();
int sub_107a0();
int sub_133b0();
int sub_157c0();
int sub_16350();
int sub_16510();
int sub_16f30();
int sub_19330();
int sub_29290();
void sub_2edf0();
int sub_39820();
int sub_3c940();
int sub_3cad0();
void sub_40550();
void sub_40ae0();
void sub_41dd0();
void sub_4eae0();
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
void sub_1e720(void (*draw)(), void *p, VEC *at, int size);

typedef struct { int unknown0, unknown4, used, owner, model; VEC at; int turn[3], m[9], unknown50, unknown54, unknown58; } SHOT;
extern SHOT D_a7d40[256];
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
extern BLAST D_a7af8[16];
BLAST *sub_19860(VEC *p, int size, int kind, int flags);

extern int *D_a7cf8[18], *D_ad964, *D_ad968;
typedef struct { VEC at; int unknown0c[4], health, unknown20[17], model, unknown2[7], alive, unknown3[11]; } TARGET;
extern TARGET *D_68158;
typedef struct { int time; VEC at; int model; } FLASH;
extern FLASH D_a5f90[8];
void sub_1c8e0(FLASH *p);
typedef struct { int unknown0, clock, used, owner, target; VEC at; int turn[3], speed, smoke; } TRAIL;
extern TRAIL D_a68d0[16];
extern int D_679c4[23];

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
extern char *D_678ec[18], *D_67ae0[4], D_a7ad0[24], D_a7ae8[16];
extern int D_6797c[18], *D_ad950[4];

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

typedef struct { VEC at; int pitch, bank, heading, unknown18; int m[9]; } AIMED;
typedef struct { int have, guns; } GUNS;
extern GUNS D_a7a10[23];
extern int D_67b00[5], D_67b14[5], D_67b28[5], D_67934[18], D_67a20[23];
extern char D_7ce44[128];
SHOT *sub_19070(PLACE *from, int a, int b, int owner, int model);
void sub_1c5a0(VEC *at, int model);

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

/* Draws something that was shot, and lets it be heard when it passes by */
void drawLaser(SHOT *s)
{
    PLACE p;
    VEC at;
    int n, model;

    if ((s->owner != 2 || D_68a80 != 1) && s->owner != D_68a7c && !s->unknown54) {
        n = distance(D_7cfe4, D_7cfe8, D_7cfec, s->at.x, s->at.y, s->at.z) / 65536.0;
        if (n < s->unknown50 && n < 16) {
            at.x = s->at.x;
            at.y = s->at.y;
            at.z = s->at.z;
            if (s->model == 17)
                playSoundAt("missile.wav", 3, &at);
            else
                playSoundAt("whiz3.wav", 2, &at);
            s->unknown54 = 1;
        }
        s->unknown50 = n;
    }
    p.at.x = s->at.x;
    p.at.y = s->at.y;
    p.at.z = s->at.z;
    p.unknown[0] = s->turn[0];
    p.unknown[1] = s->turn[1];
    p.unknown[2] = s->turn[2];
    model = s->model;
    switch (model) {
    case 0:
    case 1:
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 17:
        addObject(&p, D_a7cf8[model], 65536);
        break;
    case 2:
    case 4:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        p.unknown[0] = D_7cfe0;
        p.unknown[1] = 0;
        p.unknown[2] = D_7cfdc;
        addObject(&p, D_a7cf8[model], 65536);
        break;
    }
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
            p[i].time += fixMul(frameTime, p[i].speed);
            if (p[i].time > p[i].end)
                p[i].end = 0;
            else
                sub_1e720(sub_1a000, &p[i], &at, p[i].size);
        }
    }
}

/* A missile leaves */
TRAIL *sub_1a0c0(PLACE *from, int target, int a, int speed, int owner, int time)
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
    p->smoke = 0x4000;
    p->unknown0 = a;
    p->used = time;
    p->speed = speed;
    p->owner = owner;
    p->target = target;
    if (!owner) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        playSoundAt("missile.wav", 2, &at);
    }
    return p;
}

/* The guided missiles fly */
void sub_1a190(void)
{
    PLACE smoke, o, shape;
    VEC at, v;
    TRAIL *p;
    int i, j, x, y, z, heading, pitch, speed, dx, dy, dz, fx, fy, fz, sinH, cosH, sinP, cosP;
    float d;

    p = D_a68d0;
    for (i = 0; i < 16; i++, p++) {
        if (p->used)
            for (j = 0; j < 4 && p->used; j++) {
                speed = p->used;
                at.x = p->at.x;
                at.y = p->at.y;
                at.z = p->at.z;
                if (!p->owner) {
                    if (sub_29290(&at, p->unknown0)) {
                        p->used = 0;
                        continue;
                    }
                    if (D_64d48 == 1 && sub_39820(&at, p->unknown0)) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        sub_19860(&o, 0x10000, 1, 1);
                        continue;
                    }
                } else {
                    if (sub_133b0(&at, p->unknown0)) {
                        p->used = 0;
                        continue;
                    }
                    if (D_64d48 == 1 && sub_39820(&at, p->unknown0)) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        sub_19860(&o, 0x10000, 1, 1);
                        continue;
                    }
                }
                x = p->at.x;
                y = p->at.y;
                z = p->at.z;
                if (p->target == -1) {
                    heading = p->turn[2];
                    pitch = p->turn[0];
                } else {
                    if (D_68158[p->target].health <= 0)
                        p->target = -1;
                    v = sub_29050(&D_68158[p->target]);
                    dx = DELTA(v.x, x);
                    dy = DELTA(v.y, y);
                    dz = DELTA(v.z, z);
                    d = sqrt((float)dx * (float)dx + (float)dz * (float)dz);
                    heading = atan2(dx, dz) / PI * 32768.0;
                    pitch = -atan2(dy, d) / PI * 32768.0;
                    if (pitch > 0x4000) {
                        pitch = 0x8000 - pitch;
                        heading += 0x8000;
                    }
                    if (pitch < -0x4000) {
                        pitch += 0x8000;
                        heading += 0x8000;
                    }
                }
                speed = speed + fixMul(frameTime, 0x100000);
                if (speed > p->speed)
                    speed = p->speed;
                p->turn[0] = pitch;
                p->turn[1] = 0;
                p->turn[2] = heading;
                p->used = speed;
                sinH = fixSin(heading);
                cosH = fixCos(heading);
                sinP = fixSin(pitch);
                cosP = fixCos(pitch);
                fx = fixMul(sinH, cosP);
                fy = -sinP;
                fz = fixMul(cosH, cosP);
                x += fixMul(speed, fixMul(fx, frameTime / 4));
                y += fixMul(speed, fixMul(fy, frameTime / 4));
                z += fixMul(speed, fixMul(fz, frameTime / 4));
                p->at.x = x;
                p->at.y = y;
                p->at.z = z;
                if (D_64d48 != 1) {
                    if (sub_3c940(z, x) > y) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        sub_19860(&o, 0x10000, 1, 1);
                    }
                    if (D_64d8c && sub_3cad0(z, x) < y) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        sub_19860(&o, 0x10000, 1, 1);
                    }
                }
            }
    }
    p = D_a68d0;
    for (i = 0; i < 16; i++, p++)
        if (p->used) {
            shape.at.x = p->at.x;
            shape.at.y = p->at.y;
            shape.at.z = p->at.z;
            shape.unknown[0] = p->turn[0];
            shape.unknown[1] = p->turn[1];
            shape.unknown[2] = p->turn[2];
            addObject(&shape, D_ad968, 0x10000);
            p->clock -= frameTime;
            if (p->clock < 0)
                p->used = 0;
            p->smoke -= frameTime;
            if (p->smoke < 0) {
                p->smoke += 0x4000;
                smoke.at.x = p->at.x;
                smoke.at.y = p->at.y;
                smoke.at.z = p->at.z;
                sub_1c5a0(&smoke, 0x10000);
            }
        }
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

/* The player's guns shoot straight ahead */
void sub_1a870(int kind, int speed, int model)
{
    AIMED shot;
    int d;

    shot.at.x = D_7cb04.x;
    shot.at.y = D_7cb04.y;
    shot.at.z = D_7cb04.z;
    shot.pitch = D_7cb10;
    shot.bank = D_7cb14;
    shot.heading = D_7cb18;
    shot.m[0] = D_7cb20;
    shot.m[1] = D_7cb24;
    shot.m[2] = D_7cb28;
    shot.m[3] = D_7cb2c;
    shot.m[4] = D_7cb30;
    shot.m[5] = D_7cb34;
    shot.m[6] = D_7cb38;
    shot.m[7] = D_7cb3c;
    shot.m[8] = D_7cb40;
    d = fixMul(speed, frameTime);
    if (D_64ce8) {
        d = d / 2;
        shot.at.x -= fixMul(d, D_7cb28);
        shot.at.y -= fixMul(d, D_7cb34);
        shot.at.z -= fixMul(d, D_7cb40);
    } else {
        shot.at.x -= fixMul(d, D_7cb28);
        shot.at.y -= fixMul(d, D_7cb34);
        shot.at.z -= fixMul(d, D_7cb40);
    }
    shot.at.x += D_7cb28 / 2;
    shot.at.y += D_7cb34 / 2;
    shot.at.z += D_7cb40 / 2;
    if (D_a7a10[kind].guns == 1) {
        D_67af8 = 1 - D_67af8;
        if (D_67af8) {
            shot.at.x += D_7cb20 / 2;
            shot.at.y += D_7cb2c / 2;
            shot.at.z += D_7cb38 / 2;
        } else {
            shot.at.x -= D_7cb20 / 2;
            shot.at.y -= D_7cb2c / 2;
            shot.at.z -= D_7cb38 / 2;
        }
        sub_19070(&shot, model, speed, D_68a7c, kind);
    } else if (D_a7a10[kind].guns == 2) {
        shot.at.x += D_7cb20 / 2;
        shot.at.y += D_7cb2c / 2;
        shot.at.z += D_7cb38 / 2;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb20;
        shot.at.y -= D_7cb2c;
        shot.at.z -= D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
    } else if (D_a7a10[kind].guns == 4) {
        shot.at.x += (D_7cb20 + D_7cb24) / 2;
        shot.at.y += (D_7cb2c + D_7cb30) / 2;
        shot.at.z += (D_7cb38 + D_7cb3c) / 2;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb20;
        shot.at.y -= D_7cb2c;
        shot.at.z -= D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb24;
        shot.at.y -= D_7cb30;
        shot.at.z -= D_7cb3c;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x += D_7cb20;
        shot.at.y += D_7cb2c;
        shot.at.z += D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
    }
}

void sub_1ac30(int kind, int speed, int model)
{
    AIMED shot;
    int d;

    shot.at.x = D_7cb04.x;
    shot.at.y = D_7cb04.y;
    shot.at.z = D_7cb04.z;
    shot.pitch = D_7cb10;
    shot.bank = D_7cb14;
    shot.heading = D_7cb18;
    shot.m[0] = D_7cb20;
    shot.m[1] = D_7cb24;
    shot.m[2] = D_7cb28;
    shot.m[3] = D_7cb2c;
    shot.m[4] = D_7cb30;
    shot.m[5] = D_7cb34;
    shot.m[6] = D_7cb38;
    shot.m[7] = D_7cb3c;
    shot.m[8] = D_7cb40;
    d = fixMul(speed, frameTime);
    if (!D_64ce8) {
        shot.at.x -= fixMul(d, D_7cb28);
        shot.at.y -= fixMul(d, D_7cb34);
        shot.at.z -= fixMul(d, D_7cb40);
    }
    shot.at.x += D_7cb28 / 2;
    shot.at.y += D_7cb34 / 2;
    shot.at.z += D_7cb40 / 2;
    if (D_a7a10[kind].guns != 4) {
        shot.at.x -= D_7cb24 / 4;
        shot.at.y -= D_7cb30 / 4;
        shot.at.z -= D_7cb3c / 4;
    }
    if (D_a7a10[kind].guns == 1) {
        D_67af8 = 1 - D_67af8;
        if (D_67af8) {
            shot.at.x += D_7cb20 / 2;
            shot.at.y += D_7cb2c / 2;
            shot.at.z += D_7cb38 / 2;
        } else {
            shot.at.x -= D_7cb20 / 2;
            shot.at.y -= D_7cb2c / 2;
            shot.at.z -= D_7cb38 / 2;
        }
        sub_19070(&shot, model, speed, D_68a7c, kind);
    } else if (D_a7a10[kind].guns == 2) {
        shot.at.x += D_7cb20 / 2;
        shot.at.y += D_7cb2c / 2;
        shot.at.z += D_7cb38 / 2;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb20;
        shot.at.y -= D_7cb2c;
        shot.at.z -= D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
    } else if (D_a7a10[kind].guns == 4) {
        shot.at.x += (D_7cb20 + D_7cb24) / 2;
        shot.at.y += (D_7cb2c + D_7cb30) / 2;
        shot.at.z += (D_7cb38 + D_7cb3c) / 2;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb20;
        shot.at.y -= D_7cb2c;
        shot.at.z -= D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x -= D_7cb24;
        shot.at.y -= D_7cb30;
        shot.at.z -= D_7cb3c;
        sub_19070(&shot, model, speed, D_68a7c, kind);
        shot.at.x += D_7cb20;
        shot.at.y += D_7cb2c;
        shot.at.z += D_7cb38;
        sub_19070(&shot, model, speed, D_68a7c, kind);
    }
}

/* The shots spread from five places in turn */
void sub_1b050(int kind, int speed, int model)
{
    AIMED shot;
    int i, d, sinA, cosA, sinB, cosB, sinC, cosC;

    for (i = 0; i < D_a7a10[kind].guns; i++) {
        shot.at.x = D_7cb04.x;
        shot.at.y = D_7cb04.y;
        shot.at.z = D_7cb04.z;
        shot.pitch = D_7cb10 + D_67b14[D_67afc];
        shot.bank = D_7cb14;
        shot.heading = D_7cb18 + D_67b00[D_67afc];
        sinA = fixSin(shot.pitch);
        cosA = fixCos(shot.pitch);
        sinB = fixSin(shot.bank);
        cosB = fixCos(shot.bank);
        sinC = fixSin(shot.heading);
        cosC = fixCos(shot.heading);
        shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        shot.m[2] = fixMul(sinC, cosA);
        shot.m[3] = fixMul(sinB, cosA);
        shot.m[4] = fixMul(cosB, cosA);
        shot.m[5] = -sinA;
        shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        shot.m[8] = fixMul(cosC, cosA);
        d = fixMul(speed, frameTime);
        if (!D_64ce8) {
            shot.at.x -= fixMul(d, D_7cb28);
            shot.at.y -= fixMul(d, D_7cb34);
            shot.at.z -= fixMul(d, D_7cb40);
        }
        shot.at.x += D_7cb28 / 2;
        shot.at.y += D_7cb34 / 2;
        shot.at.z += D_7cb40 / 2;
        shot.at.x -= D_7cb24 / 2;
        shot.at.y -= D_7cb30 / 2;
        shot.at.z -= D_7cb3c / 2;
        shot.at.x += fixMul(D_67b28[D_67afc], D_7cb20 / 2);
        shot.at.y += fixMul(D_67b28[D_67afc], D_7cb2c / 2);
        shot.at.z += fixMul(D_67b28[D_67afc], D_7cb38 / 2);
        sub_19070(&shot, model, speed, D_68a7c, kind);
        D_67afc++;
        if (D_67afc >= 5)
            D_67afc = 0;
    }
}

int sub_1b3d0(int model)
{
    TRAIL *p = D_a68d0;
    int found = 0, i;

    for (i = 0; i < 16; i++, p++)
        if (p->used && model == p->target) {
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
    d = fixMul(0x200000, frameTime);
    p.at.x -= fixMul(d, D_7cb28);
    p.at.y -= fixMul(d, D_7cb34);
    p.at.z -= fixMul(d, D_7cb40);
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

/* Shoots with the weapon the player has chosen */
void fireWeapon(void)
{
    VEC at, from;
    int speed;
    float x, y, z;
    GUNS *p;

    if (D_68a24)
        return;
    p = &D_a7a10[D_ad970];
    if (!p->have)
        D_ad970 = 1;
    x = D_7cf8c;
    y = D_7cf90;
    z = D_7cf94;
    from.x = D_7cb04.x;
    from.y = D_7cb04.y;
    from.z = D_7cb04.z;
    speed = sqrt(x * x + y * y + z * z);
    switch (D_ad970) {
    case 0:
        sub_1a870(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser.wav", 1, &from);
        break;
    case 1:
        sub_1ac30(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser2.wav", 1, &from);
        break;
    case 2:
        sub_1b050(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser3.wav", 1, &from);
        break;
    case 3:
        sub_1a870(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser4.wav", 1, &from);
        break;
    case 4:
        sub_1b050(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser5.wav", 1, &from);
        break;
    case 5:
        sub_1b050(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser6.wav", 1, &from);
        break;
    case 6:
        sub_1ac30(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser7.wav", 1, &from);
        break;
    case 7:
        sub_1ac30(D_ad970, speed + D_67934[D_ad970], D_6797c[D_ad970]);
        playSoundAt("laser8.wav", 1, &from);
        break;
    case 18:
        sub_1b490(-1, 0x4000, speed);
        break;
    case 19:
        sub_1b490(sub_1b400(), 0x8000, speed);
        break;
    case 20:
        sub_1b490(sub_1b400(), 0x10000, speed);
        break;
    case 21:
        sub_1b600();
        D_7cf64 = 65535;
        break;
    case 22:
        if (!D_ad948) {
            at.x = from.x;
            at.y = from.y;
            at.z = from.z;
            playSoundAt("blast7.wav", 3, &at);
            D_ad94c = playSoundAt("engine4.wav", 1, &at);
            if (D_ad94c != -1) {
                D_ad948 = 1;
                D_b46e4[D_ad94c].loop = 1;
            }
        }
        if (D_ad948) {
            D_b46e4[D_ad94c].rate += 200;
            if (D_b46e4[D_ad94c].rate > 22050)
                D_b46e4[D_ad94c].rate = 22050;
        }
        break;
    }
    if (p->have != -1) {
        p->have--;
        if (!p->have) {
            if (p->guns > 1) {
                p->guns = 1;
                p->have = -1;
            } else
                D_ad970 = 1;
        }
    }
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

/* The keys that choose weapons and shoot */
void sub_1bab0(void)
{
    VEC at;

    if (D_7cf64 > 0 && frameTime) {
        if (D_7ce44[weaponKey] || D_7cf38 == 1) {
            if (D_ad970 != 22 && D_a7a10[22].have > 0) {
                D_ad940 = D_ad970;
                D_ad970 = 22;
            }
        } else if (D_ad970 == 22)
            D_ad970 = D_ad940;
        if (D_ad970 == 22 && D_a7a10[D_ad970].have <= 0)
            D_ad970 = D_ad940;
        if (!D_7ce44[fireKey] && !D_7cf40 && D_ad970 != 22)
            D_ad944 = 65536;
        if (D_7ce44[fireKey] || D_7cf40 == 1 || D_ad970 == 22) {
            if (D_68574 && D_7cf40 == 1)
                sub_41dd0(fireKey);
            D_ad944 += frameTime * D_67a20[D_ad970];
            if (D_ad944 > 65536) {
                fireWeapon();
                D_ad944 -= 65536;
            }
        }
        if (D_ad970 != 22 && D_ad948) {
            if (D_ad948) {
                D_ad948 = 0;
                D_b46e4[D_ad94c].used = 0;
            }
            at.x = D_7cb04.x;
            at.y = D_7cb04.y;
            at.z = D_7cb04.z;
            playSoundAt("shut-dn7.wav", 3, &at);
        }
        if (D_7ce44[25] && D_7ce44[29] && D_64cf0) {
            D_a7a10[D_ad970].guns *= 2;
            if (D_a7a10[D_ad970].guns > 4)
                D_a7a10[D_ad970].guns = 1;
        }
        if (!D_68a24) {
            if (D_7ce44[2]) {
                D_7ce44[2] = 0;
                if (D_a7a10[1].have)
                    D_ad970 = 1;
            }
            if (D_7ce44[3]) {
                D_7ce44[3] = 0;
                if (D_a7a10[2].have)
                    D_ad970 = 2;
            }
            if (D_7ce44[4]) {
                D_7ce44[4] = 0;
                if (D_a7a10[3].have)
                    D_ad970 = 3;
            }
            if (D_7ce44[5]) {
                D_7ce44[5] = 0;
                if (D_a7a10[18].have)
                    D_ad970 = 18;
            }
            if (D_7ce44[6]) {
                D_7ce44[6] = 0;
                if (D_a7a10[19].have)
                    D_ad970 = 19;
            }
            if (D_7ce44[7]) {
                D_7ce44[7] = 0;
                if (D_a7a10[20].have)
                    D_ad970 = 20;
            }
            if (D_7ce44[8]) {
                D_7ce44[8] = 0;
                if (D_a7a10[21].have)
                    D_ad970 = 21;
            }
        }
    }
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
    p->vx = fixMul(p->vx, s);
    p->vz = fixMul(p->vz, c);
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
            p->vy += fixMul(p->gravity, frameTime);
            p->at.x += fixMul(p->vx, frameTime);
            p->at.y += fixMul(p->vy, frameTime);
            p->at.z += fixMul(p->vz, frameTime);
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
    int v982, i, a, b, c;
    PART *p;

    if (partsFlag) {
        i = D_67b44;
        D_67b44++;
        if (D_67b44 >= 32)
            D_67b44 = 0;
        p = &D_a6030[i];
        p->gravity = -0x100000;
        p->at.x = at->x;
        v982 = at->y;
        p->at.y = v982;
        p->at.z = at->z;
        switch (kind) {
        case 0:
            a = rand() / 4 + 0x2000;
            break;
        case 1:
            a = rand();
            a -= 0x4000;
            break;
        }
        b = rand() * 2;
        p->speed.x = fixMul(1000000, fixCos(b));
        p->speed.z = fixMul(1000000, fixSin(b));
        p->speed.y = fixMul(1000000, fixSin(a));
        c = fixCos(a);
        p->speed.x = fixMul(p->speed.x, c);
        p->speed.z = fixMul(p->speed.z, c);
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
            d = fixMul(n.x, v.x) + fixMul(n.y, v.y) + fixMul(n.z, v.z);
            d *= 2;
            r.x = fixMul(d, n.x) - v.x;
            r.y = fixMul(d, n.y) - v.y;
            r.z = fixMul(d, n.z) - v.z;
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
            d = fixMul(n.x, v.x) + fixMul(n.y, v.y) + fixMul(n.z, v.z);
            d *= 2;
            r.x = fixMul(d, n.x) - v.x;
            r.y = fixMul(d, n.y) - v.y;
            r.z = fixMul(d, n.z) - v.z;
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
            p->speed.y += fixMul(p->gravity, frameTime);
            p->at.x += fixMul(p->speed.x, frameTime);
            p->at.y += fixMul(p->speed.y, frameTime);
            p->at.z += fixMul(p->speed.z, frameTime);
            p->turn.x += fixMul(p->spin.x, frameTime);
            p->turn.y += fixMul(p->spin.y, frameTime);
            p->turn.z += fixMul(p->spin.z, frameTime);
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

/* A puff of smoke */
void sub_1c610(PUFF *p)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC v;
    struct { int kind, scale; } scale;
    int n;

    n = (0x8000 - p->time) / 0x2000;
    if (n > 3) {
        p->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "puff%d.raw", n + 1);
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
    scale.scale = 256;
    sub_16510(&scale);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    v.x = -p->model / 256;
    v.y = -p->model / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->model / 256;
    v.y = -p->model / 256;
    worldToView(1, &v);
    v.x = p->model / 256;
    v.y = p->model / 256;
    worldToView(2, &v);
    v.x = -p->model / 256;
    v.y = p->model / 256;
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
    sub_16f30(&face);
    popMatrix();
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

/* An explosion on the ground */
void sub_1c8e0(FLASH *p)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC v;
    struct { int kind, scale; } scale;
    int n;

    n = (0x4000 - p->time) / 0x800;
    if (n > 7) {
        p->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "splode%d.raw", n);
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
    scale.scale = 256;
    sub_16510(&scale);
    sub_1d220(D_7cfe0, 0, D_7cfdc, 0, 0, 0);
    v.x = -p->model / 256;
    v.y = -p->model / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->model / 256;
    v.y = -p->model / 256;
    worldToView(1, &v);
    v.x = p->model / 256;
    v.y = p->model / 256;
    worldToView(2, &v);
    v.x = -p->model / 256;
    v.y = p->model / 256;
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

void sub_1cb00(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(size * 4, rand() - 16384);
        p.at.y = at->y + fixMul(size * 4, rand() - 16384);
        p.at.z = at->z + fixMul(size * 4, rand() - 16384);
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
