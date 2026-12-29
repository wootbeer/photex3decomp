#include "game.h"
#define GOAL_MOD(goal) ((char *)(goal)->list)

BOX jumpPointBox;
int *jumpPointModel;

char goalText[48], previousMusic[20], weaponText[40];
int goalCount, currentGoal, goalDistance;
PLACETOGO goals[50];

static int naviCompHeight, naviCompWidth, naviCompY, naviCompX;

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
    float roll;
    char s[256];
    int i, hasEnd, j, n, height;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        error("Unable to open nav file");
    fscanf(f, "%d\n", &goalCount);
    for (i = 0; i < goalCount; i++) {
        fscanf(f, "%d\n", &goals[i].kind);
        fscanf(f, "%d,%d,%d\n", &goals[i].at.x, &goals[i].at.y, &goals[i].at.z);
        n = fgetc(f);
        ungetc(n, f);
        if (n == '!') {
            fgets(s, 256, f);
            fscanf(f, "%d,%d\n", &goals[i].priority, &goals[i].time);
        } else {
            goals[i].priority = 1;
            goals[i].time = 0;
        }
        n = fgetc(f);
        ungetc(n, f);
        if (n == '@') {
            fgets(s, 256, f);
            fscanf(f, "%s\n", goals[i].doneSound);
            fgets(s, 256, f);
        } else {
            strcpy(goals[i].doneSound, "null");
            strcpy(goals[i].doneText, "null");
        }
        n = fgetc(f);
        ungetc(n, f);
        if (n == ';') {
            fgets(s, 256, f);
            fscanf(f, "%s\n", goals[i].nearSound);
        } else
            strcpy(goals[i].nearSound, "null");
        goals[i].done = 0;
        height = heightBelow(goals[i].at.z, goals[i].at.x, goals[i].at.y);
        if (goals[i].at.y < height)
            goals[i].at.y = height;
        fgets(s, 256, f);
        strncpy(goals[i].name, s, 79);
        n = strlen(goals[i].name);
        if (n > 0)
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
        case GOAL_BOSS:
            fscanf(f, "%d\n", &n);
            goals[i].goal.count = n;
            fscanf(f, "%s\n", (char *)goals[i].goal.list);
            fgets(s, 256, f);
            n = getc(f);
            ungetc(n, f);
            if (n == '!') {
                fgets(s, 256, f);
                fscanf(f, "%d\n", &goals[i].goal.guardCount);
                for (n = 0; n < goals[i].goal.guardCount; n++)
                    fscanf(f, "%d\n", &goals[i].goal.guards[n]);
            } else {
                goals[i].goal.guardCount = 0;
                for (n = 0; n < goals[i].goal.guardCount; n++)
                    goals[i].goal.guards[n] = 0;
            }
            goals[i].at.x = enemies[n].at.x;
            goals[i].at.y = enemies[n].at.y;
            goals[i].at.z = enemies[n].at.z;
            break;
        case GOAL_START:
            fscanf(f, "%d,%d,%d\n", &goals[i].goal.count, &goals[i].goal.list[0], &goals[i].goal.list[1]);
            break;
        case GOAL_WARP:
            fscanf(f, "%d,%d,%d\n", &goals[i].goal.count, &goals[i].goal.list[0], &goals[i].goal.list[1]);
            fscanf(f, "%s\n", (char *)&goals[i].goal.list[2]);
            break;
        case GOAL_BEACON:
            goals[i].goal.count = getTime();
            break;
        case GOAL_ESCORT:
            fscanf(f, "%d\n", &goals[i].goal.count);
            break;
        case GOAL_MESSAGE_POD:
            fscanf(f, "%d\n", &goals[i].goal.count);
            break;
        case GOAL_DUEL:
            fscanf(f, "%d\n", &goals[i].goal.count);
            break;
        case GOAL_TUNNEL:
        case GOAL_CHECKPOINT:
        case GOAL_JUMP_ZONE:
        case GOAL_EXIT:
        case GOAL_SYNC_POINT:
        case GOAL_DROP_BEACON:
        case GOAL_END:
            break;
        default:
            error("Bad nav type!");
            break;
        }
        n = fgetc(f);
        ungetc(n, f);
        if (n == '-')
            fgets(s, 256, f);
    }
    fclose(f);
    hasEnd = 0;
    for (i = 0; i < goalCount; i++)
        if (goals[i].kind == GOAL_END) {
            hasEnd = 1;
            break;
        }
    if (!hasEnd) {
        goals[goalCount].kind = GOAL_END;
        goals[goalCount].priority = 1;
        goals[goalCount].done = 0;
        goalCount++;
    }
    for (i = 0; i < goalCount - 1; i++)
        if (goals[i].kind == GOAL_EXIT && goals[i + 1].kind != GOAL_SYNC_POINT) {
            goalCount++;
            if (goalCount >= 50)
                error("loadNav: not enough navs allocated");
            for (j = goalCount - 1; j > i + 1; j--)
                goals[j] = goals[j - 1];
            memset(&goals[i + 1], 0, sizeof(PLACETOGO));
            goals[i + 1].kind = GOAL_SYNC_POINT;
            strcpy(goals[i + 1].name, "Sync point: auto added");
        }
    for (i = 1; i < goalCount; i++)
        switch (goals[i].kind) {
        case GOAL_TUNNEL:
        case GOAL_JUMP_ZONE:
        case GOAL_EXIT:
            if (goals[i - 1].kind != GOAL_SYNC_POINT) {
                goalCount++;
                if (goalCount >= 50)
                    error("loadNav: not enough navs allocated");
                for (j = goalCount - 1; j > i; j--)
                    goals[j] = goals[j - 1];
                memset(&goals[i], 0, sizeof(PLACETOGO));
                goals[i].kind = GOAL_SYNC_POINT;
                strcpy(goals[i].name, "Sync point: auto added");
            }
            break;
        }
    currentGoal = 0;
    srand(getTime());
    for (i = 0; i < goalCount; i++)
        if (goals[i].priority == 1 && goals[i].kind <= GOAL_END) {
            roll = rand() * (1.0f / RAND_MAX) * 100.0;
            if (roll > 33.0f)
                goals[i].done = 1;
        }
    if (goals[0].kind == GOAL_START) {
        ship.at.x = goals[0].at.x;
        ship.at.y = goals[0].at.y;
        ship.at.z = goals[0].at.z;
        ship.at.y = heightBelow(ship.at.z, ship.at.x, ship.at.y) + 0x100000;
        ship.pitch = goals[0].goal.count;
        ship.bank = goals[0].goal.list[0];
        ship.heading = goals[0].goal.list[1];
        currentGoal = 1;
        goals[0].done = 1;
    } else {
        ship.at.x = 0;
        ship.at.z = 0;
        ship.at.y = groundHeight(0, 0) + 0x100000;
        ship.pitch = 0;
        ship.bank = 0;
        ship.heading = 0;
    }
    setShipMatrix();
}

void saveNav(char *name)
{
    int j, ground, i;
    FILE *f;

    f = openFile("data", name, "wt");
    if (!f)
        error("Unable to open nav file write");
    fprintf(f, "%d\n", goalCount);
    for (i = 0; i < goalCount; i++) {
        fprintf(f, "%d\n", goals[i].kind);
        fprintf(f, "%d,%d,%d\n", goals[i].at.x, goals[i].at.y, goals[i].at.z);
        fprintf(f, "!priority,time\n");
        fprintf(f, "%d,%d\n", goals[i].priority, goals[i].time);
        fprintf(f, "@Completion sound & completion text (%d chars max)\n", 39);
        if (!goals[i].doneSound[0])
            fprintf(f, "%s\n", "null");
        else
            fprintf(f, "%s\n", goals[i].doneSound);
        fprintf(f, "%s\n", "null: line ignored");
        fprintf(f, "; Proximity Sound file\n");
        if (!goals[i].nearSound[0])
            fprintf(f, "%s\n", "null");
        else
            fprintf(f, "%s\n", goals[i].nearSound);
        ground = groundHeight(goals[i].at.z, goals[i].at.x);
        if (ground > goals[i].at.y)
            goals[i].at.y = ground;
        fprintf(f, "%s\n", goals[i].name);
        switch (goals[i].kind) {
        case GOAL_TARGET:
            fprintf(f, "%d\n", goals[i].goal.count);
            for (j = 0; j < goals[i].goal.count; j++)
                fprintf(f, "%d\n", goals[i].goal.list[j]);
            break;
        case GOAL_TUNNEL:
            break;
        case GOAL_CHECKPOINT:
            break;
        case GOAL_JUMP_ZONE:
            break;
        case GOAL_EXIT:
            break;
        case GOAL_BOSS:
            fprintf(f, "%d\n", goals[i].goal.count);
            fprintf(f, "%s\n", (char *)goals[i].goal.list);
            fprintf(f, ";place4\n");
            fprintf(f, "!NewH\n");
            fprintf(f, "%d\n", goals[i].goal.guardCount);
            for (j = 0; j < goals[i].goal.guardCount; j++)
                fprintf(f, "%d\n", goals[i].goal.guards[j]);
            break;
        case GOAL_START:
            fprintf(f, "%d,%d,%d\n", goals[i].goal.count, goals[i].goal.list[0], goals[i].goal.list[1]);
            break;
        case GOAL_WARP:
            fprintf(f, "%d,%d,%d\n", goals[i].goal.count, goals[i].goal.list[0], goals[i].goal.list[1]);
            fprintf(f, "%s\n", (char *)&goals[i].goal.list[2]);
            break;
        case GOAL_ESCORT:
            fprintf(f, "%d\n", goals[i].goal.count);
            break;
        case GOAL_MESSAGE_POD:
            fprintf(f, "%d\n", goals[i].goal.count);
            break;
        case GOAL_DUEL:
            fprintf(f, "%d\n", goals[i].goal.count);
            break;
        }
        fprintf(f, "-------------------------------------------------\n");
    }
    fclose(f);
    currentGoal = 0;
}

/* The next goal to do; a sync point holds everything back that is before it */
void stepToNextGoal(void)
{
    int i, n = 0, again;

    if (goals[currentGoal].time > 0)
        return;
    currentGoal++;
    if (currentGoal >= goalCount)
        currentGoal = 0;
    do {
        if (goals[currentGoal].done) {
            currentGoal++;
            if (currentGoal >= goalCount)
                currentGoal = 0;
        }
        switch (goals[currentGoal].kind) {
        case GOAL_SYNC_POINT:
            if (!goals[currentGoal].done) {
                for (i = 0; i < goalCount; i++)
                    if (goals[i].kind == GOAL_END) {
                        currentGoal = i + 1;
                        break;
                    }
                if (currentGoal >= goalCount)
                    currentGoal = 0;
                if (goals[currentGoal].kind != GOAL_BEACON && goals[currentGoal].kind != GOAL_WARP)
                    for (i = 0; i < currentGoal; i++)
                        if (!goals[i].priority && !goals[i].done) {
                            currentGoal = i;
                            break;
                        }
            }
            break;
        case GOAL_END:
            currentGoal++;
            if (currentGoal >= goalCount)
                currentGoal = 0;
            break;
        case GOAL_PLAYER:
            if (!playerIsAlive()) {
                currentGoal++;
                if (currentGoal >= goalCount)
                    currentGoal = 0;
            }
            break;
        }
        n++;
        if (!netGame)
            again = goals[currentGoal].done && goalCount > n;
        else
            again = !playerIsAlive() && goalCount > n;
    } while (again);
    if (goalCount == n)
        currentGoal = 0;
}

/* In a net game a goal may be another player: is he there? A beacon always is */
int playerIsAlive(void)
{
    int alive;

    if (currentGoal != playerNumber && remotes[currentGoal].shield > 0)
        alive = 1;
    else
        alive = goals[currentGoal].kind == GOAL_BEACON;
    return alive;
}

void nextGoal(void)
{
    VEC at;
    GOAL *goal;
    int i;

    if (goals[currentGoal].kind != GOAL_BEACON)
        goals[currentGoal].done = 1;
    goals[currentGoal].time = 0;
    resetSpawner();
    for (i = 0; i < goalCount; i++) {
        if (!goals[i].priority && !goals[i].done && goals[i].kind != GOAL_SYNC_POINT)
            break;
        if (!goals[i].done && goals[i].kind == GOAL_SYNC_POINT) {
            goals[i].done = 1;
            startGoalQuakes(i);
            break;
        }
    }
    stepToNextGoal();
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
        playSFXPan("warning.wav", 4, &at);
        displayMessage("Mission Goal Ahead!", 65536);
    }
    if (goals[currentGoal].kind == GOAL_JUMP_ZONE) {
        if (currentGoal % 2)
            sayPhrase(87, 0);
        else
            sayPhrase(88, 0);
    }
}

void stepToLastGoal(void)
{
    int n = 0, found = 0, kind, i;

    if (goals[currentGoal].time > 0)
        return;
    currentGoal--;
    if (currentGoal < 0)
        currentGoal = goalCount - 1;
    do {
        kind = goals[currentGoal].kind;
        switch (kind) {
        case GOAL_START:
            currentGoal--;
            if (currentGoal < 0)
                currentGoal = goalCount - 1;
            break;
        case GOAL_SYNC_POINT:
            if (goals[currentGoal].done) {
                for (i = currentGoal; i > 0; i--)
                    if (goals[i].priority == 1 && !goals[i].done)
                        break;
                currentGoal = i;
            } else {
                currentGoal--;
                if (currentGoal < 0)
                    currentGoal = goalCount - 1;
            }
            break;
        case GOAL_END:
            for (currentGoal = 0; currentGoal < goalCount; currentGoal++)
                if ((goals[currentGoal].kind == GOAL_SYNC_POINT || goals[currentGoal].kind == GOAL_JUMP_ZONE || goals[currentGoal].kind == GOAL_END)
                    && !goals[currentGoal].done)
                    break;
            if (goals[currentGoal].kind == GOAL_END)
                currentGoal--;
            break;
        case GOAL_BEACON:
            found = 1;
            break;
        case GOAL_PLAYER:
            if (!playerIsAlive()) {
                currentGoal--;
                if (currentGoal < 0)
                    currentGoal = goalCount - 1;
            }
            break;
        default:
            if (goals[currentGoal].done) {
                currentGoal--;
                if (currentGoal < 0)
                    currentGoal = goalCount - 1;
            } else
                found = 1;
            break;
        }
        n++;
        if (netGame)
            found = playerIsAlive();
    } while (!found && goalCount > n);
    if (goalCount == n)
        currentGoal = 0;
}

int countBeacons(void)
{
    int i, n = 0;

    for (i = 0; i < goalCount; i++)
        if (goals[i].kind == GOAL_BEACON)
            n++;
    return n;
}

void processNav(void)
{
    PLACETOGO *place;
    ENEMY *enemy;
    GOAL *goal;
    VEC at;
    BODY body;
    float x, y, z, away;
    unsigned j, count, oldest;
    int i, n, boss, target, heading, under, was, all, now, hereX, hereY, hereZ;

    if (weapons[currentWeapon].ammo == -1)
        sprintf(weaponText, "%s", weaponNames[currentWeapon]);
    else
        sprintf(weaponText, "%s", weaponNames[currentWeapon], weapons[currentWeapon].ammo);
    place = &goals[currentGoal];
    if (keys[49] && developerFlag) {
        keys[49] = 0;
        ship.at.x = place->at.x;
        ship.at.y = place->at.y;
        ship.at.z = place->at.z;
        if (place->kind == GOAL_TARGET || place->kind == GOAL_BOSS) {
            startGoalQuakes(currentGoal);
            nextGoal();
            place = &goals[currentGoal];
        }
    }
    if (keys[keyBeacon] && !typingMessage) {
        keys[keyBeacon] = 0;
        n = count = goalCount;
        oldest = 0xffffffff;
        if (countBeacons() >= 10)
            for (j = 0; j < count; j++)
                if (goals[j].kind == GOAL_BEACON && goals[j].goal.count < oldest) {
                    oldest = goals[j].goal.count;
                    n = j;
                }
        now = getTime();
        goals[n].kind = GOAL_BEACON;
        goals[n].at.x = ship.at.x;
        goals[n].at.y = ship.at.y;
        goals[n].at.z = ship.at.z;
        goals[n].goal.count = now;
        sprintf(goals[n].name, "Beacon");
        goals[n].priority = 1;
        goals[n].time = 0;
        goals[n].done = 0;
        if (goals[currentGoal].kind != GOAL_DROP_BEACON)
            sayPhrase(94, 0);
        else
            displayMessage("Beacon launched", 65536);
        if (goalCount == n)
            goalCount++;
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
            sayFile(place->doneSound);
            startGoalQuakes(currentGoal);
            nextGoal();
        } else {
            at.x = enemies[target].at.x;
            at.y = enemies[target].at.y;
            at.z = enemies[target].at.z;
        }
        break;
    case GOAL_TUNNEL:
    case GOAL_EXIT:
        at.x = place->at.x;
        at.y = place->at.y;
        at.z = place->at.z;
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
                strcpy(currentLevel.files[8], previousMusic);
                if (redbookFlag && !playCdTrack(currentLevel.cdTrack))
                    loadMod(currentLevel.files[8]);
                startMusic();
            }
            body.at.x = enemies[boss].at.x;
            body.at.y = enemies[boss].at.y;
            body.at.z = enemies[boss].at.z;
            bigExplosion(&body.at, enemyTypes[enemies[boss].type].hitRadius);
            sayFile(place->doneSound);
            startGoalQuakes(currentGoal);
            nextGoal();
        } else {
            at.x = enemies[boss].at.x;
            at.y = enemies[boss].at.y;
            at.z = enemies[boss].at.z;
            sprintf(goalText, "Guardian: %d%%", mulDiv(enemies[boss].health, 100, enemies[boss].startHealth));
        }
        break;
    case GOAL_SYNC_POINT:
        nextGoal();
        break;
    case GOAL_DROP_BEACON:                 /* a beacon must be dropped here, above or below the ground */
        at.x = place->at.x;
        at.y = place->at.y;
        at.z = place->at.z;
        hereX = goals[currentGoal].at.x;
        hereZ = goals[currentGoal].at.z;
        hereY = goals[currentGoal].at.y;
        under = hereY >= 0 ? 0 : 2;
        for (j = 0; j < goalCount; j++)
            if (goals[j].kind == GOAL_BEACON) {
                int beaconX = goals[j].at.x, beaconY = goals[j].at.y, beaconZ = goals[j].at.z;

                if ((beaconY >= 0 ? 0 : 2) == under && abs(DELTA(beaconX, hereX)) < 0x80000
                    && abs(DELTA(beaconZ, hereZ)) < 0x80000) {
                    sayFile(place->doneSound);
                    nextGoal();
                    break;
                }
            }
        break;
    case GOAL_WARP:
        at.x = place->at.x;
        at.y = place->at.y;
        at.z = place->at.z;
        break;
    case GOAL_ESCORT:
        enemy = &enemies[goals[currentGoal].goal.count];
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        break;
    case GOAL_MESSAGE_POD:
        at.x = powerUps[goals[currentGoal].goal.count].at.x;
        at.y = powerUps[goals[currentGoal].goal.count].at.y;
        at.z = powerUps[goals[currentGoal].goal.count].at.z;
        break;
    case GOAL_DUEL:
        enemy = &enemies[goals[currentGoal].goal.count];
        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        break;
    case GOAL_PLAYER:
        at.x = remotes[currentGoal].at[0];
        at.y = remotes[currentGoal].at[1];
        at.z = remotes[currentGoal].at[2];
        break;
    default:
        at.x = place->at.x;
        at.y = place->at.y;
        at.z = place->at.z;
        break;
    }
    x = DELTA(ship.at.x, at.x);
    y = DELTA(ship.at.y, at.y);
    z = DELTA(ship.at.z, at.z);
    heading = atan2(x, z) * 32768.0 / PI;
    away = sqrt(x * x + z * z);
    penColor = 16;
    if (away < 60 * 65536)
        penColor = 31;
    if (!netGame || currentGoal >= playerCount
        || !(place->kind == GOAL_PLAYER && players[currentGoal].flags & 2) && playerCount > 1) {
        goalHeading = heading - ship.heading & 65535;
        goalDistance = away * (1 / 65536.0);
    }
    if (place->kind == GOAL_JUMP_ZONE && away < 15 * 65536 && ship.at.y > place->at.y && place->at.y + 0x140000 > ship.at.y)
        levelFinished = 1;
    if (away < 80 * 65536) {
        if (place->nearSound[0])
            sayFile(place->nearSound);
        place->nearSound[0] = 0;
    }
    switch (place->kind) {
    case GOAL_CHECKPOINT:
        if (away < 40 * 65536) {
            displayMessage("Checkpoint", 65536);
            startGoalQuakes(currentGoal);
            sayFile(place->doneSound);
            nextGoal();
        }
        break;
    case GOAL_TUNNEL:
        if (away < 40 * 65536 && ship.at.y < 0) {
            displayMessage("Enter Tunnel", 65536);
            startGoalQuakes(currentGoal);
            sayFile(place->doneSound);
            nextGoal();
        }
        break;
    case GOAL_EXIT:
        if (away < 40 * 65536 && ship.at.y > 0) {
            displayMessage("Exit Tunnel", 65536);
            startGoalQuakes(currentGoal);
            sayFile(place->doneSound);
            nextGoal();
        }
        break;
    case GOAL_WARP:                /* to another place at once */
        if (away < 30 * 65536) {
            sayFile(place->doneSound);
            startGoalQuakes(currentGoal);
            ship.at.x = goals[currentGoal].goal.count;
            ship.at.y = goals[currentGoal].goal.list[0];
            ship.at.z = goals[currentGoal].goal.list[1];
            ship.at.y = heightBelow(ship.at.z, ship.at.x, ship.at.y) + 0x100000;
        }
        break;
    case GOAL_BEACON:
        if (away < 40 * 65536 && abs((int)y) < 0x140000) {
            sayPhrase(60, 0);
            nextGoal();
        }
        break;
    case GOAL_ESCORT:
        if (enemy->health <= 0) {
            startGoalQuakes(currentGoal);
            sayFile(place->doneSound);
            nextGoal();
        }
        break;
    case GOAL_MESSAGE_POD:
        if (place->done) {
            startGoalQuakes(currentGoal);
            nextGoal();
        }
        break;
    case GOAL_DUEL:
        if (enemy->health <= 0) {
            startGoalQuakes(currentGoal);
            sayFile(place->doneSound);
            if (shield > 0)
                levelFinished = 1;
        }
        break;
    }
    all = 1;
    for (i = 0; i < 50; i++) {
        if (goals[i].kind == GOAL_END)
            break;
        if (!goals[i].done && !goals[i].priority)
            all = 0;
    }
    if (all)
        allGoalsDone = 1;
    switch (place->kind) {
    case GOAL_TARGET:
    case GOAL_DUEL:
        sprintf(goalText, "Destroy Target");
        break;
    case GOAL_TUNNEL:
        sprintf(goalText, "Enter Tunnel");
        break;
    case GOAL_EXIT:
        sprintf(goalText, "Exit Tunnel");
        break;
    case GOAL_CHECKPOINT:
        sprintf(goalText, "Fly to Checkpoint");
        break;
    case GOAL_JUMP_ZONE:
        sprintf(goalText, "Fly to Jump Zone");
        break;
    case GOAL_BOSS:
        break;
    case GOAL_ESCORT:
        sprintf(goalText, "Escort Ship");
        break;
    case GOAL_MESSAGE_POD:
        sprintf(goalText, "Pick up Message Pod");
        break;
    }
    if (goals[currentGoal].time) {
        int *time = &goals[currentGoal].time;

        was = *time;
        *time -= frameTime;
        if (was > 20 << 16 && goals[currentGoal].time <= 20 << 16)
            sayFile("20-sec.wav");
        else if (was > 10 << 16 && goals[currentGoal].time <= 10 << 16)
            sayPhrase(161, 0);
        else if (was > 9 << 16 && goals[currentGoal].time <= 9 << 16)
            sayPhrase(162, 0);
        else if (was > 8 << 16 && goals[currentGoal].time <= 8 << 16)
            sayPhrase(163, 0);
        else if (was > 7 << 16 && goals[currentGoal].time <= 7 << 16)
            sayPhrase(164, 0);
        else if (was > 6 << 16 && goals[currentGoal].time <= 6 << 16)
            sayPhrase(165, 0);
        else if (was > 5 << 16 && goals[currentGoal].time <= 5 << 16)
            sayPhrase(166, 0);
        else if (was > 4 << 16 && goals[currentGoal].time <= 4 << 16)
            sayPhrase(167, 0);
        else if (was > 3 << 16 && goals[currentGoal].time <= 3 << 16)
            sayPhrase(168, 0);
        else if (was > 2 << 16 && goals[currentGoal].time <= 2 << 16)
            sayPhrase(169, 0);
        else if (was > 1 << 16 && goals[currentGoal].time <= 1 << 16)
            sayPhrase(170, 0);
        if (goals[currentGoal].time <= 0) {
            missionLost = 1;
            goals[currentGoal].time = 0;
        }
    }
}
/* The square around what the goal is about */
void markGoal(void)
{
    int target, i;
    GOAL *goal;

    switch (goals[currentGoal].kind) {
    case GOAL_TARGET:
        goal = &goals[currentGoal].goal;
        target = -1;
        for (i = 0; i < goal->count; i++)
            if (enemies[goal->list[i]].health > 0 && enemies[goal->list[i]].state != 301) {
                target = goal->list[i];
                break;
            }
        if (target != -1) {
            ENEMY *enemy;
            ENEMYTYPE *type;

            enemy = &enemies[target];
            type = &enemyTypes[enemy->type];
            markEnemy(enemy, type, 143, 1, 20);
        }
        break;
    case GOAL_ESCORT: {
        ENEMY *enemy;
        ENEMYTYPE *type;

        enemy = &enemies[goals[currentGoal].goal.count];
        type = &enemyTypes[enemy->type];
        markEnemy(enemy, type, shadeColor(2, 0x6000) & 255, 1, 20);
        break;
    }
    case 14: {
        ENEMY *enemy;
        ENEMYTYPE *type;

        enemy = &enemies[goals[currentGoal].goal.count];
        type = &enemyTypes[enemy->type];
        markEnemy(enemy, type, 143, 1, 20);
        break;
    }
    case 15:
        if (currentGoal < playerCount && !(players[currentGoal].flags & 2) && goalDistance <= 100
            && remotes[currentGoal].shield > 0)
            markPlayer(currentGoal, 143, 0, 20, 0, 1);
        break;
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

int naviCompOn, naviCompStep, lettersShown, naviCompClock, beepPhase, runningLight;
extern int developerFlag, deadTime, shipFalling;
void breakText(char *text, int width, char *to);
int textWidth(char *text);

/* The window of the NaviComp opens in six steps from its lower edge up. Its places are those of a screen of 640 x 480 */
void placeNaviComp(int step)
{
    naviCompX = viewLeft + 3;
    if (step < 0)
        naviCompHeight = (step + 6) * 14;
    else if (step > 0)
        naviCompHeight = (6 - step) * 14;
    else
        naviCompHeight = 84;
    naviCompX = naviCompX * screenWidth / 640;
    naviCompY = screenHeight * 355 / 480;
    naviCompWidth = screenWidth * 212 / 640;
    naviCompHeight = screenHeight * naviCompHeight / 480;
}

/* What the level wants next: its name, the sector, and whether it is done. The letters come one after another */
void drawNaviComp(void)
{
    int time = frameTime;
    VEC at = { -1, -1, -1 };
    int right, top, left, bottom, i, x, lights, visible;
    int color3, color4, color1, color2;
    char place[16], text[256], broken[256];

    if (keys[keyNaviComp] && !typingMessage && !developerFlag) {
        keys[keyNaviComp] = 0;
        naviCompOn = 1 - naviCompOn;
        if (naviCompOn) {
            lettersShown = 0;
            naviCompClock = 0;
            beepPhase = 0;
            runningLight = 0;
            naviCompStep = -6;
            playSFXPan("scrn2u.wav", 4, &at);
        } else {
            naviCompStep = 1;
            playSFXPan("scrn2d.wav", 4, &at);
        }
    }
    if (keys[keyNavChoose] && !keys[42] && !keys[54] && frameTime) {
        keys[keyNavChoose] = 0;
        stepToNextGoal();
        naviCompClock = 0;
        lettersShown = 0;
        beepPhase = 0;
        time = 0;
    }
    if (keys[keyNavChoose] && (keys[42] || keys[54]) && frameTime) {
        keys[keyNavChoose] = 0;
        stepToLastGoal();
        naviCompClock = 0;
        lettersShown = 0;
        beepPhase = 0;
        time = 0;
    }
    visible = (naviCompOn || naviCompStep) && !lookHeading && !lookPitch && !shipFalling && !deadTime;
    if (!visible)
        return;
    if (naviCompStep < 0) {
        placeNaviComp(naviCompStep);
        left = naviCompX;
        bottom = naviCompY;
        right = left + naviCompWidth;
        top = bottom + (-6 - naviCompStep) * 14;
        drawBox(left, top, right, bottom, 0, nearestColor(80, 80, 80, 0, 255));
        drawBox(left + 1, top + 1, right - 1, bottom, 0, nearestColor(180, 180, 180, 0, 255));
        drawBox(left + 1, top + 2, right - 2, bottom, 0, nearestColor(120, 120, 120, 0, 255));
        naviCompStep++;
        return;
    }
    if (naviCompStep > 0) {
        placeNaviComp(naviCompStep);
        left = naviCompX;
        bottom = naviCompY;
        right = left + naviCompWidth;
        top = bottom + (naviCompStep - 6) * 14;
        drawBox(left, top, right, bottom, 0, nearestColor(80, 80, 80, 0, 255));
        drawBox(left + 1, top + 1, right - 1, bottom, 0, nearestColor(180, 180, 180, 0, 255));
        drawBox(left + 1, top + 2, right - 2, bottom, 0, nearestColor(120, 120, 120, 0, 255));
        naviCompStep++;
        if (naviCompStep >= 6)
            naviCompStep = 0;
        return;
    }
    placeNaviComp(naviCompStep);
    left = naviCompX;
    bottom = naviCompY;
    right = left + naviCompWidth;
    top = bottom - 84;
    drawBox(left, top, right, bottom, 0, nearestColor(80, 80, 80, 0, 255));
    drawBox(left + 1, top + 1, right - 1, bottom, 0, nearestColor(180, 180, 180, 0, 255));
    drawBox(left + 1, top + 2, right - 2, bottom, 0, nearestColor(120, 120, 120, 0, 255));
    lights = (right - left - 12) / 5 + 1;
    runningLight += 2;
    if (runningLight > lights)
        runningLight = 0;
    color1 = shadeColor(2, 0x8000) & 255;
    color2 = shadeColor(2, 0x6000) & 255;
    color3 = shadeColor(2, 0x4000) & 255;
    color4 = shadeColor(2, 0x2000) & 255;
    for (i = 0; i < lights; i++) {
        switch (abs(runningLight - i)) {
        default:
            drawBox(left + 4 + i * 5, top + 3, left + 6 + i * 5, top + 4, color4, color4);
            break;
        case 0:
            drawBox(left + 4 + i * 5, top + 3, left + 6 + i * 5, top + 4, color1, color1);
            break;
        case 1:
        case 2:
            drawBox(left + 4 + i * 5, top + 3, left + 6 + i * 5, top + 4, color2, color2);
            break;
        case 3:
        case 4:
            drawBox(left + 4 + i * 5, top + 3, left + 6 + i * 5, top + 4, color3, color3);
            break;
        }
    }
    x = computeGridX(goals[currentGoal].at.x);
    sprintf(place, "(%03d,%03d)", x, computeGridX(goals[currentGoal].at.z));
    textWidth(place);
    textWidth(" ");
    strcpy(text, "Objective:\n");
    broken[0] = 0;
    if (goals[currentGoal].name[0]) {
        x = right - 18;
        breakText(goals[currentGoal].name, x, broken);
        strcat(text, broken);
        strcat(text, "\n\n");
    }
    if (goals[currentGoal].kind != GOAL_PLAYER) {
        sprintf(text, "%sSector : %s\n", text, place);
        if (goals[currentGoal].kind != GOAL_BEACON) {
            if (goals[currentGoal].done)
                sprintf(text, "%sStatus : %s\n", text, "Complete");
            else
                sprintf(text, "%sStatus : %s\n", text, "Incomplete");
        }
    }
    if (strlen(text) > lettersShown) {
        if (!lettersShown && time)
            playSFXPan("text-2.wav", 4, &at);
        lettersShown = strlen(text);
        naviCompClock += time;
        if (naviCompClock <= 0x20000) {
            if (!naviCompClock)
                time = 1;
            else
                time = naviCompClock;
            lettersShown <<= 8;
            lettersShown = lettersShown / (0x200000 / time) >> 4;
            text[lettersShown] = 0;
        } else {
            lettersShown = strlen(text);
            naviCompClock = 0;
        }
        drawTextInside("Wait...", left + 6, bottom - 7, right - 6, bottom, 154);
    } else {
        naviCompClock += time;
        if (naviCompClock > 0x8000) {
            naviCompClock = 0;
            beepPhase = 1 - beepPhase;
            if (!goals[currentGoal].priority && !beepPhase && goals[currentGoal].time > 0)
                playSFXPan("beep.wav", 4, &at);
        }
    }
    drawTextInside(text, left + 6, top + 7, right - 6, bottom, 47);
}

void showNaviComp(void)
{
    drawNaviComp();
}

/* Nothing calls it */
void sayDoneSound(PLACETOGO *goal)
{
    sayFile(goal->doneSound);
}

/* Whether destroying the enemy is what the goal wants. With a list of enemies, any of them that lives will do */
int isGoalEnemy(ENEMY *enemy, ENEMYTYPE *type)
{
    GOAL *goal;
    int found, i, n;

    enemyPtrToIndex(enemy);
    switch (goals[currentGoal].kind) {
    case GOAL_TARGET:
        found = 0;
        goal = &goals[currentGoal].goal;
        for (i = 0, n = goal->count; i < n; i++)
            if (enemies[goal->list[i]].health > 0 && enemies[goal->list[i]].state != 301) {
                found = 1;
                break;
            }
        if (!found)
            return 0;
        break;
    case GOAL_BOSS:
        return 1;
    }
    return 1;
}

/* In a game over the network the goals are the players */
void setNetGoals(void)
{
    int i;

    currentGoal = (playerNumber + 1) % playerCount;
    for (i = 0; i < 8; i++) {
        goals[i].time = 0;
        goals[i].priority = 0;
        goals[i].kind = GOAL_PLAYER;
        strcpy(goals[i].name, players[i].name);
        goals[i].done = 0;
        if (i >= playerCount)
            goals[i].done = 1;
    }
    goalCount = 8;
}

/* Nothing calls it */
int neededGoalsDone(void)
{
    int i, all = 1;

    for (i = 0; i < 50; i++) {
        if (goals[i].kind == GOAL_END)
            break;
        if (!goals[i].done && !goals[i].priority)
            all = 0;
    }
    return all;
}

/* In a game over the network */
void placeAtRandomGoal(BODY *body)
{
    int n;

    srand(getTime());
    n = rand() % 8;
    body->at.x = goals[n].at.x;
    body->at.y = goals[n].at.y;
    body->at.z = goals[n].at.z;
    body->pitch = goals[n].goal.count;     /* a place to start from has its angles there */
    body->bank = goals[n].goal.list[0];
    body->heading = goals[n].goal.list[1];
}
