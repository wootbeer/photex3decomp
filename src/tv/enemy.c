#include "game.h"

/* declared by address */
extern int D_67888, D_6815c, D_68160, D_db058, D_db060;
int logicStaticFiring();
int sub_3cad0();
int sub_40550();

typedef struct {
    int unknown0;
    int *model;
    int size, behaviour;
    int unknown10, height, unknown18[19];
    int frame;
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int unknown18, unknown1c;
    int unknown20[12];
    int unknown50, unknown54[3];
    int unknown60, state, unknown68, turn, time;
} ENEMY;

extern struct { char name[16]; int *model; } D_bd3c4[];

void sub_22c70(void)
{
    int i;

    for (i = 0; i < D_6815c; i++) {
        sub_40550(D_bd3c4[i].model);
        D_bd3c4[i].model = 0;
        D_bd3c4[i].name[0] = 0;
    }
    D_6815c = 0;
}

void sub_23de0(void)
{
    if (difficulty < 2)
        D_68160 = -262144;
    else
        D_68160 = -131072;
    D_db058 = D_db060;
}

void sub_25db0(ENEMY *e)
{
    e->bank = fixMul(e->turn, frameTime) + e->bank & 65535;
}

void sub_27da0(ENEMY *e, ENEMYTYPE *t)
{
    logicStaticFiring(e, t);
    e->heading += frameTime / 8;
    e->at.y = sub_3cad0(e->at.z, e->at.x);
}

void sub_280a0(ENEMY *e)
{
    if (!e->state) {
        e->state = 100;
        e->time = 0;
    }
    if (e->state == 101) {
        e->time += frameTime;
        e->unknown1c = 0xfffff;
        if (e->time > 32768)
            e->unknown1c = 0;
    }
}

void sub_280e0(ENEMY *e)
{
    e->at.y = sub_3cad0(e->at.z, e->at.x);
    e->pitch = -32768;
}

void sub_28100(ENEMY *e, ENEMYTYPE *t)
{
    e->heading += frameTime / 8;
    logicStaticFiring(e, t);
}

void sub_282a0(ENEMY *e, ENEMYTYPE *t)
{
    int y = D_67888 - t->size;

    if (y < e->at.y)
        e->at.y = y;
}

void sub_282d0(ENEMY *e, ENEMYTYPE *t)
{
    int y = D_67888 + t->size;

    if (y > e->at.y)
        e->at.y = y;
}

void sub_28300(ENEMY *e, ENEMYTYPE *t)
{
    e->unknown50 = D_67888 + t->height + t->size;
}

void sub_28520(ENEMY *e, ENEMYTYPE *t)
{
    if (t->model[4] / t->model[3] != t->frame)
        e->unknown68 = 0;
    logicStaticFiring(e, t);
    e->heading = e->unknown60;
}
