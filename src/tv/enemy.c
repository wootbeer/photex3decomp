#include "game.h"

/* declared by address */
extern int D_64d48, D_64d60, D_67888, D_6815c, D_68160, D_7ced4, D_7cedc, D_7cef4, D_7cef8, D_7cf8c, D_7cf90, D_7cf94,
    D_7cfdc, D_db054, D_db058, D_db05c, D_db060, D_db064;
int logicAttackRetreat();
int playSoundAt();
int sub_19070();
int sub_19860();
int sub_1bd70();
int sub_1c0b0();
int sub_1c5a0();
int sub_1c8a0();
int sub_243f0();
int sub_24700();
int sub_26420();
int sub_27f30();
int sub_28e50();
int sub_3c940();
int sub_3cad0();
int sub_401f0();
int sub_40550();
int sub_4ee60();
int sub_29290();

typedef struct {
    int *dead, *model;
    int size, behaviour;
    int unknown10, height, unknown18[3];
    char deadName[32], name[32];
    int frame;                          /* or speed */
    int turnSpeed, period, shot;
    VEC low, high;
    VEC tip;
    int unknown98;
    VEC reachAll;
    int unknowna8[10];
    VEC reach301;
    int unknowndc[3], chance, item, unknownf0[40], hasGun, gun, unknown198[7], hasVertex, vertex[8], reach[8], unknown1f8[6], shotModel, unknown214, shotSpeed, unknown21c[10];
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int type, health;
    int isNear, unknown24;
    VEC spin, target, aim;
    VEC home;
    VEC homeTurn;
    int state, clock, turn, time, moreSpeed, moreTurn, distance, unknown80, alive;
    int m[9];
    int unknownac, shotClock;
} ENEMY;

extern struct { char name[16]; int *model; } D_bd3c4[];
extern ENEMYTYPE *D_68154;
extern ENEMY *D_68158, *D_bd7ac[];
extern int partsFlag;
VEC sub_245e0(ENEMY *e, ENEMYTYPE *t, int n);

typedef struct { VEC at, turn; int *model, size, kind, unknown24[3]; VEC low, high; } OBJECT;
extern OBJECT objects[];

typedef struct { int x, y, x2, y2, unknown[141]; } SECTION;
extern SECTION D_f2d34[];
VEC sub_34ee0(SECTION *);

void sub_22c70(void)
{
    int i;

    for (i = 0; i < D_6815c; i++) {
        sub_40550(D_bd3c4[i].model);
        D_bd3c4[i].model = 0;
        D_bd3c4[i].name[0] = 0;
    }
    D_6815c = 0;
}

int *modelIndex(char *name)
{
    int i, found = -1;

    for (i = 0; i < D_6815c; i++)
        if (strcmp(name, D_bd3c4[i].name) == 0) {
            found = i;
            break;
        }
    if (found == -1) {
        found = D_6815c;
        D_6815c++;
        D_bd3c4[found].model = loadModel(name);
        if (D_6815c >= 50)
            fatalError("Too many models!");
        strcpy(D_bd3c4[found].name, name);
    }
    return D_bd3c4[found].model;
}

void sub_22d90(void)
{
    int i;

    for (i = 0; i < D_db064; i++) {
        D_68154[i].model = modelIndex(D_68154[i].name);
        D_68154[i].dead = modelIndex(D_68154[i].deadName);
    }
}

void saveEnemyState(void)
{
    int i;
    FILE *f = fopen("enemy2.sav", "wt");

    if (!f)
        fatalError("Unable to save enemy state");
    for (i = 0; i < D_db060; i++)
        fprintf(f, "%d\n", D_68158[i].state);
    fclose(f);
}

void loadEnemyState(void)
{
    int i;
    FILE *f = fopen("enemy2.sav", "rt");

    if (!f)
        fatalError("Unable to load enemy state");
    for (i = 0; i < D_db060; i++)
        fscanf(f, "%d\n", &D_68158[i].state);
    fclose(f);
}

/* Counts the enemies that have to be destroyed */
void sub_23d70(ENEMY *e)
{
    switch (D_68154[e->type].behaviour) {
    case 1: case 2: case 4: case 7: case 8: case 10: case 11: case 14: case 32: case 35: case 38: case 39:
        D_db054++;
    }
}

void sub_23de0(void)
{
    if (difficulty < 2)
        D_68160 = -262144;
    else
        D_68160 = -131072;
    D_db058 = D_db060;
}

/* A corner of the model */
VEC sub_24540(ENEMY *e, ENEMYTYPE *t, int n)
{
    int *model = t->model;
    VEC v, *p;

    if (*model != 20) {
        if (*model == 32)
            model = (int *)model[5];
        else
            fatalError("Cannot find vertex!");
    }
    p = (VEC *)(model + 5);
    v = p[n];
    v.x = mulDiv(v.x, 65536, model[1]);
    v.y = mulDiv(v.y, 65536, model[1]);
    v.z = mulDiv(v.z, 65536, model[1]);
    return v;
}

/* Where a point of an enemy's model is */
VEC sub_245e0(ENEMY *e, ENEMYTYPE *t, int n)
{
    VEC v, r;

    v = sub_24540(e, t, n);
    r.x = e->at.x;
    r.y = e->at.y;
    r.z = e->at.z;
    r.x += fixMul(e->m[0], v.x) + fixMul(e->m[1], v.y) + fixMul(e->m[2], v.z);
    r.y += fixMul(e->m[3], v.x) + fixMul(e->m[4], v.y) + fixMul(e->m[5], v.z);
    r.z += fixMul(e->m[6], v.x) + fixMul(e->m[7], v.y) + fixMul(e->m[8], v.z);
    return r;
}

/* Turns to where the player will be, and shoots */
void logicTargeting(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, d, time;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->shotSpeed;
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, d) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    sub_243f0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_24700(e, t);
    }
}

/* Flies on, turning a little to where it wants to go; not into the ground */
void sub_24c30(ENEMY *e, ENEMYTYPE *t, int turn, int speed, int side)
{
    VEC o;
    int sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, dp, dh, d;

    o.x = e->at.x;
    o.y = e->at.y;
    o.z = e->at.z;
    turn = fixMul(frameTime, turn);
    speed = fixMul(frameTime, speed);
    sinA = fixSin(e->pitch);
    cosA = fixCos(e->pitch);
    sinB = fixSin(e->bank);
    cosB = fixCos(e->bank);
    sinC = fixSin(e->heading);
    cosC = fixCos(e->heading);
    x = fixMul(cosA, sinC);
    y = -sinA;
    z = fixMul(cosA, cosC);
    dp = e->aim.x - e->pitch;
    dh = (e->aim.z << 16) - (e->heading << 16) >> 16;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    if (e->state != 203)
        e->pitch += fixMul(turn, dp);
    if (e->state != 202)
        e->bank = -fixMul(turn, dh) / 2;
    e->heading = fixMul(turn, dh) + e->heading & 65535;
    e->at.x += fixMul(x, speed);
    e->at.y += fixMul(y, speed);
    e->at.z += fixMul(z, speed);
    y = sub_3c940(e->at.z, e->at.x) + t->unknown98;
    if (y > e->at.y)
        e->at.y = y;
    y = DELTA(e->at.y, o.y);
    d = distance(e->at.x, o.x, 0, 0, e->at.z, o.z);
    d = atan2(y, d) / PI * 32768.0;
    e->spin.x = -d;
}

/* It blows up, and is counted */
void sub_24e50(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } o;

    o.at.x = e->at.x + t->tip.x;
    o.at.y = e->at.y + t->tip.y;
    o.at.z = e->at.z + t->tip.z;
    if (D_64d48 == 1) {
        sub_19860(&o, t->size, 1, 1);
        D_7cedc++;
        return;
    }
    switch (t->behaviour) {
    case 0:
    case 1:
    case 3:
    case 9:
    case 10:
    case 11:
    case 14:
    case 15:
    case 19:
    case 20:
    case 21:
        sub_19860(&o, t->size, 0, 1);
        D_7cef8++;
        return;
    case 33:
        sub_19860(&o, t->size / 2, 3, 0);
        D_7cef4++;
        return;
    default:
        sub_19860(&o, t->size, 1, 1);
        D_7cedc++;
    }
}

/* It was hit and falls */
void sub_24f80(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } o;
    int speed, sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, d;

    speed = t->frame + e->moreSpeed;
    e->pitch += frameTime / 4;
    if (e->pitch >= 0x1fff)
        e->pitch = 0x1fff;
    e->bank += frameTime / 2;
    sinA = fixSin(e->pitch);
    cosA = fixCos(e->pitch);
    sinB = fixSin(e->bank);
    cosB = fixCos(e->bank);
    sinC = fixSin(e->heading);
    cosC = fixCos(e->heading);
    x = fixMul(cosA, sinC);
    y = -sinA;
    z = fixMul(cosA, cosC);
    d = fixMul(frameTime, speed);
    e->at.x += fixMul(x, d);
    e->at.y += fixMul(y, d);
    e->at.z += fixMul(z, d);
    if (sub_3c940(e->at.z, e->at.x) > e->at.y) {
        e->health = 0;
        sub_24e50(e, t);
    }
    e->clock += frameTime * 2;
    if (e->clock > 65536) {
        e->clock -= 65536;
        o.at.x = e->at.x;
        o.at.y = e->at.y;
        o.at.z = e->at.z;
        sub_1c5a0(&o, t->size / 2);
    }
}

void logicFlyingDumb(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period, side;
    float x, y, z, d;

    if (e->state == 600)
        sub_24f80(e, t);
    else {
        speed = t->frame + e->moreSpeed;
        turn = t->turnSpeed + e->moreTurn;
        period = t->period;
        if (e->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(D_7cb04.x, e->at.x);
        y = DELTA(D_7cb04.y, e->at.y);
        z = DELTA(D_7cb04.z, e->at.z);
        d = sqrt(x * x + z * z);
        if (d < 5242880.0f) {
            e->aim.z = atan2(x, z) / PI * 32768.0;
            e->aim.x = -atan2(y, d) / PI * 32768.0;
            if (e->aim.x > 0x4000) {
                e->aim.x = 0x8000 - e->aim.x;
                e->aim.z += 0x8000;
            }
            if (e->aim.x < -0x4000) {
                e->aim.x += 0x8000;
                e->aim.z += 0x8000;
            }
            e->target.x = D_7cb04.x;
            e->target.y = D_7cb04.y;
            e->target.z = D_7cb04.z;
            sub_24c30(e, t, turn, speed, side);
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 1310720.0f)
                    sub_24700(e, t);
            }
        }
    }
}

void logicFlying(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period, side;
    float x, y, z, d;

    if (e->state == 600)
        sub_24f80(e, t);
    else {
        speed = t->frame + e->moreSpeed;
        turn = t->turnSpeed + e->moreTurn;
        period = t->period;
        if (e->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(D_7cb04.x, e->at.x);
        y = DELTA(D_7cb04.y, e->at.y);
        z = DELTA(D_7cb04.z, e->at.z);
        d = sqrt(x * x + z * z);
        if (d < 5242880.0f) {
            e->aim.z = atan2(x, z) / PI * 32768.0;
            e->aim.x = -atan2(y, d) / PI * 32768.0;
            if (e->aim.x > 0x4000) {
                e->aim.x = 0x8000 - e->aim.x;
                e->aim.z += 0x8000;
            }
            if (e->aim.x < -0x4000) {
                e->aim.x += 0x8000;
                e->aim.z += 0x8000;
            }
            sub_24c30(e, t, turn, speed, side);
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 1310720.0f)
                    sub_24700(e, t);
            }
        }
    }
}

/* Turns its gun to where the player will be */
void sub_25470(ENEMY *e, ENEMYTYPE *t)
{
    float x, y, z, d, time;
    int heading, pitch, turn, dh, dp;

    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / t->shotSpeed;
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    heading = atan2(x, z) / PI * 32768.0;
    pitch = -atan2(y, d) / PI * 32768.0;
    if (pitch > 0x4000) {
        pitch = 0x8000 - pitch;
        heading += 0x8000;
    }
    if (pitch < -0x4000) {
        pitch += 0x8000;
        heading += 0x8000;
    }
    turn = fixMul(frameTime, t->turnSpeed);
    dh = heading - e->homeTurn.z;
    dp = pitch - e->homeTurn.x;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->homeTurn.z = fixMul(turn, dh) + e->homeTurn.z & 65535;
    e->homeTurn.x += fixMul(turn, dp);
}

/* Its gun shoots */
void sub_25620(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at, turn; int unknown18, m[9]; } p;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    e->shotClock += frameTime;
    if (e->shotClock >= t->period) {
        e->shotClock -= t->period;
        sinA = fixSin(e->homeTurn.x);
        cosA = fixCos(e->homeTurn.x);
        sinB = fixSin(0);
        cosB = fixCos(0);
        sinC = fixSin(e->homeTurn.z);
        cosC = fixCos(e->homeTurn.z);
        p.m[0] = fixMul(cosB, cosC) + fixMul(fixMul(sinB, sinA), sinC);
        p.m[1] = fixMul(sinB, -cosC) + fixMul(fixMul(cosB, sinA), sinC);
        p.m[2] = fixMul(cosA, sinC);
        p.m[3] = fixMul(cosA, sinB);
        p.m[4] = fixMul(cosA, cosB);
        p.m[5] = -sinA;
        p.m[6] = fixMul(cosB, -sinC) + fixMul(fixMul(sinB, sinA), cosC);
        p.m[7] = fixMul(sinB, sinC) + fixMul(fixMul(cosB, sinA), cosC);
        p.m[8] = fixMul(cosA, cosC);
        p.at.x = e->at.x;
        p.at.y = e->at.y;
        p.at.z = e->at.z;
        p.turn.x = e->homeTurn.x;
        p.turn.y = 0;
        p.turn.z = e->homeTurn.z;
        sub_19070(&p, t->shot, t->shotSpeed, 1, t->shotModel);
    }
}

void logicGroundDumb(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period, dx, dy, dz;
    float d;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    dx = DELTA(D_7cb04.x, e->at.x);
    dy = DELTA(D_7cb04.y, e->at.y);
    dz = DELTA(D_7cb04.z, e->at.z);
    d = sqrt((float)dx * (float)dx + (float)dz * (float)dz);
    e->aim.z = atan2(dx, dz) / PI * 32768.0;
    e->aim.x = -atan2(dy, d) / PI * 32768.0;
    e->aim.y = 0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    sub_243f0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        if (d < 1310720.0f)
            sub_24700(e, t);
    }
}

void sub_25db0(ENEMY *e)
{
    e->bank = fixMul(e->turn, frameTime) + e->bank & 65535;
}

void sub_25de0(ENEMY *e, ENEMYTYPE *t)
{
    int n;

    e->distance = n = distance(D_7cfe4, D_7cfe8, D_7cfec, e->at.x, e->at.y, e->at.z);
    if (n)
        n = (t->size << 8) / n;
    e->isNear = n >= 16;
}

/* The noise of one that comes past */
void sub_25e40(ENEMY *e, ENEMYTYPE *t)
{
    int n, before = e->distance;
    VEC at;

    sub_25de0(e, t);
    if (before > 0x200000 && e->distance < 0x200000) {
        n = e->heading - D_7cfdc & 65535;
        if (n > 0x6000 && n < 0xa000) {
            n = rand() / 8192;
            at.x = e->at.x;
            at.y = e->at.y;
            at.z = e->at.z;
            switch (n) {
            case 0:
                playSoundAt("flyby56.wav", 3, &at);
                break;
            case 1:
                playSoundAt("flyby60.wav", 3, &at);
                break;
            case 2:
                playSoundAt("flyby80.wav", 3, &at);
                break;
            default:
                playSoundAt("flyby81.wav", 3, &at);
                break;
            }
        }
    }
}

void sub_25f10(ENEMY *e, ENEMYTYPE *t)
{
    VEC *p = (VEC *)t->model;
    int s, r;

    if (e->state == 0) {
        e->state = 100;
        e->time = p->y;
    }
    if (e->state == 100) {
        e->isNear = 1;
        s = abs(fixSin(e->turn));
        e->turn += frameTime / 4;
        r = fixMul(e->time, s / 4);
        p->y = e->time + r;
    } else {
        e->isNear = 0;
        e->spin.x += frameTime / 2;
        e->spin.y += frameTime / 4;
        e->spin.z += frameTime / 8;
    }
}

/* Only turns left and right */
void logicTargetHeading(ENEMY *e, ENEMYTYPE *t)
{
    float time, x, y, z;
    int speed, turn, period;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->shotSpeed;
    x += D_7cf8c * time;
    z += D_7cf94 * time;
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = 0;
    sub_243f0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_24700(e, t);
    }
}

/* Only turns up and down */
void logicTargetPitch(ENEMY *e, ENEMYTYPE *t)
{
    int turn, speed, period;
    float x, y, z, d, time;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->shotSpeed;
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    e->aim.x = -atan2(y, d) / PI * 32768.0;
    e->aim.z = 0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    sub_243f0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_24700(e, t);
    }
}

/* Goes from home to the target, and turns to where it aims */
void sub_262d0(ENEMY *e, int speed, int turn)
{
    int dx, dy, dz, dp, db, dh;

    speed = fixMul(speed, frameTime);
    turn = fixMul(turn, frameTime);
    e->target.x = e->target.x << 4 >> 4;
    e->target.z = e->target.z << 4 >> 4;
    dx = DELTA(e->target.x, e->home.x);
    dy = DELTA(e->target.y, e->home.y);
    dz = DELTA(e->target.z, e->home.z);
    dp = e->aim.x - e->homeTurn.x;
    e->aim.y &= 65535;
    db = e->aim.y - e->homeTurn.y;
    e->aim.z &= 65535;
    dh = e->aim.z - e->homeTurn.z;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->home.x = fixMul(speed, dx) + e->home.x << 4 >> 4;
    e->home.y = fixMul(speed, dy) + e->home.y << 4 >> 4;
    e->home.z = fixMul(speed, dz) + e->home.z << 4 >> 4;
    e->homeTurn.x += fixMul(turn, dp);
    e->homeTurn.y = fixMul(turn, db) + e->homeTurn.y & 65535;
    e->homeTurn.z = fixMul(turn, dh) + e->homeTurn.z & 65535;
}

/* Stays where it is; only the gun turns */
void logicStaticFiring(ENEMY *e, ENEMYTYPE *t)
{
    VEC from;
    int speed, turn, period;
    float x, y, z, d, time;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->aim.y = 0;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    if (t->hasGun)
        from = sub_245e0(e, t, t->gun);
    else {
        from.x = e->at.x;
        from.y = e->at.y;
        from.z = e->at.z;
    }
    x = DELTA(D_7cb04.x, from.x);
    y = DELTA(D_7cb04.y, from.y);
    z = DELTA(D_7cb04.z, from.z);
    time = sqrt(x * x + y * y + z * z) / t->shotSpeed;
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, d) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    sub_262d0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_26420(e, t);
    }
}

/* Comes along the middle of a tunnel */
void logicTunnelAttack(ENEMY *e, ENEMYTYPE *t)
{
    int speed, period, n, z;
    float d, dx, dz;
    VEC a, b;
    SECTION *p;

    speed = t->frame + e->moreSpeed;
    period = t->period;
    dx = DELTA(D_7cb04.x, e->at.x);
    dz = DELTA(D_7cb04.z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        n = e->at.z / 0x100000;
        p = &D_f2d34[n];
        e->heading = atan2(p->x - p->x2, -4096.0) / PI * 32768.0;
        e->pitch = -atan2(p->y - p->y2, d) / PI * 32768.0;
        e->bank = 0;
        a = sub_34ee0(p);
        if (n >= D_64d60 - 1)
            b = a;
        else
            b = sub_34ee0(p + 1);
        z = e->at.z - (n << 20);
        e->at.x = a.x + mulDiv(b.x - a.x, z, 0x100000);
        e->at.y = a.y + mulDiv(b.y - a.y, z, 0x100000);
        e->at.z -= fixMul(frameTime, speed);
        if (e->at.z <= 0)
            e->health = 0;
        e->clock += frameTime;
        if (e->clock > period) {
            e->clock -= period;
            if (d < 2621440.0f)
                sub_24700(e, t);
        }
    }
}

void logicTakeoff(ENEMY *e)
{
    if (!e->state)
        e->state = 400;
    if (e->state == 400) {
        e->at.y += fixMul(frameTime, 0x40000);
        e->heading += fixMul(frameTime, 0x1000);
        if (e->at.y > D_67888 * 2)
            e->health = 0;
    }
}

/* Comes down somewhere, again and again */
void logicAsteroid(ENEMY *e, ENEMYTYPE *t)
{
    int y, health;
    struct { VEC at; int unknown[13]; } o;
    VEC at;

    y = sub_3c940(e->at.z, e->at.x) + t->unknown98;
    if (e->state == 0) {
        e->state = 500;
        e->at.y = D_67888 / 2 + y;
        e->at.x += fixMul(0x800000, rand() - 0x4000);
        e->at.z += fixMul(0x800000, rand() - 0x4000);
    }
    e->at.y -= fixMul(frameTime, 64 << 16);
    e->pitch += fixMul(frameTime, 65536);
    e->heading += fixMul(frameTime, 0x4000);
    e->bank += fixMul(frameTime, 0x4000);
    if (y >= e->at.y) {
        e->state = 0;
        o.at.x = e->at.x + t->tip.x;
        o.at.y = t->tip.y + y;
        o.at.z = e->at.z + t->tip.z;
        sub_19860(&o, t->size, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    health = e->health;
    e->health = 0;
    sub_29290(&at, 0x7ffff);
    e->health = health;
}

void logicVolcanoBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed = t->frame + e->moreSpeed;
    int shot = t->shot;
    VEC from;
    VEC to;
    int period = t->period;

    from.x = e->at.x;
    from.y = e->at.y;
    from.z = e->at.z;
    from.y += t->high.y;
    to.x = D_7cb04.x;
    to.y = D_7cb04.y;
    to.z = D_7cb04.z;
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_1bd70(&from, &to, shot, 1, speed * 2);
    }
}

void sub_277a0(ENEMY *e, ENEMYTYPE *t)
{
    VEC to, at;
    int item, size, period, angle, s, c, r;

    size = t->frame + e->moreSpeed;
    period = t->period;
    item = t->shot;
    e->clock += frameTime;
    if (e->clock > period) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        at.y += t->high.y;
        angle = rand() * 2;
        s = fixSin(angle);
        c = fixCos(angle);
        r = fixMul(48 << 16, rand() * 2);
        to.x = fixMul(c, r);
        to.z = fixMul(s, r);
        to.y = sub_3c940(to.z, to.x);
        e->clock -= period;
        sub_1bd70(&at, &to, item, 1, size * 2);
    }
}

void logicMissile(ENEMY *e, ENEMYTYPE *t)
{
    VEC at;
    struct { VEC at; int unknown[13]; } p;

    if (!e->state && rand() < 511U) {
        e->state = 700;
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt("missile.wav", 2, &at);
    }
    if (e->state == 700) {
        e->at.y += fixMul(frameTime, 0x400000);
        if (e->at.y > D_67888 * 2) {
            e->state = 0;
            e->at.y = sub_3c940(e->at.z, e->at.x);
            p.at.x = e->at.x + t->tip.x;
            p.at.y = e->at.y + t->tip.y;
            p.at.z = e->at.z + t->tip.z;
            sub_1c5a0(&p, t->size);
        }
    }
}

void logicBob(ENEMY *e, ENEMYTYPE *t)
{
    if (!e->state) {
        e->home.x = e->at.x;
        e->home.y = e->at.y;
        e->home.z = e->at.z;
        e->state = 800;
    }
    e->clock += frameTime / 8;
    e->at.y = fixMul(t->size / 4, fixSin(e->clock)) + e->home.y;
    e->heading += frameTime / 8;
}

void logicLavaMan(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, dx, dy, dz;
    float d;

    e->isNear = 1;
    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    dx = DELTA(D_7cb04.x, e->at.x);
    dy = DELTA(D_7cb04.y, e->at.y);
    dz = DELTA(D_7cb04.z, e->at.z);
    d = sqrt((float)dx * (float)dx + (float)dz * (float)dz);
    e->aim.z = atan2(dx, dz) / PI * 32768.0;
    e->aim.x = -atan2(dy, d) / PI * 32768.0;
    e->aim.y = 0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    e->aim.x = e->pitch;
    e->aim.y = e->bank;
    sub_243f0(e, speed, turn);
    logicStaticFiring(e, t);
}

void logicCanyonBoss(ENEMY *e, ENEMYTYPE *t)
{
    if (!e->state)
        e->state = 400;
    if (e->state == 400) {
        e->at.y += fixMul(frameTime, 0x40000);
        e->heading += fixMul(frameTime, 0x1000);
        if (e->at.y > sub_3c940(e->at.z, e->at.x) + D_67888 / 2) {
            t->behaviour = 29;
            e->state = 0;
        }
    }
}

void sub_27da0(ENEMY *e, ENEMYTYPE *t)
{
    logicStaticFiring(e, t);
    e->heading += frameTime / 8;
    e->at.y = sub_3cad0(e->at.z, e->at.x);
}

/* Goes up, attacks, and stands still in the air to shoot */
void logicHelicopter(ENEMY *e, ENEMYTYPE *t)
{
    int y;

    if (e->state == 0) {
        if ((unsigned)rand() <= 0x77ff)
            return;
        e->state = 400;
    }
    if (e->state == 400) {
        e->at.y += fixMul(frameTime, 0x40000);
        e->heading += fixMul(frameTime, 0x1000);
        y = sub_3c940(e->at.z, e->at.x);
        if (D_67888 / 8 + y >= e->at.y)
            return;
        e->state = 200;
        e->time = fixMul(0x100000, rand() * 2);
        return;
    }
    e->time += frameTime;
    if (e->state == 900) {
        logicTargeting(e, t);
        if (e->time > 0x100000) {
            e->state = 200;
            e->time = 0;
        }
    } else {
        logicAttackRetreat(e, t);
    if (e->state != 200)
        e->state = 201;
    if (e->time > 0x80000) {
        e->state = 900;
        e->bank = 0;
    }
    }
}

void sub_280a0(ENEMY *e)
{
    if (!e->state) {
        e->state = 100;
        e->time = 0;
    }
    if (e->state == 101) {
        e->time += frameTime;
        e->health = 0xfffff;
        if (e->time > 32768)
            e->health = 0;
    }
}

void sub_280e0(ENEMY *e)
{
    e->at.y = sub_3cad0(e->at.z, e->at.x);
    e->pitch = -32768;
}

void sub_28100(ENEMY *e, ENEMYTYPE *t)
{
    e->heading += frameTime / 8;
    logicStaticFiring(e, t);
}

void logicForwardDrive(ENEMY *e, ENEMYTYPE *t)
{
    int d;

    e->pitch = 0;
    e->bank = 0;
    sub_27f30(e);
    d = fixMul(t->frame, frameTime);
    e->at.x += fixMul(e->m[2], d);
    e->at.z += fixMul(e->m[8], d);
    e->at.y = t->height + sub_3c940(e->at.z, e->at.x);
}

void logicStalagmite(ENEMY *e, ENEMYTYPE *t)
{
    int y, isNear;
    struct { VEC at; int unknown[13]; } o;
    VEC at;

    y = sub_3c940(e->at.z, e->at.x) + t->unknown98;
    if (e->state == 0) {
        e->at.y = sub_3cad0(e->at.z, e->at.x);
        if (rand() <= 30000)
            return;
        e->state = 500;
    }
    e->at.y -= fixMul(frameTime, 32 << 16);
    if (y >= e->at.y) {
        e->state = 0;
        o.at.x = e->at.x + t->tip.x;
        o.at.y = t->tip.y + y;
        o.at.z = e->at.z + t->tip.z;
        sub_19860(&o, t->size, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    isNear = e->health;
    e->health = 0;
    sub_29290(&at, 0x7ffff);
    e->health = isNear;
}

void sub_282a0(ENEMY *e, ENEMYTYPE *t)
{
    int y = D_67888 - t->size;

    if (y < e->at.y)
        e->at.y = y;
}

void sub_282d0(ENEMY *e, ENEMYTYPE *t)
{
    int y = D_67888 + t->size;

    if (y > e->at.y)
        e->at.y = y;
}

void sub_28300(ENEMY *e, ENEMYTYPE *t)
{
    e->home.y = D_67888 + t->height + t->size;
}

void sub_28520(ENEMY *e, ENEMYTYPE *t)
{
    if (t->model[4] / t->model[3] != t->frame)
        e->clock = 0;
    logicStaticFiring(e, t);
    e->heading = e->homeTurn.z;
}

/* Turns into the first type with behaviour 20 */
void sub_28d20(ENEMY *e)
{
    int i;

    for (i = 0; i < D_db064; i++)
        if (D_68154[i].behaviour == 20) {
            e->state = 301;
            e->type = i;
            e->health = e->unknown24 * 2;
            break;
        }
}

/* What it leaves behind */
void sub_28d90(ENEMY *e)
{
    ENEMYTYPE *t;
    int n, item;
    VEC at;

    if (e->state == 301 && e->health <= 0)
        return;
    t = &D_68154[e->type];
    if (t->chance) {
        n = rand() * 100U / 32767;
        if (n <= t->chance) {
            item = t->item;
            if (item == -1)
                item = rand() * 12U / 32767;
            at.x = e->at.x;
            at.y = e->at.y;
            at.z = e->at.z;
            sub_401f0(&at, item);
        }
    }
}

void sub_28fe0(VEC *at, ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } p;

    if (t->behaviour != 33 && (partsFlag == 2 || rand() <= 8192)) {
        p.at.x = at->x;
        p.at.y = at->y;
        p.at.z = at->z;
        switch (t->behaviour) {
        case 2:
        case 4:
        case 7:
            sub_1c0b0(&p, 1);
            break;
        default:
            sub_1c0b0(&p, 0);
            break;
        }
    }
}

VEC sub_29050(ENEMY *e)
{
    ENEMYTYPE *t = &D_68154[e->type];
    VEC v;

    if (!t->hasVertex) {
        v.x = e->at.x;
        v.y = e->at.y;
        v.z = e->at.z;
    } else
        v = sub_245e0(e, t, t->vertex[0]);
    return v;
}

/* Does a place touch an enemy? */
int sub_290d0(ENEMY *e, ENEMYTYPE *t, VEC *at)
{
    int i;
    int reach;
    int x;
    int y;
    VEC v;
    int z;

    if (!t->hasVertex || e->state == 100) {
        if (e->state == 301) {
            x = t->reach301.x;
            y = t->reach301.y;
            z = t->reach301.z;
        } else {
            x = t->reachAll.x;
            y = t->reachAll.y;
            z = t->reachAll.z;
        }
        if (DISTANCE(e->at.x, at->x) < x && DISTANCE(e->at.y, at->y) < y && DISTANCE(e->at.z, at->z) < z)
            return 1;
    } else
        for (i = 0; i < t->hasVertex; i++) {
            v = sub_245e0(e, t, t->vertex[i]);
            reach = t->reach[i];
            if (DISTANCE(v.x, at->x) < reach && DISTANCE(v.y, at->y) < reach && DISTANCE(v.z, at->z) < reach)
                return 1;
        }
    return 0;
}

/* Something hits here with this power. Returns how many enemies it hit */
int sub_29290(VEC *at, int power)
{
    int i, hits = 0;
    ENEMY *e;
    ENEMYTYPE *t;

    for (i = 0; i < D_db05c; i++) {
        e = D_bd7ac[i];
        if (e->health > 0 && e->alive) {
            t = &D_68154[e->type];
            if (sub_290d0(e, t, at)) {
                if (D_7ced4)
                    sub_4ee60(i, e->health, power);
                e->health -= power;
                hits++;
                if (e->health <= 0)
                    sub_28e50(e, t);
                else {
                    sub_1c8a0(at, 65536);
                    sub_28fe0(at, e, t);
                }
                break;
            }
        }
    }
    return hits;
}

/* Adds an enemy to what is drawn. True if it is too far away */
int sub_29370(ENEMY *e)
{
    OBJECT *o;
    int seen;

    seen = sub_1e500(e->at.x, e->at.y, e->at.z, D_68154[e->type].size);
    if (seen) {
        if (seen == 2)
            return 1;
        o = &objects[objectCount];
        o->at.x = e->at.x;
        o->at.y = e->at.y;
        o->at.z = e->at.z;
        o->turn.x = e->pitch + e->spin.x;
        o->turn.y = e->bank + e->spin.y;
        o->turn.z = e->heading + e->spin.z;
        o->size = D_68154[e->type].size;
        o->low = D_68154[e->type].low;
        o->high = D_68154[e->type].high;
        o->kind = 0;
        if (e->isNear)
            o->model = D_68154[e->type].model;
        else
            o->model = D_68154[e->type].dead;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
    return 0;
}
