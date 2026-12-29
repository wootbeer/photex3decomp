#include "game.h"
#include "double.h"
int goalDistance, currentGoal;
/* declared by address */
extern int shipPitch, shipBank, shipHeading;
void addObjectToWorld();
void loadMod();
int playSFXPan();
void setShipMatrix();
void startMusic();
void resetSpawner();
void displayMessage();
int groundHeight();
void freeModel();

typedef struct { int limits[9], size, hitBox[3]; } BOX;
/* The list of a kind 0 begins where the name of the goal's music is */
typedef struct GOAL { int count, list[4], guardCount, guards[11]; } GOAL;
#define GOAL_MOD(goal) ((char *)(goal)->list)
#include "level.h"
extern LEVEL currentLevel;
BOX computeModelSize(int *);

typedef struct { VEC at; int pitch, bank, heading, type, health, showComplex, startHealth, logicPlaces[15], state, restOfEnemy[19]; } ENEMY;
BOX jumpPointBox;
int *jumpPointModel;
extern ENEMY *enemies;
extern struct { int models[2], hitRadius, restOfType[142]; } *enemyTypes;
extern struct { int ammo, guns; } weapons[24];
extern struct { int x, y, x2, y2, restOfSection[141]; } tunnelSections[];
extern int currentWeapon, levelKind, tunnelLength, developerFlag, levelFinished, penColor, goalBearing;
extern char keys[128];
extern char *weaponNames[];
void bigExplosion();
void initNav(), freeNav(), loadNav(), saveNav(), nextGoal(), processNav(), leaveTunnelGoal(),
    enterTunnelGoal(), createJumpPointModel();

typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;

/* What follows the name of a place depends on its kind */
struct PLACETOGO { VEC at; int kind; char name[80]; GOAL goal; } goals[32];
int goalCount;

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
    /* wording found by trying; the original's is not known */
    ENEMY *enemy;
    FILE *f;
    int i, ground, n, first;
    char s[80];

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
            n = first = goals[i].goal.list[0];
            ground = n * sizeof(ENEMY);
            enemy = enemies;
            enemy = (ENEMY *)((char *)enemy + ground);
            goals[i].at.x = enemy->at.x;
            goals[i].at.y = enemy->at.y;
            goals[i].at.z = enemy->at.z;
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
        ship.x = goals[0].at.x;
        ship.z = goals[0].at.z;
        ship.y = groundHeight(ship.z, ship.x) + 0x80000;
        shipPitch = goals[0].goal.count;
        shipBank = goals[0].goal.list[0];
        shipHeading = goals[0].goal.list[1];
        currentGoal = 1;
    } else {
        ship.x = 0;
        ship.z = 0;
        ship.y = groundHeight(0, 0) + 0x80000;
        shipPitch = 0;
        shipBank = 0;
        shipHeading = 0;
    }
    setShipMatrix();
}

void saveNav(char *name)
{
    FILE *f;
    int i, j, ground;
    struct PLACETOGO *place;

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
        place = &goals[i];
        fprintf(f, "%s\n", goals[i].name);
        switch (goals[i].kind) {
        case GOAL_TARGET:
            fprintf(f, "%d\n", goals[i].goal.count);
            for (j = 0; j < goals[i].goal.count; j++)
                fprintf(f, "%d\n", goals[i].goal.list[j]);
            break;
        case GOAL_TUNNEL:
            fprintf(f, "%s\n", (char *)&place->goal.count);
            fprintf(f, ";place1\n");
            break;
        case GOAL_EXIT:
            fprintf(f, ";place2\n");
            fprintf(f, ";place3\n");
            break;
        case GOAL_BOSS:
            fprintf(f, "%d\n", goals[i].goal.count);
            fprintf(f, "%s\n", (char *)place->goal.list);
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

char goalText[40];
char weaponText[40];
char previousMusic[20];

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
        at.x = ship.x;
        at.y = ship.y;
        at.z = ship.z;
        playSFXPan("warning.wav", 3, &at);
        displayMessage("Mission Goal Ahead!", 65536);
    }
}

/* What to do next, how away and in which direction it is */
void processNav(void)
{
    /* wording found by trying; the original's is not known: that i, k and d serve for several things, offset and base */
    int offset;
    int base;
    ENEMY *enemy;
    float awayY;
    int d;
    GOAL *goal;
    float awayX;
    ENEMY *guard;
    float awayZ;
    int heading;
    VEC at;
    float away;
    int i;
    int k;
    BODY body;
    GOAL *lastGoal;
    struct PLACETOGO *place;

    if (weapons[currentWeapon].ammo == -1)
        sprintf(weaponText, "%s", weaponNames[currentWeapon]);
    else
        sprintf(weaponText, "%s", weaponNames[currentWeapon], weapons[currentWeapon].ammo);
    if (levelKind == 1) {
        goalDistance = tunnelLength * 16 - ship.z / 65536;
        strcpy(goalText, "Exit Tunnel");
        goalBearing = -shipHeading + 0x8000;
        if (keys[49] && developerFlag) {
            keys[49] = 0;
            ship.x = tunnelSections[tunnelLength - 1].x2 << 8;
            ship.y = tunnelSections[tunnelLength - 1].y2 << 8;
            ship.z = tunnelLength << 20;
        }
        return;
    }
    place = &goals[currentGoal];
    if (keys[49] && developerFlag) {
        ship.x = place->at.x;
        ship.y = place->at.y;
        keys[49] = 0;
        ship.z = place->at.z;
        if (place->kind == GOAL_TARGET || place->kind == GOAL_BOSS) {
            nextGoal();
            place = &goals[currentGoal];
        }
    }
    switch (place->kind) {
    case GOAL_TARGET:
        k = -1;
        goal = &goals[currentGoal].goal;
        for (i = 0; i < goal->count; i++)
            if (enemies[goal->list[i]].health > 0 && enemies[goal->list[i]].state != 301) {
                k = goal->list[i];
                break;
            }
        if (k == -1) {
            nextGoal();
            if (goals[currentGoal].kind == GOAL_JUMP_ZONE)
                displayMessage("Mission Complete", 65536);
            else
                displayMessage("Target Destroyed", 65536);
        } else {
            offset = k * sizeof(ENEMY);
            base = (int)enemies;
            enemy = (ENEMY *)(offset + base);
            at.x = enemy->at.x;
            at.y = enemy->at.y;
            at.z = enemy->at.z;
        }
        break;
    case GOAL_BOSS:
        d = 0;
        lastGoal = &goals[currentGoal].goal;
        for (k = 0; k < lastGoal->guardCount; k++)
            if (enemies[lastGoal->guards[k]].health > 0) {
                d++;
                i = lastGoal->guards[k];
            }
        if (lastGoal->guardCount == 0 || d == 0)
            i = lastGoal->count;
        else
            enemies[lastGoal->count].health = enemies[lastGoal->count].startHealth;
        if (lastGoal->count == i && (enemies[i].health <= 0 || enemies[i].state == 301)) {
            nextGoal();
            displayMessage("Boss Destroyed", 65536);
            if (previousMusic[0]) {
                loadMod(strcpy(currentLevel.files[8], previousMusic));
                startMusic();
            }
            body.at.x = enemies[i].at.x;
            body.at.y = enemies[i].at.y;
            body.at.z = enemies[i].at.z;
            bigExplosion(&body.at, enemyTypes[enemies[i].type].hitRadius);
        } else {
            guard = &enemies[i];
            at.x = guard->at.x;
            at.y = guard->at.y;
            at.z = guard->at.z;
            sprintf(goalText, "Boss : %d%%", mulDiv(enemies[i].health, 100, enemies[i].startHealth));
        }
        break;
    case GOAL_TUNNEL:
    default:
        at.x = place->at.x;
        at.y = place->at.y;
        at.z = place->at.z;
        break;
    }
    awayX = k = DELTA(ship.x, at.x);
    d = DELTA(ship.y, at.y);
    awayY = d;
    d = DELTA(ship.z, at.z);
    awayZ = d;
    heading = atan2(k, awayZ) * 32768.0 / PI;
    if (place->kind == GOAL_TUNNEL)
        away = sqrt(awayX * awayX + awayY * awayY + awayZ * awayZ);
    else
        away = sqrt(awayX * awayX + awayZ * awayZ);
    penColor = 16;
    if (away < 60 * 65536)
        penColor = 31;
    k = heading - shipHeading & 65535;
    goalBearing = k;
    if (place->kind == GOAL_JUMP_ZONE && away < 15 * 65536)
        levelFinished = 1;
    if (place->kind == GOAL_CHECKPOINT && away < 40 * 65536) {
        nextGoal();
        displayMessage("Checkpoint", 65536);
    }
    if (currentGoal >= goalCount)
        levelFinished = 1;
    switch (place->kind) {
    case GOAL_TARGET:
        sprintf(goalText, "Destroy target");
        break;
    case GOAL_TUNNEL:
        sprintf(goalText, "Enter tunnel");
        break;
    case GOAL_CHECKPOINT:
        sprintf(goalText, "Fly to checkpoint");
        break;
    case GOAL_JUMP_ZONE:
        sprintf(goalText, "Jump out point");
        break;
    case GOAL_EXIT:
        sprintf(goalText, "Tunnel exit");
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
    BODY body;

    if (goals[currentGoal].kind == GOAL_JUMP_ZONE) {
        body.at.x = goals[currentGoal].at.x;
        body.at.z = goals[currentGoal].at.z;
        body.at.y = groundHeight(body.at.z, body.at.x);
        body.pitch = 0;
        body.bank = 0;
        body.heading = 0;
        addObjectToWorld(&body.at, jumpPointModel, jumpPointBox.size);
    }
}
