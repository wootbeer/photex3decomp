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
FVEC scaleVector(FVEC *vector, float a)
{
    FVEC to;

    if (a == 0.0) {
        to.x = 0;
        to.y = 0;
        to.z = 0;
    } else {
        to.x = vector->x * a;
        to.y = vector->y * a;
        to.z = vector->z * a;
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

float vectorLength(FVEC *vector)
{
    return sqrt(vector->x * vector->x + vector->y * vector->y + vector->z * vector->z);
}

/* The same direction with the length 1 */
FVEC directionOf(FVEC *vector)
{
    FVEC to;
    float length = sqrt(vector->x * vector->x + vector->y * vector->y + vector->z * vector->z);

    to.x = vector->x / length;
    to.y = vector->y / length;
    to.z = vector->z / length;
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
FVEC turnQuarters(int axis, FVEC *vector)
{
    FVEC from, to;

    from.x = vector->x;
    from.y = vector->y;
    from.z = vector->z;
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
FVEC vectorFromEnemy(ENEMY *enemy, FVEC *vector)
{
    FVEC to;

    to.x = enemy->m[0] * (1 / 65536.0f) * vector->x + enemy->m[1] * (1 / 65536.0f) * vector->y + enemy->m[2] * (1 / 65536.0f) * vector->z;
    to.y = enemy->m[3] * (1 / 65536.0f) * vector->x + enemy->m[4] * (1 / 65536.0f) * vector->y + enemy->m[5] * (1 / 65536.0f) * vector->z;
    to.z = enemy->m[6] * (1 / 65536.0f) * vector->x + enemy->m[7] * (1 / 65536.0f) * vector->y + enemy->m[8] * (1 / 65536.0f) * vector->z;
    return to;
}

/* and back */
FVEC vectorToEnemy(ENEMY *enemy, FVEC *vector)
{
    FVEC to;

    to.x = enemy->m[0] * (1 / 65536.0f) * vector->x + enemy->m[3] * (1 / 65536.0f) * vector->y + enemy->m[6] * (1 / 65536.0f) * vector->z;
    to.y = enemy->m[1] * (1 / 65536.0f) * vector->x + enemy->m[4] * (1 / 65536.0f) * vector->y + enemy->m[7] * (1 / 65536.0f) * vector->z;
    to.z = enemy->m[5] * (1 / 65536.0f) * vector->y + (enemy->m[2] * (1 / 65536.0f) * vector->x + enemy->m[8] * (1 / 65536.0f) * vector->z);
    return to;
}

/* The same for the ship and what is like it */
FVEC vectorFromBody(BODY *body, FVEC *vector)
{
    FVEC to;

    to.x = body->m[2] * (1 / 65536.0f) * vector->z + body->m[0] * (1 / 65536.0f) * vector->x + body->m[1]
        * (1 / 65536.0f) * vector->y;
    to.y = body->m[5] * (1 / 65536.0f) * vector->z + body->m[3] * (1 / 65536.0f) * vector->x + body->m[4]
        * (1 / 65536.0f) * vector->y;
    to.z = body->m[6] * (1 / 65536.0f) * vector->x + body->m[7] * (1 / 65536.0f) * vector->y + body->m[8]
        * (1 / 65536.0f) * vector->z;
    return to;
}

FVEC vectorToBody(BODY *body, FVEC *vector)
{
    FVEC to;

    to.x = body->m[0] * (1 / 65536.0f) * vector->x + (body->m[3] * (1 / 65536.0f) * vector->y + body->m[6]
        * (1 / 65536.0f) * vector->z);
    to.y = body->m[4] * (1 / 65536.0f) * vector->y + (body->m[1] * (1 / 65536.0f) * vector->x + body->m[7]
        * (1 / 65536.0f) * vector->z);
    to.z = body->m[8] * (1 / 65536.0f) * vector->z + (body->m[2] * (1 / 65536.0f) * vector->x + body->m[5]
        * (1 / 65536.0f) * vector->y);
    return to;
}
