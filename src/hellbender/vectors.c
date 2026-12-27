#include "game.h"

/* Vectors of whole numbers without their fractions */
FVEC vectorToFloat(int x, int y, int z)
{
    FVEC v;

    v.x = x / 65536;
    v.y = y / 65536;
    v.z = z / 65536;
    return v;
}

FVEC copyVector(FVEC *from)
{
    FVEC v;

    v.x = from->x;
    v.y = from->y;
    v.z = from->z;
    return v;
}

FVEC addVectors(FVEC *a, FVEC *b)
{
    FVEC v;

    v.x = b->x + a->x;
    v.y = b->y + a->y;
    v.z = b->z + a->z;
    return v;
}

/* a times the vector */
FVEC scaleVector(FVEC *v, float a)
{
    FVEC to;

    if (a == 0.0) {
        to.x = 0;
        to.y = 0;
        to.z = 0;
    } else {
        to.x = v->x * a;
        to.y = v->y * a;
        to.z = v->z * a;
    }
    return to;
}

FVEC subtractVectors(FVEC *a, FVEC *b)
{
    FVEC v;

    v.x = a->x - b->x;
    v.y = a->y - b->y;
    v.z = a->z - b->z;
    return v;
}

float vectorLength(FVEC *v)
{
    return sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* The same direction with the length 1 */
FVEC directionOf(FVEC *v)
{
    FVEC to;
    float length = sqrt(v->x * v->x + v->y * v->y + v->z * v->z);

    to.x = v->x / length;
    to.y = v->y / length;
    to.z = v->z / length;
    return to;
}

FVEC crossVectors(FVEC *a, FVEC *b)
{
    FVEC v;

    v.x = a->y * b->z - a->z * b->y;
    v.y = a->z * b->x - a->x * b->z;
    v.z = a->x * b->y - a->y * b->x;
    return v;
}

float dotVectors(FVEC *a, FVEC *b)
{
    return (int)(a->x * b->x + a->y * b->y + a->z * b->z);
}

/* By a right angle around one of the axes, one way or the other */
FVEC turnQuarters(int axis, FVEC *v)
{
    FVEC from, to;

    from.x = v->x;
    from.y = v->y;
    from.z = v->z;
    to = from;

    switch (axis) {
    case 0:
    case 3:
        to.y = from.x;
        to.x = -from.y;
        break;
    case 1:
    case 4:
        to.y = from.z;
        to.z = -from.y;
        break;
    case 2:
    case 5:
        to.z = from.x;
        to.x = -from.z;
        break;
    }
    return to;
}

/* From the enemy's own directions to the world's */
FVEC vectorFromEnemy(ENEMY *e, FVEC *v)
{
    FVEC to;

    to.x = e->m[0] * (1 / 65536.0f) * v->x + e->m[1] * (1 / 65536.0f) * v->y + e->m[2] * (1 / 65536.0f) * v->z;
    to.y = e->m[3] * (1 / 65536.0f) * v->x + e->m[4] * (1 / 65536.0f) * v->y + e->m[5] * (1 / 65536.0f) * v->z;
    to.z = e->m[6] * (1 / 65536.0f) * v->x + e->m[7] * (1 / 65536.0f) * v->y + e->m[8] * (1 / 65536.0f) * v->z;
    return to;
}

/* and back */
FVEC vectorToEnemy(ENEMY *e, FVEC *v)
{
    FVEC to;

    to.x = e->m[0] * (1 / 65536.0f) * v->x + e->m[3] * (1 / 65536.0f) * v->y + e->m[6] * (1 / 65536.0f) * v->z;
    to.y = e->m[1] * (1 / 65536.0f) * v->x + e->m[4] * (1 / 65536.0f) * v->y + e->m[7] * (1 / 65536.0f) * v->z;
    to.z = e->m[5] * (1 / 65536.0f) * v->y + (e->m[2] * (1 / 65536.0f) * v->x + e->m[8] * (1 / 65536.0f) * v->z);
    return to;
}

/* The same for the ship and what is like it */
FVEC vectorFromBody(BODY *o, FVEC *v)
{
    FVEC to;

    to.x = o->m[2] * (1 / 65536.0f) * v->z + o->m[0] * (1 / 65536.0f) * v->x + o->m[1] * (1 / 65536.0f) * v->y;
    to.y = o->m[5] * (1 / 65536.0f) * v->z + o->m[3] * (1 / 65536.0f) * v->x + o->m[4] * (1 / 65536.0f) * v->y;
    to.z = o->m[6] * (1 / 65536.0f) * v->x + o->m[7] * (1 / 65536.0f) * v->y + o->m[8] * (1 / 65536.0f) * v->z;
    return to;
}

FVEC vectorToBody(BODY *o, FVEC *v)
{
    FVEC to;

    to.x = o->m[0] * (1 / 65536.0f) * v->x + (o->m[3] * (1 / 65536.0f) * v->y + o->m[6] * (1 / 65536.0f) * v->z);
    to.y = o->m[4] * (1 / 65536.0f) * v->y + (o->m[1] * (1 / 65536.0f) * v->x + o->m[7] * (1 / 65536.0f) * v->z);
    to.z = o->m[8] * (1 / 65536.0f) * v->z + (o->m[2] * (1 / 65536.0f) * v->x + o->m[5] * (1 / 65536.0f) * v->y);
    return to;
}
