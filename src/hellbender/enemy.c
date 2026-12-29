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
void resetEnemy(ENEMY *enemy, int number)
{
    enemy->state = 0;
    enemy->clock = rand() & 65535;
    enemy->turn = rand() & 65535;
    enemy->time = rand() & 65535;
    enemy->showComplex = 1;
    enemy->at.x += enemyTypes[enemy->type].groundX;
    enemy->at.z += enemyTypes[enemy->type].groundZ;
    enemy->startHealth = enemy->health;
    enemy->spin.x = 0;
    enemy->spin.y = 0;
    enemy->spin.z = 0;
    enemy->gunAt.x = 0;
    enemy->gunAt.y = 0;
    enemy->gunAt.z = 0;
    enemy->gunTurn.x = 0;
    enemy->gunTurn.y = 0;
    enemy->gunTurn.z = 0;
    enemy->extraTurn = enemy->extraSpeed = number << 30 >> 16;
    enemy->hash = number & 3;
    enemy->spread = 0;
    enemy->shotClock = 0;
    if (enemyTypes[enemy->type].rotationSpeed + enemy->extraTurn <= 0)
        enemy->extraTurn /= 2;
    switch (enemyTypes[enemy->type].logic) {   /* Fury3 puts these flyers half a model higher here; nothing is left of it, but the compiler saw a switch */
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
    int ignored;
    char s[160];
    int i, slot, k;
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
            fscanf(f, "%d,%d,%d,%d\n", &enemyTypes[type].attackDistance, &enemyTypes[type].retreatDistance, &enemyTypes[type].isBoss, &ignored);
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
        ENEMY *enemy = &enemies[i];

        if (enemyTypes[enemy->type].complexModel[0] == 38)
            enemy->health = fillPartHealth(enemy->partHealth, enemyTypes[enemy->type].complexModel);
    }
    for (k = 0; k < enemyCount; k++)
        resetEnemy(&enemies[k], k);
    for (slot = 0; slot < enemyTypeCount; slot++) {
        loadTexturesOfModel(enemyTypes[slot].complexModel);
        loadTexturesOfModel(enemyTypes[slot].simpleModel);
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
    ENEMY *enemy;
    ENEMYTYPE *type;
    BODY body;

    targetsLeft = 0;
    activeEnemyCount = 0;
    resetWayTry();
    resetSeekTry();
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
                countTarget(enemy);
                enemy->active = 1;
                activeEnemies[activeEnemyCount] = enemy;
                activeEnemyCount++;
            } else if (hit != 1 && enemy->state == 600)
                enemy->health = 0;
        }
    }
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
                addShadow(&body, type->hitRadius, type->complexModel);
            }
        }
}

/* Moves an enemy to where it wants to be, and turns it */
void moveEnemyTo(ENEMY *enemy, int speed, int turn)
{
    int turned, s, dx, dy, dz, pitchDelta, bankDelta, headingDelta;

    turned = fixMul(frameTime, turn);
    s = fixMul(frameTime, speed);
    enemy->target.x = enemy->target.x << 6 >> 6;
    enemy->target.z = enemy->target.z << 6 >> 6;
    enemy->aim.y &= 65535;
    enemy->aim.z &= 65535;
    dx = DELTA(enemy->target.x, enemy->at.x);
    dy = DELTA(enemy->target.y, enemy->at.y);
    dz = DELTA(enemy->target.z, enemy->at.z);
    pitchDelta = enemy->aim.x - enemy->pitch;
    bankDelta = enemy->aim.y - enemy->bank;
    headingDelta = enemy->aim.z - enemy->heading;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->at.x = fixMul(dx, s) + enemy->at.x << 6 >> 6;
    enemy->at.y = fixMul(dy, s) + enemy->at.y << 6 >> 6;
    enemy->at.z = fixMul(dz, s) + enemy->at.z << 6 >> 6;
    enemy->pitch += fixMul(pitchDelta, turned);
    enemy->bank = fixMul(bankDelta, turned) + enemy->bank & 65535;
    enemy->heading = fixMul(headingDelta, turned) + enemy->heading & 65535;
}

/* A corner of the model */
VEC modelCorner(ENEMY *enemy, ENEMYTYPE *type, int corner)
{
    int *model = type->complexModel;
    VEC place, *point;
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
    place = point[corner];
    x = place.x;
    x = mulDiv(x, 65536, model[1]);
    place.x = x;
    y = place.y;
    y = mulDiv(y, 65536, model[1]);
    place.y = y;
    z = place.z;
    z = mulDiv(z, 65536, model[1]);
    place.z = z;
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
    VEC at, gun;
    int spread, side, kind, dx, dy, dz, sinA, cosA, sinB, cosB, sinC, cosC;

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
    shot.m[2] = fixMul(sinC, cosA);
    shot.m[5] = -sinA;
    shot.m[8] = fixMul(cosC, cosA);
    dx = DELTA(enemy->at.x, prey.at.x);
    dy = DELTA(enemy->at.y, prey.at.y);
    dz = DELTA(enemy->at.z, prey.at.z);
    if (fixMul(dx, shot.m[2]) + fixMul(dy, shot.m[5]) + fixMul(dz, shot.m[8]) > 0)
        return;
    shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
    shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
    shot.m[3] = fixMul(sinB, cosA);
    shot.m[4] = fixMul(cosB, cosA);
    shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
    shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
    shot.at.x = enemy->at.x;
    shot.at.y = enemy->at.y;
    shot.at.z = enemy->at.z;
    shot.pitch = enemy->pitch;
    shot.bank = enemy->bank;
    shot.heading = enemy->heading;
    if (type->gunCount) {
        gun = modelCorner(enemy, type, (&type->gunCorners)[rand() * type->gunCount / (RAND_MAX + 1)]);
        if (!(gun.x | gun.y | gun.z))
            return;
        shot.at.x += fixMul(gun.x, enemy->m[0]) + fixMul(gun.y, enemy->m[1]) + fixMul(gun.z, enemy->m[2]);
        shot.at.y += fixMul(gun.x, enemy->m[3]) + fixMul(gun.y, enemy->m[4]) + fixMul(gun.z, enemy->m[5]);
        shot.at.z += fixMul(gun.x, enemy->m[6]) + fixMul(gun.y, enemy->m[7]) + fixMul(gun.z, enemy->m[8]);
    }
    if (type->fireSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->fireSound, 4, &at);
    }
    if (type->isBoss)
        newLaser(&shot, type->fireStrength, type->fireVelocity, 2, type->weaponType);
    else
        newLaser(&shot, type->fireStrength, type->fireVelocity, 1, type->weaponType);
}

/* The same with a missile */
void enemyShootsMissile(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY shot;
    VEC v, at;

    shot.at.x = enemy->at.x;
    shot.at.y = enemy->at.y;
    shot.at.z = enemy->at.z;
    shot.pitch = enemy->pitch;
    shot.bank = 0;
    shot.heading = enemy->heading;
    if (type->gunCount) {
        v = modelCorner(enemy, type, (&type->gunCorners)[rand() * type->gunCount / (RAND_MAX + 1)]);
        if (!(v.x | v.y | v.z))
            return;
        shot.at.x += fixMul(v.x, enemy->m[0]) + fixMul(v.y, enemy->m[1]) + fixMul(v.z, enemy->m[2]);
        shot.at.y += fixMul(v.x, enemy->m[3]) + fixMul(v.y, enemy->m[4]) + fixMul(v.z, enemy->m[5]);
        shot.at.z += fixMul(v.x, enemy->m[6]) + fixMul(v.y, enemy->m[7]) + fixMul(v.z, enemy->m[8]);
    }
    newMissile(&shot, 0, 0x4000, 0x400000, 1, enemy->extraSpeed + type->thrustSpeed + 1, 19, 0x40000);
    if (type->fireSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->fireSound, 4, &at);
    }
}

/* Shoots when it is time to, and only from near */
void enemyShootsInTime(ENEMY *enemy, ENEMYTYPE *type, int distance)
{
    int clock;
    int period = type->fireSpeed;

    enemy->clock += frameTime;
    clock = enemy->clock;
    if (clock > period) {
        enemy->clock -= period;
        if (distance < 0x280000) {
            if (type->weaponType != 19)
                enemyShoots(enemy, type);
            else
                enemyShootsMissile(enemy, type);
        }
    }
}

/* Turns to where the player will be, and shoots */
void logicTargeting(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float x, z, y, flat, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z);
    time /= type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
}

/* Flies on, turning a little to where it wants to go; not into the ground */
void flyEnemy(ENEMY *enemy, ENEMYTYPE *type, int turn, int speed, int side)
{
    VEC old;
    int x, headingDelta, flat, z, pitchDelta, dy, ground, y, sinA, cosA, sinB, cosB, sinC, cosC;

    old.x = enemy->at.x;
    old.y = enemy->at.y;
    old.z = enemy->at.z;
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
    ground = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->modelRadius;
    if (ground > enemy->at.y)
        enemy->at.y = ground;
    ground = ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y) - type->modelRadius;
    if (enemy->at.y > ground)
        enemy->at.y = ground;
    dy = DELTA(enemy->at.y, old.y);
    flat = distance(enemy->at.x, old.x, 0, 0, enemy->at.z, old.z);
    enemy->spin.x = -(int)(atan2(dy, flat) / PI * 32768.0);
}

void enemyExplosion(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;

    body.at.x = enemy->at.x + type->middle.x;
    body.at.y = enemy->at.y + type->middle.y;
    body.at.z = enemy->at.z + type->middle.z;
    if (levelKind == 1) {
        newExplosion(&body, type->hitRadius, 1, 1);
        airKills++;
    } else if (type->logic == 33) {
        newExplosion(&body, type->hitRadius / 2, 3, 0);
        greenKills++;
    } else if (isGroundKill(type->logic)) {
        newExplosion(&body, type->hitRadius, 0, 1);
        groundKills++;
    } else {
        newExplosion(&body, type->hitRadius, 1, 1);
        airKills++;
    }
}

/* It was hit and falls */
void fallEnemy(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY body;
    int speed, sinA, cosA, sinB, cosB, sinC, cosC, x, y, z, step;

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
    step = fixMul(speed, frameTime);
    enemy->at.x += fixMul(step, x);
    enemy->at.y += fixMul(step, y);
    enemy->at.z += fixMul(step, z);
    y = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y);
    if (y > enemy->at.y) {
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
    int speed, turn, period, side;
    float x, y, z, flat;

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
        x = DELTA(prey.at.x, enemy->at.x);
        y = DELTA(prey.at.y, enemy->at.y);
        z = DELTA(prey.at.z, enemy->at.z);
        flat = sqrt(x * x + z * z);
        if (flat < 5242880.0f) {
            enemy->aim.z = atan2(x, z) / PI * 32768.0;
            enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
            if (enemy->aim.x > 0x4000) {
                enemy->aim.x = 0x8000 - enemy->aim.x;
                enemy->aim.z += 0x8000;
            }
            if (enemy->aim.x < -0x4000) {
                enemy->aim.x = enemy->aim.x + 0x8000;
                enemy->aim.z += 0x8000;
            }
            enemy->target.x = prey.at.x;
            enemy->target.y = prey.at.y;
            enemy->target.z = prey.at.z;
            flyEnemy(enemy, type, turn, speed, side);
            enemyShootsInTime(enemy, type, flat);
        }
    }
}

void logicFlying(ENEMY *enemy, ENEMYTYPE *type)
{

    if (enemy->state == 600)
        fallEnemy(enemy, type);
    else {
        float z, x, flat, y;
        int period, speed, side;
        int turn;

        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        period = type->fireSpeed;
        if (enemy->turn & 1)
            side = 1;
        else
            side = -1;
        x = DELTA(prey.at.x, enemy->at.x);
        y = DELTA(prey.at.y, enemy->at.y);
        z = DELTA(prey.at.z, enemy->at.z);
        flat = sqrt(x * x + z * z);
        if (flat < 5242880.0f) {
            enemy->aim.z = atan2(x, z) / PI * 32768.0;
            enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
            if (enemy->aim.x > 0x4000) {
                enemy->aim.x = 0x8000 - enemy->aim.x;
                enemy->aim.z += 0x8000;
            }
            if (enemy->aim.x < -0x4000) {
                enemy->aim.x += 0x8000;
                enemy->aim.z += 0x8000;
            }
            flyEnemy(enemy, type, turn, speed, side);
            enemyShootsInTime(enemy, type, flat);
        }
    }
}

/* Turns its gun to where the player will be */
void aimSecondGun(ENEMY *enemy, ENEMYTYPE *type)
{
    float x, y, z, flat, time;
    int heading, pitch, turn, headingDelta, pitchDelta;

    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / type->fireVelocity;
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
    struct { VEC at, turn; int model, m[9]; } body;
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
        body.turn.x = enemy->gunTurn.x;
        body.turn.y = 0;
        body.turn.z = enemy->gunTurn.z;
        newLaser(&body, type->fireStrength, type->fireVelocity, 1, type->secondWeapon);
    }
}

void logicAttackRetreat(ENEMY *enemy, ENEMYTYPE *type)
{
    attackRetreat(enemy, type);
}

void logicGroundDumb(ENEMY *enemy, ENEMYTYPE *type)
{
    float flat, dx, dy, dz, square;
    int speed, turn, period;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    dx = DELTA(prey.at.x, enemy->at.x);
    dy = DELTA(prey.at.y, enemy->at.y);
    dz = DELTA(prey.at.z, enemy->at.z);
    square = dx * dx + dz * dz;
    flat = sqrt(square);
    enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
    enemy->aim.x = -atan2(dy, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, flat);
}

void logicSpinForDrill(ENEMY *enemy, ENEMYTYPE *type)
{
    enemy->bank = fixMul(frameTime, enemy->turn) + enemy->bank & 65535;
}

void checkEnemyNear(ENEMY *enemy, ENEMYTYPE *type)
{
    int n, away;

    enemy->distance = distance(eyeX, eyeY, eyeZ, enemy->at.x, enemy->at.y, enemy->at.z);
    away = enemy->distance;
    if (away) {
        n = type->hitRadius << 8;
        n /= away;
    } else
        n = 0;
    if (n < 16)
        enemy->showComplex = 0;
    else
        enemy->showComplex = 1;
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
    VEC *point = (VEC *)type->complexModel;
    int s, raised;

    if (enemy->state == 0) {
        enemy->state = 100;
        enemy->time = point->y;
    }
    if (enemy->state == 100) {
        enemy->showComplex = 1;
        s = abs(sine(enemy->turn));
        enemy->turn += frameTime / 4;
        raised = fixMul(s / 4, enemy->time);
        point->y = enemy->time + raised;
    } else {
        enemy->showComplex = 0;
        enemy->spin.x += frameTime / 2;
        enemy->spin.y += frameTime / 4;
        enemy->spin.z += frameTime / 8;
    }
}

void logicRuin(ENEMY *enemy, ENEMYTYPE *type)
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
    float away, time, x, y, z, square;
    int period, speed, turn;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    square = x * x + y * y + z * z;
    away = sqrt(square);
    time = away / type->fireVelocity;
    x += velocity.x * time;
    z += velocity.z * time;
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = 0;
    moveEnemyTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
}

/* Only turns up and down */
void logicTargetPitch(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float x, y, z, flat, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->target.x = enemy->at.x;
    enemy->target.y = enemy->at.y;
    enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z);
    time /= type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    enemy->aim.z = 0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    moveEnemyTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
}

/* Goes from home to the target, and turns to where it aims */
void turnGunTo(ENEMY *enemy, int speed, int turn)
{
    int bankDelta, headingDelta, pitchDelta, dx, dy, dz, move, spin;

    move = fixMul(frameTime, speed);
    spin = fixMul(frameTime, turn);
    enemy->target.x = enemy->target.x << 6 >> 6;
    enemy->target.z = enemy->target.z << 6 >> 6;
    enemy->aim.y &= 65535;
    enemy->aim.z &= 65535;
    dx = DELTA(enemy->target.x, enemy->gunAt.x);
    dy = DELTA(enemy->target.y, enemy->gunAt.y);
    dz = DELTA(enemy->target.z, enemy->gunAt.z);
    pitchDelta = enemy->aim.x - enemy->gunTurn.x;
    bankDelta = enemy->aim.y - enemy->gunTurn.y;
    headingDelta = enemy->aim.z - enemy->gunTurn.z;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->gunAt.x = fixMul(dx, move) + enemy->gunAt.x << 6 >> 6;
    enemy->gunAt.y = fixMul(dy, move) + enemy->gunAt.y << 6 >> 6;
    enemy->gunAt.z = fixMul(dz, move) + enemy->gunAt.z << 6 >> 6;
    enemy->gunTurn.x += fixMul(pitchDelta, spin);
    enemy->gunTurn.y = fixMul(bankDelta, spin) + enemy->gunTurn.y & 65535;
    enemy->gunTurn.z = fixMul(headingDelta, spin) + enemy->gunTurn.z & 65535;
}

/* An enemy whose gun turns by itself shoots */
void enemyGunShoots(ENEMY *enemy, ENEMYTYPE *type)
{
    BODY shot;
    VEC at, gun;
    BODY body;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    if (invisibleTime)
        return;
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
        gun = modelCorner(enemy, type, (&type->gunCorners)[rand() * type->gunCount / (RAND_MAX + 1)]);
        if (!(gun.x | gun.y | gun.z))
            return;
        shot.at.x += fixMul(gun.x, body.m[0]) + fixMul(gun.y, body.m[1]) + fixMul(gun.z, body.m[2]);
        shot.at.y += fixMul(gun.x, body.m[3]) + fixMul(gun.y, body.m[4]) + fixMul(gun.z, body.m[5]);
        shot.at.z += fixMul(gun.x, body.m[6]) + fixMul(gun.y, body.m[7]) + fixMul(gun.z, body.m[8]);
    }
    if (type->fireSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->fireSound, 4, &at);
    }
    if (type->isBoss)
        newLaser(&shot, type->fireStrength, type->fireVelocity, 2, type->weaponType);
    else
        newLaser(&shot, type->fireStrength, type->fireVelocity, 1, type->weaponType);
}

void coreBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    float flat, time, z, x, y;
    int speed, turn, period;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += time * velocity.z;
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
    enemy->time = enemy->time + frameTime & 0x7ffff;
    if (enemy->time / 0x40000)
        enemy->showComplex = 1;
    else
        enemy->showComplex = 0;
}

void cityBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, period;
    float x, y, z, flat, time;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    time = sqrt(x * x + y * y + z * z) / (speed * 2);
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
}

/* Stays where it is; only the gun turns */
void logicStaticFiring(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC from;
    int speed, turn, period;
    float x, y, z, time, flat;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    if (type->gunCount)
        from = enemyCorner(enemy, type, type->gunCorners);
    else {
        from.x = enemy->at.x;
        from.y = enemy->at.y;
        from.z = enemy->at.z;
    }
    x = DELTA(prey.at.x, from.x);
    y = DELTA(prey.at.y, from.y);
    z = DELTA(prey.at.z, from.z);
    time = sqrt(x * x + y * y + z * z) / type->fireVelocity;
    x += velocity.x * time;
    y += velocity.y * time;
    z += velocity.z * time;
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    turnGunTo(enemy, speed, turn);
    enemyShootsInTime(enemy, type, 0);
}

/* Comes along the middle of a tunnel */
void tunnelAttack(ENEMY *enemy, ENEMYTYPE *type)
{
    float dx, dz, x, y, flat;
    int speed, turn, period, z;
    VEC middle, nextMiddle;
    SECTION *section;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    period = type->fireSpeed;
    dx = DELTA(prey.at.x, enemy->at.x);
    dz = DELTA(prey.at.z, enemy->at.z);
    flat = sqrt(dx * dx + dz * dz);
    if (flat < 5242880.0f) {
        int n;

        n = enemy->at.z / 0x100000;
        section = &tunnelSections[n];
        x = section->x - section->x2;
        y = section->y - section->y2;
        enemy->heading = atan2(x, -4096.0) / PI * 32768.0;
        enemy->pitch = -atan2(y, flat) / PI * 32768.0;
        enemy->bank = 0;
        middle = sectionMiddle(section);
        if (n >= tunnelLength - 1)
            nextMiddle = middle;
        else
            nextMiddle = sectionMiddle(section + 1);
        z = enemy->at.z - (n << 20);
        enemy->at.x = middle.x + mulDiv(nextMiddle.x - middle.x, z, 0x100000);
        enemy->at.y = middle.y + mulDiv(nextMiddle.y - middle.y, z, 0x100000);
        enemy->at.z -= fixMul(speed, frameTime);
        if (enemy->at.z <= 0)
            enemy->health = 0;
        enemyShootsInTime(enemy, type, flat);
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
void logicAsteroid(ENEMY *enemy, ENEMYTYPE *type)
{
    int y, health;
    BODY body;
    VEC at;

    y = groundHeight(enemy->at.z, enemy->at.x) + type->modelRadius;
    if (enemy->state == 0) {
        enemy->state = 500;
        enemy->at.y = skyHeight / 2 + y;
        enemy->at.x += fixMul(rand() - 0x4000, 0x400000);
        enemy->at.z += fixMul(rand() - 0x4000, 0x400000);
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
    hitEnemies(&at, 0x7ffff, 1000);
    enemy->health = health;
}

void logicCNome(ENEMY *enemy, ENEMYTYPE *type)
{
    float flat;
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
    x = prey.at.x + prey.m[2] * 8;
    z = prey.at.z + prey.m[8] * 8;
    dx = DELTA(x, enemy->at.x);
    dz = DELTA(z, enemy->at.z);
    flat = sqrt(dx * dx + dz * dz);
    if (flat < 5242880.0f) {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, prey.at.x, prey.at.y, prey.at.z);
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
    int j, n;

    enemy->time += frameTime / 4;
    if (enemy->time > 65536) {
        enemy->time &= 65535;
        if (enemies[enemy->gunTurn.x].at.x != enemy->gunAt.x || enemies[enemy->gunTurn.x].at.z != enemy->gunAt.z) {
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
    int period = type->fireSpeed;
    int shot = type->fireStrength;
    VEC from;
    VEC to;

    from.x = enemy->at.x;
    from.y = enemy->at.y;
    from.z = enemy->at.z;
    from.y += type->high.y;
    to.x = prey.at.x;
    to.y = prey.at.y;
    to.z = prey.at.z;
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
        away = fixMul(rand() * 2, 24 << 16);            /* the game never uses it: r is still the angle */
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

    if (!enemy->state && rand() < RAND_MAX / 64) {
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
    if (type->secondWeapon) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void logicAlienBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    int turn, speed, period;
    float dx, dy, dz, flat;

    if (!enemy->state)
        enemy->state = 100;
    if (enemy->state == 100) {
        enemy->showComplex = 0;
        return;
    }
    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    enemy->showComplex = 1;
    period = type->fireSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    dx = DELTA(prey.at.x, enemy->at.x);
    dy = DELTA(prey.at.y, enemy->at.y);
    dz = DELTA(prey.at.z, enemy->at.z);
    flat = sqrt(dx * dx + dz * dz);
    enemy->aim.z = atan2(dx, dz) / PI * 32768.0;
    enemy->aim.x = -atan2(dy, flat) / PI * 32768.0;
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
    enemyShootsInTime(enemy, type, 0);
}

void logicLavaMan(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn;
    float x, y, z, flat;

    enemy->showComplex = 1;
    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed;
    enemy->gunAt.x = enemy->target.x = enemy->at.x;
    enemy->gunAt.y = enemy->target.y = enemy->at.y;
    enemy->gunAt.z = enemy->target.z = enemy->at.z;
    enemy->aim.y = 0;
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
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
    int y, climb, turn;

    if (!enemy->state)
        enemy->state = 400;
    if (enemy->state == 400) {
        climb = fixMul(0x40000, frameTime);
        enemy->at.y += climb;
        turn = fixMul(0x1000, frameTime);
        enemy->heading += turn;
        y = groundHeight(enemy->at.z, enemy->at.x);
        if (skyHeight / 2 + y < enemy->at.y) {
            type->logic = 29;
            enemy->state = 0;
        }
    }
}

void logicArcticBoss(ENEMY *enemy, ENEMYTYPE *type)
{
    logicStaticFiring(enemy, type);
    enemy->heading += frameTime / 8;
    enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y);
}

/* Goes up, attacks, and stands still in the air to shoot */
void logicHelicopter(ENEMY *enemy, ENEMYTYPE *type)
{
    int y;
    VEC at;

    if (enemy->state == 0) {
        attackRetreat(enemy, type);
        if (rand() <= 0x77ff)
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
        at.x = prey.at.x;
        at.y = prey.at.y;
        at.z = prey.at.z;
        steerEnemy(enemy, type, 0, 32768.0f, 1.0f, &at, 0);
        enemyShootsInTime(enemy, type, 0);
        if (enemy->time > 0x100000) {
            enemy->state = 200;
            enemy->time = 0;
        }
    } else {
        attackRetreat(enemy, type);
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

void logicTree(ENEMY *enemy, ENEMYTYPE *type)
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

void logicCeilingStatic(ENEMY *enemy, ENEMYTYPE *type)
{
    enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y);
    enemy->pitch = -32768;
}

void logicBobAttack(ENEMY *enemy, ENEMYTYPE *type)
{
    enemy->heading += frameTime / 8;
    logicStaticFiring(enemy, type);
}

void logicForwardDrive(ENEMY *enemy, ENEMYTYPE *type)
{
    int step;

    enemy->pitch = 0;
    enemy->bank = 0;
    setEnemyMatrix(enemy);
    step = fixMul(frameTime, type->thrustSpeed);
    enemy->at.x += fixMul(step, enemy->m[2]);
    enemy->at.z += fixMul(step, enemy->m[8]);
    enemy->at.y = type->groundY + groundHeight(enemy->at.z, enemy->at.x);
}

void logicStalagmite(ENEMY *enemy, ENEMYTYPE *type)
{
    int y, isNear;
    BODY body;
    VEC at;

    y = groundHeight(enemy->at.z, enemy->at.x) + type->modelRadius;
    if (enemy->state == 0) {
        enemy->at.y = ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y);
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
    hitEnemies(&at, 0x7ffff, 1000);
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
    enemy->clock += frameTime;
    if (enemy->clock >= type->fireSpeed) {
        BODY body;
        ENEMY *from;
        int i, n;

        enemy->clock -= type->fireSpeed;
        n = type->thrustSpeed;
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
    int frame = type->complexModel[4] / type->complexModel[3];

    if (frame != type->thrustSpeed)
        enemy->clock = 0;
    logicStaticFiring(enemy, type);
    enemy->heading = enemy->gunTurn.z;
}

/* Flies to a place */
void flyEnemyTo(ENEMY *enemy, ENEMYTYPE *type, VEC *to)
{
    int side, speed, turn;
    float x, y, z, flat;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    if (enemy->turn & 1)
        side = 1;
    else
        side = -1;
    x = DELTA(to->x, enemy->at.x);
    y = DELTA(to->y, enemy->at.y);
    z = DELTA(to->z, enemy->at.z);
    flat = sqrt(x * x + z * z);
    enemy->aim.z = atan2(x, z) / PI * 32768.0;
    enemy->aim.x = -atan2(y, flat) / PI * 32768.0;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    enemy->target.x = to->x;
    enemy->target.y = to->y;
    enemy->target.z = to->z;
    flyEnemy(enemy, type, turn, speed, side);
}

void logicTunnelGuard(ENEMY *enemy, ENEMYTYPE *type)
{
    seekAndDestroy(enemy, type);
}

void logicChamberGuard(ENEMY *enemy, ENEMYTYPE *type)
{
    logicChamberGuard2(enemy, type);
}

/* What an enemy does in a frame */
void updateEnemy(ENEMY *enemy)
{
    ENEMYTYPE *type = &enemyTypes[enemy->type];
    VEC at;

    if (type->isBoss && rand() > 30000 && type->yellSound[0]) {
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        playSFXPan(type->yellSound, 4, &at);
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
        logicSpinForDrill(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 6:
        logicTargeting(enemy, type);
        sphereBoss(enemy, type);
        break;
    case 7:
        logicAttackRetreat(enemy, type);
        checkEnemyFlyBy(enemy, type);
        break;
    case 8:
        logicAttackRetreat(enemy, type);
        checkEnemyFlyBy(enemy, type);
        break;
    case 9:
        logicRuin(enemy, type);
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
        logicArcticBoss(enemy, type);
        break;
    case 32:
        logicHelicopter(enemy, type);
        checkEnemyNear(enemy, type);
        break;
    case 33:
        logicTree(enemy, type);
        break;
    case 34:
        logicCeilingStatic(enemy, type);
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
    case 43:
    case 44:
        logicTunnelGuard(enemy, type);
        break;
    case 45:
        logicChamberGuard(enemy, type);
        break;
    case 46:
        logicFollowPath(enemy, type);
        break;
    case 47:
        logicFollowGroundPath(enemy, type);
        break;
    case 48:
        logicPathDogfight(enemy, type);
        break;
    case 49:
        logicPathFollow(enemy, type);
        break;
    case 50:
        logicTransportDisappear(enemy, type);
        break;
    case 51:
        logicTransportTakeoffLand(enemy, type);
        break;
    case 52:
        logicTransportTakeoffLandLeave(enemy, type);
        break;
    case 53:
        logicAttackRetreat(enemy, type);
        break;
    case 54:
        logicBackAndRam(enemy, type);
        break;
    case 55:
        logicMiner(enemy, type);
        break;
    case 56:
        logicBoomAndZoom(enemy, type);
        break;
    case 57:
        logicKamikaze(enemy, type);
        break;
    case 58:
        logicSurfaceGuard(enemy, type);
        break;
    case 59:
        logicChamberGuard2(enemy, type);
        break;
    case 60:
        logicSeekAndDestroy(enemy, type);
        break;
    case 61:
        logicSurfaceSeekAndDestroy(enemy, type);
        break;
    case 62:
        logicFollowPathAttitude(enemy, type);
        break;
    case 63:
        logicAttackAndEscape(enemy, type);
        break;
    case 64:
        cloakEnemy(enemy, type);
        break;
    }
    setEnemyMatrix(enemy);
}/* An enemy that breaks into two halves */
void splitEnemy(ENEMY *enemy)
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
    enemies[enemyCount] = *enemy;
    enemies[enemyCount + 1] = *enemy;
    enemies[enemyCount].health = enemy->startHealth;
    enemies[enemyCount + 1].health = enemy->startHealth;
    enemies[enemyCount].type = half;
    enemies[enemyCount + 1].type = half;
    enemies[enemyCount].state = 201;
    enemies[enemyCount + 1].state = 200;
    enemies[enemyCount].heading += 0x4000;
    enemies[enemyCount + 1].heading -= 0x4000;
    enemyCount += 2;
    i = rand() / 8192;
    at.x = enemy->at.x;
    at.y = enemy->at.y;
    at.z = enemy->at.z;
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
        n = rand() * 100 / RAND_MAX;
        if (n <= type->powerUpChance) {
            if (type->powerUpType == -1)
                n = rand() * 31 / RAND_MAX;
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
    int kind, oldState;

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
        playSFXPan("scream1.wav", 4, &at);
    }
    if (kind == 19)
        dropToLegs(enemy);
    switch (kind) {
    case 2:
    case 4:
    case 7:
    case 43:
    case 44:
    case 45:
        if (oldState == 201) {
            if (rand() < RAND_MAX / 2) {
                enemy->state = 600;
                enemy->health = enemy->startHealth * 2;
            }
        } else if (rand() < RAND_MAX / 4) {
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

/* A model with parts loses them one by one */
int touchesParts(ENEMY *enemy, ENEMYTYPE *type, VEC *at, int power)
{
    int *model = type->complexModel, hit;

    if (*model != 38)
        return 1;
    setPartHealth(enemy->partHealth, model);
    hit = hitParts(at, enemy, enemy->m, model, power);
    if (hit)
        enemy->health = fillPartHealth(enemy->partHealth, model);
    return hit;
}

int touchesEnemy(ENEMY *enemy, ENEMYTYPE *type, VEC *at, int power)
{
    int i, reach, y, z, n, *model = type->complexModel, x;
    VEC low, high, corner;

    if (type->hitCount && enemy->state != 100 && *model != 38) {
        for (i = 0; i < type->hitCount; i++) {
            corner = enemyCorner(enemy, type, type->hitCorners[i]);
            reach = type->hitRadii[i];
            if (abs(DELTA(corner.x, at->x)) < reach && abs(DELTA(corner.y, at->y)) < reach && abs(DELTA(corner.z, at->z)) < reach)
                return touchesParts(enemy, type, at, power);
        }
        return 0;
    }
    if (enemy->state == 301) {
        low.x = type->simpleBox[0];
        low.y = type->simpleBox[1];
        low.z = type->simpleBox[2];
        high.x = type->simpleBox[3];
        high.y = type->simpleBox[4];
        high.z = type->simpleBox[5];
    } else {
        low.x = type->low.x;
        low.y = type->low.y;
        low.z = type->low.z;
        high.x = type->high.x;
        high.y = type->high.y;
        high.z = type->high.z;
    }
    x = DELTA(at->x, enemy->at.x);
    y = DELTA(at->y, enemy->at.y);
    z = DELTA(at->z, enemy->at.z);
    n = fixMul(x, enemy->m[0]) + fixMul(y, enemy->m[3]) + fixMul(z, enemy->m[6]);
    if (low.x > n)
        return 0;
    if (high.x < n)
        return 0;
    n = fixMul(x, enemy->m[1]) + fixMul(y, enemy->m[4]) + fixMul(z, enemy->m[7]);
    if (low.y > n)
        return 0;
    if (high.y < n)
        return 0;
    n = fixMul(x, enemy->m[2]) + fixMul(y, enemy->m[5]) + fixMul(z, enemy->m[8]);
    if (low.z > n)
        return 0;
    if (high.z < n)
        return 0;
    return touchesParts(enemy, type, at, power);
}

/* What a shot does to an enemy: some are safe from some weapons */
void damageEnemy(ENEMY *enemy, ENEMYTYPE *type, int power, int weapon, VEC at)
{
    BODY body;
    int i, missile;

    missile = 0;

    switch (weapon) {
    case 1:
    case 2:
    case 3:
        power = fixMul(power, type->laserDamage);
        break;
    case 18:
    case 19:
    case 24:
    case 25:
    case 26:
    case 27:
    case 28:
        missile = 1;
        power = fixMul(power, type->missileDamage);
        break;
    case 23:
        power = fixMul(power, type->cannonDamage);
        break;
    }
    if (netGame) {
        for (i = 0; i < enemyCount; i++)
            if (&enemies[i] == enemy)
                break;
        if (&enemies[i] != enemy)
            error("Enemy not found in enemy list");
        sendEnemyHealth(i, enemy->health, power);
    }
    enemy->health -= power;
    if (enemy->health <= 0) {
        blowUpEnemy(enemy, type);
        if (type->friendly)
            friendlyKills++;
        if (friendlyKills >= 3)
            missionLost = 1;
        if (isGoalEnemy(enemy, type))
            sayFile(type->destroySound);
    } else {
        explodeSmall(&at, 65536);
        if (missile) {
            body.at.x = at.x;
            body.at.y = at.y;
            body.at.z = at.z;
            explodeMissile(&body, 65536, 3);
        }
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        throwEnemyPart(&at, enemy, type);
        if (type->logic >= 43 && type->logic <= 44)
            killTunnelGuard(enemy, type);
    }
}

int hitEnemies(VEC *at, int power, int weapon)
{
    ENEMY *enemy;
    ENEMYTYPE *type;
    int i, hits = 0;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        if (enemy->health > 0 && enemy->active) {
            type = &enemyTypes[enemy->type];
            if (touchesEnemy(enemy, type, at, power)) {
                hits = 1;
                damageEnemy(enemy, type, power, weapon, *at);
                lastHitEnemy = enemy;
                lastHitType = type;
                break;
            }
        }
    }
    return hits;
}

/* The ship flies into them */
int hitEnemiesWithShip(VEC *at, int power, int damage)
{
    ENEMY *enemy;
    ENEMYTYPE *type;
    VEC p;
    int i, hits = 0;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        if (enemy->health > 0 && enemy->active) {
            type = &enemyTypes[enemy->type];
            if (type->logic != 0 && type->logic != 9) {
                p.x = at->x;
                p.y = at->y;
                p.z = at->z;
                if (touchesEnemy(enemy, type, &p, 0)) {
                    hits = 1;
                    damageEnemy(enemy, type, power, 1000, p);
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
    ENEMY *enemy;
    ENEMYTYPE *type;
    int hits = 0;

    if (findEscortedShip(&enemy, &type) && enemy->health > 0 && touchesEnemy(enemy, type, at, power)) {
        hits = 1;
        damageEnemy(enemy, type, power, weapon, *at);
        if (enemy->health <= 0)
            missionLost = 1;
        lastHitEnemy = enemy;
        lastHitType = type;
    }
    return hits;
}

extern int debugTextY;

void clearHit(HIT *hit), pushEnemy(ENEMY *e, ENEMYTYPE *t, VEC *arm, VEC *way, int power);
void pushHitEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at, VEC *last, int speed);

/* A shot pushes the enemy away */
void shotPushesEnemy(SHOT *shot, ENEMY *enemy, ENEMYTYPE *type)
{
    VEC at, last;

    at.x = shot->at.x;
    at.y = shot->at.y;
    at.z = shot->at.z;
    last.x = shot->last.x;
    last.y = shot->last.y;
    last.z = shot->last.z;
    pushHitEnemy(enemy, type, &at, &last, shot->speed);
}

/* Only those that fly freely */
void pushHitEnemy(ENEMY *enemy, ENEMYTYPE *type, VEC *at, VEC *last, int speed)
{
    HIT hit;
    VEC way;

    switch (type->logic) {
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
        lineHitsEnemy(last, at, enemy, type, &hit);
        if (hit.hit) {
            way.x = DELTA(at->x, last->x);
            way.y = DELTA(at->y, last->y);
            way.z = DELTA(at->z, last->z);
            pushEnemy(enemy, type, &hit.at, &way, 0x10000);
        }
    }
}

/* A model whose parts can be shot off */
void drawEnemyParts(ENEMY *enemy)
{
    CAMERA camera;
    int *model = enemyTypes[enemy->type].complexModel;

    setPartHealth(enemy->partHealth, model);
    camera.at.x = enemy->at.x;
    camera.at.y = enemy->at.y;
    camera.at.z = enemy->at.z;
    setPlace(&camera);
    pushTurnedMatrix(enemy->pitch + enemy->spin.x, enemy->bank + enemy->spin.y, enemy->heading + enemy->spin.z, 0, 0, 0);
    drawModel(model);
    popMatrix();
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
        if (enemy->cloaked)
            return 0;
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
        if (*(int *)object->model == 38) {
            object->kind = 1;
            object->draw = drawEnemyParts;
            object->argument = enemy;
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
    ENEMY *enemy;

    for (i = 0; i < activeEnemyCount; i++) {
        ENEMYTYPE *type;

        enemy = activeEnemies[i];
        type = &enemyTypes[enemy->type];
        sprintf(s, "Logic : %d,  X: %x,  Y: %x,  Z: %x", type->logic, enemy->at.x, enemy->at.y, enemy->at.z);
        drawText(s, 0, debugTextY);
        debugTextY += 7;
    }
}

int enemyPtrToIndex(ENEMY *enemy)
{
    int i;

    for (i = 0; i < enemyCount; i++)
        if (enemy == enemies + i)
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
