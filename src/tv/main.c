#include "game.h"

/* declared by address */
int sub_20770();
int sub_20c80();
int sub_21240();

extern short D_67c44[][36];

int checkMemory(void)
{
    int n = 65536;
    void *p;

    printf("Sizing available memory...");
    while ((p = malloc(n)) != 0) {
        free(p);
        n += 65536;
    }
    printf("%d bytes free\n", n);
    return n;
}

int sub_201c0(int key, int row)
{
    int i, found = -1;

    for (i = 0; i < 36; i++)
        if (key == D_67c44[0][i]) {
            found = i;
            break;
        }
    if (found == -1)
        return key;
    return D_67c44[row][found];
}

void sub_21870(int n)
{
    if (stereoFlag == 1)
        sub_20c80(n);
    if (stereoFlag == 2)
        sub_21240(n);
    if (stereoFlag == 0)
        sub_20770(n);
}

void sub_218b0(void)
{
    int i;

    for (i = 0; i < 12; i++)
        D_b46e4[i].used = 0;
}
