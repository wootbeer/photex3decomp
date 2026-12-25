#include "game.h"

/* declared by address */
extern int D_68574, D_68578, D_6857c, D_68580, D_68584, D_68588, D_7cb10, D_7cb14, D_7cb18, D_ad970;
int editLine();
int endDemoPlay();
int sub_137b5();
int sub_2cbe0();
int waitKey();

extern char D_7ce44[128];
/* What the player did: where the ship was, or a key */
extern struct { int kind, time; VEC at; int turn[4]; } D_1099bc[];
extern char D_109994[40];

typedef struct { VEC at; int turn[4]; } PLACE;

/* Without a name, asks for one */
void loadDemo(char *name)
{
    char s[80];
    int i;
    FILE *f;

    if (!name) {
        clearFrame();
        waitKey();
        editLine(s, 20, 0, 0, "Load which demo : ");
    } else
        strcpy(s, name);
    f = openFile("demo", s, "rt");
    if (!f)
        fatalError("Unable to load demo");
    fscanf(f, "%d\n", &D_68580);
    fscanf(f, "%s\n", D_109994);
    if (D_68580 > 1024)
        D_68580 = 1024;
    for (i = 0; i < D_68580; i++) {
        fscanf(f, "%d,%d\n", &D_1099bc[i].kind, &D_1099bc[i].time);
        switch (D_1099bc[i].kind) {
        case 0:
            fscanf(f, "%d,%d,%d\n", &D_1099bc[i].at.x, &D_1099bc[i].at.y, &D_1099bc[i].at.z);
            fscanf(f, "%d,%d,%d,%d\n", &D_1099bc[i].turn[0], &D_1099bc[i].turn[1], &D_1099bc[i].turn[2],
                &D_1099bc[i].turn[3]);
            break;
        case 1:
            fscanf(f, "%d\n", &D_1099bc[i].at.x);
            break;
        default:
            fatalError("Unknown demo record");
        }
    }
    fclose(f);
}

void saveDemo(char *name)
{
    char s[80];
    int i;
    FILE *f;

    if (!name) {
        clearFrame();
        waitKey();
        editLine(s, 20, 0, 0, "Save demo (CR to abort) : ");
    } else
        strcpy(s, name);
    f = openFile("demo", s, "wt");
    if (f) {
        fprintf(f, "%d\n", D_68580);
        fprintf(f, "%s\n", D_109994);
        for (i = 0; i < D_68580; i++) {
            fprintf(f, "%d,%d\n", D_1099bc[i].kind, D_1099bc[i].time);
            switch (D_1099bc[i].kind) {
            case 0:
                fprintf(f, "%d,%d,%d\n", D_1099bc[i].at.x, D_1099bc[i].at.y, D_1099bc[i].at.z);
                fprintf(f, "%d,%d,%d,%d\n", D_1099bc[i].turn[0], D_1099bc[i].turn[1], D_1099bc[i].turn[2],
                    D_1099bc[i].turn[3]);
                break;
            case 1:
                fprintf(f, "%d\n", D_1099bc[i].at.x);
                break;
            default:
                fatalError("Unknown demo record");
            }
        }
        fclose(f);
    }
}

void sub_41be0(void)
{
    D_6857c = 0;
    if (D_68578) {
        D_68584 = 0;
        D_68588 = 0;
    }
    if (D_68574)
        D_68580 = 0;
}

void sub_41c20(void)
{
    if (D_68574) {
        D_68574 = 0;
        saveDemo(0);
        return;
    }
    if (D_68578)
        D_68578 = 0;
}

/* Keeps where the ship is, and the keys pressed */
void sub_41c50(void)
{
    PLACE *p;
    int key;

    D_1099bc[D_68580].time = D_6857c;
    D_1099bc[D_68580].kind = 0;
    p = (PLACE *)&D_1099bc[D_68580].at;
    p->at.x = D_7cb04.x;
    p->at.y = D_7cb04.y;
    p->at.z = D_7cb04.z;
    p->turn[0] = D_7cb10;
    p->turn[1] = D_7cb14;
    p->turn[2] = D_7cb18;
    p->turn[3] = D_ad970 == 22;
    D_68580++;
    if (D_68580 > 1024) {
        sub_2cbe0("Demo Record Done", 65536);
        if (D_68574) {
            D_68574 = 0;
            saveDemo(0);
        } else if (D_68578)
            D_68578 = 0;
    } else
        while (sub_137c1()) {
            D_1099bc[D_68580].time = D_6857c;
            D_1099bc[D_68580].kind = 1;
            key = sub_137b5() & 255;
            D_1099bc[D_68580].at.x = key;
            D_68580++;
            if (D_68580 > 1024) {
                sub_2cbe0("Demo Record Done", 65536);
                if (D_68574) {
                    D_68574 = 0;
                    saveDemo(0);
                } else if (D_68578)
                    D_68578 = 0;
                break;
            }
        }
}

void sub_41dd0(int key)
{
    D_1099bc[D_68580].time = D_6857c;
    D_1099bc[D_68580].kind = 1;
    D_1099bc[D_68580].at.x = key;
    D_68580++;
    if (D_68580 > 1024) {
        sub_2cbe0("Demo Record Done", 65536);
        if (D_68574) {
            D_68574 = 0;
            saveDemo(0);
            return;
        }
        if (D_68578)
            D_68578 = 0;
    }
}

void sub_41e60(int from, int to)
{
    int i;

    for (i = from; i < to; i++)
        if (D_1099bc[i].kind == 1)
            D_7ce44[D_1099bc[i].at.x] = 1;
}

void sub_42130(void)
{
    if (D_68574)
        sub_41c50();
    if (D_68578)
        endDemoPlay();
    D_6857c += frameTime;
}
