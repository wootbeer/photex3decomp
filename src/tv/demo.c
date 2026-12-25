#include "game.h"

/* declared by address */
extern int D_68574, D_68578, D_6857c, D_68580, D_68584, D_68588, D_7cb10, D_7cb14, D_7cb18, D_ad970;
void editLine();
void sub_12570();
int sub_137b5();
void sub_2cbe0();
void waitKey();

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

/* One moment of a demo: the ship between the place before and the one after it */
void endDemoPlay(void)
{
    PLACE *from, *to;
    int i, next, last, start, end;

    next = -1;
    for (i = 0; i < D_68580; i++)
        if (D_6857c < D_1099bc[i].time && D_1099bc[i].kind == 0) {
            next = i;
            break;
        }
    if (next == -1) {
        if (D_68574) {
            D_68574 = 0;
            saveDemo(0);
        } else if (D_68578)
            D_68578 = 0;
        sub_2cbe0("Demo Play Done", 0x10000);
        return;
    }
    to = (PLACE *)&D_1099bc[next].at;
    end = D_1099bc[next].time;
    last = -1;
    for (i = next - 1; i >= 0; i--)
        if (D_1099bc[i].kind == 0) {
            last = i;
            break;
        }
    if (last == -1) {
        from = (PLACE *)&D_1099bc[0].at;
        start = 0;
    } else {
        from = (PLACE *)&D_1099bc[last].at;
        start = D_1099bc[last].time;
    }
    D_7cb04.x = mulDiv(to->at.x - from->at.x, D_6857c - start, end - start) + from->at.x;
    D_7cb04.y = mulDiv(to->at.y - from->at.y, D_6857c - start, end - start) + from->at.y;
    D_7cb04.z = mulDiv(to->at.z - from->at.z, D_6857c - start, end - start) + from->at.z;
    D_7cb10 = mulDiv(((to->turn[0] << 16) - (from->turn[0] << 16)) >> 16, D_6857c - start, end - start) + from->turn[0];
    D_7cb10 &= 65535;
    D_7cb14 = mulDiv(((to->turn[1] << 16) - (from->turn[1] << 16)) >> 16, D_6857c - start, end - start) + from->turn[1];
    D_7cb14 &= 65535;
    D_7cb18 = mulDiv(((to->turn[2] << 16) - (from->turn[2] << 16)) >> 16, D_6857c - start, end - start) + from->turn[2];
    D_7cb18 &= 65535;
    sub_12570();
    for (i = 0; i < 128; i++)
        D_7ce44[i] = 0;
    if (to->turn[3])
        D_7ce44[weaponKey] = 1;
    else
        D_7ce44[weaponKey] = 0;
    if (D_68588 != next) {
        sub_41e60(D_68584, D_68588);
        D_68584 = D_68588;
        D_68588 = next;
    }
}

void sub_42130(void)
{
    if (D_68574)
        sub_41c50();
    if (D_68578)
        endDemoPlay();
    D_6857c += frameTime;
}
