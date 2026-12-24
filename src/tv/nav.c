#include "game.h"

/* declared by address */
extern int D_1065b8, D_1065e0, D_1065f8;
int addObject();
int sub_3c940();

typedef struct { int unknown[13]; } BOX;
extern BOX D_1065bc;
extern struct { VEC at; int kind, unknown10[20]; char name[68]; } D_105124[];
extern int *D_1065f0;
BOX readModelVertices(int *);

void loadJumpPoint(void)
{
    D_1065f0 = loadModel("jump-pnt.bin");
    D_1065bc = readModelVertices(D_1065f0);
}

void sub_3f9f0(char *name)
{
    int i;

    for (i = 0; i < D_1065b8; i++)
        if (D_105124[i].kind == 1 && strcmp(D_105124[i].name, name) == 0) {
            D_1065f8 = i + 1;
            return;
        }
}

/* The way into a tunnel */
void sub_3fa50(void)
{
    struct { int kind; VEC at, turn; int unknown[9]; } o;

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
