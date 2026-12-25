#include "game.h"
#include "double.h"
int goalDistance, currentGoal;
/* declared by address */
extern int shipPitch, shipBank, shipHeading;
void addObject();
void loadMod();
int playSoundAt();
void setShipMatrix();
void startMusic();
void resetSpawner();
void showMessage();
int groundHeight();
void freeModel();

typedef struct { int limits[9], size, hitBox[3]; } BOX;
/* The list of a kind 0 begins where the name of the goal's music is */
typedef struct GOAL { int count, list[4], count2, list2[11]; } GOAL;
#define GOAL_MOD(goal) ((char *)(goal)->list)
typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char story[5][40]; } LEVEL;
extern LEVEL currentLevel;
BOX measureModel(int *);

/* What follows the name of a place depends on its kind */
typedef struct { VEC at; int kind; char name[80]; int count, list[4], count2, list2[11]; } ORDER;

typedef struct { VEC at; int pitch, bank, heading, type, health, showComplex, startHealth, logicPlaces[15], state, restOfEnemy[19]; } ENEMY;
BOX jumpPointBox;
int *jumpPointModel;
extern ENEMY *enemies;
extern struct { int unknown[2], size, unknown0c[142]; } *enemyTypes;
extern struct { int have, guns; } weapons[24];
extern struct { int unknown[2], x, y, unknown10[141]; } tunnelSections[];
extern int currentWeapon, inTunnel, tunnelLength, developerFlag, levelFinished, penColor, goalBearing;
extern char keys[128];
extern char *weaponNames[];
void explodeBig();
void loadJumpPoint(), freeJumpPoint(), loadNav(), writeNav(), nextGoal(), checkGoal(), leaveTunnelGoal(),
    enterTunnelGoal(), addJumpPoint();

struct PLACE { VEC at; int kind, unknown10[20]; GOAL goal; } goals[32];
int goalCount;

void loadJumpPoint(void)
{
    jumpPointModel = loadModel("jump-pnt.bin");
    jumpPointBox = measureModel(jumpPointModel);
}

void freeJumpPoint(void)
{
    freeModel(jumpPointModel);
}

void loadNav(char *name)
{
    ENEMY *e;
    FILE *f;
    int h;
    char s[80];
    int i, n;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open nav file");
    fscanf(f, "%d\n", &goalCount);
    for (i = 0; i < goalCount; i++) {
        fscanf(f, "%d\n", &((ORDER *)goals)[i].kind);
        fscanf(f, "%d,%d,%d\n", &((ORDER *)goals)[i].at.x, &((ORDER *)goals)[i].at.y, &((ORDER *)goals)[i].at.z);
        h = groundHeight(((ORDER *)goals)[i].at.z, ((ORDER *)goals)[i].at.x);
        if (h > ((ORDER *)goals)[i].at.y)
            ((ORDER *)goals)[i].at.y = h;
        fgets(((ORDER *)goals)[i].name, 80, f);
        n = strlen(((ORDER *)goals)[i].name);
        if (n < 1)
            fatalError("Hose nav crlf");
        ((ORDER *)goals)[i].name[n - 1] = 0;
        switch (((ORDER *)goals)[i].kind) {
        case 0:
            fscanf(f, "%d\n", &((ORDER *)goals)[i].count);
            for (n = 0; n < ((ORDER *)goals)[i].count; n++)
                fscanf(f, "%d\n", &((ORDER *)goals)[i].list[n]);
            n = ((ORDER *)goals)[i].list[0];
            ((ORDER *)goals)[i].at.x = enemies[n].at.x;
            ((ORDER *)goals)[i].at.y = enemies[n].at.y;
            ((ORDER *)goals)[i].at.z = enemies[n].at.z;
            break;
        case 1:
            fscanf(f, "%s\n", (char *)&((ORDER *)goals)[i].count);
            fgets(s, 80, f);
            break;
        case 4:
            fgets(s, 80, f);
            fgets(s, 80, f);
            break;
        case 5:
            fscanf(f, "%d\n", &n);
            ((ORDER *)goals)[i].count = n;
            fscanf(f, "%s\n", (char *)((ORDER *)goals)[i].list);
            fgets(s, 80, f);
            n = getc(f);
            ungetc(n, f);
            if (n == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &((ORDER *)goals)[i].count2);
                for (n = 0; n < ((ORDER *)goals)[i].count2; n++)
                    fscanf(f, "%d\n", &((ORDER *)goals)[i].list2[n]);
            } else {
                ((ORDER *)goals)[i].count2 = 0;
                for (n = 0; n < ((ORDER *)goals)[i].count2; n++)
                    ((ORDER *)goals)[i].list2[n] = 0;
            }
            e = &enemies[n];
            ((ORDER *)goals)[i].at.x = e->at.x;
            ((ORDER *)goals)[i].at.y = e->at.y;
            ((ORDER *)goals)[i].at.z = e->at.z;
            break;
        case 6:
            fscanf(f, "%d,%d,%d\n", &((ORDER *)goals)[i].count, &((ORDER *)goals)[i].list[0], &((ORDER *)goals)[i].list[1]);
            break;
        }
    }
    fclose(f);
    currentGoal = 0;
    if (goals[0].kind == 6) {
        ship.x = goals[0].at.x;
        ship.z = goals[0].at.z;
        ship.y = groundHeight(ship.z, ship.x) + 0x80000;
        shipPitch = ((ORDER *)goals)[0].count;
        shipBank = ((ORDER *)goals)[0].list[0];
        shipHeading = ((ORDER *)goals)[0].list[1];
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

void writeNav(char *name)
{
    FILE *f;
    int i, j, h;
    ORDER *p;

    f = openFile("data", name, "wt");
    if (!f)
        fatalError("Unable to open nav file write");
    fprintf(f, "%d\n", goalCount);
    for (i = 0; i < goalCount; i++) {
        fprintf(f, "%d\n", goals[i].kind);
        fprintf(f, "%d,%d,%d\n", goals[i].at.x, goals[i].at.y, goals[i].at.z);
        h = groundHeight(goals[i].at.z, goals[i].at.x);
        if (h > goals[i].at.y)
            goals[i].at.y = h;
        p = (ORDER *)&goals[i];
        fprintf(f, "%s\n", (char *)goals[i].unknown10);
        switch (goals[i].kind) {
        case 0:
            fprintf(f, "%d\n", ((ORDER *)goals)[i].count);
            for (j = 0; j < ((ORDER *)goals)[i].count; j++)
                fprintf(f, "%d\n", ((ORDER *)goals)[i].list[j]);
            break;
        case 1:
            fprintf(f, "%s\n", (char *)&p->count);
            fprintf(f, ";place1\n");
            break;
        case 4:
            fprintf(f, ";place2\n");
            fprintf(f, ";place3\n");
            break;
        case 5:
            fprintf(f, "%d\n", ((ORDER *)goals)[i].count);
            fprintf(f, "%s\n", (char *)p->list);
            fprintf(f, ";place4\n");
            fprintf(f, "!NewH\n");
            fprintf(f, "%d\n", ((ORDER *)goals)[i].count2);
            for (j = 0; j < ((ORDER *)goals)[i].count2; j++)
                fprintf(f, "%d\n", ((ORDER *)goals)[i].list2[j]);
            break;
        case 6:
            fprintf(f, "%d,%d,%d\n", ((ORDER *)goals)[i].count, ((ORDER *)goals)[i].list[0], ((ORDER *)goals)[i].list[1]);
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
    GOAL *p;

    currentGoal++;
    resetSpawner();
    if (goals[currentGoal].kind == 5) {
        p = &goals[currentGoal].goal;
        if (strcmp(currentLevel.files[8], GOAL_MOD(p))) {
            strcpy(previousMusic, currentLevel.files[8]);
            strcpy(currentLevel.files[8], GOAL_MOD(p));
            loadMod(GOAL_MOD(p));
            startMusic();
        } else
            previousMusic[0] = 0;
        at.x = ship.x;
        at.y = ship.y;
        at.z = ship.z;
        playSoundAt("warning.wav", 3, &at);
        showMessage("Mission Goal Ahead!", 65536);
    }
}

/* What to do next, how away and in which direction it is */
void checkGoal(void)
{
    float fx;
    int n;
    struct { VEC at, turn; int unknown[10]; } o;
    float away;
    struct PLACE *p;
    VEC at;
    int health, target;
    float fy, fz;
    int d, dx;
    GOAL *goal;
    int i, heading;

    if (weapons[currentWeapon].have == -1)
        sprintf(weaponText, "%s", weaponNames[currentWeapon]);
    else
        sprintf(weaponText, "%s", weaponNames[currentWeapon], weapons[currentWeapon].have);
    if (inTunnel == 1) {
        goalDistance = tunnelLength * 16 - ship.z / 65536;
        strcpy(goalText, "Exit Tunnel");
        goalBearing = -shipHeading + 0x8000;
        if (keys[49] && developerFlag) {
            keys[49] = 0;
            ship.x = tunnelSections[tunnelLength - 1].x << 8;
            ship.y = tunnelSections[tunnelLength - 1].y << 8;
            ship.z = tunnelLength << 20;
        }
        return;
    }
    p = &goals[currentGoal];
    if (keys[49] && developerFlag) {
        ship.x = p->at.x;
        ship.y = p->at.y;
        keys[49] = 0;
        ship.z = p->at.z;
        if (p->kind == 0 || p->kind == 5) {
            nextGoal();
            p = &goals[currentGoal];
        }
    }
    switch (p->kind) {
    case 0:
        target = -1;
        goal = &goals[currentGoal].goal;
        for (i = 0; i < goal->count; i++)
            if (enemies[goal->list[i]].health > 0 && enemies[goal->list[i]].state != 301) {
                target = goal->list[i];
                break;
            }
        if (target == -1) {
            nextGoal();
            if (goals[currentGoal].kind == 3)
                showMessage("Mission Complete", 65536);
            else
                showMessage("Target Destroyed", 65536);
        } else {
            at.x = enemies[target].at.x;
            at.y = enemies[target].at.y;
            at.z = enemies[target].at.z;
        }
        break;
    case 5:
        n = 0;
        goal = &goals[currentGoal].goal;
        for (i = 0; i < goal->count2; i++)
            if (enemies[goal->list2[i]].health > 0) {
                n++;
                target = goal->list2[i];
            }
        if (goal->count2 == 0 || n == 0)
            target = goal->count;
        else {
            health = enemies[goal->count].startHealth;
            enemies[goal->count].health = health;
        }
        if (target == goal->count && (enemies[goal->count].health <= 0 || enemies[goal->count].state == 301)) {
            nextGoal();
            showMessage("Boss Destroyed", 65536);
            if (previousMusic[0]) {
                loadMod(strcpy(currentLevel.files[8], previousMusic));
                startMusic();
            }
            o.at.x = enemies[target].at.x;
            o.at.y = enemies[target].at.y;
            o.at.z = enemies[target].at.z;
            explodeBig(&o.at, enemyTypes[enemies[target].type].size);
        } else {
            at.x = enemies[target].at.x;
            at.y = enemies[target].at.y;
            at.z = enemies[target].at.z;
            sprintf(goalText, "Boss : %d%%", mulDiv(enemies[target].health, 100, enemies[target].startHealth));
        }
        break;
    case 1:
    default:
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        break;
    }
    dx = DELTA(ship.x, at.x);
    fx = dx;
    d = DELTA(ship.y, at.y);
    fy = d;
    d = DELTA(ship.z, at.z);
    fz = d;
    heading = atan2(dx, d) * 32768.0 / PI;
    if (p->kind == 1)
        away = sqrt(fx * fx + fy * fy + fz * fz);
    else
        away = sqrt(fx * fx + fz * fz);
    penColor = 16;
    if (away < 60 * 65536)
        penColor = 31;
    goalBearing = heading - shipHeading & 65535;
    if (p->kind == 3 && away < 15 * 65536)
        levelFinished = 1;
    if (p->kind == 2 && away < 40 * 65536) {
        nextGoal();
        showMessage("Checkpoint", 65536);
    }
    if (currentGoal >= goalCount)
        levelFinished = 1;
    switch (p->kind) {
    case 0:
        sprintf(goalText, "Destroy target");
        break;
    case 1:
        sprintf(goalText, "Enter tunnel");
        break;
    case 2:
        sprintf(goalText, "Fly to checkpoint");
        break;
    case 3:
        sprintf(goalText, "Jump out point");
        break;
    case 4:
        sprintf(goalText, "Tunnel exit");
        break;
    case 5:
        break;
    }
    goalDistance = away * (1 / 65536.0);
}

void leaveTunnelGoal(void)
{
    if (goals[currentGoal].kind == 4)
        nextGoal();
}

void enterTunnelGoal(char *name)
{
    int i;

    for (i = 0; i < goalCount; i++)
        if (goals[i].kind == 1 && strcmp((char *)&goals[i].goal, name) == 0) {
            currentGoal = i + 1;
            return;
        }
}

/* The way to a jump point */
void addJumpPoint(void)
{
    struct { VEC at, turn; int unknown[10]; } o;

    if (goals[currentGoal].kind == 3) {
        o.at.x = goals[currentGoal].at.x;
        o.at.z = goals[currentGoal].at.z;
        o.at.y = groundHeight(o.at.z, o.at.x);
        o.turn.x = 0;
        o.turn.y = 0;
        o.turn.z = 0;
        addObject(&o.at, jumpPointModel, jumpPointBox.size);
    }
}
