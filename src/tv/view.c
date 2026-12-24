#include "game.h"

/* declared by address */
extern int D_64d54, D_64d58, D_64d5c, D_7cb10, D_7cb14, D_7cb18, D_7cfd8, D_7cfdc, D_7cfe0;

extern struct { int unknown, id; char name[16]; } D_9e278;

void sub_17500(void)
{
    D_7cfe4 = D_7cb04.x;
    D_7cfe8 = D_7cb04.y;
    D_7cfec = D_7cb04.z;
    D_7cfe0 = D_7cb10 + D_64d54;
    D_7cfd8 = D_7cb14 + D_64d58;
    D_7cfdc = D_7cb18 + D_64d5c;
}
