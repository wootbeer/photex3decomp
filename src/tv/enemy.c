/* wcc386 /4s /oatx /oe=20 /fpi /fp3 /zq */
#include "game.h"
#include "double.h"
int enemyTypeCount;

/* declared by address */
extern VEC velocity;
extern int objectCount, currentGoal, briefing, inTunnel, tunnelLength, ceilingFlag, skyHeight, shipHeading, shipForwardX,
    shipForwardY, shipForwardZ, netGame, airKills, greenKills, groundKills, cameraHeading;
int playSoundAt();
int addShot();
int startExplosion();
int throwBomb();
void addPart();
void addPuff();
void explodeSmall();
void freeEnemyModels();
int groundHeight();
int ceilingHeight();
void dropPowerUp();
void freeModel();
void drawModelAlone();
void sendEnemyHealth();
int hitEnemies();
int addEnemy();

typedef struct {
    int *simpleModel, *complexModel;
    int hitRadius, logic;
    int groundX, groundY, groundZ, unused1c, unused20;
    char simpleName[32], complexName[32];
    int thrustSpeed;                          /* or speed */
    int rotationSpeed, fireSpeed, fireStrength;
    VEC low, high;
    VEC middle;
    int modelRadius;
    VEC hitBox;
    int simpleBox[10];
    VEC ruinHitBox;
    int weaponType, showOnBriefing, randomGenerate, powerUpChance, powerUpType, description[40], gunCount, gunCorners, moreGunCorners[7], hitCount, hitCorners[8], hitRadii[8], attackDistance, retreatDistance, isBoss, unused204[2], fireSpread, secondWeapon, secondWeaponDistance, fireVelocity;
    char fireSound[20], yellSound[20];
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int type, health;
    int showComplex, startHealth;
    VEC spin, target, aim;
    VEC gunAt;
    VEC gunTurn;
    int state, clock, turn, time, extraSpeed, extraTurn, distance, hash, alive;
    int m[9];
    int spread, shotClock;
} ENEMY;
ENEMY enemyList[500];

typedef struct { VEC at, turn; int *model, size, kind, drawData[3]; VEC low, high; } OBJECT;
extern OBJECT objects[];

typedef struct { int x, y, x2, y2, restOfSection[141]; } SECTION;
extern SECTION tunnelSections[];
VEC sectionMiddle(SECTION *);

typedef struct { VEC at; int turnAndMatrix[13]; } PLACE;
typedef struct { VEC at; int pitch, bank, heading, model; int m[9]; } AIMED;
typedef struct { int limits[13]; } BOX;
BOX measureModel(int *);
ENEMYTYPE enemyTypeList[50];
int enemyCount;
extern struct { VEC at; int kind, unknown[37]; } goals[];

void addShadow();
void runEnemyLogic(ENEMY *e);

ENEMYTYPE *enemyTypes = enemyTypeList;
ENEMY *enemies = enemyList;
int enemyModelCount = 0, spawnClock = 0, spawnType = 0;
int enemySpreadPitch[5] = { 0, -2048, 0, 2048, 0 };
int enemySpreadHeading[5] = { 0, 0, -2048, 0, 2048 };
void initEnemies(), loadEnemyModels(), measureEnemies(), resetEnemy(), loadEnemies(), saveEnemies(), saveEnemyState(),
    loadEnemyState(), countTarget(), resetSpawner(), spawnEnemies(), moveEnemies(), moveEnemyTo(), enemyShoots();
ENEMY *liveEnemies[500];
int levelEnemyCount, liveEnemyCount;
void logicTargeting(), flyEnemy(), explodeEnemy(), fallEnemy(), logicFlyingDumb(), logicFlying(), aimSecondGun(),
    shootSecondGun(), logicAttackRetreat(), logicGroundDumb(), logicSpinForDrill(), checkEnemyNear(), checkEnemyFlyBy(),
    pulseSphereBoss(), logicRuin(), logicTargetHeading(), logicTargetPitch(), turnGunTo(), enemyGunShoots(), logicCoreBoss(),
    logicCityBoss(), logicStaticFiring();
struct { char name[16]; int *model; } enemyModels[50];
int targetsLeft;
void logicTunnelAttack(), logicTakeoff(), logicAsteroid(), logicCNome(), logicCNomeFactory(), logicVolcanoBoss(),
    logicVolcano(), logicMissile(), logicBob(), logicAlienBoss(), logicLavaMan(), logicCanyonBoss(), logicArcticBoss(),
    logicHelicopter(), setEnemyMatrix(), logicTree(), logicCeilingStatic(), logicBobAndAttack(), logicForwardDrive(),
    logicStalagmite(), keepBelowSky(), keepAboveSky(), bobAboveSky(), logicFactory(), logicAnubis(), splitEnemy(),
    dropToLegs(), leavePowerUp(), killEnemy(), throwEnemyPart();
int *modelIndex(), touchesEnemy();
VEC modelCorner(), enemyCorner(), enemyTarget();

void initEnemies(void)
{
}

void freeEnemyModels(void)
{
    int i;

    for (i = 0; i < enemyModelCount; i++) {
        freeModel(enemyModels[i].model);
        enemyModels[i].model = 0;
        enemyModels[i].name[0] = 0;
    }
    enemyModelCount = 0;
}

int *modelIndex(char *name)
{
    int i, found = -1;

    for (i = 0; i < enemyModelCount; i++)
        if (strcmp(name, enemyModels[i].name) == 0) {
            found = i;
            break;
        }
    if (found == -1) {
        found = enemyModelCount;
        enemyModelCount++;
        enemyModels[found].model = loadModel(name);
        if (enemyModelCount >= 50)
            fatalError("Too many models!");
        strcpy(enemyModels[found].name, name);
    }
    return enemyModels[found].model;
}

void loadEnemyModels(void)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++) {
        enemyTypes[i].complexModel = modelIndex(enemyTypes[i].complexName);
        enemyTypes[i].simpleModel = modelIndex(enemyTypes[i].simpleName);
    }
}

/* The enemies' sizes, from their models */
void measureEnemies(void)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++) {
        *(BOX *)&enemyTypes[i].low = measureModel(enemyTypes[i].complexModel);
        *(BOX *)&enemyTypes[i].simpleBox = measureModel(enemyTypes[i].simpleModel);
        enemyTypes[i].hitRadius = enemyTypes[i].modelRadius;
        switch (enemyTypes[i].logic) {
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
            enemyTypes[i].hitBox.x = enemyTypes[i].high.x;
            enemyTypes[i].hitBox.y = enemyTypes[i].high.y;
            enemyTypes[i].hitBox.z = enemyTypes[i].high.z;
            break;
        default:
            enemyTypes[i].hitBox.z = enemyTypes[i].hitBox.y = enemyTypes[i].hitBox.x = enemyTypes[i].modelRadius;
        }
    }
}

/* An enemy at its start */
void resetEnemy(ENEMY *e, int n)
{
    e->state = 0;
    e->clock = rand() & 65535;
    e->turn = rand() & 65535;
    e->time = rand() & 65535;
    e->showComplex = 1;
    e->at.x += enemyTypes[e->type].groundX;
    e->at.y += enemyTypes[e->type].groundY;
    e->at.z += enemyTypes[e->type].groundZ;
    e->spin.x = 0;
    e->spin.y = 0;
    e->spin.z = 0;
    e->gunAt.x = 0;
    e->gunAt.y = 0;
    e->gunAt.z = 0;
    e->gunTurn.x = 0;
    e->gunTurn.y = 0;
    e->gunTurn.z = 0;
    e->startHealth = e->health;
    e->extraTurn = e->extraSpeed = n << 30 >> 16;
    e->hash = n & 3;
    e->spread = 0;
    e->shotClock = 0;
    switch (enemyTypes[e->type].logic) {
    case 2:
    case 4:
    case 7:
    case 8:
        e->at.y += enemyTypes[e->type].modelRadius / 2;
        break;
    }
}

/* What kinds of enemies there are, and where each one is */
void loadEnemies(char *name)
{
    char s[160], names[80];
    int dummy, i, j, c;
    FILE *f;

    freeEnemyModels();
    if (strcmp(name, "enemy.sav") == 0)
        f = fopen(name, "rt");
    else
        f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open enemy description file");
    fscanf(f, "%d\n", &enemyTypeCount);
    if (enemyTypeCount > 50)
        fatalError("Too many enemy defs");
    for (i = 0; i < enemyTypeCount; i++) {
        if (fscanf(f, "%d,%d,%d,%d,%d,%d,%s\n", &enemyTypes[i].logic, &enemyTypes[i].unused1c, &enemyTypes[i].hitRadius, &enemyTypes[i].groundX, &enemyTypes[i].groundY, &enemyTypes[i].groundZ, names) != 7)
            fatalError("Out of sync enemy 1!");
        enemyTypes[i].weaponType = 0;
        fscanf(f, "%d,%d,%d,%d,%d\n", &enemyTypes[i].thrustSpeed, &enemyTypes[i].rotationSpeed, &enemyTypes[i].fireSpeed, &enemyTypes[i].fireStrength, &enemyTypes[i].weaponType);
        fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[i].showOnBriefing, &enemyTypes[i].randomGenerate, &enemyTypes[i].powerUpChance, &enemyTypes[i].powerUpType);
        fgets(s, 159, f);
        sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d", &enemyTypes[i].gunCount, &enemyTypes[i].gunCorners, &enemyTypes[i].moreGunCorners[0], &enemyTypes[i].moreGunCorners[1], &enemyTypes[i].moreGunCorners[2], &enemyTypes[i].moreGunCorners[3], &enemyTypes[i].moreGunCorners[4], &enemyTypes[i].moreGunCorners[5], &enemyTypes[i].moreGunCorners[6]);
        c = getc(f);
        ungetc(c, f);
        if (c == ';') {
            fgets(s, 159, f);
            fgets(s, 159, f);
            sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &enemyTypes[i].hitCount, &enemyTypes[i].hitCorners[0], &enemyTypes[i].hitRadii[0], &enemyTypes[i].hitCorners[1], &enemyTypes[i].hitRadii[1], &enemyTypes[i].hitCorners[2], &enemyTypes[i].hitRadii[2], &enemyTypes[i].hitCorners[3], &enemyTypes[i].hitRadii[3], &enemyTypes[i].hitCorners[3], &enemyTypes[i].hitRadii[4], &enemyTypes[i].hitCorners[3], &enemyTypes[i].hitRadii[5], &enemyTypes[i].hitCorners[3], &enemyTypes[i].hitRadii[6], &enemyTypes[i].hitCorners[3], &enemyTypes[i].hitRadii[7]);
        } else {
            enemyTypes[i].hitCount = 0;
            for (j = 0; j < 4; j++) {
                enemyTypes[i].hitCorners[j] = 0;
                enemyTypes[i].hitRadii[j] = 0;
            }
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '!') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[i].attackDistance, &enemyTypes[i].retreatDistance, &enemyTypes[i].isBoss, &dummy);
        } else {
            enemyTypes[i].attackDistance = 32;
            enemyTypes[i].retreatDistance = 16;
        }
        fgets((char *)enemyTypes[i].description, 160, f);
        c = getc(f);
        ungetc(c, f);
        if (c == '#') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[i].fireSpread, &enemyTypes[i].secondWeapon, &enemyTypes[i].secondWeaponDistance, &enemyTypes[i].fireVelocity);
        } else {
            enemyTypes[i].fireSpread = 0;
            enemyTypes[i].secondWeapon = 0;
            enemyTypes[i].secondWeaponDistance = 0;
            enemyTypes[i].fireVelocity = enemyTypes[i].thrustSpeed * 2;
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '%') {
            fgets(s, 79, f);
            fscanf(f, "%s\n", enemyTypes[i].fireSound);
            fscanf(f, "%s\n", enemyTypes[i].yellSound);
            if (strcmp(enemyTypes[i].fireSound, "null") == 0)
                enemyTypes[i].fireSound[0] = 0;
            if (strcmp(enemyTypes[i].yellSound, "null") == 0)
                enemyTypes[i].yellSound[0] = 0;
        } else {
            enemyTypes[i].fireSound[0] = 0;
            enemyTypes[i].yellSound[0] = 0;
        }
        j = strlen((char *)enemyTypes[i].description);
        if (j < 1)
            fatalError("Hose enemy crlf");
        ((char *)enemyTypes[i].description)[j - 1] = 0;
        for (j = 0; j < strlen(names); j++)
            if ((int)names[j] == ',')
                break;
        names[j] = 0;
        j++;
        strcpy(enemyTypes[i].simpleName, names + j);
        strcpy(enemyTypes[i].complexName, names);
        enemyTypes[i].unused20 = 0;
    }
    loadEnemyModels();
    fscanf(f, "%d\n", &enemyCount);
    if (enemyCount > 500)
        fatalError("Too many enemies!");
    for (i = 0; i < enemyCount; i++) {
        enemies[i].pitch = 0;
        enemies[i].bank = 0;
        enemies[i].heading = 0;
        fscanf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", &enemies[i].type, &enemies[i].health, &enemies[i].at.x, &enemies[i].at.y,
            &enemies[i].at.z, &enemies[i].pitch, &enemies[i].bank, &enemies[i].heading);
        enemies[i].at.x = enemies[i].at.x << 4 >> 4;
        enemies[i].at.z = enemies[i].at.z << 4 >> 4;
        if (inTunnel != 1)
            enemies[i].at.y = groundHeight(enemies[i].at.z, enemies[i].at.x);
        if (difficulty == 2)
            enemies[i].health = enemies[i].health * 3 / 2;
        if (difficulty == 3)
            enemies[i].health *= 2;
    }
    fclose(f);
    measureEnemies();
    for (i = 0; i < enemyCount; i++)
        resetEnemy(&enemies[i], i);
    for (i = 0; i < enemyTypeCount; i++) {
        drawModelAlone(enemyTypes[i].complexModel);
        drawModelAlone(enemyTypes[i].simpleModel);
    }
    resetSpawner();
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
    fprintf(f, "%d\n", enemyTypeCount);
    for (i = 0; i < enemyTypeCount; i++) {
        fprintf(f, "%d,%d,%d,%d,%d,%d,%s,%s\n", enemyTypes[i].logic, enemyTypes[i].unused1c, enemyTypes[i].hitRadius, enemyTypes[i].groundX, enemyTypes[i].groundY, enemyTypes[i].groundZ, enemyTypes[i].complexName, enemyTypes[i].simpleName);
        fprintf(f, "%d,%d,%d,%d,%d\n", enemyTypes[i].thrustSpeed, enemyTypes[i].rotationSpeed, enemyTypes[i].fireSpeed, enemyTypes[i].fireStrength, enemyTypes[i].weaponType);
        fprintf(f, "%d,%d,%d,%d\n", enemyTypes[i].showOnBriefing, enemyTypes[i].randomGenerate, enemyTypes[i].powerUpChance, enemyTypes[i].powerUpType);
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d\n", enemyTypes[i].gunCount, enemyTypes[i].gunCorners, enemyTypes[i].moreGunCorners[0], enemyTypes[i].moreGunCorners[1], enemyTypes[i].moreGunCorners[2], enemyTypes[i].moreGunCorners[3], enemyTypes[i].moreGunCorners[4], enemyTypes[i].moreGunCorners[5], enemyTypes[i].moreGunCorners[6]);
        fprintf(f, ";NewHit\n");
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", enemyTypes[i].hitCount, enemyTypes[i].hitCorners[0], enemyTypes[i].hitRadii[0], enemyTypes[i].hitCorners[1], enemyTypes[i].hitRadii[1], enemyTypes[i].hitCorners[2], enemyTypes[i].hitRadii[2], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[3], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[3], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[4], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[5], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[6], enemyTypes[i].hitCorners[3], enemyTypes[i].hitRadii[7]);
        fprintf(f, "!NewAtakRet\n");
        fprintf(f, "%d,%d,%d,0\n", enemyTypes[i].attackDistance, enemyTypes[i].retreatDistance, enemyTypes[i].isBoss);
        fprintf(f, "%s\n", (char *)enemyTypes[i].description);
        fprintf(f, "#New2ndweapon\n");
        fprintf(f, "%d,%d,%d,%d\n", enemyTypes[i].fireSpread, enemyTypes[i].secondWeapon, enemyTypes[i].secondWeaponDistance, enemyTypes[i].fireVelocity);
        fprintf(f, "%%SFX\n");
        if (enemyTypes[i].fireSound[0])
            fprintf(f, "%s\n", enemyTypes[i].fireSound);
        else
            fprintf(f, "null\n");
        if (enemyTypes[i].yellSound[0])
            fprintf(f, "%s\n", enemyTypes[i].yellSound);
        else
            fprintf(f, "null\n");
    }
    fprintf(f, "%d\n", enemyCount);
    for (i = 0; i < enemyCount; i++) {
        x = enemies[i].at.x - enemyTypes[enemies[i].type].groundX;
        y = enemies[i].at.y - enemyTypes[enemies[i].type].groundY;
        z = enemies[i].at.z - enemyTypes[enemies[i].type].groundZ;
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", enemies[i].type, enemies[i].health, x, y, z, enemies[i].pitch, enemies[i].bank, enemies[i].heading);
    }
    fclose(f);
}

void saveEnemyState(void)
{
    int i;
    FILE *f = fopen("enemy2.sav", "wt");

    if (!f)
        fatalError("Unable to save enemy state");
    for (i = 0; i < enemyCount; i++)
        fprintf(f, "%d\n", enemies[i].state);
    fclose(f);
}

void loadEnemyState(void)
{
    int i;
    FILE *f = fopen("enemy2.sav", "rt");

    if (!f)
        fatalError("Unable to load enemy state");
    for (i = 0; i < enemyCount; i++)
        fscanf(f, "%d\n", &enemies[i].state);
    fclose(f);
}

/* Counts the enemies that have to be destroyed */
void countTarget(ENEMY *e)
{
    switch (enemyTypes[e->type].logic) {
    case 1: case 2: case 4: case 7: case 8: case 10: case 11: case 14: case 32: case 35: case 38: case 39:
        targetsLeft++;
    }
}

void resetSpawner(void)
{
    if (difficulty < 2)
        spawnClock = -262144;
    else
        spawnClock = -131072;
    levelEnemyCount = enemyCount;
}

/* Brings new enemies near the player */
void spawnEnemies(void)
{
    ENEMY *from = 0;
    int i, n, kind, angle, z, away;

    if (inTunnel == 1 || ceilingFlag)
        return;
    switch (difficulty) {
    case 0:
        return;
    case 1:
        if (targetsLeft > 1)
            return;
        break;
    case 2:
        if (targetsLeft > 2)
            return;
        break;
    case 3:
        if (targetsLeft > 4)
            return;
        break;
    }
    spawnClock += frameTime / 4;
    if (spawnClock >= 65536) {
        spawnClock -= 65536;
        kind = -1;
        for (i = 0; i < enemyTypeCount; i++)
            if (enemyTypes[i].randomGenerate) {
                kind = i;
                break;
            }
        if (kind == -1)
            return;
        for (i = 0; i < enemyTypeCount; i++) {
            spawnType++;
            if (spawnType >= enemyTypeCount)
                spawnType = 0;
            if (enemyTypes[spawnType].randomGenerate) {
                kind = spawnType;
                break;
            }
        }
        if (kind == -1)
            fatalError("Hosed spawner");
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == kind) {
                from = &enemies[i];
                break;
            }
        if (!from)
            fatalError("Unable to find a spawn copycat!");
        n = -1;
        for (i = levelEnemyCount; i < enemyCount; i++)
            if (!enemies[i].health) {
                n = i;
                break;
            }
        if (n == -1) {
            if (enemyCount >= 499)
                return;
            n = enemyCount;
            enemyCount++;
        }
        enemies[n] = *from;
        resetEnemy(&enemies[n], n);
        enemies[n].at.y = groundHeight(ship.z, ship.x) + fixMul(skyHeight, rand() * 2);
        if (rand() > 0x2000)
            angle = shipHeading + (rand() - 0x4000) / 2;
        else
            angle = rand() * 2;
        enemies[n].at.x = ship.x + fixMul(0x300000, fixSin(angle));
        away = fixMul(0x300000, fixCos(angle));
        z = ship.z;
        enemies[n].at.z = z + away;
        enemies[n].health = enemies[n].startHealth;
    }
}

/* All enemies in a frame */
void moveEnemies(void)
{
    ENEMY *e;
    int hit, i;
    PLACE o;
    ENEMYTYPE *t;

    targetsLeft = 0;
    liveEnemyCount = 0;
    for (i = 0; i < enemyCount; i++) {
        e = &enemies[i];
        t = enemyTypes + e->type;
        e->alive = 0;
        if (e->health > 0) {
            if (t->isBoss && goals[currentGoal].kind != 5 && !briefing)
                continue;
            hit = addEnemy(e);
            if (briefing)
                continue;
            if (!hit) {
                runEnemyLogic(e);
                t = &enemyTypes[e->type];
                countTarget(e);
                e->alive = 1;
                liveEnemies[liveEnemyCount] = e;
                liveEnemyCount++;
            } else if (hit != 1 && e->state == 600)
                e->health = 0;
        }
    }
    if (!briefing)
        spawnEnemies();
    for (i = 0; i < enemyCount; i++)
        if (enemies[i].alive) {
            t = &enemyTypes[enemies[i].type];
            switch (t->logic) {
            case 2:
            case 4:
            case 7:
            case 8:
            case 17:
            case 18:
            case 38:
            case 39:
                o.at.x = enemies[i].at.x;
                o.at.y = enemies[i].at.y;
                o.at.z = enemies[i].at.z;
                o.turnAndMatrix[0] = enemies[i].pitch;
                o.turnAndMatrix[1] = enemies[i].bank;
                o.turnAndMatrix[2] = enemies[i].heading;
                addShadow(&o, t->hitRadius, t->complexModel);
            }
        }
}

/* Moves an enemy to where it wants to be, and turns it */
void moveEnemyTo(ENEMY *e, int speed, int turn)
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
VEC modelCorner(ENEMY *e, ENEMYTYPE *t, int n)
{
    int *model = t->complexModel;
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
VEC enemyCorner(ENEMY *e, ENEMYTYPE *t, int n)
{
    VEC v, r;

    v = modelCorner(e, t, n);
    r.x = e->at.x;
    r.y = e->at.y;
    r.z = e->at.z;
    r.x += fixMul(v.x, e->m[0]) + fixMul(v.y, e->m[1]) + fixMul(v.z, e->m[2]);
    r.y += fixMul(v.x, e->m[3]) + fixMul(v.y, e->m[4]) + fixMul(v.z, e->m[5]);
    r.z += fixMul(v.x, e->m[6]) + fixMul(v.y, e->m[7]) + fixMul(v.z, e->m[8]);
    return r;
}

/* An enemy shoots */
void enemyShoots(ENEMY *e, ENEMYTYPE *t)
{
    AIMED shot;
    int up, cosB;
    VEC v;
    int cosA, cosC, side, kind, sinA, sinC;
    VEC at;
    int sinB;

    up = enemySpreadPitch[e->spread];
    side = enemySpreadHeading[e->spread];
    kind = t->fireSpread;
    switch (kind) {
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
    if (t->gunCount) {
        v = modelCorner(e, t, (&t->gunCorners)[(unsigned)(rand() * t->gunCount) >> 15]);
        shot.at.x += fixMul(v.x, shot.m[0]) + fixMul(v.y, shot.m[1]) + fixMul(v.z, shot.m[2]);
        shot.at.y += fixMul(v.x, shot.m[3]) + fixMul(v.y, shot.m[4]) + fixMul(v.z, shot.m[5]);
        shot.at.z += fixMul(v.x, shot.m[6]) + fixMul(v.y, shot.m[7]) + fixMul(v.z, shot.m[8]);
    }
    if (t->fireSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->fireSound, 3, &at);
    }
    if (t->isBoss)
        addShot(&shot, t->fireStrength, t->fireVelocity, 2, t->weaponType);
    else
        addShot(&shot, t->fireStrength, t->fireVelocity, 1, t->weaponType);
}

/* Turns to where the player will be, and shoots */
void logicTargeting(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, d, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    moveEnemyTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyShoots(e, t);
    }
}

/* Flies on, turning a little to where it wants to go; not into the ground */
void flyEnemy(ENEMY *e, ENEMYTYPE *t, int turn, int speed, int side)
{
    int x, dh, sinA, cosC, d;
    VEC o;
    int sinB, z, dp, dy, ground, cosA, cosB, y, sinC;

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
    ground = groundHeight(e->at.z, e->at.x) + t->modelRadius;
    if (ground > e->at.y)
        e->at.y = ground;
    dy = DELTA(e->at.y, o.y);
    d = distance(e->at.x, o.x, 0, 0, e->at.z, o.z);
    ground = atan2(dy, d) / PI * 32768.0;
    e->spin.x = -ground;
}

/* It blows up, and is counted */
void explodeEnemy(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } o;

    o.at.x = e->at.x + t->middle.x;
    o.at.y = e->at.y + t->middle.y;
    o.at.z = e->at.z + t->middle.z;
    if (inTunnel == 1) {
        startExplosion(&o, t->hitRadius, 1, 1);
        airKills++;
        return;
    }
    switch (t->logic) {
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
        startExplosion(&o, t->hitRadius, 0, 1);
        groundKills++;
        return;
    case 33:
        startExplosion(&o, t->hitRadius / 2, 3, 0);
        greenKills++;
        return;
    default:
        startExplosion(&o, t->hitRadius, 1, 1);
        airKills++;
    }
}

/* It was hit and falls */
void fallEnemy(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } o;
    int speed, sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, d;

    speed = t->thrustSpeed + e->extraSpeed;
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
    if (groundHeight(e->at.z, e->at.x) > e->at.y) {
        e->health = 0;
        explodeEnemy(e, t);
    }
    e->clock += frameTime * 2;
    if (e->clock > 65536) {
        e->clock -= 65536;
        o.at.x = e->at.x;
        o.at.y = e->at.y;
        o.at.z = e->at.z;
        addPuff(&o, t->hitRadius / 2);
    }
}

void logicFlyingDumb(ENEMY *e, ENEMYTYPE *t)
{
    int period, side, speed;
    float d, y, z;
    int turn;
    float x;

    if (600 == e->state)
        fallEnemy(e, t);
    else {
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        period = t->fireSpeed;
        if (e->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(ship.x, e->at.x);
        y = DELTA(ship.y, e->at.y);
        z = DELTA(ship.z, e->at.z);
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
            e->target.x = ship.x;
            e->target.y = ship.y;
            e->target.z = ship.z;
            flyEnemy(e, t, turn, speed, side);
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 1310720.0f)
                    enemyShoots(e, t);
            }
        }
    }
}

void logicFlying(ENEMY *e, ENEMYTYPE *t)
{
    int period;
    float x, z, d;
    int turn, speed, side;
    float y;

    if (e->state == 600)
        fallEnemy(e, t);
    else {
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        period = t->fireSpeed;
        if (e->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(ship.x, e->at.x);
        y = DELTA(ship.y, e->at.y);
        z = DELTA(ship.z, e->at.z);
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
            flyEnemy(e, t, turn, speed, side);
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 1310720.0f)
                    enemyShoots(e, t);
            }
        }
    }
}

/* Turns its gun to where the player will be */
void aimSecondGun(ENEMY *e, ENEMYTYPE *t)
{
    float x, y, z, d, time;
    int heading, pitch, turn, dh, dp;

    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    turn = fixMul(t->rotationSpeed, frameTime);
    dh = heading - e->gunTurn.z;
    dp = pitch - e->gunTurn.x;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->gunTurn.z = fixMul(dh, turn) + e->gunTurn.z & 65535;
    e->gunTurn.x += fixMul(dp, turn);
}

/* Its gun shoots */
void shootSecondGun(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at, turn; int unknown18, m[9]; } p;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    e->shotClock += frameTime;
    if (e->shotClock >= t->fireSpeed) {
        e->shotClock = e->shotClock - t->fireSpeed;
        sinA = fixSin(e->gunTurn.x);
        cosA = fixCos(e->gunTurn.x);
        sinB = fixSin(0);
        cosB = fixCos(0);
        sinC = fixSin(e->gunTurn.z);
        cosC = fixCos(e->gunTurn.z);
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
        p.turn.x = e->gunTurn.x;
        p.turn.y = 0;
        p.turn.z = e->gunTurn.z;
        addShot(&p, t->fireStrength, t->fireVelocity, 1, t->secondWeapon);
    }
}

/* Attacks, turns away, and attacks again */
void logicAttackRetreat(ENEMY *e, ENEMYTYPE *t)
{
    float dx;
    int ahead, side, away;
    float dz;
    int x, angle;
    float dy;
    int speed, turn, z, y, n, up, period;
    float d;

    if (!e->state)
        e->state = 200;
    if (e->state == 600) {
        fallEnemy(e, t);
        return;
    }
    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    if (e->turn & 1)
        side = 1;
    else
        side = -1;
    x = ship.x + shipForwardX * 8;
    y = ship.y + shipForwardY * 8;
    /* wording found by trying; the original's is not known */
    ahead = shipForwardZ;
    ahead *= 8;
    z = ship.z + ahead;
    dx = DELTA(x, e->at.x);
    dy = DELTA(y, e->at.y);
    dz = DELTA(z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        away = distance(e->at.x, e->at.y, e->at.z, ship.x, ship.y, ship.z);
        if (e->state == 201 && away > t->attackDistance << 16)
            e->state = 200;
        if (e->state == 200 && away < t->retreatDistance << 16) {
            e->state = 201;
            n = rand();
            if (n > 0x6000)
                e->state = 202;
            if (n > 0x7800)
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
            switch (e->hash) {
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
            n = t->hitRadius * 4 + groundHeight(e->at.z, e->at.x);
            if (n > ship.y && up > 0)
                up -= 0x3000;
            e->aim.x += up;
        }
        flyEnemy(e, t, turn, speed, side);
        if (e->state == 200) {
            e->clock += frameTime;
            if (e->clock > period) {
                e->clock -= period;
                if (d < 2621440.0f)
                    enemyShoots(e, t);
            }
        }
        if (t->secondWeapon && d * 1.52587890625e-05f < t->secondWeaponDistance) {
            aimSecondGun(e, t);
            shootSecondGun(e, t);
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

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    dx = DELTA(ship.x, e->at.x);
    dy = DELTA(ship.y, e->at.y);
    dz = DELTA(ship.z, e->at.z);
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
    moveEnemyTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        if (d < 1310720.0f)
            enemyShoots(e, t);
    }
}

void logicSpinForDrill(ENEMY *e)
{
    e->bank = fixMul(frameTime, e->turn) + e->bank & 65535;
}

void checkEnemyNear(ENEMY *e, ENEMYTYPE *t)
{
    int n, d;

    e->distance = distance(eyeX, eyeY, eyeZ, e->at.x, e->at.y, e->at.z);
    d = e->distance;
    if (d)
        n = (t->hitRadius << 8) / d;
    else
        n = 0;
    e->showComplex = n >= 16;
}

/* The noise of one that comes past */
void checkEnemyFlyBy(ENEMY *e, ENEMYTYPE *t)
{
    int v412;
    int n, before = e->distance;
    VEC at;

    checkEnemyNear(e, t);
    if (before > 0x200000 && e->distance < 0x200000) {
        n = e->heading - cameraHeading & 65535;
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

void pulseSphereBoss(ENEMY *e, ENEMYTYPE *t)
{
    VEC *p = (VEC *)t->complexModel;
    int s, r;

    if (e->state == 0) {
        e->state = 100;
        e->time = p->y;
    }
    if (e->state == 100) {
        e->showComplex = 1;
        s = abs(fixSin(e->turn));
        e->turn += frameTime / 4;
        r = fixMul(s / 4, e->time);
        p->y = e->time + r;
    } else {
        e->showComplex = 0;
        e->spin.x += frameTime / 2;
        e->spin.y += frameTime / 4;
        e->spin.z += frameTime / 8;
    }
}

void logicRuin(ENEMY *e)
{
    if (e->state != 301) {
        e->state = 300;
        e->showComplex = 1;
    } else
        e->showComplex = 0;
}

/* Only turns left and right */
void logicTargetHeading(ENEMY *e, ENEMYTYPE *t)
{
    float time, x, y, z;
    int speed, turn, period;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->fireVelocity;
    x += velocity.x * time;
    z += velocity.z * time;
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = 0;
    moveEnemyTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyShoots(e, t);
    }
}

/* Only turns up and down */
void logicTargetPitch(ENEMY *e, ENEMYTYPE *t)
{
    int turn, speed, period;
    float x, y, z, d, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    e->aim.y = 0;
    time /= t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    moveEnemyTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyShoots(e, t);
    }
}

/* Goes from home to the target, and turns to where it aims */
void turnGunTo(ENEMY *e, int speed, int turn)
{
    int move, spin, dh, dz, db, dx, dy, dp;

    move = fixMul(frameTime, speed);
    spin = fixMul(frameTime, turn);
    e->target.x = e->target.x << 4 >> 4;
    e->target.z = e->target.z << 4 >> 4;
    dx = DELTA(e->target.x, e->gunAt.x);
    dy = DELTA(e->target.y, e->gunAt.y);
    dz = DELTA(e->target.z, e->gunAt.z);
    dp = e->aim.x - e->gunTurn.x;
    e->aim.y &= 65535;
    db = e->aim.y - e->gunTurn.y;
    e->aim.z &= 65535;
    dh = e->aim.z - e->gunTurn.z;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->gunAt.x = fixMul(dx, move) + e->gunAt.x << 4 >> 4;
    e->gunAt.y = fixMul(dy, move) + e->gunAt.y << 4 >> 4;
    e->gunAt.z = fixMul(dz, move) + e->gunAt.z << 4 >> 4;
    e->gunTurn.x += fixMul(dp, spin);
    e->gunTurn.y = fixMul(db, spin) + e->gunTurn.y & 65535;
    e->gunTurn.z = fixMul(dh, spin) + e->gunTurn.z & 65535;
}

/* An enemy whose gun turns by itself shoots */
void enemyGunShoots(ENEMY *e, ENEMYTYPE *t)
{
    int cosB;
    VEC at;
    int sinC;
    int sinA, cosA, sinB;
    AIMED shot, body;
    int cosC;
    VEC v;

    t = &enemyTypes[e->type];
    sinA = fixSin(e->gunTurn.x);
    cosA = fixCos(e->gunTurn.x);
    sinB = fixSin(e->gunTurn.y);
    cosB = fixCos(e->gunTurn.y);
    sinC = fixSin(e->gunTurn.z);
    cosC = fixCos(e->gunTurn.z);
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[5] = -sinA;
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.m[8] = fixMul(cosC, cosA);
    shot.at.x = e->gunAt.x;
    shot.at.y = e->gunAt.y;
    shot.at.z = e->gunAt.z;
    shot.pitch = e->gunTurn.x;
    shot.bank = e->gunTurn.y;
    shot.heading = e->gunTurn.z;
    if (t->gunCount) {
        sinA = fixSin(e->pitch);
        cosA = fixCos(e->pitch);
        sinB = fixSin(e->bank);
        cosB = fixCos(e->bank);
        sinC = fixSin(e->heading);
        cosC = fixCos(e->heading);
        body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        body.m[2] = fixMul(sinC, cosA);
        body.m[3] = fixMul(sinB, cosA);
        body.m[4] = fixMul(cosB, cosA);
        body.m[5] = -sinA;
        body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        body.m[8] = fixMul(cosC, cosA);
        v = modelCorner(e, t, (&t->gunCorners)[(unsigned)(rand() * t->gunCount) >> 15]);
        shot.at.x += fixMul(v.x, body.m[0]) + fixMul(v.y, body.m[1]) + fixMul(v.z, body.m[2]);
        shot.at.y += fixMul(v.x, body.m[3]) + fixMul(v.y, body.m[4]) + fixMul(v.z, body.m[5]);
        shot.at.z += fixMul(v.x, body.m[6]) + fixMul(v.y, body.m[7]) + fixMul(v.z, body.m[8]);
    }
    if (t->fireSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->fireSound, 3, &at);
    }
    if (t->isBoss)
        addShot(&shot, t->fireStrength, t->fireVelocity, 2, t->weaponType);
    else
        addShot(&shot, t->fireStrength, t->fireVelocity, 1, t->weaponType);
}

void logicCoreBoss(ENEMY *e, ENEMYTYPE *t)
{
    float time, d, y, x;
    int period, speed;
    float z;
    int turn;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    turnGunTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyGunShoots(e, t);
    }
    e->time = e->time + frameTime & 0x7ffff;
    if (e->time / 0x40000)
        e->showComplex = 1;
    else
        e->showComplex = 0;
}

void logicCityBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, d, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    turnGunTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyGunShoots(e, t);
    }
}

/* Stays where it is; only the gun turns */
void logicStaticFiring(ENEMY *e, ENEMYTYPE *t)
{
    VEC from;
    int speed, period, turn;
    float x, y, z, d, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->aim.y = 0;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    if (t->gunCount)
        from = enemyCorner(e, t, t->gunCorners);
    else {
        from.x = e->at.x;
        from.y = e->at.y;
        from.z = e->at.z;
    }
    x = DELTA(ship.x, from.x);
    y = DELTA(ship.y, from.y);
    z = DELTA(ship.z, from.z);
    time = sqrt(x * x + y * y + z * z) / t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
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
    turnGunTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyGunShoots(e, t);
    }
}

/* Comes along the middle of a tunnel */
void logicTunnelAttack(ENEMY *e, ENEMYTYPE *t)
{
    int speed;
    float dz, x;
    int n, period;
    float dx, y;
    VEC b, a;
    int z;
    float d;
    SECTION *p;

    speed = t->thrustSpeed + e->extraSpeed;
    period = t->fireSpeed;
    dx = DELTA(ship.x, e->at.x);
    dz = DELTA(ship.z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        n = e->at.z / 0x100000;
        p = &tunnelSections[n];
        x = p->x - p->x2;
        y = p->y - p->y2;
        e->heading = atan2(x, -4096.0) / PI * 32768.0;
        e->pitch = -atan2(y, d) / PI * 32768.0;
        e->bank = 0;
        a = sectionMiddle(p);
        if (n >= tunnelLength - 1)
            b = a;
        else
            b = sectionMiddle(p + 1);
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
                enemyShoots(e, t);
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
        if (e->at.y > skyHeight * 2)
            e->health = 0;
    }
}

/* Comes down somewhere, again and again */
void logicAsteroid(ENEMY *e, ENEMYTYPE *t)
{
    int y, health;
    struct { VEC at; int unknown[13]; } o;
    VEC at;

    y = groundHeight(e->at.z, e->at.x) + t->modelRadius;
    if (e->state == 0) {
        e->state = 500;
        e->at.y = skyHeight / 2 + y;
        e->at.x += fixMul(rand() - 0x4000, 0x800000);
        e->at.z += fixMul(rand() - 0x4000, 0x800000);
    }
    e->at.y -= fixMul(64 << 16, frameTime);
    e->pitch += fixMul(65536, frameTime);
    e->heading += fixMul(0x4000, frameTime);
    e->bank += fixMul(0x4000, frameTime);
    if (y >= e->at.y) {
        e->state = 0;
        o.at.x = e->at.x + t->middle.x;
        o.at.y = t->middle.y + y;
        o.at.z = e->at.z + t->middle.z;
        startExplosion(&o, t->hitRadius, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    health = e->health;
    e->health = 0;
    hitEnemies(&at, 0x7ffff);
    e->health = health;
}

void logicCNome(ENEMY *e, ENEMYTYPE *t)
{
    float d;
    int side;
    float dx;
    int away, z, angle, speed;
    float dz;
    int turn, x;
    int heading;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    if (e->turn & 1)
        side = 1;
    else
        side = -1;
    x = ship.x + shipForwardX * 8;
    z = ship.z + shipForwardZ * 8;
    dx = DELTA(x, e->at.x);
    dz = DELTA(z, e->at.z);
    d = sqrt(dx * dx + dz * dz);
    if (d < 5242880.0f) {
        away = distance(e->at.x, e->at.y, e->at.z, ship.x, ship.y, ship.z);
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
            switch (e->hash) {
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
            heading = e->aim.x + angle & 65535;
            e->aim.z = heading;
        }
        if (e->state == 201)
            speed *= 2;
        flyEnemy(e, t, turn, speed, side);
        e->at.y = groundHeight(e->at.z, e->at.x);
        e->bank = 0;
        e->pitch = 0;
        e->spin.x = 0;
        e->spin.y = 0;
        e->spin.z = 0;
    }
}

/* Makes a new C-Nome when the last one has gone */
void logicCNomeFactory(ENEMY *e, ENEMYTYPE *t)
{
    PLACE o;
    int i, j, n;

    e->time += frameTime / 4;
    if (e->time > 65536) {
        e->time &= 65535;
        if (enemies[e->gunTurn.x].at.x != e->gunAt.x || enemies[e->gunTurn.x].at.z != e->gunAt.z) {
            n = -1;
            for (i = 0; i < enemyCount; i++)
                if (!enemies[i].health) {
                    n = i;
                    break;
                }
            if (n == -1) {
                if (enemyCount >= 500)
                    return;
                n = enemyCount;
            enemyCount++;
            }
            e->gunTurn.x = n;
            e->gunAt.x = e->at.x;
            e->gunAt.z = e->at.z;
            for (i = 0; i < enemyTypeCount; i++)
                if (enemyTypes[i].logic == 19)
                    break;
            if (i == enemyTypeCount)
                fatalError("Factory with no C-Nomes!");
            enemies[n].at.x = e->at.x;
            enemies[n].at.y = e->at.y;
            enemies[n].at.z = e->at.z;
            enemies[n].pitch = 0;
            enemies[n].bank = 0;
            enemies[n].heading = 0;
            for (j = 0; j < enemyCount; j++)
                if (enemies[j].type == i)
                    break;
            if (j == enemyCount)
                fatalError("No C-Nomes placed in DB!");
            enemies[n].type = i;
            enemies[n].health = enemies[j].health;
            resetEnemy(&enemies[n], n);
            o.at.x = e->at.x;
            o.at.y = e->at.y;
            o.at.z = e->at.z;
            addPuff(&o, enemyTypes[i].hitRadius);
        }
    }
}

void logicVolcanoBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed = t->thrustSpeed + e->extraSpeed;
    int shot = t->fireStrength;
    VEC from;
    VEC to;
    int period = t->fireSpeed;

    from.x = e->at.x;
    from.y = e->at.y;
    from.z = e->at.z;
    from.y += t->high.y;
    to.x = ship.x;
    to.y = ship.y;
    to.z = ship.z;
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        throwBomb(&from, &to, shot, 1, speed * 2);
    }
}

void logicVolcano(ENEMY *e, ENEMYTYPE *t)
{
    int size, r, c, period, s, item, away;
    VEC at, to;

    size = t->thrustSpeed + e->extraSpeed;
    period = t->fireSpeed;
    item = t->fireStrength;
    e->clock += frameTime;
    if (e->clock > period) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        at.y += t->high.y;
        r = rand() * 2;
        s = fixSin(r);
        c = fixCos(r);
        away = fixMul(rand() * 2, 48 << 16);            /* the game never uses it: r is still the angle */
        to.x = fixMul(r, c);
        to.z = fixMul(r, s);
        to.y = groundHeight(to.z, to.x);
        e->clock -= period;
        throwBomb(&at, &to, item, 1, size * 2);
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
        if (e->at.y > skyHeight * 2) {
            e->state = 0;
            e->at.y = groundHeight(e->at.z, e->at.x);
            p.at.x = e->at.x + t->middle.x;
            p.at.y = e->at.y + t->middle.y;
            p.at.z = e->at.z + t->middle.z;
            addPuff(&p, t->hitRadius);
        }
    }
}

void logicBob(ENEMY *e, ENEMYTYPE *t)
{
    int n;

    if (!e->state) {
        e->gunAt.x = e->at.x;
        e->gunAt.y = e->at.y;
        e->gunAt.z = e->at.z;
        e->state = 800;
    }
    e->clock += frameTime / 8;
    n = fixSin(e->clock);
    e->at.y = fixMul(n, t->hitRadius / 4) + e->gunAt.y;
    e->heading += frameTime / 8;
}

void logicAlienBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float dx, dy, dz, d;

    if (!e->state)
        e->state = 100;
    if (e->state == 100) {
        e->showComplex = 0;
        return;
    }
    e->showComplex = 1;
    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    dx = DELTA(ship.x, e->at.x);
    dy = DELTA(ship.y, e->at.y);
    dz = DELTA(ship.z, e->at.z);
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
    turnGunTo(e, speed, turn);
    e->aim.x = e->pitch;
    e->aim.y = e->bank;
    moveEnemyTo(e, speed, turn);
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        enemyGunShoots(e, t);
    }
}

void logicLavaMan(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn;
    float x, y, z, d;

    e->showComplex = 1;
    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    x = DELTA(ship.x, e->at.x);
    y = DELTA(ship.y, e->at.y);
    z = DELTA(ship.z, e->at.z);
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
    moveEnemyTo(e, speed, turn);
    logicStaticFiring(e, t);
}

void logicCanyonBoss(ENEMY *e, ENEMYTYPE *t)
{
    if (!e->state)
        e->state = 400;
    if (e->state == 400) {
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        if (e->at.y > groundHeight(e->at.z, e->at.x) + skyHeight / 2) {
            t->logic = 29;
            e->state = 0;
        }
    }
}

void logicArcticBoss(ENEMY *e, ENEMYTYPE *t)
{
    logicStaticFiring(e, t);
    e->heading += frameTime / 8;
    e->at.y = ceilingHeight(e->at.z, e->at.x);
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
        y = groundHeight(e->at.z, e->at.x);
        if (skyHeight / 8 + y >= e->at.y)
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
void setEnemyMatrix(ENEMY *e)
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
    e->at.y = ceilingHeight(e->at.z, e->at.x);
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
    setEnemyMatrix(e);
    d = fixMul(frameTime, t->thrustSpeed);
    e->at.x += fixMul(d, e->m[2]);
    e->at.z += fixMul(d, e->m[8]);
    e->at.y = t->groundY + groundHeight(e->at.z, e->at.x);
}

void logicStalagmite(ENEMY *e, ENEMYTYPE *t)
{
    int y, isNear;
    struct { VEC at; int unknown[13]; } o;
    VEC at;

    y = groundHeight(e->at.z, e->at.x) + t->modelRadius;
    if (e->state == 0) {
        e->at.y = ceilingHeight(e->at.z, e->at.x);
        if (rand() <= 30000)
            return;
        e->state = 500;
    }
    e->at.y -= fixMul(32 << 16, frameTime);
    if (y >= e->at.y) {
        e->state = 0;
        o.at.x = e->at.x + t->middle.x;
        o.at.y = t->middle.y + y;
        o.at.z = e->at.z + t->middle.z;
        startExplosion(&o, t->hitRadius, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    isNear = e->health;
    e->health = 0;
    hitEnemies(&at, 0x7ffff);
    e->health = isNear;
}

void keepBelowSky(ENEMY *e, ENEMYTYPE *t)
{
    int y = skyHeight - t->hitRadius;

    if (y < e->at.y)
        e->at.y = y;
}

void keepAboveSky(ENEMY *e, ENEMYTYPE *t)
{
    int y = skyHeight + t->hitRadius;

    if (y > e->at.y)
        e->at.y = y;
}

void bobAboveSky(ENEMY *e, ENEMYTYPE *t)
{
    e->gunAt.y = skyHeight + t->groundY + t->hitRadius;
}

/* Makes another enemy of a kind from time to time */
void logicFactory(ENEMY *e, ENEMYTYPE *t)
{
    PLACE o;
    ENEMY *from;
    int i, n, kind;

    e->clock += frameTime;
    if (e->clock >= t->fireSpeed) {
        e->clock -= t->fireSpeed;
        kind = t->thrustSpeed;
        from = 0;
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == kind) {
                from = &enemies[i];
                break;
            }
        if (!from)
            fatalError("Unable to find a spawn copycat!");
        n = -1;
        for (i = levelEnemyCount; i < enemyCount; i++)
            if (!enemies[i].health) {
                n = i;
                break;
            }
        if (n == -1) {
            if (enemyCount >= 499)
                return;
            n = enemyCount;
            enemyCount++;
        }
        enemies[n] = *from;
        resetEnemy(&enemies[n], n);
        enemies[n].at.y = e->at.y + t->hitRadius;
        enemies[n].at.x = e->at.x;
        enemies[n].at.z = e->at.z;
        enemies[n].health = enemies[n].startHealth;
        o.at.x = enemies[n].at.x;
        o.at.y = enemies[n].at.y;
        o.at.z = enemies[n].at.z;
        addPuff(&o, enemyTypes[t->thrustSpeed].hitRadius);
    }
}

void logicAnubis(ENEMY *e, ENEMYTYPE *t)
{
    if (t->complexModel[4] / t->complexModel[3] != t->thrustSpeed)
        e->clock = 0;
    logicStaticFiring(e, t);
    e->heading = e->gunTurn.z;
}

/* What an enemy does in a frame */
void runEnemyLogic(ENEMY *e)
{
    ENEMYTYPE *t = &enemyTypes[e->type];
    VEC at;

    if (t->hitCount)
        setEnemyMatrix(e);
    if (t->isBoss && rand() > 30000 && t->yellSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt(t->yellSound, 3, &at);
    }
    switch (enemyTypes[e->type].logic) {
    case 0:
        checkEnemyNear(e, t);
        break;
    case 1:
        logicTargeting(e, t);
        checkEnemyNear(e, t);
        break;
    case 2:
        logicFlyingDumb(e, t);
        checkEnemyFlyBy(e, t);
        break;
    case 3:
        logicGroundDumb(e, t);
        checkEnemyNear(e, t);
        break;
    case 4:
        logicFlying(e, t);
        checkEnemyFlyBy(e, t);
        break;
    case 5:
        logicSpinForDrill(e);
        checkEnemyNear(e, t);
        break;
    case 6:
        logicTargeting(e, t);
        pulseSphereBoss(e, t);
        break;
    case 7:
    case 8:
        logicAttackRetreat(e, t);
        checkEnemyFlyBy(e, t);
        break;
    case 9:
        logicRuin(e);
        break;
    case 10:
        logicTargetHeading(e, t);
        checkEnemyNear(e, t);
        break;
    case 11:
        logicTargetPitch(e, t);
        checkEnemyNear(e, t);
        break;
    case 12:
        logicCoreBoss(e, t);
        break;
    case 13:
        logicCityBoss(e, t);
        checkEnemyNear(e, t);
        break;
    case 14:
        logicStaticFiring(e, t);
        checkEnemyNear(e, t);
        break;
    case 15:
        checkEnemyNear(e, t);
        break;
    case 16:
        logicTunnelAttack(e, t);
        checkEnemyNear(e, t);
        break;
    case 17:
        logicTakeoff(e, t);
        break;
    case 18:
        logicAsteroid(e, t);
        break;
    case 19:
        logicCNome(e, t);
        checkEnemyNear(e, t);
        break;
    case 20:
        checkEnemyNear(e, t);
        break;
    case 21:
        logicCNomeFactory(e, t);
        checkEnemyNear(e, t);
        break;
    case 22:
        logicTargeting(e, t);
        checkEnemyNear(e, t);
        break;
    case 23:
        logicVolcanoBoss(e, t);
        checkEnemyNear(e, t);
        break;
    case 24:
        checkEnemyNear(e, t);
        break;
    case 25:
        logicMissile(e, t);
        checkEnemyNear(e, t);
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
        e->at.y = ceilingHeight(e->at.z, e->at.x);
        break;
    case 32:
        logicHelicopter(e, t);
        checkEnemyNear(e, t);
        break;
    case 33:
        logicTree(e);
        break;
    case 34:
        logicCeilingStatic(e);
        checkEnemyNear(e, t);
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
        checkEnemyFlyBy(e, t);
        keepBelowSky(e, t);
        break;
    case 39:
        logicAttackRetreat(e, t);
        checkEnemyFlyBy(e, t);
        keepAboveSky(e, t);
        break;
    case 40:
        logicBob(e, t);
        bobAboveSky(e, t);
        break;
    case 41:
        logicFactory(e, t);
        checkEnemyNear(e, t);
        break;
    case 42:
        logicAnubis(e, t);
        break;
    }
}

/* An enemy that breaks into two halves */
void splitEnemy(ENEMY *e)
{
    int i, half;
    ENEMY *a, *b;
    VEC at;

    if (enemyCount >= 498)
        return;
    half = -1;
    for (i = 0; i < enemyTypeCount; i++)
        if (!strcmp(enemyTypes[i].complexName, "half.bin")) {
            half = i;
            break;
        }
    if (half == -1)
        fatalError("Unable to find half in list");
    enemies[enemyCount] = *e;
    enemies[enemyCount + 1] = *e;
    a = &enemies[enemyCount];
    b = &enemies[enemyCount + 1];
    b->health = a->health = e->startHealth;
    b->type = a->type = half;
    a->state = 201;
    b->state = 200;
    a->heading += 0x4000;
    b->heading -= 0x4000;
    enemyCount += 2;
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
void dropToLegs(ENEMY *e)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++)
        if (enemyTypes[i].logic == 20) {
            e->type = i;
            e->health = e->startHealth * 2;
            e->state = 301;
            break;
        }
}

/* What it leaves behind */
void leavePowerUp(ENEMY *e)
{
    ENEMYTYPE *t;
    int n, item;
    VEC at;

    if (e->state == 301 && e->health <= 0)
        return;
    t = &enemyTypes[e->type];
    if (t->powerUpChance) {
        n = rand() * 100U / 32767;
        if (n <= t->powerUpChance) {
            if (t->powerUpType == -1)
                n = rand() * 12U / 32767;
            else
                n = t->powerUpType;
            item = n;
            at.x = e->at.x;
            at.y = e->at.y;
            at.z = e->at.z;
            dropPowerUp(&at, item);
        }
    }
}

/* An enemy's end */
void killEnemy(ENEMY *e, ENEMYTYPE *t)
{
    VEC at;
    int state, kind;

    explodeEnemy(e, t);
    kind = t->logic;
    state = e->state;
    if (state == 100) {
        e->health = e->startHealth * 2;
        e->state = 101;
        e->startHealth = e->health;
    }
    if (kind == 8)
        splitEnemy(e);
    if (state == 300) {
        e->health = e->startHealth * 2;
        e->state = 301;
        e->startHealth = e->health;
    }
    if (kind == 12) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSoundAt("scream1.wav", 3, &at);
    }
    if (kind == 19)
        dropToLegs(e);
    switch (kind) {
    case 2:
    case 4:
    case 7:
        if (state == 201) {
            if (rand() < 32767U / 2) {
                e->state = 600;
                e->health = e->startHealth * 2;
            }
        } else if (rand() < 32767U / 4) {
            e->state = 600;
            e->health = e->startHealth * 2;
        }
        break;
    }
    leavePowerUp(e);
}

void throwEnemyPart(VEC *at, ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at; int unknown[13]; } p;

    if (t->logic != 33 && (partsFlag == 2 || rand() <= 8192)) {
        p.at.x = at->x;
        p.at.y = at->y;
        p.at.z = at->z;
        switch (t->logic) {
        case 2:
        case 4:
        case 7:
            addPart(&p, 1);
            break;
        default:
            addPart(&p, 0);
            break;
        }
    }
}

VEC enemyTarget(ENEMY *e)
{
    ENEMYTYPE *t = &enemyTypes[e->type];
    VEC v;

    if (!t->hitCount) {
        v.x = e->at.x;
        v.y = e->at.y;
        v.z = e->at.z;
    } else
        v = enemyCorner(e, t, t->hitCorners[0]);
    return v;
}

/* Does a place touch an enemy? */
int touchesEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at)
{
    int i;
    int reach;
    int x;
    int y;
    VEC v;
    int z;

    if (!t->hitCount || e->state == 100) {
        if (e->state == 301) {
            x = t->ruinHitBox.x;
            y = t->ruinHitBox.y;
            z = t->ruinHitBox.z;
        } else {
            x = t->hitBox.x;
            y = t->hitBox.y;
            z = t->hitBox.z;
        }
        if (DISTANCE(e->at.x, at->x) < x && DISTANCE(e->at.y, at->y) < y && DISTANCE(e->at.z, at->z) < z)
            return 1;
    } else
        for (i = 0; i < t->hitCount; i++) {
            v = enemyCorner(e, t, t->hitCorners[i]);
            reach = t->hitRadii[i];
            if (DISTANCE(v.x, at->x) < reach && DISTANCE(v.y, at->y) < reach && DISTANCE(v.z, at->z) < reach)
                return 1;
        }
    return 0;
}

/* Something hits here with this power. Returns how many enemies it hit */
int hitEnemies(VEC *at, int power)
{
    int i, hits = 0;
    ENEMY *e;
    ENEMYTYPE *t;

    for (i = 0; i < liveEnemyCount; i++) {
        e = liveEnemies[i];
        if (e->health > 0 && e->alive) {
            t = &enemyTypes[e->type];
            if (touchesEnemy(e, t, at)) {
                if (netGame)
                    sendEnemyHealth(i, e->health, power);
                e->health -= power;
                hits++;
                if (e->health <= 0)
                    killEnemy(e, t);
                else {
                    explodeSmall(at, 65536);
                    throwEnemyPart(at, e, t);
                }
                break;
            }
        }
    }
    return hits;
}

/* Adds an enemy to what is drawn. True if it is too away away */
int addEnemy(ENEMY *e)
{
    OBJECT *o;
    int seen;

    seen = inSight(e->at.x, e->at.y, e->at.z, enemyTypes[e->type].hitRadius);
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
        o->size = enemyTypes[e->type].hitRadius;
        o->low = enemyTypes[e->type].low;
        o->high = enemyTypes[e->type].high;
        o->kind = 0;
        if (e->showComplex)
            o->model = enemyTypes[e->type].complexModel;
        else
            o->model = enemyTypes[e->type].simpleModel;
        objectCount++;
        if (objectCount > 256)
            fatalError("FATAL! Too many objects!");
    }
    return 0;
}
