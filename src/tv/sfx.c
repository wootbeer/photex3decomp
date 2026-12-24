#include "game.h"

/* declared by address */
extern int D_db174;
void sub_29800();

extern struct { char name[28]; void *data; } D_db074[8];

int sub_294d0(char *name)
{
    int i;

    for (i = 0; i < 8; i++)
        if (strcmp(D_db074[i].name, name) == 0 && D_db074[i].data)
            return i;
    return -1;
}

void sub_296f0(void)
{
    D_db174 = 0;
}

void sub_29700(void)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (D_db074[i].data)
            sub_29800(D_db074[i].data);
        D_db074[i].data = 0;
    }
}

void sub_29800(void *data)
{
    int i;

    for (i = 8; i < 12; i++)
        if (D_b46e4[i].used == data)
            D_b46e4[i].used = 0;
    free(data);
}
