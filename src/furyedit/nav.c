/* Fury3's nav.c. In the editor there are 16 bytes more, which nothing uses */
#include "game.h"
#define GOAL_MOD(goal) ((char *)(goal)->list)

int unusedNav[4] = { 0 };
BOX jumpPointBox;
int *jumpPointModel;

char goalText[48], previousMusic[20], weaponText[40];
int goalCount, currentGoal, goalDistance;
PLACETOGO goals[32];

void initNav(void)
{
    jumpPointModel = loadModel("jump-pnt.bin");
    jumpPointBox = computeModelSize(jumpPointModel);
}

void freeNav(void)
{
    freeModel(jumpPointModel);
}

void loadNav(char *name)
{
    ENEMY *enemy;
    FILE *f;
    int ground;
    char s[80];
    int i, n;

    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open nav file");
    fscanf(f, "%d\n", &goalCount);
    for (i = 0; i < goalCount; i++) {
        fscanf(f, "%d\n", &goals[i].kind);
        fscanf(f, "%d,%d,%d\n", &goals[i].at.x, &goals[i].at.y, &goals[i].at.z);
        ground = groundHeight(goals[i].at.z, goals[i].at.x);
        if (ground > goals[i].at.y)
            goals[i].at.y = ground;
        fgets(goals[i].name, 80, f);
        n = strlen(goals[i].name);
        if (n < 1)
            error("Hose nav crlf");
        goals[i].name[n - 1] = 0;
        switch (goals[i].kind) {
        case GOAL_TARGET:
            fscanf(f, "%d\n", &goals[i].goal.count);
            for (n = 0; n < goals[i].goal.count; n++)
                fscanf(f, "%d\n", &goals[i].goal.list[n]);
            n = goals[i].goal.list[0];
            goals[i].at.x = enemies[n].at.x;
            goals[i].at.y = enemies[n].at.y;
            goals[i].at.z = enemies[n].at.z;
            break;
        case GOAL_TUNNEL:
            fscanf(f, "%s\n", (char *)&goals[i].goal.count);
            fgets(s, 80, f);
            break;
        case GOAL_EXIT:
            fgets(s, 80, f);
            fgets(s, 80, f);
            break;
        case GOAL_BOSS:
            fscanf(f, "%d\n", &n);
            goals[i].goal.count = n;
            fscanf(f, "%s\n", (char *)goals[i].goal.list);
            fgets(s, 80, f);
            n = getc(f);
            ungetc(n, f);
            if (n == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &goals[i].goal.guardCount);
                for (n = 0; n < goals[i].goal.guardCount; n++)
                    fscanf(f, "%d\n", &goals[i].goal.guards[n]);
            } else {
                goals[i].goal.guardCount = 0;
                for (n = 0; n < goals[i].goal.guardCount; n++)
                    goals[i].goal.guards[n] = 0;
            }
            enemy = &enemies[n];
            goals[i].at.x = enemy->at.x;
            goals[i].at.y = enemy->at.y;
            goals[i].at.z = enemy->at.z;
            break;
        case GOAL_START:
            fscanf(f, "%d,%d,%d\n", &goals[i].goal.count, &goals[i].goal.list[0], &goals[i].goal.list[1]);
            break;
        }
    }
    fclose(f);
    currentGoal = 0;
    if (goals[0].kind == GOAL_START) {
        ship.at.x = goals[0].at.x;
        ship.at.z = goals[0].at.z;
        ship.at.y = groundHeight(ship.at.z, ship.at.x) + 0x80000;
        ship.pitch = goals[0].goal.count;
        ship.bank = goals[0].goal.list[0];
        ship.heading = goals[0].goal.list[1];
        currentGoal = 1;
    } else {
        ship.at.x = 0;
        ship.at.z = 0;
        ship.at.y = groundHeight(0, 0) + 0x80000;
        ship.pitch = 0;
        ship.bank = 0;
        ship.heading = 0;
    }
    setShipMatrix();
}

void saveNav(char *name)
{
    FILE *f;
    int i, j, ground;
    PLACETOGO *goal;

    f = openFile("data", name, "wt");
    if (!f)
        error("Unable to open nav file write");
    fprintf(f, "%d\n", goalCount);
    for (i = 0; i < goalCount; i++) {
        fprintf(f, "%d\n", goals[i].kind);
        fprintf(f, "%d,%d,%d\n", goals[i].at.x, goals[i].at.y, goals[i].at.z);
        ground = groundHeight(goals[i].at.z, goals[i].at.x);
        if (ground > goals[i].at.y)
            goals[i].at.y = ground;
        goal = (PLACETOGO *)&goals[i];
        fprintf(f, "%s\n", goals[i].name);
        switch (goals[i].kind) {
        case GOAL_TARGET:
            fprintf(f, "%d\n", goals[i].goal.count);
            for (j = 0; j < goals[i].goal.count; j++)
                fprintf(f, "%d\n", goals[i].goal.list[j]);
            break;
        case GOAL_TUNNEL:
            fprintf(f, "%s\n", (char *)&goal->goal.count);
            fprintf(f, ";place1\n");
            break;
        case GOAL_EXIT:
            fprintf(f, ";place2\n");
            fprintf(f, ";place3\n");
            break;
        case GOAL_BOSS:
            fprintf(f, "%d\n", goals[i].goal.count);
            fprintf(f, "%s\n", (char *)goal->goal.list);
            fprintf(f, ";place4\n");
            fprintf(f, "!NewH\n");
            fprintf(f, "%d\n", goals[i].goal.guardCount);
            for (j = 0; j < goals[i].goal.guardCount; j++)
                fprintf(f, "%d\n", goals[i].goal.guards[j]);
            break;
        case GOAL_START:
            fprintf(f, "%d,%d,%d\n", goals[i].goal.count, goals[i].goal.list[0], goals[i].goal.list[1]);
            break;
        }
    }
    fclose(f);
    currentGoal = 0;
}

/* The next goal is that of the mission */
void nextGoal(void)
{
    VEC at;
    GOAL *goal;

    currentGoal++;
    resetSpawner();
    if (goals[currentGoal].kind == GOAL_BOSS) {
        goal = &goals[currentGoal].goal;
        if (strcmp(currentLevel.files[8], GOAL_MOD(goal))) {
            strcpy(previousMusic, currentLevel.files[8]);
            strcpy(currentLevel.files[8], GOAL_MOD(goal));
            loadMod(GOAL_MOD(goal));
            startMusic();
        } else
            previousMusic[0] = 0;
        at.x = ship.at.x;
        at.y = ship.at.y;
        at.z = ship.at.z;
        playSFXPan("warning.wav", 3, &at);
        displayMessage("Mission Goal Ahead!", 65536);
    }
    if (goals[currentGoal].kind == GOAL_JUMP_ZONE)
        displayMessage("Mission Complete", 65536);
}

/* What to do next, how away and in which direction it is */
void processNav(void)
{
    int i, target;
    float awayX, away;
    int n;
    BODY body;
    PLACETOGO *place;
    int boss;
    float awayZ;
    GOAL *goal;
    int heading;
    VEC at;

    if (weapons[currentWeapon].ammo == -1)
        sprintf(weaponText, "%s", weaponNames[currentWeapon]);
    else
        sprintf(weaponText, "%s", weaponNames[currentWeapon], weapons[currentWeapon].ammo);
    if (levelKind == 1) {
        strcpy(goalText, "Exit Tunnel");
        goalDistance = tunnelLength * 16 - ship.at.z / 65536;
        goalBearing = -ship.heading + 0x8000;
        if (keys[49] && developerFlag) {
            keys[49] = 0;
            ship.at.x = tunnelSections[tunnelLength - 1].x2 << 8;
            ship.at.y = tunnelSections[tunnelLength - 1].y2 << 8;
            ship.at.z = tunnelLength << 20;
        }
        return;
    }
    place = &goals[currentGoal];
    if (keys[49] && developerFlag) {
        keys[49] = 0;
        ship.at.x = place->at.x;
        ship.at.y = place->at.y;
        ship.at.z = place->at.z;
        if (place->kind == GOAL_TARGET || place->kind == GOAL_BOSS) {
            nextGoal();
            place = &goals[currentGoal];
        }
    }
    switch (place->kind) {
    case GOAL_TARGET:
        goal = &goals[currentGoal].goal;
        target = -1;
        for (i = 0; i < goal->count; i++)
            if (enemies[goal->list[i]].health > 0 && enemies[goal->list[i]].state != 301) {
                target = goal->list[i];
                break;
            }
        if (target == -1) {
            if (goals[currentGoal].kind != GOAL_JUMP_ZONE)
                displayMessage("Target Destroyed", 65536);
            nextGoal();
        } else {
            at.x = enemies[target].at.x;
            at.z = enemies[target].at.z;
        }
        break;
    case GOAL_BOSS:
        goal = &goals[currentGoal].goal;
        n = 0;
        for (i = 0; i < goal->guardCount; i++)
            if (enemies[goal->guards[i]].health > 0) {
                n++;
                boss = goal->guards[i];
            }
        if (goal->guardCount == 0 || n == 0)
            boss = goal->count;
        else
            enemies[goal->count].health = enemies[goal->count].startHealth;
        if (goal->count == boss && (enemies[boss].health <= 0 || enemies[boss].state == 301)) {
            displayMessage("Guardian Destroyed", 65536);
            if (previousMusic[0]) {
                loadMod(strcpy(currentLevel.files[8], previousMusic));
                startMusic();
            }
            body.at.x = enemies[boss].at.x;
            body.at.y = enemies[boss].at.y;
            body.at.z = enemies[boss].at.z;
            bigExplosion(&body.at, enemyTypes[enemies[boss].type].hitRadius);
            nextGoal();
        } else {
            at.x = enemies[boss].at.x;
            at.z = enemies[boss].at.z;
            sprintf(goalText, "Guardian: %d%%", mulDiv(enemies[boss].health, 100, enemies[boss].startHealth));
        }
        break;
    case GOAL_TUNNEL:
        at.x = place->at.x;
        at.z = place->at.z;
        break;
    default:
        at.x = place->at.x;
        at.z = place->at.z;
        break;
    }
    awayX = DELTA(ship.at.x, at.x);
    awayZ = DELTA(ship.at.z, at.z);
    heading = atan2(awayX, awayZ) * 32768.0 / PI;
    away = sqrt(awayX * awayX + awayZ * awayZ);
    penColor = 16;
    if (away < 60 * 65536)
        penColor = 31;
    goalBearing = heading - ship.heading & 65535;
    if (place->kind == GOAL_JUMP_ZONE && away < 15 * 65536)
        levelFinished = 1;
    if (place->kind == GOAL_CHECKPOINT && away < 40 * 65536) {
        displayMessage("Checkpoint", 65536);
        nextGoal();
    }
    if (currentGoal >= goalCount)
        levelFinished = 1;
    switch (place->kind) {
    case GOAL_TARGET:
        sprintf(goalText, "Destroy Target");
        break;
    case GOAL_TUNNEL:
        sprintf(goalText, "Enter Tunnel");
        break;
    case GOAL_CHECKPOINT:
        sprintf(goalText, "Fly to Checkpoint");
        break;
    case GOAL_JUMP_ZONE:
        sprintf(goalText, "Fly to Jump Zone");
        break;
    case GOAL_EXIT:
        sprintf(goalText, "Tunnel Exit");
        break;
    case GOAL_BOSS:
        break;
    }
    goalDistance = away * (1 / 65536.0);
}

void leaveTunnelGoal(void)
{
    if (goals[currentGoal].kind == GOAL_EXIT)
        nextGoal();
}

void enterTunnelGoal(char *name)
{
    int i;

    for (i = 0; i < goalCount; i++)
        if (goals[i].kind == GOAL_TUNNEL && strcmp((char *)&goals[i].goal, name) == 0) {
            currentGoal = i + 1;
            return;
        }
}

/* The way to a jump point */
void createJumpPointModel(void)
{
    struct { VEC at, turn; int model, m[9]; } body;

    if (goals[currentGoal].kind == GOAL_JUMP_ZONE) {
        body.at.x = goals[currentGoal].at.x;
        body.at.z = goals[currentGoal].at.z;
        body.at.y = groundHeight(body.at.z, body.at.x);
        body.turn.x = 0;
        body.turn.y = 0;
        body.turn.z = 0;
        addObjectToWorld(&body.at, jumpPointModel, jumpPointBox.size);
    }
}
