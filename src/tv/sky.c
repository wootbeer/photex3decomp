#include "game.h"

extern int objectCount;

/* declared by address */
extern int D_64d8c, D_67888;
int sub_107a0();
int sub_1e410();
int sub_1e7d0();
int sub_42fe5();

extern struct { int unknown, id; char name[16]; } D_9e278;
typedef struct { VEC at; int unknown[15]; } OBJECT;
extern OBJECT objects[];

void sub_17cd0(void)
{
    sub_42fe5(-1);
}

void sub_18a40(char *name)
{
    D_64d8c = 1;
    strcpy(D_9e278.name, name);
    D_9e278.id = -1;
    sub_107a0(&D_9e278);
}

void sub_18ce0(void)
{
    int i;

    sub_1e7d0();
    for (i = 0; i < objectCount; i++)
        if (objects[i].at.y > D_67888)
            sub_1e410(objects + i);
}
