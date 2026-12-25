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
extern struct { VEC at; int kind, unknown10[20]; struct GOAL { int unknown; char mod[40]; } goal; char unknown8c[24]; } D_105124[];
extern char D_1065a4[20], D_e36b0[40];
extern int *D_1065f0;
BOX readModelVertices(int *);

/* What follows the name of a place depends on its kind */
typedef struct { VEC at; int kind; char name[80]; int count, list[4], count2, list2[11]; } ORDER;

extern struct { VEC at; int unknown[42]; } *D_68158;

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
    struct GOAL *p;

    D_1065f8++;
    sub_23de0();
    if (D_105124[D_1065f8].kind == 5) {
        p = &D_105124[D_1065f8].goal;
        if (strcmp(D_e36b0, p->mod)) {
            strcpy(D_1065a4, D_e36b0);
            strcpy(D_e36b0, p->mod);
            loadMod(p->mod);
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
