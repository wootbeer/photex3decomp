/* wcc386 /4s /oatx /oe=20 /fpi87 /fp3 /zq */
#include "game.h"

int targetsLeft, levelEnemyCount, activeEnemyCount;

struct { char name[16]; int *model; } enemyModels[100];
ENEMY *activeEnemies[500];

int enemyCount, enemyTypeCount;
char enemyList[202000];

ENEMYTYPE enemyTypeList[100];
ENEMYTYPE *enemyTypes = enemyTypeList;
ENEMY *enemies = enemyList;
/* What is called unused has its place in the program, but nothing uses it */
int enemyModelCount = 0, unusedEnemy = 1, spawnClock = 0, spawnType = 0;
int enemySpreadPitch[5] = { 0, -2048, 0, 2048, 0 };
int enemySpreadHeading[5] = { 0, 0, -2048, 0, 2048 };

ENEMY *lastHitEnemy;
ENEMYTYPE *lastHitType;

void initEnemy(void)
{
}

void killEnemy(void)
{
    freeEnemyModels();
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
    int found = -1, i;

    for (i = 0; i < enemyModelCount; i++)
        if (strcmp(name, enemyModels[i].name) == 0) {
            found = i;
            break;
        }
    if (found == -1) {
        found = enemyModelCount;
        enemyModelCount++;
        enemyModels[found].model = loadModel(name);
        if (enemyModelCount >= 100)
            error("Too many models!");
        strcpy(enemyModels[found].name, name);
    }
    return enemyModels[found].model;
}

void loadEnemyModels(void)
{
    int i, *model;

    for (i = 0; i < enemyTypeCount; i++) {
        enemyTypes[i].complexModel = loadEnemyModel(enemyTypes[i].complexName);
        model = loadEnemyModel(enemyTypes[i].simpleName);
        enemyTypes[i].simpleModel = model;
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
            enemyTypes[i].hitBox.x = enemyTypes[i].modelRadius;
            enemyTypes[i].hitBox.y = enemyTypes[i].modelRadius;
            enemyTypes[i].hitBox.z = enemyTypes[i].modelRadius;
        }
    }
}

/* An enemy at its start */
void resetEnemy(ENEMY *e, int number)
{
    e->state = 0;
    e->clock = rand() & 65535;
    e->turn = rand() & 65535;
    e->time = rand() & 65535;
    e->showComplex = 1;
    e->at.x += enemyTypes[e->type].groundX;
    e->at.z += enemyTypes[e->type].groundZ;
    e->startHealth = e->health;
    e->spin.x = 0;
    e->spin.y = 0;
    e->spin.z = 0;
    e->gunAt.x = 0;
    e->gunAt.y = 0;
    e->gunAt.z = 0;
    e->gunTurn.x = 0;
    e->gunTurn.y = 0;
    e->gunTurn.z = 0;
    e->extraTurn = e->extraSpeed = number << 30 >> 16;
    e->hash = number & 3;
    e->spread = 0;
    e->shotClock = 0;
    if (enemyTypes[e->type].rotationSpeed + e->extraTurn <= 0)
        e->extraTurn /= 2;
    switch (enemyTypes[e->type].logic) {   /* Fury3 puts these flyers half a model higher here; nothing is left of it, but the compiler saw a switch */
    case 2:
    case 4:
    case 7:
    case 8:
        break;
    }
}

/* What kinds of enemies there are, and where each one is */
void loadEnemy(char *name)
{
    int dummy;
    char s[160];
    int i, m, k;
    char names[80];
    int type, c, x, y, z;
    FILE *f;

    freeEnemyModels();
    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open enemy description file");
    fscanf(f, "%d\n", &enemyTypeCount);
    if (enemyTypeCount > 100)
        error("Too many enemy defs");
    for (type = 0; type < enemyTypeCount; type++) {
        int j;

        if (fscanf(f, "%d,%d,%d,%d,%d,%d,%s\n", &enemyTypes[type].logic, &enemyTypes[type].unused1c, &enemyTypes[type].hitRadius, &enemyTypes[type].groundX, &enemyTypes[type].groundY, &enemyTypes[type].groundZ, names) != 7)
            error("Out of sync enemy 1!");
        enemyTypes[type].weaponType = 0;
        fscanf(f, "%d,%d,%d,%d,%d\n", &enemyTypes[type].thrustSpeed, &enemyTypes[type].rotationSpeed, &enemyTypes[type].fireSpeed, &enemyTypes[type].fireStrength, &enemyTypes[type].weaponType);
        fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[type].showOnBriefing, &enemyTypes[type].randomGenerate, &enemyTypes[type].powerUpChance, &enemyTypes[type].powerUpType);
        fgets(s, 159, f);
        sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d", &enemyTypes[type].gunCount, &enemyTypes[type].gunCorners, &enemyTypes[type].moreGunCorners[0], &enemyTypes[type].moreGunCorners[1], &enemyTypes[type].moreGunCorners[2], &enemyTypes[type].moreGunCorners[3], &enemyTypes[type].moreGunCorners[4], &enemyTypes[type].moreGunCorners[5], &enemyTypes[type].moreGunCorners[6]);
        c = getc(f);
        ungetc(c, f);
        if (c == ';') {
            fgets(s, 159, f);
            fgets(s, 159, f);
            sscanf(s, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &enemyTypes[type].hitCount, &enemyTypes[type].hitCorners[0], &enemyTypes[type].hitRadii[0], &enemyTypes[type].hitCorners[1], &enemyTypes[type].hitRadii[1], &enemyTypes[type].hitCorners[2], &enemyTypes[type].hitRadii[2], &enemyTypes[type].hitCorners[3], &enemyTypes[type].hitRadii[3], &enemyTypes[type].hitCorners[3], &enemyTypes[type].hitRadii[4], &enemyTypes[type].hitCorners[3], &enemyTypes[type].hitRadii[5], &enemyTypes[type].hitCorners[3], &enemyTypes[type].hitRadii[6], &enemyTypes[type].hitCorners[3], &enemyTypes[type].hitRadii[7]);
        } else {
            enemyTypes[type].hitCount = 0;
            for (j = 0; j < 4; j++) {
                enemyTypes[type].hitCorners[j] = 0;
                enemyTypes[type].hitRadii[j] = 0;
            }
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '!') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[type].attackDistance, &enemyTypes[type].retreatDistance, &enemyTypes[type].isBoss, &dummy);
        } else {
            enemyTypes[type].attackDistance = 32;
            enemyTypes[type].retreatDistance = 16;
        }
        fgets(enemyTypes[type].description, 160, f);
        c = getc(f);
        ungetc(c, f);
        if (c == '#') {
            fgets(s, 79, f);
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[type].fireSpread, &enemyTypes[type].secondWeapon, &enemyTypes[type].secondWeaponDistance, &enemyTypes[type].fireVelocity);
        } else {
            enemyTypes[type].fireVelocity = enemyTypes[type].thrustSpeed * 2;
            enemyTypes[type].fireSpread = 0;
            enemyTypes[type].secondWeapon = 0;
            enemyTypes[type].secondWeaponDistance = 0;
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '%') {
            fgets(s, 79, f);
            fscanf(f, "%s\n", enemyTypes[type].fireSound);
            fscanf(f, "%s\n", enemyTypes[type].yellSound);
            if (strcmp(enemyTypes[type].fireSound, "null") == 0)
                enemyTypes[type].fireSound[0] = 0;
            if (strcmp(enemyTypes[type].yellSound, "null") == 0)
                enemyTypes[type].yellSound[0] = 0;
        } else {
            enemyTypes[type].fireSound[0] = 0;
            enemyTypes[type].yellSound[0] = 0;
        }
        c = getc(f);
        ungetc(c, f);
        if (c == ':') {
            fgets(s, 79, f);
            fscanf(f, "%d\n", &enemyTypes[type].path);
        } else
            enemyTypes[type].path = -1;
        c = getc(f);
        ungetc(c, f);
        if (c == '=') {
            fgets(s, 79, f);
            fscanf(f, "%d\n", &enemyTypes[type].cannonDamage);
            fscanf(f, "%d\n", &enemyTypes[type].laserDamage);
            fscanf(f, "%d\n", &enemyTypes[type].missileDamage);
        } else {
            enemyTypes[type].cannonDamage = 65536;
            enemyTypes[type].laserDamage = 65536;
            enemyTypes[type].missileDamage = 65536;
        }
        c = getc(f);
        ungetc(c, f);
        if (c == '@') {
            fgets(s, 79, f);
            fscanf(f, "%d\n", &enemyTypes[type].friendly);
        } else
            enemyTypes[type].friendly = 0;
        c = getc(f);
        ungetc(c, f);
        if (c == '{') {
            fgets(s, 79, f);
            fscanf(f, "%s\n", enemyTypes[type].escapeSound);
            fscanf(f, "%s\n", enemyTypes[type].destroySound);
        } else {
            strcpy(enemyTypes[type].escapeSound, "null");
            strcpy(enemyTypes[type].destroySound, "null");
        }
        j = strlen(enemyTypes[type].description);
        if (j < 1)
            error("Hose enemy crlf");
        enemyTypes[type].description[j - 1] = 0;
        for (j = 0; j < strlen(names); j++) {
            if (names[j] == ',')
                break;
        }
        names[j] = 0;
        strcpy(enemyTypes[type].simpleName, &names[j + 1]);
        strcpy(enemyTypes[type].complexName, names);
        enemyTypes[type].unused20 = 0;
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
        enemies[i].at.x = enemies[i].at.x << 6 >> 6;
        enemies[i].at.z = enemies[i].at.z << 6 >> 6;
        enemies[i].pathStep = 1;
        enemies[i].pathPoint = 0;
        enemies[i].cloaked = 0;
        enemies[i].cloakTime = 0;
        if (levelKind != 1) {
            if (enemies[i].at.y < 0) {
                y = cavernHeight(enemies[i].at.z, enemies[i].at.x);
                if (enemies[i].at.y < y)
                    enemies[i].at.y = y;
                else {
                    x = computeGridX(enemies[i].at.x);
                    z = computeGridZ(enemies[i].at.z);
                    if (cavernBoxes[z][x].bottom < enemies[i].at.y && cavernBoxes[z][x].top > enemies[i].at.y)
                        enemies[i].at.y = heightBelow(enemies[i].at.z, enemies[i].at.x, enemies[i].at.y);
                }
            } else {
                y = groundHeight(enemies[i].at.z, enemies[i].at.x);
                if (enemies[i].at.y < y)
                    enemies[i].at.y = y;
                else {
                    x = computeGridX(enemies[i].at.x);
                    z = computeGridZ(enemies[i].at.z);
                    if (groundBoxes[z][x].bottom < enemies[i].at.y && groundBoxes[z][x].top > enemies[i].at.y)
                        enemies[i].at.y = heightBelow(enemies[i].at.z, enemies[i].at.x, enemies[i].at.y);
                }
            }
        }
        if (difficulty == 2)
            enemies[i].health = enemies[i].health * 3 / 2;
        if (difficulty == 3)
            enemies[i].health *= 2;
    }
    fclose(f);
    computeEnemySizes();
    for (i = 0; i < enemyCount; i++) {
        ENEMY *e = &enemies[i];

        if (enemyTypes[e->type].complexModel[0] == 38)
            e->health = fillPartHealth(e->partHealth, enemyTypes[e->type].complexModel);
    }
    for (k = 0; k < enemyCount; k++)
        resetEnemy(&enemies[k], k);
    for (m = 0; m < enemyTypeCount; m++) {
        loadTexturesOfModel(enemyTypes[m].complexModel);
        loadTexturesOfModel(enemyTypes[m].simpleModel);
    }
    resetSpawner();
    levelEnemyCount = enemyCount;
}

void saveEnemy(char *name)
{
    int x, y, i, z;
    FILE *f;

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
        fprintf(f, "%s\n", enemyTypes[i].description);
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
        fprintf(f, ": Path to follow\n");
        if (enemyTypes[i].path >= 0)
            fprintf(f, "%d\n", enemyTypes[i].path);
        else
            fprintf(f, "-1\n");
        fprintf(f, "= cannonDamage, laserDamage, missileDamage\n");
        fprintf(f, "%d\n", enemyTypes[i].cannonDamage);
        fprintf(f, "%d\n", enemyTypes[i].laserDamage);
        fprintf(f, "%d\n", enemyTypes[i].missileDamage);
        fprintf(f, "@ Friendly flag\n");
        fprintf(f, "%d\n", enemyTypes[i].friendly);
        fprintf(f, "{ Escape and destroy sound files\n");
        fprintf(f, "%s\n", enemyTypes[i].escapeSound);
        fprintf(f, "%s\n", enemyTypes[i].destroySound);
    }
    fprintf(f, "%d\n", enemyCount);
    for (i = 0; enemyCount > i; i++) {
        x = enemies[i].at.x - enemyTypes[enemies[i].type].groundX;
        y = enemies[i].at.y;
        z = enemies[i].at.z - enemyTypes[enemies[i].type].groundZ;
        fprintf(f, "%d,%d,%d,%d,%d,%d,%d,%d\n", enemies[i].type, enemies[i].health, x, y, z, enemies[i].pitch, enemies[i].bank, enemies[i].heading);
    }
    fclose(f);
}

void saveEnemyState(void)
{
    int i;
    FILE *f = openFile("data", "enemy2.sav", "wt");

    if (!f)
        error("Unable to save enemy state");
    for (i = 0; i < enemyCount; i++)
        fprintf(f, "%d\n", enemies[i].state);
    fclose(f);
}

void loadEnemyState(void)
{
    int i;
    FILE *f = openFile("data", "enemy2.sav", "rt");

    if (!f)
        error("Unable to load enemy state");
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
void respawnEnemy(void)
{
    int height;
    ENEMY *from;
    int i, i2, angle, n, kind;

    from = 0;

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
        spawnClock = spawnClock - 65536;
        kind = -1;
        for (i = 0; enemyTypeCount > i; i++)
            if (enemyTypes[i].randomGenerate) {
                kind = i;
                break;
            }
        if (kind == -1)
            return;
        for (i = 0; i < enemyTypeCount; i++) {
            spawnType++;
            if (enemyTypeCount <= spawnType)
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
        for (i2 = levelEnemyCount; i2 < enemyCount; i2++)
            if (!enemies[i2].health) {
                n = i2;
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
        height = groundHeight(prey.at.z, prey.at.x) + fixMul(skyHeight, rand() * 2);
        enemies[n].at.y = height;
        if (rand() > 0x2000)
            angle = prey.heading + (rand() - 0x4000) / 2;
        else
            angle = rand() * 2;
        enemies[n].at.x = prey.at.x + fixMul(0x300000, sine(angle));
        enemies[n].at.z = prey.at.z + fixMul(0x300000, cosine(angle));
        enemies[n].health = enemies[n].startHealth;
    }
}

/* All enemies in a frame */
void moveEnemies(void)
{
    int hit, i;
    ENEMY *e;
    ENEMYTYPE *t;
    BODY body;

    targetsLeft = 0;
    activeEnemyCount = 0;
    resetWayTry();
    resetSeekTry();
    for (i = 0; i < enemyCount; i++) {
        e = &enemies[i];
        t = enemyTypes + e->type;
        e->active = 0;
        if (e->health > 0) {
            if (t->isBoss && goals[currentGoal].kind != GOAL_BOSS && !briefing)
                continue;
            hit = addEnemy(e);
            if (briefing)
                continue;
            if (!hit) {
                updateEnemy(e);
                countTarget(e);
                e->active = 1;
                activeEnemies[activeEnemyCount] = e;
                activeEnemyCount++;
            } else if (hit != 1 && e->state == 600)
                e->health = 0;
        }
    }
    for (i = 0; i < enemyCount; i++)
        if (enemies[i].active) {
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
            case 46:
            case 48:
            case 49:
            case 50:
            case 51:
            case 52:
            case 53:
            case 54:
            case 56:
            case 57:
            case 58:
            case 61:
            case 62:
            case 63:
            case 64:
                body.at.x = enemies[i].at.x;
                body.at.y = enemies[i].at.y;
                body.at.z = enemies[i].at.z;
                body.pitch = enemies[i].pitch;
                body.bank = enemies[i].bank;
                body.heading = enemies[i].heading;
                addShadow(&body, t->hitRadius, t->complexModel);
            }
        }
}

/* Moves an enemy to where it wants to be, and turns it */
void moveEnemyTo(ENEMY *e, int speed, int turn)
{
    int dx, dy, dz, dp, db, dh, t, s;

    t = fixMul(frameTime, turn);
    s = fixMul(frameTime, speed);
    e->target.x = e->target.x << 6 >> 6;
    e->target.z = e->target.z << 6 >> 6;
    e->aim.y &= 65535;
    e->aim.z &= 65535;
    dx = DELTA(e->target.x, e->at.x);
    dy = DELTA(e->target.y, e->at.y);
    dz = DELTA(e->target.z, e->at.z);
    dp = e->aim.x - e->pitch;
    db = e->aim.y - e->bank;
    dh = e->aim.z - e->heading;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->at.x = fixMul(dx, s) + e->at.x << 6 >> 6;
    e->at.y = fixMul(dy, s) + e->at.y << 6 >> 6;
    e->at.z = fixMul(dz, s) + e->at.z << 6 >> 6;
    e->pitch += fixMul(dp, t);
    e->bank = fixMul(db, t) + e->bank & 65535;
    e->heading = fixMul(dh, t) + e->heading & 65535;
}

/* A corner of the model */
VEC modelCorner(ENEMY *e, ENEMYTYPE *t, int corner)
{
    int *model = t->complexModel;
    VEC v, *point;
    int x, y, z;

    if (*model == 38)
        return partCorner(model, corner);
    if (*model != 20) {
        if (*model == 32)
            model = (int *)model[5];
        else
            error("Cannot find vertex!");
    }
    point = (VEC *)(model + 5);
    v = point[corner];
    x = v.x;
    x = mulDiv(x, 65536, model[1]);
    v.x = x;
    y = v.y;
    y = mulDiv(y, 65536, model[1]);
    v.y = y;
    z = v.z;
    z = mulDiv(z, 65536, model[1]);
    v.z = z;
    return v;
}

/* Where a point of an enemy's model is */
VEC enemyCorner(ENEMY *e, ENEMYTYPE *t, int corner)
{
    VEC v, r;

    v = modelCorner(e, t, corner);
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
    BODY shot;
    int up, cosB;
    int dx, dy, dz;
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
        error("Bad spread");
    }
    sinA = sine(e->pitch + up);
    cosA = cosine(e->pitch + up);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading + side);
    cosC = cosine(e->heading + side);
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[5] = -sinA;
    shot.m[8] = fixMul(cosC, cosA);
    dx = DELTA(e->at.x, prey.at.x);
    dy = DELTA(e->at.y, prey.at.y);
    dz = DELTA(e->at.z, prey.at.z);
    if (fixMul(dx, shot.m[2]) + fixMul(dy, shot.m[5]) + fixMul(dz, shot.m[8]) > 0)
        return;
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.at.x = e->at.x;
    shot.at.y = e->at.y;
    shot.at.z = e->at.z;
    shot.pitch = e->pitch;
    shot.bank = e->bank;
    shot.heading = e->heading;
    if (t->gunCount) {
        v = modelCorner(e, t, (&t->gunCorners)[rand() * t->gunCount / (RAND_MAX + 1)]);
        if (!(v.x | v.y | v.z))
            return;
        shot.at.x += fixMul(v.x, e->m[0]) + fixMul(v.y, e->m[1]) + fixMul(v.z, e->m[2]);
        shot.at.y += fixMul(v.x, e->m[3]) + fixMul(v.y, e->m[4]) + fixMul(v.z, e->m[5]);
        shot.at.z += fixMul(v.x, e->m[6]) + fixMul(v.y, e->m[7]) + fixMul(v.z, e->m[8]);
    }
    if (t->fireSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSFXPan(t->fireSound, 4, &at);
    }
    if (t->isBoss)
        newLaser(&shot, t->fireStrength, t->fireVelocity, 2, t->weaponType);
    else
        newLaser(&shot, t->fireStrength, t->fireVelocity, 1, t->weaponType);
}

/* The same with a missile */
void enemyShootsMissile(ENEMY *e, ENEMYTYPE *t)
{
    BODY shot;
    VEC v, at;

    shot.at.x = e->at.x;
    shot.at.y = e->at.y;
    shot.at.z = e->at.z;
    shot.pitch = e->pitch;
    shot.bank = 0;
    shot.heading = e->heading;
    if (t->gunCount) {
        v = modelCorner(e, t, (&t->gunCorners)[rand() * t->gunCount / (RAND_MAX + 1)]);
        if (!(v.x | v.y | v.z))
            return;
        shot.at.x += fixMul(v.x, e->m[0]) + fixMul(v.y, e->m[1]) + fixMul(v.z, e->m[2]);
        shot.at.y += fixMul(v.x, e->m[3]) + fixMul(v.y, e->m[4]) + fixMul(v.z, e->m[5]);
        shot.at.z += fixMul(v.x, e->m[6]) + fixMul(v.y, e->m[7]) + fixMul(v.z, e->m[8]);
    }
    newMissile(&shot, 0, 0x4000, 0x400000, 1, t->thrustSpeed + e->extraSpeed + 1, 19, 0x40000);
    if (t->fireSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSFXPan(t->fireSound, 4, &at);
    }
}

/* Shoots when it is time to, and only from near */
void enemyShootsInTime(ENEMY *e, ENEMYTYPE *t, int distance)
{
    int clock;
    int period = t->fireSpeed;

    e->clock += frameTime;
    clock = e->clock;
    if (clock > period) {
        e->clock -= period;
        if (distance < 0x280000) {
            if (t->weaponType != 19)
                enemyShoots(e, t);
            else
                enemyShootsMissile(e, t);
        }
    }
}

/* Turns to where the player will be, and shoots */
void logicTargeting(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, flat, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    time /= t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    moveEnemyTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
}

/* Flies on, turning a little to where it wants to go; not into the ground */
void flyEnemy(ENEMY *e, ENEMYTYPE *t, int turn, int speed, int side)
{
    int x, dh, sinA, cosC, flat;
    VEC old;
    int sinB, z, dp, dy, ground, cosA, cosB, y, sinC;

    old.x = e->at.x;
    old.y = e->at.y;
    old.z = e->at.z;
    turn = fixMul(turn, frameTime);
    speed = fixMul(speed, frameTime);
    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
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
    ground = heightBelow(e->at.z, e->at.x, e->at.y) + t->modelRadius;
    if (ground > e->at.y)
        e->at.y = ground;
    ground = ceilingHeight(e->at.z, e->at.x, e->at.y) - t->modelRadius;
    if (e->at.y > ground)
        e->at.y = ground;
    dy = DELTA(e->at.y, old.y);
    flat = distance(e->at.x, old.x, 0, 0, e->at.z, old.z);
    e->spin.x = -(int)(atan2(dy, flat) / PI * 32768.0);
}

void enemyExplosion(ENEMY *e, ENEMYTYPE *t)
{
    BODY body;

    body.at.x = e->at.x + t->middle.x;
    body.at.y = e->at.y + t->middle.y;
    body.at.z = e->at.z + t->middle.z;
    if (levelKind == 1) {
        newExplosion(&body, t->hitRadius, 1, 1);
        airKills++;
    } else if (t->logic == 33) {
        newExplosion(&body, t->hitRadius / 2, 3, 0);
        greenKills++;
    } else if (isGroundKill(t->logic)) {
        newExplosion(&body, t->hitRadius, 0, 1);
        groundKills++;
    } else {
        newExplosion(&body, t->hitRadius, 1, 1);
        airKills++;
    }
}

/* It was hit and falls */
void fallEnemy(ENEMY *e, ENEMYTYPE *t)
{
    BODY body;
    int speed, sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, step;

    speed = t->thrustSpeed + e->extraSpeed;
    e->pitch += frameTime / 4;
    if (e->pitch >= 0x1fff)
        e->pitch = 0x1fff;
    e->bank += frameTime / 2;
    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
    x = fixMul(sinC, cosA);
    y = -sinA;
    z = fixMul(cosC, cosA);
    step = fixMul(speed, frameTime);
    e->at.x += fixMul(step, x);
    e->at.y += fixMul(step, y);
    e->at.z += fixMul(step, z);
    y = heightBelow(e->at.z, e->at.x, e->at.y);
    if (y > e->at.y) {
        e->health = 0;
        enemyExplosion(e, t);
    }
    e->clock += frameTime * 2;
    if (e->clock > 65536) {
        e->clock -= 65536;
        body.at.x = e->at.x;
        body.at.y = e->at.y;
        body.at.z = e->at.z;
        newSmoke(&body, t->hitRadius / 2);
    }
}

void logicFlyingDumb(ENEMY *e, ENEMYTYPE *t)
{
    int period, side, speed;
    float flat, y, z;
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
        x = DELTA(prey.at.x, e->at.x);
        y = DELTA(prey.at.y, e->at.y);
        z = DELTA(prey.at.z, e->at.z);
        flat = sqrt(x * x + z * z);
        if (flat < 5242880.0f) {
            e->aim.z = atan2(x, z) / PI * 32768.0;
            e->aim.x = -atan2(y, flat) / PI * 32768.0;
            if (e->aim.x > 0x4000) {
                e->aim.x = 0x8000 - e->aim.x;
                e->aim.z += 0x8000;
            }
            if (e->aim.x < -0x4000) {
                e->aim.x = e->aim.x + 0x8000;
                e->aim.z += 0x8000;
            }
            e->target.x = prey.at.x;
            e->target.y = prey.at.y;
            e->target.z = prey.at.z;
            flyEnemy(e, t, turn, speed, side);
            enemyShootsInTime(e, t, flat);
        }
    }
}

void logicFlying(ENEMY *e, ENEMYTYPE *t)
{

    if (e->state == 600)
        fallEnemy(e, t);
    else {
        float x, z, flat, y;
        int period, speed, side;
        int turn;

        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        period = t->fireSpeed;
        if (e->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(prey.at.x, e->at.x);
        y = DELTA(prey.at.y, e->at.y);
        z = DELTA(prey.at.z, e->at.z);
        flat = sqrt(x * x + z * z);
        if (flat < 5242880.0f) {
            e->aim.z = atan2(x, z) / PI * 32768.0;
            e->aim.x = -atan2(y, flat) / PI * 32768.0;
            if (e->aim.x > 0x4000) {
                e->aim.x = 0x8000 - e->aim.x;
                e->aim.z += 0x8000;
            }
            if (e->aim.x < -0x4000) {
                e->aim.x += 0x8000;
                e->aim.z += 0x8000;
            }
            flyEnemy(e, t, turn, speed, side);
            enemyShootsInTime(e, t, flat);
        }
    }
}

/* Turns its gun to where the player will be */
void aimSecondGun(ENEMY *e, ENEMYTYPE *t)
{
    float x, y, z, flat, time;
    int heading, pitch, turn, dh, dp;

    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    heading = atan2(x, z) / PI * 32768.0;
    pitch = -atan2(y, flat) / PI * 32768.0;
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
void fireSecondaryWeapon(ENEMY *e, ENEMYTYPE *t)
{
    struct { VEC at, turn; int model, m[9]; } p;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    e->shotClock += frameTime;
    if (e->shotClock >= t->fireSpeed) {
        e->shotClock = e->shotClock - t->fireSpeed;
        sinA = sine(e->gunTurn.x);
        cosA = cosine(e->gunTurn.x);
        sinB = sine(0);
        cosB = cosine(0);
        sinC = sine(e->gunTurn.z);
        cosC = cosine(e->gunTurn.z);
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
        newLaser(&p, t->fireStrength, t->fireVelocity, 1, t->secondWeapon);
    }
}

void logicAttackRetreat(ENEMY *e, ENEMYTYPE *t)
{
    attackRetreat(e, t);
}

void logicGroundDumb(ENEMY *e, ENEMYTYPE *t)
{
    float flat, dx, dy, dz, square;
    int speed, turn, period;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    e->aim.y = 0;
    dx = DELTA(prey.at.x, e->at.x);
    dy = DELTA(prey.at.y, e->at.y);
    dz = DELTA(prey.at.z, e->at.z);
    square = dx * dx + dz * dz;
    flat = sqrt(square);
    e->aim.z = atan2(dx, dz) / PI * 32768.0;
    e->aim.x = -atan2(dy, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    moveEnemyTo(e, speed, turn);
    enemyShootsInTime(e, t, flat);
}

void logicSpinForDrill(ENEMY *e, ENEMYTYPE *t)
{
    e->bank = fixMul(frameTime, e->turn) + e->bank & 65535;
}

void checkEnemyNear(ENEMY *e, ENEMYTYPE *t)
{
    int n, away;

    e->distance = distance(eyeX, eyeY, eyeZ, e->at.x, e->at.y, e->at.z);
    away = e->distance;
    if (away) {
        n = t->hitRadius << 8;
        n /= away;
    } else
        n = 0;
    if (n < 16)
        e->showComplex = 0;
    else
        e->showComplex = 1;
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

void sphereBoss(ENEMY *e, ENEMYTYPE *t)
{
    VEC *point = (VEC *)t->complexModel;
    int s, r;

    if (e->state == 0) {
        e->state = 100;
        e->time = point->y;
    }
    if (e->state == 100) {
        e->showComplex = 1;
        s = abs(sine(e->turn));
        e->turn += frameTime / 4;
        r = fixMul(s / 4, e->time);
        point->y = e->time + r;
    } else {
        e->showComplex = 0;
        e->spin.x += frameTime / 2;
        e->spin.y += frameTime / 4;
        e->spin.z += frameTime / 8;
    }
}

void logicRuin(ENEMY *e, ENEMYTYPE *t)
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
    float away, time, x, y, z, square;
    int period, speed, turn;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    square = x * x + y * y + z * z;
    away = sqrt(square);
    time = away / t->fireVelocity;
    x += velocity.x * time;
    z += velocity.z * time;
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = 0;
    moveEnemyTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
}

/* Only turns up and down */
void logicTargetPitch(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, flat, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->target.x = e->at.x;
    e->target.y = e->at.y;
    e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    time = sqrt(x * x + y * y + z * z);
    time /= t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    e->aim.z = 0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    moveEnemyTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
}

/* Goes from home to the target, and turns to where it aims */
void turnGunTo(ENEMY *e, int speed, int turn)
{
    int move, spin, dh, dz, db, dx, dy, dp;

    move = fixMul(frameTime, speed);
    spin = fixMul(frameTime, turn);
    e->target.x = e->target.x << 6 >> 6;
    e->target.z = e->target.z << 6 >> 6;
    e->aim.y &= 65535;
    e->aim.z &= 65535;
    dx = DELTA(e->target.x, e->gunAt.x);
    dy = DELTA(e->target.y, e->gunAt.y);
    dz = DELTA(e->target.z, e->gunAt.z);
    dp = e->aim.x - e->gunTurn.x;
    db = e->aim.y - e->gunTurn.y;
    dh = e->aim.z - e->gunTurn.z;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->gunAt.x = fixMul(dx, move) + e->gunAt.x << 6 >> 6;
    e->gunAt.y = fixMul(dy, move) + e->gunAt.y << 6 >> 6;
    e->gunAt.z = fixMul(dz, move) + e->gunAt.z << 6 >> 6;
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
    BODY shot, body;
    int cosC;
    VEC v;

    if (invisibleTime)
        return;
    t = &enemyTypes[e->type];
    sinA = sine(e->gunTurn.x);
    cosA = cosine(e->gunTurn.x);
    sinB = sine(e->gunTurn.y);
    cosB = cosine(e->gunTurn.y);
    sinC = sine(e->gunTurn.z);
    cosC = cosine(e->gunTurn.z);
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
        sinA = sine(e->pitch);
        cosA = cosine(e->pitch);
        sinB = sine(e->bank);
        cosB = cosine(e->bank);
        sinC = sine(e->heading);
        cosC = cosine(e->heading);
        body.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        body.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        body.m[2] = fixMul(sinC, cosA);
        body.m[3] = fixMul(sinB, cosA);
        body.m[4] = fixMul(cosB, cosA);
        body.m[5] = -sinA;
        body.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        body.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        body.m[8] = fixMul(cosC, cosA);
        v = modelCorner(e, t, (&t->gunCorners)[rand() * t->gunCount / (RAND_MAX + 1)]);
        if (!(v.x | v.y | v.z))
            return;
        shot.at.x += fixMul(v.x, body.m[0]) + fixMul(v.y, body.m[1]) + fixMul(v.z, body.m[2]);
        shot.at.y += fixMul(v.x, body.m[3]) + fixMul(v.y, body.m[4]) + fixMul(v.z, body.m[5]);
        shot.at.z += fixMul(v.x, body.m[6]) + fixMul(v.y, body.m[7]) + fixMul(v.z, body.m[8]);
    }
    if (t->fireSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSFXPan(t->fireSound, 4, &at);
    }
    if (t->isBoss)
        newLaser(&shot, t->fireStrength, t->fireVelocity, 2, t->weaponType);
    else
        newLaser(&shot, t->fireStrength, t->fireVelocity, 1, t->weaponType);
}

void coreBoss(ENEMY *e, ENEMYTYPE *t)
{
    float z;
    int turn;
    float x, y;
    int period;
    float flat;
    int speed;
    float time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += time * velocity.z;
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    turnGunTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
    e->time = e->time + frameTime & 0x7ffff;
    if (e->time / 0x40000)
        e->showComplex = 1;
    else
        e->showComplex = 0;
}

void cityBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float x, y, z, flat, time;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    turnGunTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
}

/* Stays where it is; only the gun turns */
void logicStaticFiring(ENEMY *e, ENEMYTYPE *t)
{
    VEC from;
    float x, y, flat, z, time;
    int speed, turn, period;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    e->aim.y = 0;
    if (t->gunCount)
        from = enemyCorner(e, t, t->gunCorners);
    else {
        from.x = e->at.x;
        from.y = e->at.y;
        from.z = e->at.z;
    }
    x = DELTA(prey.at.x, from.x);
    y = DELTA(prey.at.y, from.y);
    z = DELTA(prey.at.z, from.z);
    time = sqrt(x * x + y * y + z * z) / t->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    turnGunTo(e, speed, turn);
    enemyShootsInTime(e, t, 0);
}

/* Comes along the middle of a tunnel */
void tunnelAttack(ENEMY *e, ENEMYTYPE *t)
{
    float dx, dz, x, y, flat;
    int speed, turn, period, z;
    VEC middle, nextMiddle;
    SECTION *section;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    period = t->fireSpeed;
    dx = DELTA(prey.at.x, e->at.x);
    dz = DELTA(prey.at.z, e->at.z);
    flat = sqrt(dx * dx + dz * dz);
    if (flat < 5242880.0f) {
        int n;

        n = e->at.z / 0x100000;
        section = &tunnelSections[n];
        x = section->x - section->x2;
        y = section->y - section->y2;
        e->heading = atan2(x, -4096.0) / PI * 32768.0;
        e->pitch = -atan2(y, flat) / PI * 32768.0;
        e->bank = 0;
        middle = sectionMiddle(section);
        if (n >= tunnelLength - 1)
            nextMiddle = middle;
        else
            nextMiddle = sectionMiddle(section + 1);
        z = e->at.z - (n << 20);
        e->at.x = middle.x + mulDiv(nextMiddle.x - middle.x, z, 0x100000);
        e->at.y = middle.y + mulDiv(nextMiddle.y - middle.y, z, 0x100000);
        e->at.z -= fixMul(speed, frameTime);
        if (e->at.z <= 0)
            e->health = 0;
        enemyShootsInTime(e, t, flat);
    }
}

void logicTakeoff(e, t)
ENEMY *e;
ENEMYTYPE *t;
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
    BODY body;
    VEC at;

    y = groundHeight(e->at.z, e->at.x) + t->modelRadius;
    if (e->state == 0) {
        e->state = 500;
        e->at.y = skyHeight / 2 + y;
        e->at.x += fixMul(rand() - 0x4000, 0x400000);
        e->at.z += fixMul(rand() - 0x4000, 0x400000);
    }
    e->at.y -= fixMul(64 << 16, frameTime);
    e->pitch += fixMul(65536, frameTime);
    e->heading += fixMul(0x4000, frameTime);
    e->bank += fixMul(0x4000, frameTime);
    if (y >= e->at.y) {
        e->state = 0;
        body.at.x = e->at.x + t->middle.x;
        body.at.y = t->middle.y + y;
        body.at.z = e->at.z + t->middle.z;
        newExplosion(&body, t->hitRadius, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    health = e->health;
    e->health = 0;
    hitEnemies(&at, 0x7ffff, 1000);
    e->health = health;
}

void logicCNome(ENEMY *e, ENEMYTYPE *t)
{
    float flat;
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
    x = prey.at.x + prey.m[2] * 8;
    z = prey.at.z + prey.m[8] * 8;
    dx = DELTA(x, e->at.x);
    dz = DELTA(z, e->at.z);
    flat = sqrt(dx * dx + dz * dz);
    if (flat < 5242880.0f) {
        away = distance(e->at.x, e->at.y, e->at.z, prey.at.x, prey.at.y, prey.at.z);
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
                error("Bad hash");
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
void logicFactoryNome(ENEMY *e, ENEMYTYPE *t)
{
    BODY body;
    int j, n;

    e->time += frameTime / 4;
    if (e->time > 65536) {
        e->time &= 65535;
        if (enemies[e->gunTurn.x].at.x != e->gunAt.x || enemies[e->gunTurn.x].at.z != e->gunAt.z) {
            int i;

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
                error("Factory with no C-Nomes!");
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
                error("No C-Nomes placed in DB!");
            enemies[n].type = i;
            enemies[n].health = enemies[j].health;
            resetEnemy(&enemies[n], n);
            body.at.x = e->at.x;
            body.at.y = e->at.y;
            body.at.z = e->at.z;
            newSmoke(&body, enemyTypes[i].hitRadius);
        }
    }
}

void volcanoBossLogic(ENEMY *e, ENEMYTYPE *t)
{
    int speed = t->thrustSpeed + e->extraSpeed;
    int period = t->fireSpeed;
    int shot = t->fireStrength;
    VEC from;
    VEC to;

    from.x = e->at.x;
    from.y = e->at.y;
    from.z = e->at.z;
    from.y += t->high.y;
    to.x = prey.at.x;
    to.y = prey.at.y;
    to.z = prey.at.z;
    e->clock += frameTime;
    if (e->clock > period) {
        e->clock -= period;
        newFireBall(&from, &to, shot, 1, speed * 2);
    }
}

void volcanoLogic(ENEMY *e, ENEMYTYPE *t)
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
        s = sine(r);
        c = cosine(r);
        away = fixMul(rand() * 2, 24 << 16);            /* the game never uses it: r is still the angle */
        to.x = fixMul(r, c);
        to.z = fixMul(r, s);
        to.y = groundHeight(to.z, to.x);
        e->clock -= period;
        newFireBall(&at, &to, item, 1, size * 2);
    }
}

void logicMissile(ENEMY *e, ENEMYTYPE *t)
{
    VEC at;
    BODY body;

    if (!e->state && rand() < RAND_MAX / 64) {
        e->state = 700;
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSFXPan("missile.wav", 2, &at);
    }
    if (e->state == 700) {
        e->at.y += fixMul(0x400000, frameTime);
        if (e->at.y > skyHeight * 2) {
            e->state = 0;
            e->at.y = groundHeight(e->at.z, e->at.x);
            body.at.x = e->at.x + t->middle.x;
            body.at.y = e->at.y + t->middle.y;
            body.at.z = e->at.z + t->middle.z;
            newSmoke(&body, t->hitRadius);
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
    n = sine(e->clock);
    e->at.y = fixMul(n, t->hitRadius / 4) + e->gunAt.y;
    e->heading += frameTime / 8;
    if (t->secondWeapon) {
        aimAhead(e, t);
        fireSecondaryWeapon(e, t);
    }
}

void logicAlienBoss(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn, period;
    float dx, dy, dz, flat;

    if (!e->state)
        e->state = 100;
    if (e->state == 100) {
        e->showComplex = 0;
        return;
    }
    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    e->showComplex = 1;
    period = t->fireSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    e->aim.y = 0;
    dx = DELTA(prey.at.x, e->at.x);
    dy = DELTA(prey.at.y, e->at.y);
    dz = DELTA(prey.at.z, e->at.z);
    flat = sqrt(dx * dx + dz * dz);
    e->aim.z = atan2(dx, dz) / PI * 32768.0;
    e->aim.x = -atan2(dy, flat) / PI * 32768.0;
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
    enemyShootsInTime(e, t, 0);
}

void logicLavaMan(ENEMY *e, ENEMYTYPE *t)
{
    int speed, turn;
    float x, y, z, flat;

    e->showComplex = 1;
    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed;
    e->gunAt.x = e->target.x = e->at.x;
    e->gunAt.y = e->target.y = e->at.y;
    e->gunAt.z = e->target.z = e->at.z;
    e->aim.y = 0;
    x = DELTA(prey.at.x, e->at.x);
    y = DELTA(prey.at.y, e->at.y);
    z = DELTA(prey.at.z, e->at.z);
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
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

void canyonBoss(ENEMY *e, ENEMYTYPE *t)
{
    int y, climb, turn;

    if (!e->state)
        e->state = 400;
    if (e->state == 400) {
        climb = fixMul(0x40000, frameTime);
        e->at.y += climb;
        turn = fixMul(0x1000, frameTime);
        e->heading += turn;
        y = groundHeight(e->at.z, e->at.x);
        if (skyHeight / 2 + y < e->at.y) {
            t->logic = 29;
            e->state = 0;
        }
    }
}

void logicArcticBoss(ENEMY *e, ENEMYTYPE *t)
{
    logicStaticFiring(e, t);
    e->heading += frameTime / 8;
    e->at.y = ceilingHeight(e->at.z, e->at.x, e->at.y);
}

/* Goes up, attacks, and stands still in the air to shoot */
void logicHelicopter(ENEMY *e, ENEMYTYPE *t)
{
    int y;
    VEC at;

    if (e->state == 0) {
        attackRetreat(e, t);
        if (rand() <= 0x77ff)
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
        at.x = prey.at.x;
        at.y = prey.at.y;
        at.z = prey.at.z;
        steerEnemy(e, t, 0, 32768.0f, 1.0f, &at, 0);
        enemyShootsInTime(e, t, 0);
        if (e->time > 0x100000) {
            e->state = 200;
            e->time = 0;
        }
    } else {
        attackRetreat(e, t);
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

    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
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

void logicTree(ENEMY *e, ENEMYTYPE *t)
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

void logicCeilingStatic(ENEMY *e, ENEMYTYPE *t)
{
    e->at.y = ceilingHeight(e->at.z, e->at.x, e->at.y);
    e->pitch = -32768;
}

void logicBobAttack(ENEMY *e, ENEMYTYPE *t)
{
    e->heading += frameTime / 8;
    logicStaticFiring(e, t);
}

void logicForwardDrive(ENEMY *e, ENEMYTYPE *t)
{
    int step;

    e->pitch = 0;
    e->bank = 0;
    setEnemyMatrix(e);
    step = fixMul(frameTime, t->thrustSpeed);
    e->at.x += fixMul(step, e->m[2]);
    e->at.z += fixMul(step, e->m[8]);
    e->at.y = t->groundY + groundHeight(e->at.z, e->at.x);
}

void logicStalagmite(ENEMY *e, ENEMYTYPE *t)
{
    int y, isNear;
    BODY body;
    VEC at;

    y = groundHeight(e->at.z, e->at.x) + t->modelRadius;
    if (e->state == 0) {
        e->at.y = ceilingHeight(e->at.z, e->at.x, e->at.y);
        if (rand() <= 30000)
            return;
        e->state = 500;
    }
    e->at.y -= fixMul(32 << 16, frameTime);
    if (y >= e->at.y) {
        e->state = 0;
        body.at.x = e->at.x + t->middle.x;
        body.at.y = t->middle.y + y;
        body.at.z = e->at.z + t->middle.z;
        newExplosion(&body, t->hitRadius, 0, 0);
    }
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
    isNear = e->health;
    e->health = 0;
    hitEnemies(&at, 0x7ffff, 1000);
    e->health = isNear;
}

void stayBelowSky(ENEMY *e, ENEMYTYPE *t)
{
    int y = skyHeight - t->hitRadius;

    if (y < e->at.y)
        e->at.y = y;
}

void stayAboveSky(ENEMY *e, ENEMYTYPE *t)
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
    e->clock += frameTime;
    if (e->clock >= t->fireSpeed) {
        BODY body;
        ENEMY *from;
        int i, n;

        e->clock -= t->fireSpeed;
        n = t->thrustSpeed;
        from = 0;
        for (i = 0; i < enemyCount; i++)
            if (enemies[i].type == n) {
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
        enemies[n].at.y = e->at.y + t->hitRadius;
        enemies[n].at.x = e->at.x;
        enemies[n].at.z = e->at.z;
        enemies[n].health = enemies[n].startHealth;
        body.at.x = enemies[n].at.x;
        body.at.y = enemies[n].at.y;
        body.at.z = enemies[n].at.z;
        newSmoke(&body, enemyTypes[t->thrustSpeed].hitRadius);
    }
}

void logicAnubis(ENEMY *e, ENEMYTYPE *t)
{
    if (t->complexModel[4] / t->complexModel[3] != t->thrustSpeed)
        e->clock = 0;
    logicStaticFiring(e, t);
    e->heading = e->gunTurn.z;
}

/* Flies to a place */
void flyEnemyTo(ENEMY *e, ENEMYTYPE *t, VEC *to)
{
    int side, speed, turn;
    float x, y, z, flat;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    if (e->turn & 1)
        side = 1;
    else
        side = -1;
    x = DELTA(to->x, e->at.x);
    y = DELTA(to->y, e->at.y);
    z = DELTA(to->z, e->at.z);
    flat = sqrt(x * x + z * z);
    e->aim.z = atan2(x, z) / PI * 32768.0;
    e->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    e->target.x = to->x;
    e->target.y = to->y;
    e->target.z = to->z;
    flyEnemy(e, t, turn, speed, side);
}

void logicTunnelGuard(ENEMY *e, ENEMYTYPE *t)
{
    seekAndDestroy(e, t);
}

void logicChamberGuard(ENEMY *e, ENEMYTYPE *t)
{
    logicChamberGuard2(e, t);
}

/* What an enemy does in a frame */
void updateEnemy(ENEMY *e)
{
    ENEMYTYPE *t = &enemyTypes[e->type];
    VEC at;

    if (t->isBoss && rand() > 30000 && t->yellSound[0]) {
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        playSFXPan(t->yellSound, 4, &at);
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
        logicSpinForDrill(e, t);
        checkEnemyNear(e, t);
        break;
    case 6:
        logicTargeting(e, t);
        sphereBoss(e, t);
        break;
    case 7:
        logicAttackRetreat(e, t);
        checkEnemyFlyBy(e, t);
        break;
    case 8:
        logicAttackRetreat(e, t);
        checkEnemyFlyBy(e, t);
        break;
    case 9:
        logicRuin(e, t);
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
        coreBoss(e, t);
        break;
    case 13:
        cityBoss(e, t);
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
        tunnelAttack(e, t);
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
        logicFactoryNome(e, t);
        checkEnemyNear(e, t);
        break;
    case 22:
        logicTargeting(e, t);
        checkEnemyNear(e, t);
        break;
    case 23:
        volcanoBossLogic(e, t);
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
        canyonBoss(e, t);
        break;
    case 29:
        logicAttackRetreat(e, t);
        break;
    case 30:
        logicLavaMan(e, t);
        break;
    case 31:
        logicArcticBoss(e, t);
        break;
    case 32:
        logicHelicopter(e, t);
        checkEnemyNear(e, t);
        break;
    case 33:
        logicTree(e, t);
        break;
    case 34:
        logicCeilingStatic(e, t);
        checkEnemyNear(e, t);
        break;
    case 35:
        logicBobAttack(e, t);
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
        stayBelowSky(e, t);
        break;
    case 39:
        logicAttackRetreat(e, t);
        checkEnemyFlyBy(e, t);
        stayAboveSky(e, t);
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
    case 43:
    case 44:
        logicTunnelGuard(e, t);
        break;
    case 45:
        logicChamberGuard(e, t);
        break;
    case 46:
        logicFollowPath(e, t);
        break;
    case 47:
        logicFollowGroundPath(e, t);
        break;
    case 48:
        logicPathDogfight(e, t);
        break;
    case 49:
        logicPathFollow(e, t);
        break;
    case 50:
        logicTransportDisappear(e, t);
        break;
    case 51:
        logicTransportTakeoffLand(e, t);
        break;
    case 52:
        logicTransportTakeoffLandLeave(e, t);
        break;
    case 53:
        logicAttackRetreat(e, t);
        break;
    case 54:
        logicBackAndRam(e, t);
        break;
    case 55:
        logicMiner(e, t);
        break;
    case 56:
        logicBoomAndZoom(e, t);
        break;
    case 57:
        logicKamikaze(e, t);
        break;
    case 58:
        logicSurfaceGuard(e, t);
        break;
    case 59:
        logicChamberGuard2(e, t);
        break;
    case 60:
        logicSeekAndDestroy(e, t);
        break;
    case 61:
        logicSurfaceSeekAndDestroy(e, t);
        break;
    case 62:
        logicFollowPathAttitude(e, t);
        break;
    case 63:
        logicAttackAndEscape(e, t);
        break;
    case 64:
        cloakEnemy(e, t);
        break;
    }
    setEnemyMatrix(e);
}/* An enemy that breaks into two halves */
void splitEnemy(ENEMY *e)
{
    int i, half;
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
    enemies[enemyCount] = *e;
    enemies[enemyCount + 1] = *e;
    enemies[enemyCount].health = e->startHealth;
    enemies[enemyCount + 1].health = e->startHealth;
    enemies[enemyCount].type = half;
    enemies[enemyCount + 1].type = half;
    enemies[enemyCount].state = 201;
    enemies[enemyCount + 1].state = 200;
    enemies[enemyCount].heading += 0x4000;
    enemies[enemyCount + 1].heading -= 0x4000;
    enemyCount += 2;
    i = rand() / 8192;
    at.x = e->at.x;
    at.y = e->at.y;
    at.z = e->at.z;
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
        n = rand() * 100 / RAND_MAX;
        if (n <= t->powerUpChance) {
            if (t->powerUpType == -1)
                n = rand() * 31 / RAND_MAX;
            else
                n = t->powerUpType;
            item = n;
            at.x = e->at.x;
            at.y = e->at.y;
            at.z = e->at.z;
            createPowerUp(&at, item);
        }
    }
}

/* An enemy's end */
void blowUpEnemy(ENEMY *e, ENEMYTYPE *t)
{
    VEC at;
    int kind, state;

    enemyExplosion(e, t);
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
        playSFXPan("scream1.wav", 4, &at);
    }
    if (kind == 19)
        dropToLegs(e);
    switch (kind) {
    case 2:
    case 4:
    case 7:
    case 43:
    case 44:
    case 45:
        if (state == 201) {
            if (rand() < RAND_MAX / 2) {
                e->state = 600;
                e->health = e->startHealth * 2;
            }
        } else if (rand() < RAND_MAX / 4) {
            e->state = 600;
            e->health = e->startHealth * 2;
        }
        break;
    }
    leavePowerUp(e);
}

void throwEnemyPart(VEC *at, ENEMY *e, ENEMYTYPE *t)
{
    BODY body;

    if (t->logic != 33 && (partsFlag == 2 || rand() <= 8192)) {
        body.at.x = at->x;
        body.at.y = at->y;
        body.at.z = at->z;
        switch (t->logic) {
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

VEC enemyPlayer(ENEMY *e)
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

/* A model with parts loses them one by one */
int touchesParts(ENEMY *e, ENEMYTYPE *t, VEC *at, int power)
{
    int *model = t->complexModel, hit;

    if (*model != 38)
        return 1;
    setPartHealth(e->partHealth, model);
    hit = hitParts(at, e, e->m, model, power);
    if (hit)
        e->health = fillPartHealth(e->partHealth, model);
    return hit;
}

int touchesEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at, int power)
{
    int i, reach, y, z, n, *model = t->complexModel, x;
    VEC low, high, v;

    if (t->hitCount && e->state != 100 && *model != 38) {
        for (i = 0; i < t->hitCount; i++) {
            v = enemyCorner(e, t, t->hitCorners[i]);
            reach = t->hitRadii[i];
            if (abs(DELTA(v.x, at->x)) < reach && abs(DELTA(v.y, at->y)) < reach && abs(DELTA(v.z, at->z)) < reach)
                return touchesParts(e, t, at, power);
        }
        return 0;
    }
    if (e->state == 301) {
        low.x = t->simpleBox[0];
        low.y = t->simpleBox[1];
        low.z = t->simpleBox[2];
        high.x = t->simpleBox[3];
        high.y = t->simpleBox[4];
        high.z = t->simpleBox[5];
    } else {
        low.x = t->low.x;
        low.y = t->low.y;
        low.z = t->low.z;
        high.x = t->high.x;
        high.y = t->high.y;
        high.z = t->high.z;
    }
    x = DELTA(at->x, e->at.x);
    y = DELTA(at->y, e->at.y);
    z = DELTA(at->z, e->at.z);
    n = fixMul(x, e->m[0]) + fixMul(y, e->m[3]) + fixMul(z, e->m[6]);
    if (low.x > n)
        return 0;
    if (high.x < n)
        return 0;
    n = fixMul(x, e->m[1]) + fixMul(y, e->m[4]) + fixMul(z, e->m[7]);
    if (low.y > n)
        return 0;
    if (high.y < n)
        return 0;
    n = fixMul(x, e->m[2]) + fixMul(y, e->m[5]) + fixMul(z, e->m[8]);
    if (low.z > n)
        return 0;
    if (high.z < n)
        return 0;
    return touchesParts(e, t, at, power);
}

/* What a shot does to an enemy: some are safe from some weapons */
void damageEnemy(ENEMY *e, ENEMYTYPE *t, int power, int weapon, VEC at)
{
    BODY body;
    int i, missile;

    missile = 0;

    switch (weapon) {
    case 1:
    case 2:
    case 3:
        power = fixMul(power, t->laserDamage);
        break;
    case 18:
    case 19:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
        missile = 1;
        power = fixMul(power, t->missileDamage);
        break;
    case 23:
        power = fixMul(power, t->cannonDamage);
        break;
    }
    if (netGame) {
        for (i = 0; i < enemyCount; i++)
            if (&enemies[i] == e)
                break;
        if (&enemies[i] != e)
            error("Enemy not found in enemy list");
        sendEnemyHealth(i, e->health, power);
    }
    e->health -= power;
    if (e->health <= 0) {
        blowUpEnemy(e, t);
        if (t->friendly)
            friendlyKills++;
        if (friendlyKills >= 3)
            missionLost = 1;
        if (isGoalEnemy(e, t))
            sayFile(t->destroySound);
    } else {
        explodeSmall(&at, 65536);
        if (missile) {
            body.at.x = at.x;
            body.at.y = at.y;
            body.at.z = at.z;
            explodeMissile(&body, 65536, 3);
        }
        at.x = e->at.x;
        at.y = e->at.y;
        at.z = e->at.z;
        throwEnemyPart(&at, e, t);
        if (t->logic >= 43 && t->logic <= 44)
            killTunnelGuard(e, t);
    }
}

int hitEnemies(VEC *at, int power, int weapon)
{
    ENEMY *e;
    ENEMYTYPE *t;
    int i, hits = 0;

    for (i = 0; i < activeEnemyCount; i++) {
        e = activeEnemies[i];
        if (e->health > 0 && e->active) {
            t = &enemyTypes[e->type];
            if (touchesEnemy(e, t, at, power)) {
                hits = 1;
                damageEnemy(e, t, power, weapon, *at);
                lastHitEnemy = e;
                lastHitType = t;
                break;
            }
        }
    }
    return hits;
}

/* The ship flies into them */
int hitEnemiesWithShip(VEC *at, int power, int damage)
{
    ENEMY *e;
    ENEMYTYPE *t;
    VEC p;
    int i, hits = 0;

    for (i = 0; i < activeEnemyCount; i++) {
        e = activeEnemies[i];
        if (e->health > 0 && e->active) {
            t = &enemyTypes[e->type];
            if (t->logic != 0 && t->logic != 9) {
                p.x = at->x;
                p.y = at->y;
                p.z = at->z;
                if (touchesEnemy(e, t, &p, 0)) {
                    hits = 1;
                    damageEnemy(e, t, power, 1000, p);
                    if (!shieldTime)
                        hitShip(damage);
                    break;
                }
            }
        }
    }
    return hits;
}

/* The mission is lost when this one dies */
int hitEscortedShip(VEC *at, int power, int weapon)
{
    ENEMY *e;
    ENEMYTYPE *t;
    int hits = 0;

    if (findEscortedShip(&e, &t) && e->health > 0 && touchesEnemy(e, t, at, power)) {
        hits = 1;
        damageEnemy(e, t, power, weapon, *at);
        if (e->health <= 0)
            missionLost = 1;
        lastHitEnemy = e;
        lastHitType = t;
    }
    return hits;
}

extern int debugTextY;

void clearHit(HIT *hit), pushEnemy(ENEMY *e, ENEMYTYPE *t, VEC *arm, VEC *way, int power);
void pushHitEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at, VEC *last, int speed);

/* A shot pushes the enemy away */
void shotPushesEnemy(SHOT *shot, ENEMY *e, ENEMYTYPE *t)
{
    VEC at, last;

    at.x = shot->at.x;
    at.y = shot->at.y;
    at.z = shot->at.z;
    last.x = shot->last.x;
    last.y = shot->last.y;
    last.z = shot->last.z;
    pushHitEnemy(e, t, &at, &last, shot->speed);
}

/* Only those that fly freely */
void pushHitEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at, VEC *last, int speed)
{
    HIT hit;
    VEC way;

    switch (t->logic) {
    case 7:
    case 38:
    case 39:
    case 43:
    case 44:
    case 45:
    case 49:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 64:
        clearHit(&hit);
        lineHitsEnemy(last, at, e, t, &hit);
        if (hit.hit) {
            way.x = DELTA(at->x, last->x);
            way.y = DELTA(at->y, last->y);
            way.z = DELTA(at->z, last->z);
            pushEnemy(e, t, &hit.at, &way, 0x10000);
        }
    }
}

/* A model whose parts can be shot off */
void drawEnemyParts(ENEMY *e)
{
    CAMERA at;
    int *model = enemyTypes[e->type].complexModel;

    setPartHealth(e->partHealth, model);
    at.at.x = e->at.x;
    at.at.y = e->at.y;
    at.at.z = e->at.z;
    setPlace(&at);
    pushTurnedMatrix(e->pitch + e->spin.x, e->bank + e->spin.y, e->heading + e->spin.z, 0, 0, 0);
    drawModel(model);
    popMatrix();
}

/* Adds an enemy to what is drawn. True if it is too away away */
int addEnemy(ENEMY *e)
{
    OBJECT *object;
    int seen;

    seen = isObjectVisible(e->at.x, e->at.y, e->at.z, enemyTypes[e->type].hitRadius);
    if (seen) {
        if (seen == 2)
            return 1;
        if (e->cloaked)
            return 0;
        object = &objects[objectCount];
        object->at.x = e->at.x;
        object->at.y = e->at.y;
        object->at.z = e->at.z;
        object->turn.x = e->pitch + e->spin.x;
        object->turn.y = e->bank + e->spin.y;
        object->turn.z = e->heading + e->spin.z;
        object->size = enemyTypes[e->type].hitRadius;
        object->low = enemyTypes[e->type].low;
        object->high = enemyTypes[e->type].high;
        object->kind = 0;
        if (e->showComplex)
            object->model = enemyTypes[e->type].complexModel;
        else
            object->model = enemyTypes[e->type].simpleModel;
        if (*(int *)object->model == 38) {
            object->kind = 1;
            object->draw = drawEnemyParts;
            object->argument = e;
        }
        objectCount++;
        if (objectCount > 256)
            error("FATAL! Too many objects!");
    }
    return 0;
}

/* Which kinds count as killed on the ground */
int isGroundKill(int logic)
{
    switch (logic) {
    case 0:
    case 3:
    case 5:
    case 6:
    case 9:
    case 12:
    case 13:
    case 14:
    case 15:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 27:
    case 30:
    case 31:
    case 33:
    case 34:
    case 36:
    case 37:
    case 41:
    case 42:
    case 45:
    case 47:
    case 61:
    case 62:
        return 1;
    default:
        return 0;
    }
}

/* Which stand or drive on the ground, for the radar's colors */
int isGroundLogic(int logic)
{
    switch (logic) {
    case 0:
    case 1:
    case 3:
    case 5:
    case 6:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 27:
    case 30:
    case 31:
    case 33:
    case 34:
    case 36:
    case 37:
    case 41:
    case 42:
    case 45:
    case 47:
    case 61:
    case 62:
        return 1;
    default:
        return 0;
    }
}

/* Which a missile can follow */
int isFlyingLogic(int logic)
{
    switch (logic) {
    case 2:
    case 4:
    case 7:
    case 8:
    case 16:
    case 17:
    case 18:
    case 25:
    case 26:
    case 28:
    case 29:
    case 32:
    case 35:
    case 38:
    case 39:
    case 40:
    case 43:
    case 44:
    case 46:
    case 48:
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 59:
    case 60:
    case 63:
    case 64:
        return 1;
    default:
        return 0;
    }
}

/* For the makers: a line for each enemy that is near */
void describeEnemyLogic(void)
{
    int i;
    char s[80];
    ENEMY *e;

    for (i = 0; i < activeEnemyCount; i++) {
        ENEMYTYPE *t;

        e = activeEnemies[i];
        t = &enemyTypes[e->type];
        sprintf(s, "Logic : %d,  X: %x,  Y: %x,  Z: %x", t->logic, e->at.x, e->at.y, e->at.z);
        drawText(s, 0, debugTextY);
        debugTextY += 7;
    }
}

int enemyPtrToIndex(ENEMY *e)
{
    int i;

    for (i = 0; i < enemyCount; i++)
        if (e == enemies + i)
            break;
    if (i == enemyCount)
        error("enemyPtrToIndex: Bad dynamic enemy pointer used");
    return i;
}

void loadEnemyTextures(void)
{
    int i;

    for (i = 0; i < enemyModelCount; i++)
        loadModelTextures(enemyModels[i].model);
}
