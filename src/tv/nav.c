#include "game.h"

/* declared by address */
extern int D_1065b8, D_1065e0, D_1065f8;
int addObject();
int loadMod();
int playSoundAt();
int sub_20100();
int sub_23de0();
int sub_2cbe0();
int sub_3c940();
int sub_40550();

typedef struct { int unknown[13]; } BOX;
extern BOX D_1065bc;
extern struct { VEC at; int kind, unknown10[20]; struct GOAL { int unknown; char mod[40]; } goal; char unknown8c[24]; } D_105124[];
extern char D_1065a4[20], D_e36b0[40];
extern int *D_1065f0;
BOX readModelVertices(int *);

void loadJumpPoint(void)
{
    D_1065f0 = loadModel("jump-pnt.bin");
    D_1065bc = readModelVertices(D_1065f0);
}

void sub_3ea90(void)
{
    sub_40550(D_1065f0);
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
