#include "game.h"

/* declared by address */
extern int D_1065f8, D_64d40, D_64d48, D_64d60, D_64d8c, D_67888, D_6815c, D_68160, D_68164, D_7cb18, D_7cb28,
    D_7cb34, D_7cb40, D_7ced4, D_7cedc, D_7cef4, D_7cef8, D_7cf8c, D_7cf90, D_7cf94, D_7cfdc, D_db054, D_db058,
    D_db05c, D_db060, D_db064;
int playSoundAt();
int sub_19070();
int sub_19860();
int sub_1bd70();
void sub_1c0b0();
void sub_1c5a0();
void sub_1c8a0();
void sub_22c70();
int sub_3c940();
int sub_3cad0();
void sub_401f0();
void sub_40550();
void sub_40ae0();
void sub_4ee60();
int sub_29290();
int sub_29370();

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
    int shape, unknowne0, spawns, chance, item, unknownf0[40], hasGun, gun, unknown198[7], hasVertex, vertex[8], reach[8], reachFar, reachNear, twoShots, unknown204[2], spread, shotModel, shotReach, shotSpeed;
    char sound[20], call[20];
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
    int spread, shotClock;
} ENEMY;

extern struct { char name[16]; int *model; } D_bd3c4[];
extern ENEMYTYPE *D_68154;
extern ENEMY *D_68158, *D_bd7ac[];

typedef struct { VEC at, turn; int *model, size, kind, unknown24[3]; VEC low, high; } OBJECT;
extern OBJECT objects[];

typedef struct { int x, y, x2, y2, unknown[141]; } SECTION;
extern SECTION D_f2d34[];
VEC sub_34ee0(SECTION *);

typedef struct { VEC at; int unknown[13]; } PLACE;
typedef struct { VEC at; int pitch, bank, heading, unknown18; int m[9]; } AIMED;
typedef struct { int unknown[13]; } BOX;
BOX readModelVertices(int *);
extern struct { int kind, unknown[40]; } D_105130[];
extern int D_68168[5], D_6817c[5];
void sub_1edd0();
void sub_28610(ENEMY *e);

void sub_22c60(void)
{
}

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

/* The enemies' sizes, from their models */
void sub_22df0(void)
{
    int i;

    for (i = 0; i < D_db064; i++) {
        *(BOX *)&D_68154[i].low = readModelVertices(D_68154[i].model);
        *(BOX *)&D_68154[i].unknowna8 = readModelVertices(D_68154[i].dead);
        D_68154[i].size = D_68154[i].unknown98;
        switch (D_68154[i].behaviour) {
        case 0:
        case 9:
        case 12:
        case 13:
        case 14:
        case 22:
        case 23:
        case 24:
        case 25:
        case 26:
        case 33:
        case 34:
        case 35:
        case 36:
        case 37:
        case 41:
        case 42:
            break;
        case 6:
            D_68154[i].reachAll.x = D_68154[i].high.x;
            D_68154[i].reachAll.y = D_68154[i].high.y;
            D_68154[i].reachAll.z = D_68154[i].high.z;
            break;
        default:
            D_68154[i].reachAll.z = D_68154[i].reachAll.y = D_68154[i].reachAll.x = D_68154[i].unknown98;
        }
    }
}

/* An enemy at its start */
void sub_22f20(ENEMY *e, int n)
{
    e->state = 0;
    e->clock = rand() & 65535;
    e->turn = rand() & 65535;
    e->time = rand() & 65535;
    e->isNear = 1;
    e->at.x += D_68154[e->type].unknown10;
    e->at.y += D_68154[e->type].height;
    e->at.z += D_68154[e->type].unknown18[0];
    e->spin.x = 0;
    e->spin.y = 0;
    e->spin.z = 0;
    e->home.x = 0;
    e->home.y = 0;
    e->home.z = 0;
    e->homeTurn.x = 0;
    e->homeTurn.y = 0;
    e->homeTurn.z = 0;
    e->unknown24 = e->health;
    e->moreTurn = e->moreSpeed = n << 30 >> 16;
    e->unknown80 = n & 3;
    e->spread = 0;
    e->shotClock = 0;
    switch (D_68154[e->type].behaviour) {
    case 2:
    case 4:
    case 7:
    case 8:
        e->at.y += D_68154[e->type].unknown98 / 2;
        break;
    }
}

/* What kinds of enemies there are, and where each one is */
void loadEnemies(char *name)
{
    char s[160], names[80];
    int dummy, i, j, c;
    FILE *f;

    sub_22c70();
    if (strcmp(name, "enemy.sav") == 0)
        f = fopen(name, "rt");
    else
        f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open enemy description file");
    fscanf(f, "%d\n", &D_db064);
    if (D_db064 > 50)
        fatalError("Too many enemy defs");
    for (i = 0; i < D_db064; i++) {
        if (fscanf(f, "%d,%d,%d,%d,%d,%d,%s\n", &D_68154[i].behaviour, &D_68154[i].unknown18[1], &D_68154[i].size, &D_68154[i].unknown10, &D_68154[i].height, &D_68154[i].unknown18[0], names) != 7)
            fatalError("Out of sync enemy 1!");
        D_68154[i].shape = 0;
        fscanf(f, "%d,%d,%d,%d,%d\n", &D_68154[i].frame, &D_68154[i].turnSpeed, &D_68154[i].period, &D_68154[i].shot, &D_68154[i].shape);
        fscanf(f, "%d,%d,%d,%d\n", &D_68154[i].unknowne0, &D_68154[i].spawns, &D_68154[i].chance, &D_68154[i].item);
        fgets(s, 159, f);
        sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d", &D_68154[i].hasGun, &D_68154[i].gun, &D_68154[i].unknown198[0], &D_68154[i].unknown198[1], &D_68154[i].unknown198[2], &D_68154[i].unknown198[3], &D_68154[i].unknown198[4], &D_68154[i].unknown198[5], &D_68154[i].unknown198[6]);
        c = getc(f);
        ungetc(c, f);
        if (c == ';') {
            fgets(s, 159, f);
            fgets(s, 159, f);
            sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &D_68154[i].hasVertex, &D_68154[i].vertex[0], &D_68154[i].reach[0], &D_68154[i].vertex[1], &D_68154[i].reach[1], &D_68154[i].vertex[2], &D_68154[i].reach[2], &D_68154[i].vertex[3], &D_68154[i].reach[3], &D_68154[i].vertex[3], &D_68154[i].reach[4], &D_68154[i].vertex[3], &D_68154[i].reach[5], &D_68154[i].vertex[3], &D_68154[i].reach[6], &D_68154[i].vertex[3], &D_68154[i].reach[7]);
        } else {
            D_68154[i].hasVertex = 0;
            for (j = 0; j < 4; j++) {
                D_68154[i].vertex[j] = 0;
                D_68154[i].reach[j] = 0;
            }
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '!') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &D_68154[i].reachFar, &D_68154[i].reachNear, &D_68154[i].twoShots, &dummy);
        } else {
            D_68154[i].reachFar = 32;
            D_68154[i].reachNear = 16;
        }
        fgets((char *)D_68154[i].unknownf0, 160, f);
        c = getc(f);
        ungetc(c, f);
        if (c == '#') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &D_68154[i].spread, &D_68154[i].shotModel, &D_68154[i].shotReach, &D_68154[i].shotSpeed);
        } else {
            D_68154[i].spread = 0;
            D_68154[i].shotModel = 0;
            D_68154[i].shotReach = 0;
            D_68154[i].shotSpeed = D_68154[i].frame * 2;
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '%') {
            fgets(s, 79, f);
            fscanf(f, "%s\n", D_68154[i].sound);
            fscanf(f, "%s\n", D_68154[i].call);
            if (strcmp(D_68154[i].sound, "null") == 0)
                D_68154[i].sound[0] = 0;
            if (strcmp(D_68154[i].call, "null") == 0)
                D_68154[i].call[0] = 0;
        } else {
            D_68154[i].sound[0] = 0;
            D_68154[i].call[0] = 0;
        }
        j = strlen((char *)D_68154[i].unknownf0);
        if (j < 1)
            fatalError("Hose enemy crlf");
        ((char *)D_68154[i].unknownf0)[j - 1] = 0;
        for (j = 0; j < strlen(names); j++)
            if ((int)names[j] == ',')
                break;
        names[j] = 0;
        j++;
        strcpy(D_68154[i].deadName, names + j);
        strcpy(D_68154[i].name, names);
        D_68154[i].unknown18[2] = 0;
    }
    sub_22d90();
    fscanf(f, "%d\n", &D_db060);
    if (D_db060 > 500)
        fatalError("Too many enemies!");
    for (i = 0; i < D_db060; i++) {
        D_68158[i].pitch = 0;
        D_68158[i].bank = 0;
        D_68158[i].heading = 0;
        fscanf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", &D_68158[i].type, &D_68158[i].health, &D_68158[i].at.x, &D_68158[i].at.y,
            &D_68158[i].at.z, &D_68158[i].pitch, &D_68158[i].bank, &D_68158[i].heading);
        D_68158[i].at.x = D_68158[i].at.x << 4 >> 4;
        D_68158[i].at.z = D_68158[i].at.z << 4 >> 4;
        if (D_64d48 != 1)
            D_68158[i].at.y = sub_3c940(D_68158[i].at.z, D_68158[i].at.x);
        if (difficulty == 2)
            D_68158[i].health = D_68158[i].health * 3 / 2;
        if (difficulty == 3)
            D_68158[i].health *= 2;
    }
    fclose(f);
    sub_22df0();
    for (i = 0; i < D_db060; i++)
        sub_22f20(&D_68158[i], i);
    for (i = 0; i < D_db064; i++) {
        sub_40ae0(D_68154[i].model);
        sub_40ae0(D_68154[i].dead);
    }
    if (difficulty < 2)
        D_68160 = -0x40000;
    else
        D_68160 = -0x20000;
    D_db058 = D_db060;
}

void saveEnemies(char *name)
{
    int i, x, y, z;
    FILE *f;

    if (strcmp(name, "enemy.sav") == 0)
        f = fopen(name, "wt");
    else
        f = openFile("data", name, "wt");
    if (!f)
        fatalError("Cannot save enemy!");
    fprintf(f, "%d\n", D_db064);
    for (i = 0; i < D_db064; i++) {
        fprintf(f, "%d,%d,%d,%d,%d,%d,%s,%s\n", D_68154[i].behaviour, D_68154[i].unknown18[1], D_68154[i].size, D_68154[i].unknown10, D_68154[i].height, D_68154[i].unknown18[0], D_68154[i].name, D_68154[i].deadName);
        fprintf(f, "%d,%d,%d,%d,%d\n", D_68154[i].frame, D_68154[i].turnSpeed, D_68154[i].period, D_68154[i].shot, D_68154[i].shape);
        fprintf(f, "%d,%d,%d,%d\n", D_68154[i].unknowne0, D_68154[i].spawns, D_68154[i].chance, D_68154[i].item);
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d\n", D_68154[i].hasGun, D_68154[i].gun, D_68154[i].unknown198[0], D_68154[i].unknown198[1], D_68154[i].unknown198[2], D_68154[i].unknown198[3], D_68154[i].unknown198[4], D_68154[i].unknown198[5], D_68154[i].unknown198[6]);
        fprintf(f, ";NewHit\n");
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", D_68154[i].hasVertex, D_68154[i].vertex[0], D_68154[i].reach[0], D_68154[i].vertex[1], D_68154[i].reach[1], D_68154[i].vertex[2], D_68154[i].reach[2], D_68154[i].vertex[3], D_68154[i].reach[3], D_68154[i].vertex[3], D_68154[i].reach[3], D_68154[i].vertex[3], D_68154[i].reach[4], D_68154[i].vertex[3], D_68154[i].reach[5], D_68154[i].vertex[3], D_68154[i].reach[6], D_68154[i].vertex[3], D_68154[i].reach[7]);
        fprintf(f, "!NewAtakRet\n");
        fprintf(f, "%d,%d,%d,0\n", D_68154[i].reachFar, D_68154[i].reachNear, D_68154[i].twoShots);
        fprintf(f, "%s\n", (char *)D_68154[i].unknownf0);
        fprintf(f, "#New2ndweapon\n");
        fprintf(f, "%d,%d,%d,%d\n", D_68154[i].spread, D_68154[i].shotModel, D_68154[i].shotReach, D_68154[i].shotSpeed);
        fprintf(f, "%%SFX\n");
        if (D_68154[i].sound[0])
            fprintf(f, "%s\n", D_68154[i].sound);
        else
            fprintf(f, "null\n");
        if (D_68154[i].call[0])
            fprintf(f, "%s\n", D_68154[i].call);
        else
            fprintf(f, "null\n");
    }
    fprintf(f, "%d\n", D_db060);
    for (i = 0; i < D_db060; i++) {
        x = D_68158[i].at.x - D_68154[D_68158[i].type].unknown10;
        y = D_68158[i].at.y - D_68154[D_68158[i].type].height;
        z = D_68158[i].at.z - D_68154[D_68158[i].type].unknown18[0];
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", D_68158[i].type, D_68158[i].health, x, y, z, D_68158[i].pitch, D_68158[i].bank, D_68158[i].heading);
    }
    fclose(f);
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

/* Brings new enemies near the player */
void sub_23e20(void)
{
    ENEMY *from = 0;
    int i, n, kind, y, angle;

    if (D_64d48 == 1 || D_64d8c)
        return;
    switch (difficulty) {
    case 0:
        return;
    case 1:
        if (D_db054 > 1)
            return;
        break;
    case 2:
        if (D_db054 > 2)
            return;
        break;
    case 3:
        if (D_db054 > 4)
            return;
        break;
    }
    D_68160 += frameTime / 4;
    if (D_68160 >= 65536) {
        D_68160 -= 65536;
        kind = -1;
        for (i = 0; i < D_db064; i++)
            if (D_68154[i].spawns) {
                kind = i;
                break;
            }
        if (kind == -1)
            return;
        for (i = 0; i < D_db064; i++) {
            D_68164++;
            if (D_68164 >= D_db064)
                D_68164 = 0;
            if (D_68154[D_68164].spawns) {
                kind = D_68164;
                break;
            }
        }
        if (kind == -1)
            fatalError("Hosed spawner");
        for (i = 0; i < D_db060; i++)
            if (D_68158[i].type == kind) {
                from = &D_68158[i];
                break;
            }
        if (!from)
            fatalError("Unable to find a spawn copycat!");
        n = -1;
        for (i = D_db058; i < D_db060; i++)
            if (!D_68158[i].health) {
                n = i;
                break;
            }
        if (n == -1) {
            if (D_db060 >= 499)
                return;
            n = D_db060;
            D_db060++;
        }
        D_68158[n] = *from;
        sub_22f20(&D_68158[n], n);
        y = sub_3c940(D_7cb04.z, D_7cb04.x);
        D_68158[n].at.y = y + fixMul(D_67888, rand() * 2);
        if (rand() > 0x2000)
            angle = D_7cb18 + (rand() - 0x4000) / 2;
        else
            angle = rand() * 2;
        D_68158[n].at.x = D_7cb04.x + fixMul(0x300000, fixSin(angle));
        D_68158[n].at.z = D_7cb04.z + fixMul(0x300000, fixCos(angle));
        D_68158[n].health = D_68158[n].unknown24;
    }
}

/* All enemies in a frame */
void sub_241c0(void)
{
    int i, hit;
    ENEMY *e;
    ENEMYTYPE *t;
    PLACE o;

    D_db054 = 0;
    D_db05c = 0;
    for (i = 0; i < D_db060; i++) {
        e = &D_68158[i];
        t = &D_68154[e->type];
        e->alive = 0;
        if (e->health > 0) {
            if (t->twoShots && D_105130[D_1065f8].kind != 5 && !D_64d40)
                continue;
            hit = sub_29370(e);
            if (D_64d40)
                continue;
            if (!hit) {
                sub_28610(e);
                switch (D_68154[e->type].behaviour) {
                case 1:
                case 2:
                case 4:
                case 7:
                case 8:
                case 10:
                case 11:
                case 14:
                case 32:
                case 35:
                case 38:
                case 39:
                    D_db054++;
                }
                e->alive = 1;
                D_bd7ac[D_db05c++] = e;
            } else if (hit != 1 && e->state == 600)
                e->health = 0;
        }
    }
    if (!D_64d40)
        sub_23e20();
    for (i = 0; i < D_db060; i++)
        if (D_68158[i].alive) {
            t = &D_68154[D_68158[i].type];
            switch (t->behaviour) {
            case 2:
            case 4:
            case 7:
            case 8:
            case 17:
            case 18:
            case 38:
            case 39:
                o.at.x = D_68158[i].at.x;
                o.at.y = D_68158[i].at.y;
                o.at.z = D_68158[i].at.z;
                o.unknown[0] = D_68158[i].pitch;
                o.unknown[1] = D_68158[i].bank;
                o.unknown[2] = D_68158[i].heading;
                sub_1edd0(&o, t->size, t->model);
            }
        }
}

/* Moves an enemy to where it wants to be, and turns it */
void sub_243f0(ENEMY *e, int speed, int turn)
{
    int dx, dy, dz, dp, db, dh, t, s;

    t = fixMul(frameTime, turn);
    s = fixMul(frameTime, speed);
    e->target.x = e->target.x << 4 >> 4;
    e->target.z = e->target.z << 4 >> 4;
    dx = DELTA(e->target.x, e->at.x);
    dy = DELTA(e->target.y, e->at.y);
    dz = DELTA(e->target.z, e->at.z);
    dp = e->aim.x - e->pitch;
    e->aim.y &= 65535;
    db = e->aim.y - e->bank;
    e->aim.z &= 65535;
    dh = e->aim.z - e->heading;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->at.x = fixMul(dx, s) + e->at.x << 4 >> 4;
    e->at.y = fixMul(dy, s) + e->at.y << 4 >> 4;
    e->at.z = fixMul(dz, s) + e->at.z << 4 >> 4;
    e->pitch += fixMul(dp, t);
    e->bank = fixMul(db, t) + e->bank & 65535;
    e->heading = fixMul(dh, t) + e->heading & 65535;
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
    r.x += fixMul(v.x, e->m[0]) + fixMul(v.y, e->m[1]) + fixMul(v.z, e->m[2]);
    r.y += fixMul(v.x, e->m[3]) + fixMul(v.y, e->m[4]) + fixMul(v.z, e->m[5]);
    r.z += fixMul(v.x, e->m[6]) + fixMul(v.y, e->m[7]) + fixMul(v.z, e->m[8]);
    return r;
}

/* An enemy shoots */
void sub_24700(ENEMY *e, ENEMYTYPE *t)
{
    AIMED shot;
    VEC v, at;
    int up, side, sinA, cosA, sinB, cosB, sinC, cosC;

    up = D_68168[e->spread];
    side = D_6817c[e->spread];
    switch (t->spread) {
    case 0:
        e->spread = 0;
        break;
    case 1:
        e->spread++;
        if (e->spread > 2)
            e->spread = 0;
        break;
    case 2:
        e->spread++;
        if (e->spread > 4)
            e->spread = 0;
        break;
    default:
        fatalError("Bad spread");
    }
    sinA = fixSin(e->pitch + up);
    cosA = fixCos(e->pitch + up);
    sinB = fixSin(e->bank);
    cosB = fixCos(e->bank);
    sinC = fixSin(e->heading + side);
    cosC = fixCos(e->heading + side);
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[5] = -sinA;
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.m[8] = fixMul(cosC, cosA);
    shot.at.x = e->at.x;
    shot.at.y = e->at.y;
    shot.at.z = e->at.z;
    shot.pitch = e->pitch;
    shot.bank = e->bank;
    shot.heading = e->heading;
    if (t->hasGun) {
        v = sub_24540(e, t, (&t->gun)[rand() * t->hasGun >> 15]);
        shot.at.x += fixMul(v.x, shot.m[0]) + fixMul(v.y, shot.m[1]) + fixMul(v.z, shot.m[2]);
        shot.at.y += fixMul(v.x, shot.m[3]) + fixMul(v.y, shot.m[4]) + fixMul(v.z, shot.m[5]);
        shot.at.z += fixMul(v.x, shot.m[6]) + fixMul(v.y, shot.m[7]) + fixMul(v.z, shot.m[8]);
    }
    if (t->sound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->sound, 3, &at);
    }
    if (t->twoShots)
        sub_19070(&shot, t->shot, t->shotSpeed, 2, t->shape);
    else
        sub_19070(&shot, t->shot, t->shotSpeed, 1, t->shape);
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
    int sinA;
    VEC o;
    int dh;
    int d;
    int z;
    int sinB;
    int y;
    int cosC;
    int sinC;
    int cosB;
    int x;
    int dp;
    int cosA;

    o.x = e->at.x;
    o.y = e->at.y;
    o.z = e->at.z;
    turn = fixMul(turn, frameTime);
    speed = fixMul(speed, frameTime);
    sinA = fixSin(e->pitch);
    cosA = fixCos(e->pitch);
    sinB = fixSin(e->bank);
    cosB = fixCos(e->bank);
    sinC = fixSin(e->heading);
    cosC = fixCos(e->heading);
    x = fixMul(sinC, cosA);
    y = -sinA;
    z = fixMul(cosC, cosA);
    dp = e->aim.x - e->pitch;
    dh = (e->aim.z << 16) - (e->heading << 16) >> 16;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    if (e->state != 203)
        e->pitch += fixMul(dp, turn);
    if (e->state != 202)
        e->bank = -fixMul(dh, turn) / 2;
    e->heading = fixMul(dh, turn) + e->heading & 65535;
    e->at.x += fixMul(speed, x);
    e->at.y += fixMul(speed, y);
    e->at.z += fixMul(speed, z);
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
    x = fixMul(sinC, cosA);
    y = -sinA;
    z = fixMul(cosC, cosA);
    d = fixMul(speed, frameTime);
    e->at.x += fixMul(d, x);
    e->at.y += fixMul(d, y);
    e->at.z += fixMul(d, z);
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
    int period, side, speed;
    float d, y, z;
    int turn;
    float x;

    if (600 == e->state)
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
                e->aim.x = e->aim.x + 0x8000;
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
    turn = fixMul(t->turnSpeed, frameTime);
    dh = heading - e->homeTurn.z;
    dp = pitch - e->homeTurn.x;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->homeTurn.z = fixMul(dh, turn) + e->homeTurn.z & 65535;
    e->homeTurn.x += fixMul(dp, turn);
}

/* Its gun shoots */
void sub_25620(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at, turn; int unknown18, m[9]; } p;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    e->shotClock += frameTime;
    if (e->shotClock >= t->period) {
        e->shotClock = e->shotClock - t->period;
        sinA = fixSin(e->homeTurn.x);
        cosA = fixCos(e->homeTurn.x);
        sinB = fixSin(0);
        cosB = fixCos(0);
        sinC = fixSin(e->homeTurn.z);
        cosC = fixCos(e->homeTurn.z);
        p.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        p.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        p.m[2] = fixMul(sinC, cosA);
        p.m[3] = fixMul(sinB, cosA);
        p.m[4] = fixMul(cosB, cosA);
        p.m[5] = -sinA;
        p.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        p.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        p.m[8] = fixMul(cosC, cosA);
        p.at.x = e->at.x;
        p.at.y = e->at.y;
        p.at.z = e->at.z;
        p.turn.x = e->homeTurn.x;
        p.turn.y = 0;
        p.turn.z = e->homeTurn.z;
        sub_19070(&p, t->shot, t->shotSpeed, 1, t->shotModel);
    }
}

/* Attacks, turns away, and attacks again */
void logicAttackRetreat(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period, side, x, y, z, away, angle, up;
    float dx, dy, dz, d;

    if (!e->state)
        e->state = 200;
    if (e->state == 600) {
        sub_24f80(e, t);
        return;
    }
    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    if (e->turn & 1)
        side = 1;
    else
        side = -1;
    x = D_7cb04.x + D_7cb28 * 8;
    y = D_7cb04.y + D_7cb34 * 8;
    z = D_7cb04.z + D_7cb40 * 8;
    dx = DELTA(x, e->at.x);
    dy = DELTA(y, e->at.y);
    dz = DELTA(z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        away = distance(e->at.x, e->at.y, e->at.z, D_7cb04.x, D_7cb04.y, D_7cb04.z);
        if (e->state == 201 && away > t->reachFar << 16)
            e->state = 200;
        if (e->state == 200 && away < t->reachNear << 16) {
            e->state = 201;
            away = rand();
            if (away > 0x6000)
                e->state = 202;
            if (away > 0x7800)
                e->state = 203;
        }
        if (e->state == 202) {
            e->bank += frameTime / 2;
            if (e->bank > 65536) {
                e->bank = 0;
                e->state = 201;
            }
        }
        if (e->state == 203) {
            e->pitch -= fixMul(turn / 4, frameTime);
            if (e->pitch < -65536) {
                e->pitch = 0;
                e->state = 201;
            }
        }
        e->turn += frameTime;
        if (e->turn > 65535) {
            e->turn &= 65535;
            if (rand() < 0x800) {
                if (e->state == 200)
                    e->state = 201;
                else if (e->state == 201)
                    e->state = 200;
            }
        }
        e->aim.z = atan2(dx, dz) / PI * 32768.0;
        e->aim.x = -atan2(dy, d) / PI * 32768.0;
        if (e->aim.x > 0x4000) {
            e->aim.x = 0x8000 - e->aim.x;
            e->aim.z += 0x8000;
        }
        if (e->aim.x < -0x4000) {
            e->aim.x += 0x8000;
            e->aim.z += 0x8000;
        }
        if (e->state != 200) {
            switch (e->unknown80) {
            case 0:
                angle = 0x4000;
                up = 0x1000;
                break;
            case 1:
                angle = 0x8000;
                up = 0x2000;
                break;
            case 2:
                angle = 0xc000;
                up = -0x1000;
                break;
            case 3:
                angle = 0;
                up = -0x2000;
                break;
            default:
                fatalError("Bad hash");
            }
            e->aim.z = e->aim.x + angle & 65535;
            y = t->size * 4;
            if (sub_3c940(e->at.z, e->at.x) + y > D_7cb04.y && up > 0)
                up -= 0x3000;
            e->aim.x += up;
        }
        sub_24c30(e, t, turn, speed, side);
        if (e->state == 200) {
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 2621440.0f)
                    sub_24700(e, t);
            }
        }
        if (t->shotModel && d * 1.52587890625e-05f < t->shotReach) {
            sub_25470(e, t);
            sub_25620(e, t);
        }
    }
}

void logicGroundDumb(ENEMY *e, ENEMYTYPE *t)
{
    float d;
    int speed;
    int turn;
    int period;
    float dx;
    float dy;
    float dz;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    dx = DELTA(D_7cb04.x, e->at.x);
    dy = DELTA(D_7cb04.y, e->at.y);
    dz = DELTA(D_7cb04.z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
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

void logicSpinForDrill(ENEMY *e)
{
    e->bank = fixMul(frameTime, e->turn) + e->bank & 65535;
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
    int v412;
    int n, before = e->distance;
    VEC at;

    sub_25de0(e, t);
    if (before > 0x200000 && e->distance < 0x200000) {
        n = e->heading - D_7cfdc & 65535;
        if (0x6000 < n && n < 0xa000) {
            n = rand() / 8192;
            at.x = e->at.x;
            at.y = e->at.y;
            v412 = e->at.z;
            at.z = v412;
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
        r = fixMul(s / 4, e->time);
        p->y = e->time + r;
    } else {
        e->isNear = 0;
        e->spin.x += frameTime / 2;
        e->spin.y += frameTime / 4;
        e->spin.z += frameTime / 8;
    }
}

void logicRuin(ENEMY *e)
{
    if (e->state != 301) {
        e->state = 300;
        e->isNear = 1;
    } else
        e->isNear = 0;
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

    speed = fixMul(frameTime, speed);
    turn = fixMul(frameTime, turn);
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
    e->home.x = fixMul(dx, speed) + e->home.x << 4 >> 4;
    e->home.y = fixMul(dy, speed) + e->home.y << 4 >> 4;
    e->home.z = fixMul(dz, speed) + e->home.z << 4 >> 4;
    e->homeTurn.x += fixMul(dp, turn);
    e->homeTurn.y = fixMul(db, turn) + e->homeTurn.y & 65535;
    e->homeTurn.z = fixMul(dh, turn) + e->homeTurn.z & 65535;
}

/* An enemy whose gun turns by itself shoots */
void sub_26420(ENEMY *e, ENEMYTYPE *t)
{
    AIMED shot;
    VEC v, at;
    int sinA, cosA, sinB, cosB, sinC, cosC;
    int m[9];

    t = &D_68154[e->type];
    sinA = fixSin(e->homeTurn.x);
    cosA = fixCos(e->homeTurn.x);
    sinB = fixSin(e->homeTurn.y);
    cosB = fixCos(e->homeTurn.y);
    sinC = fixSin(e->homeTurn.z);
    cosC = fixCos(e->homeTurn.z);
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[5] = sinA;
    shot.m[5] = -shot.m[5];
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.m[8] = fixMul(cosC, cosA);
    shot.at.x = e->home.x;
    shot.at.y = e->home.y;
    shot.at.z = e->home.z;
    shot.pitch = e->homeTurn.x;
    shot.bank = e->homeTurn.y;
    shot.heading = e->homeTurn.z;
    if (t->hasGun) {
        sinA = fixSin(e->pitch);
        cosA = fixCos(e->pitch);
        sinB = fixSin(e->bank);
        cosB = fixCos(e->bank);
        sinC = fixSin(e->heading);
        cosC = fixCos(e->heading);
        m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        m[2] = fixMul(sinC, cosA);
        m[3] = fixMul(sinB, cosA);
        m[4] = fixMul(cosB, cosA);
        m[5] = sinA;
        m[5] = -m[5];
        m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        m[8] = fixMul(cosC, cosA);
        v = sub_24540(e, t, (&t->gun)[rand() * t->hasGun >> 15]);
        shot.at.x += fixMul(v.x, m[0]) + fixMul(v.y, m[1]) + fixMul(v.z, m[2]);
        shot.at.y += fixMul(v.x, m[3]) + fixMul(v.y, m[4]) + fixMul(v.z, m[5]);
        shot.at.z += fixMul(v.x, m[6]) + fixMul(v.y, m[7]) + fixMul(v.z, m[8]);
    }
    if (t->sound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->sound, 3, &at);
    }
    if (t->twoShots)
        sub_19070(&shot, t->shot, t->shotSpeed, 2, t->shape);
    else
        sub_19070(&shot, t->shot, t->shotSpeed, 1, t->shape);
}

void logicCoreBoss(ENEMY *e, ENEMYTYPE *t)
{
    float d;
    float y;
    float x;
    int period;
    float time;
    int speed;
    int turn;
    float z;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, d) / PI * 32768.0;
    e->aim.y = 0;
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
    e->time = e->time + frameTime & 0x7ffff;
    e->isNear = e->time / 0x40000 != 0;
}

void logicCityBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, d, time;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += D_7cf8c * time;
    y += D_7cf90 * time;
    z += D_7cf94 * time;
    d = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, d) / PI * 32768.0;
    e->aim.y = 0;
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
        e->at.z -= fixMul(speed, frameTime);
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
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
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
        e->at.x += fixMul(rand() - 0x4000, 0x800000);
        e->at.z += fixMul(rand() - 0x4000, 0x800000);
    }
    e->at.y -= fixMul(64 << 16, frameTime);
    e->pitch += fixMul(65536, frameTime);
    e->heading += fixMul(0x4000, frameTime);
    e->bank += fixMul(0x4000, frameTime);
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

void logicCNome(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, side, x, z, away, angle;
    float dx, dz, d;

    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    if (e->turn & 1)
        side = 1;
    else
        side = -1;
    x = D_7cb04.x + D_7cb28 * 8;
    z = D_7cb04.z + D_7cb40 * 8;
    dx = DELTA(x, e->at.x);
    dz = DELTA(z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        away = distance(e->at.x, e->at.y, e->at.z, D_7cb04.x, D_7cb04.y, D_7cb04.z);
        if (away > 0x200000)
            e->state = 200;
        if (away < 0x40000)
            e->state = 201;
        e->turn += frameTime;
        if (e->turn > 65535) {
            e->turn &= 65535;
            if (rand() < 0x800) {
                if (e->state == 200)
                    e->state = 201;
                else
                    e->state = 200;
            }
        }
        e->aim.z = atan2(dx, dz) / PI * 32768.0;
        e->aim.x = 0;
        if (e->state == 201) {
            switch (e->unknown80) {
            case 0:
                angle = 0x4000;
                break;
            case 1:
                angle = 0x8000;
                break;
            case 2:
                angle = 0xc000;
                break;
            case 3:
                angle = 0x2000;
                break;
            default:
                fatalError("Bad hash");
            }
            e->aim.z = e->aim.x + angle & 65535;
        }
        if (e->state == 201)
            speed *= 2;
        sub_24c30(e, t, turn, speed, side);
        e->at.y = sub_3c940(e->at.z, e->at.x);
        e->bank = 0;
        e->pitch = 0;
        e->spin.x = 0;
        e->spin.y = 0;
        e->spin.z = 0;
    }
}

/* Makes a new C-Nome when the last one has gone */
void initCNomeFactory(ENEMY *e, ENEMYTYPE *t)
{
    PLACE o;
    int i, j, n;

    e->time += frameTime / 4;
    if (e->time > 65536) {
        e->time &= 65535;
        if (D_68158[e->homeTurn.x].at.x != e->home.x || D_68158[e->homeTurn.x].at.z != e->home.z) {
            n = -1;
            for (i = 0; i < D_db060; i++)
                if (!D_68158[i].health) {
                    n = i;
                    break;
                }
            if (n == -1) {
                if (D_db060 >= 500)
                    return;
                n = D_db060;
            D_db060++;
            }
            e->homeTurn.x = n;
            e->home.x = e->at.x;
            e->home.z = e->at.z;
            for (i = 0; i < D_db064; i++)
                if (D_68154[i].behaviour == 19)
                    break;
            if (i == D_db064)
                fatalError("Factory with no C-Nomes!");
            D_68158[n].at.x = e->at.x;
            D_68158[n].at.y = e->at.y;
            D_68158[n].at.z = e->at.z;
            D_68158[n].pitch = 0;
            D_68158[n].bank = 0;
            D_68158[n].heading = 0;
            for (j = 0; j < D_db060; j++)
                if (D_68158[j].type == i)
                    break;
            if (j == D_db060)
                fatalError("No C-Nomes placed in DB!");
            D_68158[n].type = i;
            D_68158[n].health = D_68158[j].health;
            sub_22f20(&D_68158[n], n);
            o.at.x = e->at.x;
            o.at.y = e->at.y;
            o.at.z = e->at.z;
            sub_1c5a0(&o, D_68154[i].size);
        }
    }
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
        r = fixMul(rand() * 2, 48 << 16);
        to.x = fixMul(r, c);
        to.z = fixMul(r, s);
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
        e->at.y += fixMul(0x400000, frameTime);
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
    e->at.y = fixMul(fixSin(e->clock), t->size / 4) + e->home.y;
    e->heading += frameTime / 8;
}

void logicAlienBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float dx, dy, dz, d;

    if (!e->state)
        e->state = 100;
    if (e->state == 100) {
        e->isNear = 0;
        return;
    }
    e->isNear = 1;
    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed + e->moreTurn;
    period = t->period;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    dx = DELTA(D_7cb04.x, e->at.x);
    dy = DELTA(D_7cb04.y, e->at.y);
    dz = DELTA(D_7cb04.z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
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
    sub_262d0(e, speed, turn);
    e->aim.x = e->pitch;
    e->aim.y = e->bank;
    sub_243f0(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        sub_26420(e, t);
    }
}

void logicLavaMan(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn;
    float x, y, z, d;

    e->isNear = 1;
    speed = t->frame + e->moreSpeed;
    turn = t->turnSpeed;
    e->home.x = e->target.x = e->at.x;
    e->home.y = e->target.y = e->at.y;
    e->home.z = e->target.z = e->at.z;
    x = DELTA(D_7cb04.x, e->at.x);
    y = DELTA(D_7cb04.y, e->at.y);
    z = DELTA(D_7cb04.z, e->at.z);
    d = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, d) / PI * 32768.0;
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
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        if (e->at.y > sub_3c940(e->at.z, e->at.x) + D_67888 / 2) {
            t->behaviour = 29;
            e->state = 0;
        }
    }
}

void logicArcticBoss(ENEMY *e, ENEMYTYPE *t)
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
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        y = sub_3c940(e->at.z, e->at.x);
        if (D_67888 / 8 + y >= e->at.y)
            return;
        e->state = 200;
        e->time = fixMul(rand() * 2, 0x100000);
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

/* An enemy's matrix */
void sub_27f30(ENEMY *e)
{
    int sinA, cosA, sinB, cosB, sinC, cosC;

    sinA = fixSin(e->pitch);
    cosA = fixCos(e->pitch);
    sinB = fixSin(e->bank);
    cosB = fixCos(e->bank);
    sinC = fixSin(e->heading);
    cosC = fixCos(e->heading);
    e->m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    e->m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    e->m[2] = fixMul(sinC, cosA);
    e->m[3] = fixMul(sinB, cosA);
    e->m[4] = fixMul(cosB, cosA);
    e->m[5] = -sinA;
    e->m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    e->m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    e->m[8] = fixMul(cosC, cosA);
}

void logicTree(ENEMY *e)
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

void logicCeilingStatic(ENEMY *e)
{
    e->at.y = sub_3cad0(e->at.z, e->at.x);
    e->pitch = -32768;
}

void logicBobAndAttack(ENEMY *e, ENEMYTYPE *t)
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
    d = fixMul(frameTime, t->frame);
    e->at.x += fixMul(d, e->m[2]);
    e->at.z += fixMul(d, e->m[8]);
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
    e->at.y -= fixMul(32 << 16, frameTime);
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

/* Makes another enemy of a kind from time to time */
void logicFactory(ENEMY *e, ENEMYTYPE *t)
{
    PLACE o;
    ENEMY *from;
    int i, n, kind;

    e->clock += frameTime;
    if (e->clock >= t->period) {
        e->clock -= t->period;
        kind = t->frame;
        from = 0;
        for (i = 0; i < D_db060; i++)
            if (D_68158[i].type == kind) {
                from = &D_68158[i];
                break;
            }
        if (!from)
            fatalError("Unable to find a spawn copycat!");
        n = -1;
        for (i = D_db058; i < D_db060; i++)
            if (!D_68158[i].health) {
                n = i;
                break;
            }
        if (n == -1) {
            if (D_db060 >= 499)
                return;
            n = D_db060;
            D_db060++;
        }
        D_68158[n] = *from;
        sub_22f20(&D_68158[n], n);
        D_68158[n].at.y = e->at.y + t->size;
        D_68158[n].at.x = e->at.x;
        D_68158[n].at.z = e->at.z;
        D_68158[n].health = D_68158[n].unknown24;
        o.at.x = D_68158[n].at.x;
        o.at.y = D_68158[n].at.y;
        o.at.z = D_68158[n].at.z;
        sub_1c5a0(&o, D_68154[t->frame].size);
    }
}

void logicAnubis(ENEMY *e, ENEMYTYPE *t)
{
    if (t->model[4] / t->model[3] != t->frame)
        e->clock = 0;
    logicStaticFiring(e, t);
    e->heading = e->homeTurn.z;
}

/* What an enemy does in a frame */
void sub_28610(ENEMY *e)
{
    ENEMYTYPE *t = &D_68154[e->type];
    VEC at;

    if (t->hasVertex)
        sub_27f30(e);
    if (t->twoShots && rand() > 30000 && t->call[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->call, 3, &at);
    }
    switch (D_68154[e->type].behaviour) {
    case 0:
        sub_25de0(e, t);
        break;
    case 1:
        logicTargeting(e, t);
        sub_25de0(e, t);
        break;
    case 2:
        logicFlyingDumb(e, t);
        sub_25e40(e, t);
        break;
    case 3:
        logicGroundDumb(e, t);
        sub_25de0(e, t);
        break;
    case 4:
        logicFlying(e, t);
        sub_25e40(e, t);
        break;
    case 5:
        e->bank = fixMul(e->turn, frameTime) + e->bank & 65535;
        sub_25de0(e, t);
        break;
    case 6:
        logicTargeting(e, t);
        sub_25f10(e, t);
        break;
    case 7:
    case 8:
        logicAttackRetreat(e, t);
        sub_25e40(e, t);
        break;
    case 9:
        if (e->state != 301) {
            e->state = 300;
            e->isNear = 1;
        } else
            e->isNear = 0;
        break;
    case 10:
        logicTargetHeading(e, t);
        sub_25de0(e, t);
        break;
    case 11:
        logicTargetPitch(e, t);
        sub_25de0(e, t);
        break;
    case 12:
        logicCoreBoss(e, t);
        break;
    case 13:
        logicCityBoss(e, t);
        sub_25de0(e, t);
        break;
    case 14:
        logicStaticFiring(e, t);
        sub_25de0(e, t);
        break;
    case 15:
        sub_25de0(e, t);
        break;
    case 16:
        logicTunnelAttack(e, t);
        sub_25de0(e, t);
        break;
    case 17:
        logicTakeoff(e, t);
        break;
    case 18:
        logicAsteroid(e, t);
        break;
    case 19:
        logicCNome(e, t);
        sub_25de0(e, t);
        break;
    case 20:
        sub_25de0(e, t);
        break;
    case 21:
        initCNomeFactory(e, t);
        sub_25de0(e, t);
        break;
    case 22:
        logicTargeting(e, t);
        sub_25de0(e, t);
        break;
    case 23:
        logicVolcanoBoss(e, t);
        sub_25de0(e, t);
        break;
    case 24:
        sub_25de0(e, t);
        break;
    case 25:
        logicMissile(e, t);
        sub_25de0(e, t);
        break;
    case 26:
        logicBob(e, t);
        break;
    case 27:
        logicAlienBoss(e, t);
        break;
    case 28:
        logicCanyonBoss(e, t);
        break;
    case 29:
        logicAttackRetreat(e, t);
        break;
    case 30:
        logicLavaMan(e, t);
        break;
    case 31:
        logicStaticFiring(e, t);
        e->heading += frameTime / 8;
        e->at.y = sub_3cad0(e->at.z, e->at.x);
        break;
    case 32:
        logicHelicopter(e, t);
        sub_25de0(e, t);
        break;
    case 33:
        logicTree(e);
        break;
    case 34:
        logicCeilingStatic(e);
        sub_25de0(e, t);
        break;
    case 35:
        logicBobAndAttack(e, t);
        break;
    case 36:
        logicForwardDrive(e, t);
        break;
    case 37:
        logicStalagmite(e, t);
        break;
    case 38:
        logicAttackRetreat(e, t);
        sub_25e40(e, t);
        sub_282a0(e, t);
        break;
    case 39:
        logicAttackRetreat(e, t);
        sub_25e40(e, t);
        sub_282d0(e, t);
        break;
    case 40:
        logicBob(e, t);
        sub_28300(e, t);
        break;
    case 41:
        logicFactory(e, t);
        sub_25de0(e, t);
        break;
    case 42:
        logicAnubis(e, t);
        break;
    }
}

/* An enemy that breaks into two halves */
void sub_28b60(ENEMY *e)
{
    int i, half;
    ENEMY *a, *b;
    VEC at;

    if (D_db060 >= 498)
        return;
    half = -1;
    for (i = 0; i < D_db064; i++)
        if (!strcmp(D_68154[i].name, "half.bin")) {
            half = i;
            break;
        }
    if (half == -1)
        fatalError("Unable to find half in list");
    D_68158[D_db060] = *e;
    D_68158[D_db060 + 1] = *e;
    a = &D_68158[D_db060];
    b = &D_68158[D_db060 + 1];
    b->health = a->health = e->unknown24;
    b->type = a->type = half;
    a->state = 201;
    b->state = 200;
    a->heading += 0x4000;
    b->heading -= 0x4000;
    D_db060 += 2;
    i = rand() / 8192;
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    switch (i) {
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

/* An enemy's end */
void sub_28e50(ENEMY *e, ENEMYTYPE *t)
{
    VEC at;
    int state, kind;

    sub_24e50(e, t);
    kind = t->behaviour;
    state = e->state;
    if (state == 100) {
        e->state = 101;
        e->health = e->unknown24 * 2;
        e->unknown24 = e->health;
    }
    if (kind == 8)
        sub_28b60(e);
    if (state == 300) {
        e->state = 301;
        e->health = e->unknown24 * 2;
        e->unknown24 = e->health;
    }
    if (kind == 12) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt("scream1.wav", 3, &at);
    }
    if (kind == 19)
        sub_28d20(e);
    switch (kind) {
    case 2:
    case 4:
    case 7:
        if (state == 201) {
            if (rand() >= 32767U / 2)
                break;
        } else if (rand() >= 32767U / 4)
            break;
        e->state = 600;
        e->health = e->unknown24 * 2;
        break;
    }
    sub_28d90(e);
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

/* Adds an enemy to what is drawn. True if it is too away away */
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
