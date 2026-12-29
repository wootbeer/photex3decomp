/* wcc386 /4s /oatx /oe=20 /fpi /fp3 /zq */
#include "game.h"
#include "double.h"
int enemyTypeCount;

/* declared by address */
extern VEC velocity;
extern int objectCount, currentGoal, briefing, levelKind, tunnelLength, ceilingFlag, skyHeight, shipHeading, shipForwardX,
    shipForwardY, shipForwardZ, netGame, airKills, greenKills, groundKills, cameraHeading;
int playSFXPan();
int newLaser();
int newExplosion();
int newFireBall();
void newFlyingPart();
void newSmoke();
void explodeSmall();
void freeEnemyModels();
int groundHeight();
int ceilingHeight();
void createPowerUp();
void freeModel();
void drawModelSimple();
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
    int state, clock, turn, time, extraSpeed, extraTurn, distance, hash, active;
    int m[9];
    int spread, shotClock;
} ENEMY;
ENEMY enemyList[500];

typedef struct { VEC at, turn; int *model, size, kind, drawData[3]; VEC low, high; } OBJECT;
extern OBJECT objects[];

typedef struct { int x, y, x2, y2, restOfSection[141]; } SECTION;
extern SECTION tunnelSections[];
VEC sectionMiddle(SECTION *);

typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;
typedef struct { int limits[13]; } BOX;
BOX computeModelSize(int *);
ENEMYTYPE enemyTypeList[50];
int enemyCount;
extern struct { VEC at; int kind, restOfGoal[37]; } goals[];

void addShadow();
void updateEnemy(ENEMY *e);

ENEMYTYPE *enemyTypes = enemyTypeList;
ENEMY *enemies = enemyList;
int enemyModelCount = 0, spawnClock = 0, spawnType = 0;
int enemySpreadPitch[5] = { 0, -2048, 0, 2048, 0 };
int enemySpreadHeading[5] = { 0, 0, -2048, 0, 2048 };
void initEnemy(), loadEnemyModels(), computeEnemySizes(), resetEnemy(), loadEnemy(), saveEnemy(), saveEnemyState(),
    loadEnemyState(), countTarget(), resetSpawner(), respawnEnemy(), moveEnemies(), moveEnemyTo(), enemyShoots();
ENEMY *activeEnemies[500];
int levelEnemyCount, activeEnemyCount;
void logicTargeting(), flyEnemy(), enemyExplosion(), fallEnemy(), logicFlyingDumb(), logicFlying(), aimSecondGun(),
    fireSecondaryWeapon(), logicAttackRetreat(), logicGroundDumb(), logicSpinForDrill(), checkEnemyNear(), checkEnemyFlyBy(),
    sphereBoss(), logicRuin(), logicTargetHeading(), logicTargetPitch(), turnGunTo(), enemyGunShoots(), coreBoss(),
    cityBoss(), logicStaticFiring();
struct { char name[16]; int *model; } enemyModels[50];
int targetsLeft;
void tunnelAttack(), logicTakeoff(), logicAsteroid(), logicCNome(), logicFactoryNome(), volcanoBossLogic(),
    volcanoLogic(), logicMissile(), logicBob(), logicAlienBoss(), logicLavaMan(), canyonBoss(), logicArcticBoss(),
    logicHelicopter(), setEnemyMatrix(), logicTree(), logicCeilingStatic(), logicBobAttack(), logicForwardDrive(),
    logicStalagmite(), stayBelowSky(), stayAboveSky(), bobAboveSky(), logicFactory(), logicAnubis(), splitEnemy(),
    dropToLegs(), leavePowerUp(), blowUpEnemy(), throwEnemyPart();
int *loadEnemyModel(), touchesEnemy();
VEC modelCorner(), enemyCorner(), enemyPlayer();

void initEnemy(void)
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

int *loadEnemyModel(char *name)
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
            error("Too many models!");
        strcpy(enemyModels[found].name, name);
    }
    return enemyModels[found].model;
}

void loadEnemyModels(void)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++) {
        enemyTypes[i].complexModel = loadEnemyModel(enemyTypes[i].complexName);
        enemyTypes[i].simpleModel = loadEnemyModel(enemyTypes[i].simpleName);
    }
}

/* The enemies' sizes, from their models */
void computeEnemySizes(void)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++) {
        *(BOX *)&enemyTypes[i].low = computeModelSize(enemyTypes[i].complexModel);
        *(BOX *)&enemyTypes[i].simpleBox = computeModelSize(enemyTypes[i].simpleModel);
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
void resetEnemy(ENEMY *enemy, int n)
{
    enemy->state = 0;
    enemy->clock = rand() & 65535;
    enemy->turn = rand() & 65535;
    enemy->time = rand() & 65535;
    enemy->showComplex = 1;
    enemy->at.x += enemyTypes[enemy->type].groundX;
    enemy->at.y += enemyTypes[enemy->type].groundY;
    enemy->at.z += enemyTypes[enemy->type].groundZ;
    enemy->spin.x = 0;
    enemy->spin.y = 0;
    enemy->spin.z = 0;
    enemy->gunAt.x = 0;
    enemy->gunAt.y = 0;
    enemy->gunAt.z = 0;
    enemy->gunTurn.x = 0;
    enemy->gunTurn.y = 0;
    enemy->gunTurn.z = 0;
    enemy->startHealth = enemy->health;
    enemy->extraTurn = enemy->extraSpeed = n << 30 >> 16;
    enemy->hash = n & 3;
    enemy->spread = 0;
    enemy->shotClock = 0;
    switch (enemyTypes[enemy->type].logic) {
    case 2:
    case 4:
    case 7:
    case 8:
        enemy->at.y += enemyTypes[enemy->type].modelRadius / 2;
        break;
    }
}

/* What kinds of enemies there are, and where each one is */
void loadEnemy(char *name)
{
    char s[160], names[80];
    int ignored, i, j, c;
    FILE *f;

    freeEnemyModels();
    if (strcmp(name, "enemy.sav") == 0)
        f = fopen(name, "rt");
    else
        f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open enemy description file");
    fscanf(f, "%d\n", &enemyTypeCount);
    if (enemyTypeCount > 50)
        error("Too many enemy defs");
    for (i = 0; i < enemyTypeCount; i++) {
        if (fscanf(f, "%d,%d,%d,%d,%d,%d,%s\n", &enemyTypes[i].logic, &enemyTypes[i].unused1c, &enemyTypes[i].hitRadius, &enemyTypes[i].groundX, &enemyTypes[i].groundY, &enemyTypes[i].groundZ, names) != 7)
            error("Out of sync enemy 1!");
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
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[i].attackDistance, &enemyTypes[i].retreatDistance, &enemyTypes[i].isBoss, &ignored);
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
            error("Hose enemy crlf");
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
        error("Too many enemies!");
    for (i = 0; i < enemyCount; i++) {
        enemies[i].pitch = 0;
        enemies[i].bank = 0;
        enemies[i].heading = 0;
        fscanf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", &enemies[i].type, &enemies[i].health, &enemies[i].at.x, &enemies[i].at.y,
            &enemies[i].at.z, &enemies[i].pitch, &enemies[i].bank, &enemies[i].heading);
        enemies[i].at.x = enemies[i].at.x << 4 >> 4;
        enemies[i].at.z = enemies[i].at.z << 4 >> 4;
        if (levelKind != 1)
            enemies[i].at.y = groundHeight(enemies[i].at.z, enemies[i].at.x);
        if (difficulty == 2)
            enemies[i].health = enemies[i].health * 3 / 2;
        if (difficulty == 3)
            enemies[i].health *= 2;
    }
    fclose(f);
    computeEnemySizes();
    for (i = 0; i < enemyCount; i++)
        resetEnemy(&enemies[i], i);
    for (i = 0; i < enemyTypeCount; i++) {
        drawModelSimple(enemyTypes[i].complexModel);
        drawModelSimple(enemyTypes[i].simpleModel);
    }
    resetSpawner();
}

void saveEnemy(char *name)
{
    int i, x, y, z;
    FILE *f;

    if (strcmp(name, "enemy.sav") == 0)
        f = fopen(name, "wt");
    else
        f = openFile("data", name, "wt");
    if (!f)
        error("Cannot save enemy!");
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
        error("Unable to save enemy state");
    for (i = 0; i < enemyCount; i++)
        fprintf(f, "%d\n", enemies[i].state);
    fclose(f);
}

void loadEnemyState(void)
{
    int i;
    FILE *f = fopen("enemy2.sav", "rt");

    if (!f)
        error("Unable to load enemy state");
    for (i = 0; i < enemyCount; i++)
        fscanf(f, "%d\n", &enemies[i].state);
    fclose(f);
}

/* Counts the enemies that have to be destroyed */
void countTarget(ENEMY *enemy)
{
    switch (enemyTypes[enemy->type].logic) {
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
void respawnEnemy(void)
{
    ENEMY *from = 0;
    int i, n, kind, angle, z, away;

    if (levelKind == 1 || ceilingFlag)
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
            error("Hosed spawner");
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == kind) {
                from = &enemies[i];
                break;
            }
        if (!from)
            error("Unable to find a spawn copycat!");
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
        enemies[n].at.x = ship.x + fixMul(0x300000, sine(angle));
        away = fixMul(0x300000, cosine(angle));
        z = ship.z;
        enemies[n].at.z = z + away;
        enemies[n].health = enemies[n].startHealth;
    }
}

/* All enemies in a frame */
void moveEnemies(void)
{
    ENEMY *enemy;
    int hit, i;
    BODY body;
    ENEMYTYPE *type;

    targetsLeft = 0;
    activeEnemyCount = 0;
    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        type = enemyTypes + enemy->type;
        enemy->active = 0;
        if (enemy->health > 0) {
            if (type->isBoss && goals[currentGoal].kind != GOAL_BOSS && !briefing)
                continue;
            hit = addEnemy(enemy);
            if (briefing)
                continue;
            if (!hit) {
                updateEnemy(enemy);
                type = &enemyTypes[enemy->type];
                countTarget(enemy);
                enemy->active = 1;
                activeEnemies[activeEnemyCount] = enemy;
                activeEnemyCount++;
            } else if (hit != 1 && enemy->state == 600)
                enemy->health = 0;
        }
    }
    if (!briefing)
        respawnEnemy();
    for (i = 0; i < enemyCount; i++)
        if (enemies[i].active) {
            type = &enemyTypes[enemies[i].type];
            switch (type->logic) {
            case 2:
            case 4:
            case 7:
            case 8:
            case 17:
            case 18:
            case 38:
            case 39:
                body.at.x = enemies[i].at.x;
                body.at.y = enemies[i].at.y;
                body.at.z = enemies[i].at.z;
                body.pitch = enemies[i].pitch;
                body.bank = enemies[i].bank;
                body.heading = enemies[i].heading;
                addShadow(&body, type->hitRadius, type->complexModel);
            }
        }
}

/* Moves an enemy to where it wants to be, and turns it */
void moveEnemyTo(ENEMY *enemy, int speed, int turn)
{
    int dx, dy, dz, pitchDelta, bankDelta, headingDelta, turned, s;

    turned = fixMul(frameTime, turn);
    s = fixMul(frameTime, speed);
    enemy->target.x = enemy->target.x << 4 >> 4;
    enemy->target.z = enemy->target.z << 4 >> 4;
    dx = DELTA(enemy->target.x, enemy->at.x);
    dy = DELTA(enemy->target.y, enemy->at.y);
    dz = DELTA(enemy->target.z, enemy->at.z);
    pitchDelta = enemy->aim.x - enemy->pitch;
    enemy->aim.y &= 65535;
    bankDelta = enemy->aim.y - enemy->bank;
    enemy->aim.z &= 65535;
    headingDelta = enemy->aim.z - enemy->heading;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->at.x = fixMul(dx, s) + enemy->at.x << 4 >> 4;
    enemy->at.y = fixMul(dy, s) + enemy->at.y << 4 >> 4;
    enemy->at.z = fixMul(dz, s) + enemy->at.z << 4 >> 4;
    enemy->pitch += fixMul(pitchDelta, turned);
    enemy->bank = fixMul(bankDelta, turned) + enemy->bank & 65535;
    enemy->heading = fixMul(headingDelta, turned) + enemy->heading & 65535;
}

/* A corner of the model */
VEC modelCorner(ENEMY *enemy, ENEMYTYPE *type, int corner)
{
    int *model = type->complexModel;
    VEC place, *corners;

    if (*model != 20) {
        if (*model == 32)
            model = (int *)model[5];
        else
            error("Cannot find vertex!");
    }
    corners = (VEC *)(model + 5);
    place = corners[corner];
    place.x = mulDiv(place.x, 65536, model[1]);
    place.y = mulDiv(place.y, 65536, model[1]);
    place.z = mulDiv(place.z, 65536, model[1]);
    return place;
}

/* Where a point of an enemy's model is */
VEC enemyCorner(ENEMY *enemy, ENEMYTYPE *type, int corner)
{
    VEC place, out;

    place = modelCorner(enemy, type, corner);
    out.x = enemy->at.x;
    out.y = enemy->at.y;
    out.z = enemy->at.z;
    out.x += fixMul(place.x, enemy->m[0]) + fixMul(place.y, enemy->m[1]) + fixMul(place.z, enemy->m[2]);
    out.y += fixMul(place.x, enemy->m[3]) + fixMul(place.y, enemy->m[4]) + fixMul(place.z, enemy->m[5]);
    out.z += fixMul(place.x, enemy->m[6]) + fixMul(place.y, enemy->m[7]) + fixMul(place.z, enemy->m[8]);
    return out;
}

/* An enemy shoots */
void enemyShoots(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY shot;
    int spread, cosB;
    VEC gun;
    int cosA, cosC, side, kind, sinA, sinC;
    VEC at;
    int sinB;

    spread = enemySpreadPitch[enemy->spread];
    side = enemySpreadHeading[enemy->spread];
    kind = type->fireSpread;
    switch (kind) {
    case 0:
        enemy->spread = 0;
        break;
    case 1:
        enemy->spread++;
        if (enemy->spread > 2)
            enemy->spread = 0;
        break;
    case 2:
        enemy->spread++;
        if (enemy->spread > 4)
            enemy->spread = 0;
        break;
    default:
        error("Bad spread");
    }
    sinA = sine(enemy->pitch + spread);
    cosA = cosine(enemy->pitch + spread);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading + side);
    cosC = cosine(enemy->heading + side);
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[5] = -sinA;
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.m[8] = fixMul(cosC, cosA);
    shot.at.x = enemy->at.x;
    shot.at.y = enemy->at.y;
    shot.at.z = enemy->at.z;
    shot.pitch = enemy->pitch;
    shot.bank = enemy->bank;
    shot.heading = enemy->heading;
    if (type->gunCount) {
        gun = modelCorner(enemy, type, (&type->gunCorners)[(unsigned)(rand() * type->gunCount) >> 15]);
        shot.at.x += fixMul(gun.x, shot.m[0]) + fixMul(gun.y, shot.m[1]) + fixMul(gun.z, shot.m[2]);
        shot.at.y += fixMul(gun.x, shot.m[3]) + fixMul(gun.y, shot.m[4]) + fixMul(gun.z, shot.m[5]);
        shot.at.z += fixMul(gun.x, shot.m[6]) + fixMul(gun.y, shot.m[7]) + fixMul(gun.z, shot.m[8]);
    }
    if (type->fireSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->fireSound, 3, &at);
    }
    if (type->isBoss)
        newLaser(&shot, type->fireStrength, type->fireVelocity, 2, type->weaponType);
    else
        newLaser(&shot, type->fireStrength, type->fireVelocity, 1, type->weaponType);
}

/* Turns to where the player will be, and shoots */
void logicTargeting(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float x, y, z, distance, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z);
    enemy->aim.y = 0;
    time /= type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyShoots(enemy, type);
    }
}

/* Flies on, turning a little to where it wants to go; not into the ground */
void flyEnemy(ENEMY *enemy, ENEMYTYPE *type, int turn, int speed, int side)
{
    int x, headingDelta, sinA, cosC, moved;
    VEC before;
    int sinB, z, pitchDelta, dy, ground, cosA, cosB, y, sinC;

    before.x = enemy->at.x;
    before.y = enemy->at.y;
    before.z = enemy->at.z;
    turn = fixMul(turn, frameTime);
    speed = fixMul(speed, frameTime);
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    x = fixMul(sinC, cosA);
    y = -sinA;
    z = fixMul(cosC, cosA);
    pitchDelta = enemy->aim.x - enemy->pitch;
    headingDelta = (enemy->aim.z << 16) - (enemy->heading << 16) >> 16;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    if (enemy->state != 203)
        enemy->pitch += fixMul(pitchDelta, turn);
    if (enemy->state != 202)
        enemy->bank = -fixMul(headingDelta, turn) / 2;
    enemy->heading = fixMul(headingDelta, turn) + enemy->heading & 65535;
    enemy->at.x += fixMul(speed, x);
    enemy->at.y += fixMul(speed, y);
    enemy->at.z += fixMul(speed, z);
    ground = groundHeight(enemy->at.z, enemy->at.x) + type->modelRadius;
    if (ground > enemy->at.y)
        enemy->at.y = ground;
    dy = DELTA(enemy->at.y, before.y);
    moved = distance(enemy->at.x, before.x, 0, 0, enemy->at.z, before.z);
    ground = atan2(dy, moved) / PI * 32768.0;
    enemy->spin.x = -ground;
}

/* It blows up, and is counted */
void enemyExplosion(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;

    body.at.x = enemy->at.x + type->middle.x;
    body.at.y = enemy->at.y + type->middle.y;
    body.at.z = enemy->at.z + type->middle.z;
    if (levelKind == 1) {
        newExplosion(&body, type->hitRadius, 1, 1);
        airKills++;
        return;
    }
    switch (type->logic) {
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
        newExplosion(&body, type->hitRadius, 0, 1);
        groundKills++;
        return;
    case 33:
        newExplosion(&body, type->hitRadius / 2, 3, 0);
        greenKills++;
        return;
    default:
        newExplosion(&body, type->hitRadius, 1, 1);
        airKills++;
    }
}

/* It was hit and falls */
void fallEnemy(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;
    int speed, sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, moved;

    speed = type->thrustSpeed + enemy->extraSpeed;
    enemy->pitch += frameTime / 4;
    if (enemy->pitch >= 0x1fff)
        enemy->pitch = 0x1fff;
    enemy->bank += frameTime / 2;
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    x = fixMul(sinC, cosA);
    y = -sinA;
    z = fixMul(cosC, cosA);
    moved = fixMul(speed, frameTime);
    enemy->at.x += fixMul(moved, x);
    enemy->at.y += fixMul(moved, y);
    enemy->at.z += fixMul(moved, z);
    if (groundHeight(enemy->at.z, enemy->at.x) > enemy->at.y) {
        enemy->health = 0;
        enemyExplosion(enemy, type);
    }
    enemy->clock += frameTime * 2;
    if (enemy->clock > 65536) {
        enemy->clock -= 65536;
        body.at.x = enemy->at.x;
        body.at.y = enemy->at.y;
        body.at.z = enemy->at.z;
        newSmoke(&body, type->hitRadius / 2);
    }
}

void logicFlyingDumb(ENEMY *enemy, ENEMYTYPE *type)
{
    int period, side, speed;
    float distance, y, z;
    int turn;
    float x;

    if (600 == enemy->state)
        fallEnemy(enemy, type);
    else {
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        period = type->fireSpeed;
        if (enemy->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(ship.x, enemy->at.x);
        y = DELTA(ship.y, enemy->at.y);
        z = DELTA(ship.z, enemy->at.z);
        distance = sqrt(x * x + z * z);
        if (distance < 5242880.0f) {
            enemy->aim.z = atan2(x, z) / PI * 32768.0;
            enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
            if (enemy->aim.x > 0x4000) {
                enemy->aim.x = 0x8000 - enemy->aim.x;
                enemy->aim.z += 0x8000;
            }
            if (enemy->aim.x < -0x4000) {
                enemy->aim.x = enemy->aim.x + 0x8000;
                enemy->aim.z += 0x8000;
            }
            enemy->target.x = ship.x;
            enemy->target.y = ship.y;
            enemy->target.z = ship.z;
            flyEnemy(enemy, type, turn, speed, side);
            enemy->clock += frameTime;
            if (enemy->clock > period) {
                enemy->clock -= period;
                if (distance < 1310720.0f)
                    enemyShoots(enemy, type);
            }
        }
    }
}

void logicFlying(ENEMY *enemy, ENEMYTYPE *type)
{
    int period;
    float x, z, distance;
    int turn, speed, side;
    float y;

    if (enemy->state == 600)
        fallEnemy(enemy, type);
    else {
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        period = type->fireSpeed;
        if (enemy->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(ship.x, enemy->at.x);
        y = DELTA(ship.y, enemy->at.y);
        z = DELTA(ship.z, enemy->at.z);
        distance = sqrt(x * x + z * z);
        if (distance < 5242880.0f) {
            enemy->aim.z = atan2(x, z) / PI * 32768.0;
            enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
            if (enemy->aim.x > 0x4000) {
                enemy->aim.x = 0x8000 - enemy->aim.x;
                enemy->aim.z += 0x8000;
            }
            if (enemy->aim.x < -0x4000) {
                enemy->aim.x += 0x8000;
                enemy->aim.z += 0x8000;
            }
            flyEnemy(enemy, type, turn, speed, side);
            enemy->clock += frameTime;
            if (enemy->clock > period) {
                enemy->clock -= period;
                if (distance < 1310720.0f)
                    enemyShoots(enemy, type);
            }
        }
    }
}

/* Turns its gun to where the player will be */
void aimSecondGun(ENEMY *enemy, ENEMYTYPE *type)
{
    float x, y, z, distance, time;
    int heading, pitch, turn, headingDelta, pitchDelta;

    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    heading = atan2(x, z) / PI * 32768.0;
    pitch = -atan2(y, distance) / PI * 32768.0;
    if (pitch > 0x4000) {
        pitch = 0x8000 - pitch;
        heading += 0x8000;
    }
    if (pitch < -0x4000) {
        pitch += 0x8000;
        heading += 0x8000;
    }
    turn = fixMul(type->rotationSpeed, frameTime);
    headingDelta = heading - enemy->gunTurn.z;
    pitchDelta = pitch - enemy->gunTurn.x;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->gunTurn.z = fixMul(headingDelta, turn) + enemy->gunTurn.z & 65535;
    enemy->gunTurn.x += fixMul(pitchDelta, turn);
}

/* Its gun shoots */
void fireSecondaryWeapon(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    enemy->shotClock += frameTime;
    if (enemy->shotClock >= type->fireSpeed) {
        enemy->shotClock = enemy->shotClock - type->fireSpeed;
        sinA = sine(enemy->gunTurn.x);
        cosA = cosine(enemy->gunTurn.x);
        sinB = sine(0);
        cosB = cosine(0);
        sinC = sine(enemy->gunTurn.z);
        cosC = cosine(enemy->gunTurn.z);
        body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        body.m[2] = fixMul(sinC, cosA);
        body.m[3] = fixMul(sinB, cosA);
        body.m[4] = fixMul(cosB, cosA);
        body.m[5] = -sinA;
        body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        body.m[8] = fixMul(cosC, cosA);
        body.at.x = enemy->at.x;
        body.at.y = enemy->at.y;
        body.at.z = enemy->at.z;
        body.pitch = enemy->gunTurn.x;
        body.bank = 0;
        body.heading = enemy->gunTurn.z;
        newLaser(&body, type->fireStrength, type->fireVelocity, 1, type->secondWeapon);
    }
}

/* Attacks, turns away, and attacks again */
void logicAttackRetreat(ENEMY *enemy, ENEMYTYPE *type)
{
    float dx;
    int ahead, side, away;
    float dz;
    int x, angle;
    float dy;
    int speed, turn, z, y, n, spread, period;
    float range;

    if (!enemy->state)
        enemy->state = 200;
    if (enemy->state == 600) {
        fallEnemy(enemy, type);
        return;
    }
    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    if (enemy->turn & 1)
        side = 1;
    else
        side = -1;
    x = ship.x + shipForwardX * 8;
    y = ship.y + shipForwardY * 8;
    /* wording found by trying; the original's is not known */
    ahead = shipForwardZ;
    ahead *= 8;
    z = ship.z + ahead;
    dx = DELTA(x, enemy->at.x);
    dy = DELTA(y, enemy->at.y);
    dz = DELTA(z, enemy->at.z);
    range = sqrt(dx * dx + dz * dz);
    if (range < 5242880.0f) {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, ship.x, ship.y, ship.z);
        if (enemy->state == 201 && away > type->attackDistance << 16)
            enemy->state = 200;
        if (enemy->state == 200 && away < type->retreatDistance << 16) {
            enemy->state = 201;
            n = rand();
            if (n > 0x6000)
                enemy->state = 202;
            if (n > 0x7800)
                enemy->state = 203;
        }
        if (enemy->state == 202) {
            enemy->bank += frameTime / 2;
            if (enemy->bank > 65536) {
                enemy->bank = 0;
                enemy->state = 201;
            }
        }
        if (enemy->state == 203) {
            enemy->pitch -= fixMul(turn / 4, frameTime);
            if (enemy->pitch < -65536) {
                enemy->pitch = 0;
                enemy->state = 201;
            }
        }
        enemy->turn += frameTime;
        if (enemy->turn > 65535) {
            enemy->turn &= 65535;
            if (rand() < 0x800) {
                if (enemy->state == 200)
                    enemy->state = 201;
                else if (enemy->state == 201)
                    enemy->state = 200;
            }
        }
        enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
        enemy->aim.x = -atan2(dy, range) / PI * 32768.0;
        if (enemy->aim.x > 0x4000) {
            enemy->aim.x = 0x8000 - enemy->aim.x;
            enemy->aim.z += 0x8000;
        }
        if (enemy->aim.x < -0x4000) {
            enemy->aim.x += 0x8000;
            enemy->aim.z += 0x8000;
        }
        if (enemy->state != 200) {
            switch (enemy->hash) {
            case 0:
                angle = 0x4000;
                spread = 0x1000;
                break;
            case 1:
                angle = 0x8000;
                spread = 0x2000;
                break;
            case 2:
                angle = 0xc000;
                spread = -0x1000;
                break;
            case 3:
                angle = 0;
                spread = -0x2000;
                break;
            default:
                error("Bad hash");
            }
            enemy->aim.z = enemy->aim.x + angle & 65535;
            n = type->hitRadius * 4 + groundHeight(enemy->at.z, enemy->at.x);
            if (n > ship.y && spread > 0)
                spread -= 0x3000;
            enemy->aim.x += spread;
        }
        flyEnemy(enemy, type, turn, speed, side);
        if (enemy->state == 200) {
            enemy->clock += frameTime;
            if (enemy->clock > period) {
                enemy->clock -= period;
                if (range < 2621440.0f)
                    enemyShoots(enemy, type);
            }
        }
        if (type->secondWeapon && range * 1.52587890625e-05f < type->secondWeaponDistance) {
            aimSecondGun(enemy, type);
            fireSecondaryWeapon(enemy, type);
        }
    }
}

void logicGroundDumb(ENEMY *enemy, ENEMYTYPE *type)
{
    float distance;
    int speed;
    int turn;
    int period;
    float dx;
    float dy;
    float dz;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    dx = DELTA(ship.x, enemy->at.x);
    dy = DELTA(ship.y, enemy->at.y);
    dz = DELTA(ship.z, enemy->at.z);
    distance = sqrt(dx * dx + dz * dz);
    enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
    enemy->aim.x = -atan2(dy, distance) / PI * 32768.0;
    enemy->aim.y = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        if (distance < 1310720.0f)
            enemyShoots(enemy, type);
    }
}

void logicSpinForDrill(ENEMY *enemy)
{
    enemy->bank = fixMul(frameTime, enemy->turn) + enemy->bank & 65535;
}

void checkEnemyNear(ENEMY *enemy, ENEMYTYPE *type)
{
    int n, range;

    enemy->distance = distance(eyeX, eyeY, eyeZ, enemy->at.x, enemy->at.y, enemy->at.z);
    range = enemy->distance;
    if (range)
        n = (type->hitRadius << 8) / range;
    else
        n = 0;
    enemy->showComplex = n >= 16;
}

/* The noise of one that comes past */
void checkEnemyFlyBy(ENEMY *enemy, ENEMYTYPE *type)
{
    int enemyZ;
    int n, before = enemy->distance;
    VEC at;

    checkEnemyNear(enemy, type);
    if (before > 0x200000 && enemy->distance < 0x200000) {
        n = enemy->heading - cameraHeading & 65535;
        if (0x6000 < n && n < 0xa000) {
            n = rand() / 8192;
            at.x = enemy->at.x;
            at.y = enemy->at.y;
            enemyZ = enemy->at.z;
            at.z = enemyZ;
            switch (n) {
            case 0:
                playSFXPan("flyby56.wav", 3, &at);
                break;
            case 1:
                playSFXPan("flyby60.wav", 3, &at);
                break;
            case 2:
                playSFXPan("flyby80.wav", 3, &at);
                break;
            default:
                playSFXPan("flyby81.wav", 3, &at);
                break;
            }
        }
    }
}

void sphereBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC *corners = (VEC *)type->complexModel;
    int s, raised;

    if (enemy->state == 0) {
        enemy->state = 100;
        enemy->time = corners->y;
    }
    if (enemy->state == 100) {
        enemy->showComplex = 1;
        s = abs(sine(enemy->turn));
        enemy->turn += frameTime / 4;
        raised = fixMul(s / 4, enemy->time);
        corners->y = enemy->time + raised;
    } else {
        enemy->showComplex = 0;
        enemy->spin.x += frameTime / 2;
        enemy->spin.y += frameTime / 4;
        enemy->spin.z += frameTime / 8;
    }
}

void logicRuin(ENEMY *enemy)
{
    if (enemy->state != 301) {
        enemy->state = 300;
        enemy->showComplex = 1;
    } else
        enemy->showComplex = 0;
}

/* Only turns left and right */
void logicTargetHeading(ENEMY *enemy, ENEMYTYPE *type)
{
    float time, x, y, z;
    int speed, turn, period;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z);
    enemy->aim.y = 0;
    time /= type->fireVelocity;
    x += velocity.x * time;
    z += velocity.z * time;
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = 0;
    moveEnemyTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyShoots(enemy, type);
    }
}

/* Only turns up and down */
void logicTargetPitch(ENEMY *enemy, ENEMYTYPE *type)
{
    int turn, speed, period;
    float x, y, z, distance, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z);
    enemy->aim.y = 0;
    time /= type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    enemy->aim.z = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyShoots(enemy, type);
    }
}

/* Goes from home to the target, and turns to where it aims */
void turnGunTo(ENEMY *enemy, int speed, int turn)
{
    int move, spin, headingDelta, dz, bankDelta, dx, dy, pitchDelta;

    move = fixMul(frameTime, speed);
    spin = fixMul(frameTime, turn);
    enemy->target.x = enemy->target.x << 4 >> 4;
    enemy->target.z = enemy->target.z << 4 >> 4;
    dx = DELTA(enemy->target.x, enemy->gunAt.x);
    dy = DELTA(enemy->target.y, enemy->gunAt.y);
    dz = DELTA(enemy->target.z, enemy->gunAt.z);
    pitchDelta = enemy->aim.x - enemy->gunTurn.x;
    enemy->aim.y &= 65535;
    bankDelta = enemy->aim.y - enemy->gunTurn.y;
    enemy->aim.z &= 65535;
    headingDelta = enemy->aim.z - enemy->gunTurn.z;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->gunAt.x = fixMul(dx, move) + enemy->gunAt.x << 4 >> 4;
    enemy->gunAt.y = fixMul(dy, move) + enemy->gunAt.y << 4 >> 4;
    enemy->gunAt.z = fixMul(dz, move) + enemy->gunAt.z << 4 >> 4;
    enemy->gunTurn.x += fixMul(pitchDelta, spin);
    enemy->gunTurn.y = fixMul(bankDelta, spin) + enemy->gunTurn.y & 65535;
    enemy->gunTurn.z = fixMul(headingDelta, spin) + enemy->gunTurn.z & 65535;
}

/* An enemy whose gun turns by itself shoots */
void enemyGunShoots(ENEMY *enemy, ENEMYTYPE *type)
{
    int cosB;
    VEC at;
    int sinC;
    int sinA, cosA, sinB;
    BODY shot, body;
    int cosC;
    VEC gun;

    type = &enemyTypes[enemy->type];
    sinA = sine(enemy->gunTurn.x);
    cosA = cosine(enemy->gunTurn.x);
    sinB = sine(enemy->gunTurn.y);
    cosB = cosine(enemy->gunTurn.y);
    sinC = sine(enemy->gunTurn.z);
    cosC = cosine(enemy->gunTurn.z);
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[5] = -sinA;
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.m[8] = fixMul(cosC, cosA);
    shot.at.x = enemy->gunAt.x;
    shot.at.y = enemy->gunAt.y;
    shot.at.z = enemy->gunAt.z;
    shot.pitch = enemy->gunTurn.x;
    shot.bank = enemy->gunTurn.y;
    shot.heading = enemy->gunTurn.z;
    if (type->gunCount) {
        sinA = sine(enemy->pitch);
        cosA = cosine(enemy->pitch);
        sinB = sine(enemy->bank);
        cosB = cosine(enemy->bank);
        sinC = sine(enemy->heading);
        cosC = cosine(enemy->heading);
        body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        body.m[2] = fixMul(sinC, cosA);
        body.m[3] = fixMul(sinB, cosA);
        body.m[4] = fixMul(cosB, cosA);
        body.m[5] = -sinA;
        body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        body.m[8] = fixMul(cosC, cosA);
        gun = modelCorner(enemy, type, (&type->gunCorners)[(unsigned)(rand() * type->gunCount) >> 15]);
        shot.at.x += fixMul(gun.x, body.m[0]) + fixMul(gun.y, body.m[1]) + fixMul(gun.z, body.m[2]);
        shot.at.y += fixMul(gun.x, body.m[3]) + fixMul(gun.y, body.m[4]) + fixMul(gun.z, body.m[5]);
        shot.at.z += fixMul(gun.x, body.m[6]) + fixMul(gun.y, body.m[7]) + fixMul(gun.z, body.m[8]);
    }
    if (type->fireSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->fireSound, 3, &at);
    }
    if (type->isBoss)
        newLaser(&shot, type->fireStrength, type->fireVelocity, 2, type->weaponType);
    else
        newLaser(&shot, type->fireStrength, type->fireVelocity, 1, type->weaponType);
}

void coreBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    float time, distance, y, x;
    int period, speed;
    float z;
    int turn;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    enemy->aim.y = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyGunShoots(enemy, type);
    }
    enemy->time = enemy->time + frameTime & 0x7ffff;
    if (enemy->time / 0x40000)
        enemy->showComplex = 1;
    else
        enemy->showComplex = 0;
}

void cityBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float x, y, z, distance, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    enemy->aim.y = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyGunShoots(enemy, type);
    }
}

/* Stays where it is; only the gun turns */
void logicStaticFiring(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC from;
    int speed, period, turn;
    float x, y, z, distance, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->aim.y = 0;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    if (type->gunCount)
        from = enemyCorner(enemy, type, type->gunCorners);
    else {
        from.x = enemy->at.x;
        from.y = enemy->at.y;
        from.z = enemy->at.z;
    }
    x = DELTA(ship.x, from.x);
    y = DELTA(ship.y, from.y);
    z = DELTA(ship.z, from.z);
    time = sqrt(x * x + y * y + z * z) / type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    distance = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyGunShoots(enemy, type);
    }
}

/* Comes along the middle of a tunnel */
void tunnelAttack(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed;
    float dz, x;
    int n, period;
    float dx, y;
    VEC b, middle;
    int z;
    float distance;
    SECTION *section;

    speed = type->thrustSpeed + enemy->extraSpeed;
    period = type->fireSpeed;
    dx = DELTA(ship.x, enemy->at.x);
    dz = DELTA(ship.z, enemy->at.z);
    distance = sqrt(dx * dx + dz * dz);
    if (distance < 5242880.0f) {
        n = enemy->at.z / 0x100000;
        section = &tunnelSections[n];
        x = section->x - section->x2;
        y = section->y - section->y2;
        enemy->heading = atan2(x, -4096.0) / PI * 32768.0;
        enemy->pitch = -atan2(y, distance) / PI * 32768.0;
        enemy->bank = 0;
        middle = sectionMiddle(section);
        if (n >= tunnelLength - 1)
            b = middle;
        else
            b = sectionMiddle(section + 1);
        z = enemy->at.z - (n << 20);
        enemy->at.x = middle.x + mulDiv(b.x - middle.x, z, 0x100000);
        enemy->at.y = middle.y + mulDiv(b.y - middle.y, z, 0x100000);
        enemy->at.z -= fixMul(speed, frameTime);
        if (enemy->at.z <= 0)
            enemy->health = 0;
        enemy->clock += frameTime;
        if (enemy->clock > period) {
            enemy->clock -= period;
            if (distance < 2621440.0f)
                enemyShoots(enemy, type);
        }
    }
}

void logicTakeoff(ENEMY *enemy)
{
    if (!enemy->state)
        enemy->state = 400;
    if (enemy->state == 400) {
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        if (enemy->at.y > skyHeight * 2)
            enemy->health = 0;
    }
}

/* Comes down somewhere, again and again */
void logicAsteroid(ENEMY *enemy, ENEMYTYPE *type)
{
    int y, health;
    BODY body;
    VEC at;

    y = groundHeight(enemy->at.z, enemy->at.x) + type->modelRadius;
    if (enemy->state == 0) {
        enemy->state = 500;
        enemy->at.y = skyHeight / 2 + y;
        enemy->at.x += fixMul(rand() - 0x4000, 0x800000);
        enemy->at.z += fixMul(rand() - 0x4000, 0x800000);
    }
    enemy->at.y -= fixMul(64 << 16, frameTime);
    enemy->pitch += fixMul(65536, frameTime);
    enemy->heading += fixMul(0x4000, frameTime);
    enemy->bank += fixMul(0x4000, frameTime);
    if (y >= enemy->at.y) {
        enemy->state = 0;
        body.at.x = enemy->at.x + type->middle.x;
        body.at.y = type->middle.y + y;
        body.at.z = enemy->at.z + type->middle.z;
        newExplosion(&body, type->hitRadius, 0, 0);
    }
    at.x = enemy->at.x;
    at.y = enemy->at.y;
    at.z = enemy->at.z;
    health = enemy->health;
    enemy->health = 0;
    hitEnemies(&at, 0x7ffff);
    enemy->health = health;
}

void logicCNome(ENEMY *enemy, ENEMYTYPE *type)
{
    float range;
    int side;
    float dx;
    int away, z, angle, speed;
    float dz;
    int turn, x;
    int heading;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    if (enemy->turn & 1)
        side = 1;
    else
        side = -1;
    x = ship.x + shipForwardX * 8;
    z = ship.z + shipForwardZ * 8;
    dx = DELTA(x, enemy->at.x);
    dz = DELTA(z, enemy->at.z);
    range = sqrt(dx * dx + dz * dz);
    if (range < 5242880.0f) {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, ship.x, ship.y, ship.z);
        if (away > 0x200000)
            enemy->state = 200;
        if (away < 0x40000)
            enemy->state = 201;
        enemy->turn += frameTime;
        if (enemy->turn > 65535) {
            enemy->turn &= 65535;
            if (rand() < 0x800) {
                if (enemy->state == 200)
                    enemy->state = 201;
                else
                    enemy->state = 200;
            }
        }
        enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
        enemy->aim.x = 0;
        if (enemy->state == 201) {
            switch (enemy->hash) {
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
                error("Bad hash");
            }
            heading = enemy->aim.x + angle & 65535;
            enemy->aim.z = heading;
        }
        if (enemy->state == 201)
            speed *= 2;
        flyEnemy(enemy, type, turn, speed, side);
        enemy->at.y = groundHeight(enemy->at.z, enemy->at.x);
        enemy->bank = 0;
        enemy->pitch = 0;
        enemy->spin.x = 0;
        enemy->spin.y = 0;
        enemy->spin.z = 0;
    }
}

/* Makes a new C-Nome when the last one has gone */
void logicFactoryNome(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;
    int i, j, n;

    enemy->time += frameTime / 4;
    if (enemy->time > 65536) {
        enemy->time &= 65535;
        if (enemies[enemy->gunTurn.x].at.x != enemy->gunAt.x || enemies[enemy->gunTurn.x].at.z != enemy->gunAt.z) {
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
            enemy->gunTurn.x = n;
            enemy->gunAt.x = enemy->at.x;
            enemy->gunAt.z = enemy->at.z;
            for (i = 0; i < enemyTypeCount; i++)
                if (enemyTypes[i].logic == 19)
                    break;
            if (i == enemyTypeCount)
                error("Factory with no C-Nomes!");
            enemies[n].at.x = enemy->at.x;
            enemies[n].at.y = enemy->at.y;
            enemies[n].at.z = enemy->at.z;
            enemies[n].pitch = 0;
            enemies[n].bank = 0;
            enemies[n].heading = 0;
            for (j = 0; j < enemyCount; j++)
                if (enemies[j].type == i)
                    break;
            if (j == enemyCount)
                error("No C-Nomes placed in DB!");
            enemies[n].type = i;
            enemies[n].health = enemies[j].health;
            resetEnemy(&enemies[n], n);
            body.at.x = enemy->at.x;
            body.at.y = enemy->at.y;
            body.at.z = enemy->at.z;
            newSmoke(&body, enemyTypes[i].hitRadius);
        }
    }
}

void volcanoBossLogic(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed = type->thrustSpeed + enemy->extraSpeed;
    int shot = type->fireStrength;
    VEC from;
    VEC to;
    int period = type->fireSpeed;

    from.x = enemy->at.x;
    from.y = enemy->at.y;
    from.z = enemy->at.z;
    from.y += type->high.y;
    to.x = ship.x;
    to.y = ship.y;
    to.z = ship.z;
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        newFireBall(&from, &to, shot, 1, speed * 2);
    }
}

void volcanoLogic(ENEMY *enemy, ENEMYTYPE *type)
{
    int size, angle, cosA, period, sinA, kind, away;
    VEC at, to;

    size = type->thrustSpeed + enemy->extraSpeed;
    period = type->fireSpeed;
    kind = type->fireStrength;
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        at.y += type->high.y;
        angle = rand() * 2;
        sinA = sine(angle);
        cosA = cosine(angle);
        away = fixMul(rand() * 2, 48 << 16);            /* the game never uses it: r is still the angle */
        to.x = fixMul(angle, cosA);
        to.z = fixMul(angle, sinA);
        to.y = groundHeight(to.z, to.x);
        enemy->clock -= period;
        newFireBall(&at, &to, kind, 1, size * 2);
    }
}

void logicMissile(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC at;
    BODY body;

    if (!enemy->state && rand() < 511U) {
        enemy->state = 700;
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan("missile.wav", 2, &at);
    }
    if (enemy->state == 700) {
        enemy->at.y += fixMul(0x400000, frameTime);
        if (enemy->at.y > skyHeight * 2) {
            enemy->state = 0;
            enemy->at.y = groundHeight(enemy->at.z, enemy->at.x);
            body.at.x = enemy->at.x + type->middle.x;
            body.at.y = enemy->at.y + type->middle.y;
            body.at.z = enemy->at.z + type->middle.z;
            newSmoke(&body, type->hitRadius);
        }
    }
}

void logicBob(ENEMY *enemy, ENEMYTYPE *type)
{
    int n;

    if (!enemy->state) {
        enemy->gunAt.x = enemy->at.x;
        enemy->gunAt.y = enemy->at.y;
        enemy->gunAt.z = enemy->at.z;
        enemy->state = 800;
    }
    enemy->clock += frameTime / 8;
    n = sine(enemy->clock);
    enemy->at.y = fixMul(n, type->hitRadius / 4) + enemy->gunAt.y;
    enemy->heading += frameTime / 8;
}

void logicAlienBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float dx, dy, dz, distance;

    if (!enemy->state)
        enemy->state = 100;
    if (enemy->state == 100) {
        enemy->showComplex = 0;
        return;
    }
    enemy->showComplex = 1;
    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    dx = DELTA(ship.x, enemy->at.x);
    dy = DELTA(ship.y, enemy->at.y);
    dz = DELTA(ship.z, enemy->at.z);
    distance = sqrt(dx * dx + dz * dz);
    enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
    enemy->aim.x = -atan2(dy, distance) / PI * 32768.0;
    enemy->aim.y = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemy->aim.x = enemy->pitch;
    enemy->aim.y = enemy->bank;
    moveEnemyTo(enemy, speed, turn);
    enemy->clock += frameTime;
    if (enemy->clock > period) {
        enemy->clock -= period;
        enemyGunShoots(enemy, type);
    }
}

void logicLavaMan(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn;
    float x, y, z, distance;

    enemy->showComplex = 1;
    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    x = DELTA(ship.x, enemy->at.x);
    y = DELTA(ship.y, enemy->at.y);
    z = DELTA(ship.z, enemy->at.z);
    distance = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, distance) / PI * 32768.0;
    enemy->aim.y = 0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    enemy->aim.x = enemy->pitch;
    enemy->aim.y = enemy->bank;
    moveEnemyTo(enemy, speed, turn);
    logicStaticFiring(enemy, type);
}

void canyonBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    if (!enemy->state)
        enemy->state = 400;
    if (enemy->state == 400) {
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        if (enemy->at.y > groundHeight(enemy->at.z, enemy->at.x) + skyHeight / 2) {
            type->logic = 29;
            enemy->state = 0;
        }
    }
}

void logicArcticBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    logicStaticFiring(enemy, type);
    enemy->heading += frameTime / 8;
    enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x);
}

/* Goes up, attacks, and stands still in the air to shoot */
void logicHelicopter(ENEMY *enemy, ENEMYTYPE *type)
{
    int y;

    if (enemy->state == 0) {
        if ((unsigned)rand() <= 0x77ff)
            return;
        enemy->state = 400;
    }
    if (enemy->state == 400) {
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        y = groundHeight(enemy->at.z, enemy->at.x);
        if (skyHeight / 8 + y >= enemy->at.y)
            return;
        enemy->state = 200;
        enemy->time = fixMul(rand() * 2, 0x100000);
        return;
    }
    enemy->time += frameTime;
    if (enemy->state == 900) {
        logicTargeting(enemy, type);
        if (enemy->time > 0x100000) {
            enemy->state = 200;
            enemy->time = 0;
        }
    } else {
        logicAttackRetreat(enemy, type);
    if (enemy->state != 200)
        enemy->state = 201;
    if (enemy->time > 0x80000) {
        enemy->state = 900;
        enemy->bank = 0;
    }
    }
}

/* An enemy's matrix */
void setEnemyMatrix(ENEMY *enemy)
{
    int sinA, cosA, sinB, cosB, sinC, cosC;

    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    enemy->m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    enemy->m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    enemy->m[2] = fixMul(sinC, cosA);
    enemy->m[3] = fixMul(sinB, cosA);
    enemy->m[4] = fixMul(cosB, cosA);
    enemy->m[5] = -sinA;
    enemy->m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    enemy->m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    enemy->m[8] = fixMul(cosC, cosA);
}

void logicTree(ENEMY *enemy)
{
    if (!enemy->state) {
        enemy->state = 100;
        enemy->time = 0;
    }
    if (enemy->state == 101) {
        enemy->time += frameTime;
        enemy->health = 0xfffff;
        if (enemy->time > 32768)
            enemy->health = 0;
    }
}

void logicCeilingStatic(ENEMY *enemy)
{
    enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x);
    enemy->pitch = -32768;
}

void logicBobAttack(ENEMY *enemy, ENEMYTYPE *type)
{
    enemy->heading += frameTime / 8;
    logicStaticFiring(enemy, type);
}

void logicForwardDrive(ENEMY *enemy, ENEMYTYPE *type)
{
    int moved;

    enemy->pitch = 0;
    enemy->bank = 0;
    setEnemyMatrix(enemy);
    moved = fixMul(frameTime, type->thrustSpeed);
    enemy->at.x += fixMul(moved, enemy->m[2]);
    enemy->at.z += fixMul(moved, enemy->m[8]);
    enemy->at.y = type->groundY + groundHeight(enemy->at.z, enemy->at.x);
}

void logicStalagmite(ENEMY *enemy, ENEMYTYPE *type)
{
    int y, isNear;
    BODY body;
    VEC at;

    y = groundHeight(enemy->at.z, enemy->at.x) + type->modelRadius;
    if (enemy->state == 0) {
        enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x);
        if (rand() <= 30000)
            return;
        enemy->state = 500;
    }
    enemy->at.y -= fixMul(32 << 16, frameTime);
    if (y >= enemy->at.y) {
        enemy->state = 0;
        body.at.x = enemy->at.x + type->middle.x;
        body.at.y = type->middle.y + y;
        body.at.z = enemy->at.z + type->middle.z;
        newExplosion(&body, type->hitRadius, 0, 0);
    }
    at.x = enemy->at.x;
    at.y = enemy->at.y;
    at.z = enemy->at.z;
    isNear = enemy->health;
    enemy->health = 0;
    hitEnemies(&at, 0x7ffff);
    enemy->health = isNear;
}

void stayBelowSky(ENEMY *enemy, ENEMYTYPE *type)
{
    int y = skyHeight - type->hitRadius;

    if (y < enemy->at.y)
        enemy->at.y = y;
}

void stayAboveSky(ENEMY *enemy, ENEMYTYPE *type)
{
    int y = skyHeight + type->hitRadius;

    if (y > enemy->at.y)
        enemy->at.y = y;
}

void bobAboveSky(ENEMY *enemy, ENEMYTYPE *type)
{
    enemy->gunAt.y = skyHeight + type->groundY + type->hitRadius;
}

/* Makes another enemy of a kind from time to time */
void logicFactory(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;
    ENEMY *from;
    int i, n, kind;

    enemy->clock += frameTime;
    if (enemy->clock >= type->fireSpeed) {
        enemy->clock -= type->fireSpeed;
        kind = type->thrustSpeed;
        from = 0;
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == kind) {
                from = &enemies[i];
                break;
            }
        if (!from)
            error("Unable to find a spawn copycat!");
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
        enemies[n].at.y = enemy->at.y + type->hitRadius;
        enemies[n].at.x = enemy->at.x;
        enemies[n].at.z = enemy->at.z;
        enemies[n].health = enemies[n].startHealth;
        body.at.x = enemies[n].at.x;
        body.at.y = enemies[n].at.y;
        body.at.z = enemies[n].at.z;
        newSmoke(&body, enemyTypes[type->thrustSpeed].hitRadius);
    }
}

void logicAnubis(ENEMY *enemy, ENEMYTYPE *type)
{
    if (type->complexModel[4] / type->complexModel[3] != type->thrustSpeed)
        enemy->clock = 0;
    logicStaticFiring(enemy, type);
    enemy->heading = enemy->gunTurn.z;
}

/* What an enemy does in a frame */
void updateEnemy(ENEMY *enemy)
{
    ENEMYTYPE *type = &enemyTypes[enemy->type];
    VEC at;

    if (type->hitCount)
        setEnemyMatrix(enemy);
    if (type->isBoss && rand() > 30000 && type->yellSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->yellSound, 3, &at);
    }
    switch (enemyTypes[enemy->type].logic) {
    case 0:
        checkEnemyNear(enemy, type);
        break;
    case 1:
        logicTargeting(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 2:
        logicFlyingDumb(enemy, type);
        checkEnemyFlyBy(enemy, type);
        break;
    case 3:
        logicGroundDumb(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 4:
        logicFlying(enemy, type);
        checkEnemyFlyBy(enemy, type);
        break;
    case 5:
        logicSpinForDrill(enemy);
        checkEnemyNear(enemy, type);
        break;
    case 6:
        logicTargeting(enemy, type);
        sphereBoss(enemy, type);
        break;
    case 7:
    case 8:
        logicAttackRetreat(enemy, type);
        checkEnemyFlyBy(enemy, type);
        break;
    case 9:
        logicRuin(enemy);
        break;
    case 10:
        logicTargetHeading(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 11:
        logicTargetPitch(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 12:
        coreBoss(enemy, type);
        break;
    case 13:
        cityBoss(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 14:
        logicStaticFiring(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 15:
        checkEnemyNear(enemy, type);
        break;
    case 16:
        tunnelAttack(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 17:
        logicTakeoff(enemy, type);
        break;
    case 18:
        logicAsteroid(enemy, type);
        break;
    case 19:
        logicCNome(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 20:
        checkEnemyNear(enemy, type);
        break;
    case 21:
        logicFactoryNome(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 22:
        logicTargeting(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 23:
        volcanoBossLogic(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 24:
        checkEnemyNear(enemy, type);
        break;
    case 25:
        logicMissile(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 26:
        logicBob(enemy, type);
        break;
    case 27:
        logicAlienBoss(enemy, type);
        break;
    case 28:
        canyonBoss(enemy, type);
        break;
    case 29:
        logicAttackRetreat(enemy, type);
        break;
    case 30:
        logicLavaMan(enemy, type);
        break;
    case 31:
        logicStaticFiring(enemy, type);
        enemy->heading += frameTime / 8;
        enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x);
        break;
    case 32:
        logicHelicopter(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 33:
        logicTree(enemy);
        break;
    case 34:
        logicCeilingStatic(enemy);
        checkEnemyNear(enemy, type);
        break;
    case 35:
        logicBobAttack(enemy, type);
        break;
    case 36:
        logicForwardDrive(enemy, type);
        break;
    case 37:
        logicStalagmite(enemy, type);
        break;
    case 38:
        logicAttackRetreat(enemy, type);
        checkEnemyFlyBy(enemy, type);
        stayBelowSky(enemy, type);
        break;
    case 39:
        logicAttackRetreat(enemy, type);
        checkEnemyFlyBy(enemy, type);
        stayAboveSky(enemy, type);
        break;
    case 40:
        logicBob(enemy, type);
        bobAboveSky(enemy, type);
        break;
    case 41:
        logicFactory(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 42:
        logicAnubis(enemy, type);
        break;
    }
}

/* An enemy that breaks into two halves */
void splitEnemy(ENEMY *whole)
{
    int i, half;
    ENEMY *enemy, *second;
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
        error("Unable to find half in list");
    enemies[enemyCount] = *whole;
    enemies[enemyCount + 1] = *whole;
    enemy = &enemies[enemyCount];
    second = &enemies[enemyCount + 1];
    second->health = enemy->health = whole->startHealth;
    second->type = enemy->type = half;
    enemy->state = 201;
    second->state = 200;
    enemy->heading += 0x4000;
    second->heading -= 0x4000;
    enemyCount += 2;
    i = rand() / 8192;
    at.x = whole->at.x;
    at.y = whole->at.y;
    at.z = whole->at.z;
    switch (i) {
    case 0:
        playSFXPan("flyby56.wav", 3, &at);
        break;
    case 1:
        playSFXPan("flyby60.wav", 3, &at);
        break;
    case 2:
        playSFXPan("flyby80.wav", 3, &at);
        break;
    default:
        playSFXPan("flyby81.wav", 3, &at);
        break;
    }
}

/* Turns into the first type with behaviour 20 */
void dropToLegs(ENEMY *enemy)
{
    int i;

    for (i = 0; i < enemyTypeCount; i++)
        if (enemyTypes[i].logic == 20) {
            enemy->type = i;
            enemy->health = enemy->startHealth * 2;
            enemy->state = 301;
            break;
        }
}

/* What it leaves behind */
void leavePowerUp(ENEMY *enemy)
{
    ENEMYTYPE *type;
    int n, kind;
    VEC at;

    if (enemy->state == 301 && enemy->health <= 0)
        return;
    type = &enemyTypes[enemy->type];
    if (type->powerUpChance) {
        n = rand() * 100U / 32767;
        if (n <= type->powerUpChance) {
            if (type->powerUpType == -1)
                n = rand() * 12U / 32767;
            else
                n = type->powerUpType;
            kind = n;
            at.x = enemy->at.x;
            at.y = enemy->at.y;
            at.z = enemy->at.z;
            createPowerUp(&at, kind);
        }
    }
}

/* An enemy's end */
void blowUpEnemy(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC at;
    int oldState, kind;

    enemyExplosion(enemy, type);
    kind = type->logic;
    oldState = enemy->state;
    if (oldState == 100) {
        enemy->health = enemy->startHealth * 2;
        enemy->state = 101;
        enemy->startHealth = enemy->health;
    }
    if (kind == 8)
        splitEnemy(enemy);
    if (oldState == 300) {
        enemy->health = enemy->startHealth * 2;
        enemy->state = 301;
        enemy->startHealth = enemy->health;
    }
    if (kind == 12) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan("scream1.wav", 3, &at);
    }
    if (kind == 19)
        dropToLegs(enemy);
    switch (kind) {
    case 2:
    case 4:
    case 7:
        if (oldState == 201) {
            if (rand() < 32767U / 2) {
                enemy->state = 600;
                enemy->health = enemy->startHealth * 2;
            }
        } else if (rand() < 32767U / 4) {
            enemy->state = 600;
            enemy->health = enemy->startHealth * 2;
        }
        break;
    }
    leavePowerUp(enemy);
}

void throwEnemyPart(VEC *at, ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;

    if (type->logic != 33 && (partsFlag == 2 || rand() <= 8192)) {
        body.at.x = at->x;
        body.at.y = at->y;
        body.at.z = at->z;
        switch (type->logic) {
        case 2:
        case 4:
        case 7:
            newFlyingPart(&body, 1);
            break;
        default:
            newFlyingPart(&body, 0);
            break;
        }
    }
}

/* Where to aim at an enemy: its corner that can be hit, or its middle */
VEC enemyPlayer(ENEMY *enemy)
{
    ENEMYTYPE *type = &enemyTypes[enemy->type];
    VEC place;

    if (!type->hitCount) {
        place.x = enemy->at.x;
        place.y = enemy->at.y;
        place.z = enemy->at.z;
    } else
        place = enemyCorner(enemy, type, type->hitCorners[0]);
    return place;
}

/* Does a place touch an enemy? */
int touchesEnemy(ENEMY *enemy, ENEMYTYPE *type, VEC *at)
{
    int i;
    int reach;
    int x;
    int y;
    VEC corner;
    int z;

    if (!type->hitCount || enemy->state == 100) {
        if (enemy->state == 301) {
            x = type->ruinHitBox.x;
            y = type->ruinHitBox.y;
            z = type->ruinHitBox.z;
        } else {
            x = type->hitBox.x;
            y = type->hitBox.y;
            z = type->hitBox.z;
        }
        if (DISTANCE(enemy->at.x, at->x) < x && DISTANCE(enemy->at.y, at->y) < y && DISTANCE(enemy->at.z, at->z) < z)
            return 1;
    } else
        for (i = 0; i < type->hitCount; i++) {
            corner = enemyCorner(enemy, type, type->hitCorners[i]);
            reach = type->hitRadii[i];
            if (DISTANCE(corner.x, at->x) < reach && DISTANCE(corner.y, at->y) < reach && DISTANCE(corner.z, at->z) < reach)
                return 1;
        }
    return 0;
}

/* Something hits here with this power. Returns how many enemies it hit */
int hitEnemies(VEC *at, int power)
{
    int i, hits = 0;
    ENEMY *enemy;
    ENEMYTYPE *type;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        if (enemy->health > 0 && enemy->active) {
            type = &enemyTypes[enemy->type];
            if (touchesEnemy(enemy, type, at)) {
                if (netGame)
                    sendEnemyHealth(i, enemy->health, power);
                enemy->health -= power;
                hits++;
                if (enemy->health <= 0)
                    blowUpEnemy(enemy, type);
                else {
                    explodeSmall(at, 65536);
                    throwEnemyPart(at, enemy, type);
                }
                break;
            }
        }
    }
    return hits;
}

/* Adds an enemy to what is drawn. True if it is too away away */
int addEnemy(ENEMY *enemy)
{
    OBJECT *object;
    int seen;

    seen = isObjectVisible(enemy->at.x, enemy->at.y, enemy->at.z, enemyTypes[enemy->type].hitRadius);
    if (seen) {
        if (seen == 2)
            return 1;
        object = &objects[objectCount];
        object->at.x = enemy->at.x;
        object->at.y = enemy->at.y;
        object->at.z = enemy->at.z;
        object->turn.x = enemy->pitch + enemy->spin.x;
        object->turn.y = enemy->bank + enemy->spin.y;
        object->turn.z = enemy->heading + enemy->spin.z;
        object->size = enemyTypes[enemy->type].hitRadius;
        object->low = enemyTypes[enemy->type].low;
        object->high = enemyTypes[enemy->type].high;
        object->kind = 0;
        if (enemy->showComplex)
            object->model = enemyTypes[enemy->type].complexModel;
        else
            object->model = enemyTypes[enemy->type].simpleModel;
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return 0;
}
