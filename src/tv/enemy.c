#include "game.h"

/* declared by address */
extern int D_64d48, D_67888, D_6815c, D_68160, D_7ced4, D_7cedc, D_7cef4, D_7cef8, D_7cfdc, D_db054, D_db058, D_db05c,
    D_db060, D_db064;
int logicStaticFiring();
int playSoundAt();
int sub_19860();
int sub_1bd70();
int sub_1c0b0();
int sub_1c5a0();
int sub_1c8a0();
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
    int unknown68, period, shot;
    VEC low, high;
    VEC tip;
    int unknown98;
    VEC reachAll;
    int unknowna8[10];
    VEC reach301;
    int unknowndc[3], chance, item, unknownf0[49], hasVertex, vertex[8], reach[8], unknown1f8[19];
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int type, health;
    int isNear, unknown24, unknown28[9];
    VEC home;
    int unknown58[2];
    int unknown60, state, clock, turn, time, unknown74[2], distance, unknown80, alive, unknown88[2];
    int right, unknown94[5], forward, unknownac[2];
} ENEMY;

extern struct { char name[16]; int *model; } D_bd3c4[];
extern ENEMYTYPE *D_68154;
extern ENEMY *D_68158, *D_bd7ac[];
extern int partsFlag;
VEC sub_245e0(ENEMY *e, ENEMYTYPE *t, int n);

typedef struct { VEC at, turn; int *model, size, kind, unknown24[3]; VEC low, high; } OBJECT;
extern OBJECT objects[];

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
        e->unknown28[0] += frameTime / 2;
        e->unknown28[1] += frameTime / 4;
        e->unknown28[2] += frameTime / 8;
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

void logicVolcanoBoss(ENEMY *e, ENEMYTYPE *t)
{
    VEC to, from;
    int speed = t->frame + e->unknown74[0];
    int shot = t->shot, period = t->period;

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

    size = t->frame + e->unknown74[0];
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
    e->at.x += fixMul(e->right, d);
    e->at.z += fixMul(e->forward, d);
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
    e->heading = e->unknown60;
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
    int i, x, y, z, reach;
    VEC v;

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
        o->turn.x = e->pitch + e->unknown28[0];
        o->turn.y = e->bank + e->unknown28[1];
        o->turn.z = e->heading + e->unknown28[2];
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
