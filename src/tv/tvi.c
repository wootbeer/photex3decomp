#include "game.h"

/* declared by address */
extern int D_1134f4;
int sub_29a90();

extern char *D_1134fc, *D_113500, *D_68a1c;

void sub_4c0f0(int size)
{
    if (soundFlag) {
        if (size > 11026) {
            memcpy(D_1134fc, D_68a1c + 1, 22050);
            sub_29a90(D_1134fc, 22050, 11025);
            D_1134f4 = 0;
        } else
            memcpy(D_113500, D_68a1c + 1, 11025);
    }
}
