#include "game.h"

/* declared by address */
extern int D_1065b8, D_1065e0, D_1065f8, D_7cb10, D_7cb14, D_7cb18;
void addObject();
void loadMod();
int playSoundAt();
void sub_12570();
void sub_20100();
void sub_23de0();
void sub_2cbe0();
int sub_3c940();
void sub_40550();

typedef struct { int unknown[13]; } BOX;
extern BOX D_1065bc;
/* The list of a kind 0 begins where the name of the goal's music is */
typedef struct GOAL { int count, list[4], count2, list2[11]; } GOAL;
#define GOAL_MOD(goal) ((char *)(goal)->list)
extern struct PLACE { VEC at; int kind, unknown10[20]; GOAL goal; } D_105124[];
extern char D_1065a4[20], D_e36b0[40];
extern int *D_1065f0;
BOX readModelVertices(int *);

/* What follows the name of a place depends on its kind */
typedef struct { VEC at; int kind; char name[80]; int count, list[4], count2, list2[11]; } ORDER;

typedef struct { VEC at; int pitch, bank, heading, type, health, unknown20, full, unknown28[15], state, unknown68[19]; } ENEMY;
extern ENEMY *D_68158;
extern struct { int unknown[2], size, unknown0c[142]; } *D_68154;
extern struct { int have, unknown; } D_a7a10[23];
extern struct { int unknown[2], x, y, unknown10[141]; } D_f2d34[];
extern int D_ad970, D_64d48, D_64d60, D_64cf0, D_64d34, D_7cfb8, D_7cee8, D_1065f4;
extern unsigned char D_7ce75;
extern char *D_67890[], D_1050d4[], D_1050fc[];
void sub_1cb00();

void loadJumpPoint(void)
{
    D_1065f0 = loadModel("jump-pnt.bin");
    D_1065bc = readModelVertices(D_1065f0);
}

void sub_3ea90(void)
{
    sub_40550(D_1065f0);
}

void loadNav(char *name)
{
    char s[80];
    int i, n, h;
    FILE *f;

    f = openFile("data", name, "rt");
    if (!f)
        fatalError("Unable to open nav file");
    fscanf(f, "%d\n", &D_1065b8);
    for (i = 0; i < D_1065b8; i++) {
        fscanf(f, "%d\n", &((ORDER *)D_105124)[i].kind);
        fscanf(f, "%d,%d,%d\n", &((ORDER *)D_105124)[i].at.x, &((ORDER *)D_105124)[i].at.y, &((ORDER *)D_105124)[i].at.z);
        h = sub_3c940(((ORDER *)D_105124)[i].at.z, ((ORDER *)D_105124)[i].at.x);
        if (h > ((ORDER *)D_105124)[i].at.y)
            ((ORDER *)D_105124)[i].at.y = h;
        fgets(((ORDER *)D_105124)[i].name, 80, f);
        n = strlen(((ORDER *)D_105124)[i].name);
        if (n < 1)
            fatalError("Hose nav crlf");
        ((ORDER *)D_105124)[i].name[n - 1] = 0;
        switch (((ORDER *)D_105124)[i].kind) {
        case 0:
            fscanf(f, "%d\n", &((ORDER *)D_105124)[i].count);
            for (n = 0; n < ((ORDER *)D_105124)[i].count; n++)
                fscanf(f, "%d\n", &((ORDER *)D_105124)[i].list[n]);
            n = ((ORDER *)D_105124)[i].list[0];
            ((ORDER *)D_105124)[i].at.x = D_68158[n].at.x;
            ((ORDER *)D_105124)[i].at.y = D_68158[n].at.y;
            ((ORDER *)D_105124)[i].at.z = D_68158[n].at.z;
            break;
        case 1:
            fscanf(f, "%s\n", (char *)&((ORDER *)D_105124)[i].count);
            fgets(s, 80, f);
            break;
        case 4:
            fgets(s, 80, f);
            fgets(s, 80, f);
            break;
        case 5:
            fscanf(f, "%d\n", &n);
            ((ORDER *)D_105124)[i].count = n;
            fscanf(f, "%s\n", (char *)((ORDER *)D_105124)[i].list);
            fgets(s, 80, f);
            n = getc(f);
            ungetc(n, f);
            if (n == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &((ORDER *)D_105124)[i].count2);
                for (n = 0; n < ((ORDER *)D_105124)[i].count2; n++)
                    fscanf(f, "%d\n", &((ORDER *)D_105124)[i].list2[n]);
            } else {
                ((ORDER *)D_105124)[i].count2 = 0;
                for (n = 0; n < ((ORDER *)D_105124)[i].count2; n++)
                    ((ORDER *)D_105124)[i].list2[n] = 0;
            }
            ((ORDER *)D_105124)[i].at.x = D_68158[n].at.x;
            ((ORDER *)D_105124)[i].at.y = D_68158[n].at.y;
            ((ORDER *)D_105124)[i].at.z = D_68158[n].at.z;
            break;
        case 6:
            fscanf(f, "%d,%d,%d\n", &((ORDER *)D_105124)[i].count, &((ORDER *)D_105124)[i].list[0], &((ORDER *)D_105124)[i].list[1]);
            break;
        }
    }
    fclose(f);
    D_1065f8 = 0;
    if (D_105124[0].kind == 6) {
        D_7cb04.x = D_105124[0].at.x;
        D_7cb04.z = D_105124[0].at.z;
        D_7cb04.y = sub_3c940(D_7cb04.z, D_7cb04.x) + 0x80000;
        D_7cb10 = ((ORDER *)D_105124)[0].count;
        D_7cb14 = ((ORDER *)D_105124)[0].list[0];
        D_7cb18 = ((ORDER *)D_105124)[0].list[1];
        D_1065f8 = 1;
    } else {
        D_7cb04.x = 0;
        D_7cb04.z = 0;
        D_7cb04.y = sub_3c940(0, 0) + 0x80000;
        D_7cb10 = 0;
        D_7cb14 = 0;
        D_7cb18 = 0;
    }
    sub_12570();
}

void writeNav(char *name)
{
    FILE *f;
    int i, j, h;
    ORDER *p;

    f = openFile("data", name, "wt");
    if (!f)
        fatalError("Unable to open nav file write");
    fprintf(f, "%d\n", D_1065b8);
    for (i = 0; i < D_1065b8; i++) {
        fprintf(f, "%d\n", D_105124[i].kind);
        fprintf(f, "%d,%d,%d\n", D_105124[i].at.x, D_105124[i].at.y, D_105124[i].at.z);
        h = sub_3c940(D_105124[i].at.z, D_105124[i].at.x);
        if (h > D_105124[i].at.y)
            D_105124[i].at.y = h;
        p = (ORDER *)&D_105124[i];
        fprintf(f, "%s\n", (char *)D_105124[i].unknown10);
        switch (D_105124[i].kind) {
        case 0:
            fprintf(f, "%d\n", ((ORDER *)D_105124)[i].count);
            for (j = 0; j < ((ORDER *)D_105124)[i].count; j++)
                fprintf(f, "%d\n", ((ORDER *)D_105124)[i].list[j]);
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
            fprintf(f, "%d\n", ((ORDER *)D_105124)[i].count);
            fprintf(f, "%s\n", (char *)p->list);
            fprintf(f, ";place4\n");
            fprintf(f, "!NewH\n");
            fprintf(f, "%d\n", ((ORDER *)D_105124)[i].count2);
            for (j = 0; j < ((ORDER *)D_105124)[i].count2; j++)
                fprintf(f, "%d\n", ((ORDER *)D_105124)[i].list2[j]);
            break;
        case 6:
            fprintf(f, "%d,%d,%d\n", ((ORDER *)D_105124)[i].count, ((ORDER *)D_105124)[i].list[0], ((ORDER *)D_105124)[i].list[1]);
            break;
        }
    }
    fclose(f);
    D_1065f8 = 0;
}

/* The next goal is that of the mission */
void warnMissionGoal(void)
{
    VEC at;
    GOAL *p;

    D_1065f8++;
    sub_23de0();
    if (D_105124[D_1065f8].kind == 5) {
        p = &D_105124[D_1065f8].goal;
        if (strcmp(D_e36b0, GOAL_MOD(p))) {
            strcpy(D_1065a4, D_e36b0);
            strcpy(D_e36b0, GOAL_MOD(p));
            loadMod(GOAL_MOD(p));
            sub_20100();
        } else
            D_1065a4[0] = 0;
        at.x = D_7cb04.x;
        at.y = D_7cb04.y;
        at.z = D_7cb04.z;
        playSoundAt("warning.wav", 3, &at);
        sub_2cbe0("Mission Goal Ahead!", 65536);
    }
}

/* What to do next, how away and in which direction it is */
void showObjectiveMessage(void)
{
    float away;
    struct PLACE *p;
    float x2;
    VEC at;
    float fz;
    struct { VEC at, turn; int unknown[10]; } o;
    int target, dx, heading, i, n;
    GOAL *goal;
    float fx, z2;
    int d;
    float fy;

    if (D_a7a10[D_ad970].have == -1)
        sprintf(D_1050fc, "%s", D_67890[D_ad970]);
    else
        sprintf(D_1050fc, "%s", D_67890[D_ad970], D_a7a10[D_ad970].have);
    if (D_64d48 == 1) {
        D_1065f4 = D_64d60 * 16 - D_7cb04.z / 65536;
        strcpy(D_1050d4, "Exit Tunnel");
        D_7cee8 = -D_7cb18 + 0x8000;
        if (D_7ce75 && D_64cf0) {
            D_7ce75 = 0;
            D_7cb04.x = D_f2d34[D_64d60 - 1].x << 8;
            D_7cb04.y = D_f2d34[D_64d60 - 1].y << 8;
            D_7cb04.z = D_64d60 << 20;
        }
        return;
    }
    p = &D_105124[D_1065f8];
    if (D_7ce75 && D_64cf0) {
        D_7cb04.x = p->at.x;
        D_7cb04.y = p->at.y;
        D_7cb04.z = p->at.z;
        D_7ce75 = 0;
        if (p->kind == 0 || p->kind == 5) {
            warnMissionGoal();
            p = &D_105124[D_1065f8];
        }
    }
    goal = &D_105124[D_1065f8].goal;
    switch (p->kind) {
    case 0:
        target = -1;
        for (i = 0; i < goal->count; i++)
            if (D_68158[goal->list[i]].health > 0 && D_68158[goal->list[i]].state != 301) {
                target = goal->list[i];
                break;
            }
        if (target == -1) {
            warnMissionGoal();
            if (D_105124[D_1065f8].kind == 3)
                sub_2cbe0("Mission Complete", 65536);
            else
                sub_2cbe0("Target Destroyed", 65536);
        } else {
            at.x = D_68158[target].at.x;
            at.y = D_68158[target].at.y;
            at.z = D_68158[target].at.z;
        }
        break;
    case 5:
        n = 0;
        for (i = 0; i < goal->count2; i++)
            if (D_68158[goal->list2[i]].health > 0) {
                n++;
                target = goal->list2[i];
            }
        if (goal->count2 == 0 || n == 0)
            target = goal->count;
        else
            D_68158[goal->count].health = D_68158[goal->count].full;
        if (target == goal->count && (D_68158[goal->count].health <= 0 || D_68158[goal->count].state == 301)) {
            warnMissionGoal();
            sub_2cbe0("Boss Destroyed", 65536);
            if (D_1065a4[0]) {
                loadMod(strcpy(D_e36b0, D_1065a4));
                sub_20100();
            }
            o.at.x = D_68158[target].at.x;
            o.at.y = D_68158[target].at.y;
            o.at.z = D_68158[target].at.z;
            sub_1cb00(&o.at, D_68154[D_68158[target].type].size);
        } else {
            at.x = D_68158[target].at.x;
            at.y = D_68158[target].at.y;
            at.z = D_68158[target].at.z;
            sprintf(D_1050d4, "Boss : %d%%", mulDiv(D_68158[target].health, 100, D_68158[target].full));
        }
        break;
    case 1:
    default:
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        break;
    }
    fx = dx = DELTA(D_7cb04.x, at.x);
    fy = d = DELTA(D_7cb04.y, at.y);
    fz = d = DELTA(D_7cb04.z, at.z);
    heading = atan2(dx, d) * 32768.0 / PI;
    z2 = fz * fz;
    x2 = fx * fx;
    if (p->kind == 1)
        away = sqrt(fy * fy + x2 + z2);
    else
        away = sqrt(x2 + z2);
    D_7cfb8 = 16;
    if (away < 60 * 65536)
        D_7cfb8 = 31;
    D_7cee8 = heading - D_7cb18 & 65535;
    if (p->kind == 3 && away < 15 * 65536)
        D_64d34 = 1;
    if (p->kind == 2 && away < 40 * 65536) {
        warnMissionGoal();
        sub_2cbe0("Checkpoint", 65536);
    }
    if (D_1065f8 >= D_1065b8)
        D_64d34 = 1;
    switch (p->kind) {
    case 0:
        sprintf(D_1050d4, "Destroy target");
        break;
    case 1:
        sprintf(D_1050d4, "Enter tunnel");
        break;
    case 2:
        sprintf(D_1050d4, "Fly to checkpoint");
        break;
    case 3:
        sprintf(D_1050d4, "Jump out point");
        break;
    case 4:
        sprintf(D_1050d4, "Tunnel exit");
        break;
    }
    D_1065f4 = away * (1 / 65536.0);
}

void sub_3f9c0(void)
{
    if (D_105124[D_1065f8].kind == 4)
        warnMissionGoal();
}

void sub_3f9f0(char *name)
{
    int i;

    for (i = 0; i < D_1065b8; i++)
        if (D_105124[i].kind == 1 && strcmp((char *)&D_105124[i].goal, name) == 0) {
            D_1065f8 = i + 1;
            return;
        }
}

/* The way into a tunnel */
void sub_3fa50(void)
{
    struct { VEC at, turn; int unknown[10]; } o;

    if (D_105124[D_1065f8].kind == 3) {
        o.at.x = D_105124[D_1065f8].at.x;
        o.at.z = D_105124[D_1065f8].at.z;
        o.at.y = sub_3c940(o.at.z, o.at.x);
        o.turn.x = 0;
        o.turn.y = 0;
        o.turn.z = 0;
        addObject(&o.at, D_1065f0, D_1065e0);
    }
}
