#include "game.h"

/* declared by address */
extern int D_1065b8, D_1065f8;

typedef struct { int unknown[13]; } BOX;
extern BOX D_1065bc;
extern struct { int unknown[3], kind, unknown10[20]; char name[68]; } D_105124[];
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
