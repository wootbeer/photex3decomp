#include "game.h"

/* declared by address */
extern int D_68574, D_68578, D_6857c, D_68580, D_68584, D_68588;
int endDemoPlay();
int saveDemo();
int sub_2cbe0();
int sub_41c50();

extern char D_7ce44[128];
extern struct { int kind, unknown, key, unknown0c[6]; } D_1099bc[];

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

void sub_41dd0(int key)
{
    D_1099bc[D_68580].unknown = D_6857c;
    D_1099bc[D_68580].kind = 1;
    D_1099bc[D_68580].key = key;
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
            D_7ce44[D_1099bc[i].key] = 1;
}

void sub_42130(void)
{
    if (D_68574)
        sub_41c50();
    if (D_68578)
        endDemoPlay();
    D_6857c += frameTime;
}
