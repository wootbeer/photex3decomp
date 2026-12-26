/* Angles as numbers with a fraction, from -PI to PI, and where a ship that flies along can be met */
#include "game.h"

#define TURN 6.283185307

FVEC vectorToEnemy(ENEMY *e, FVEC *v);
FVEC vectorToBody(BODY *o, FVEC *v);

/* Leaves an angle between -PI and PI */
#define NORMALIZE(a) \
    while ((a) > PI) \
        (a) -= TURN; \
    while ((a) < -PI) \
        (a) += TURN

__inline float normalAngle(float a)
{
    NORMALIZE(a);
    return a;
}

float angleOfVector(float y, float x)
{
    double side = y;

    if (y == 0) {
        if (x < 0)
            return 3.1415927f;
        return 0;
    }
    if (x == 0) {
        if (side < 0)
            return -1.5707964f;
        return 1.5707964f;
    }
    return atan2(y, x);
}

/* No more than so much to either side */
float limitTo(float a, float most)
{
    double limit = most;

    if (most > 0) {
        if (a > most)
            return most;
        if (a < -most)
            return -most;
    }
    if (limit < 0) {
        if (a < most)
            return most;
        if (a > -most)
            return -most;
    }
    if (limit == 0)
        a = 0;
    return a;
}

float normalizeAngle(float a)
{
    NORMALIZE(a);
    return a;
}

FVEC normalizeAngles(FVEC *v)
{
    FVEC r;

    r.x = normalAngle(v->x);
    r.y = normalAngle(v->y);
    r.z = normalAngle(v->z);
    return r;
}

VEC vectorToInt(FVEC *v)
{
    VEC r;

    r.x = (int)v->x;
    r.y = (int)v->y;
    r.z = (int)v->z;
    return r;
}

FVEC vectorToFloats(VEC *v)
{
    FVEC r;

    r.x = v->x;
    r.y = v->y;
    r.z = v->z;
    return r;
}

float fixToFloat(int n)
{
    return n / 65536.0;
}

float moveBy(float from, float speed, float time)
{
    return time * speed + from;
}

/* Follows something, the slower the smaller k is */
float lag(float to, float from, float k, float time)
{
    float part;

    if (k < 0)
        fatalError("invalid K in lag");
    part = time * k;
    if (part > 1.0)
        part = 1;
    return (to - from) * part + from;
}

FVEC moveVectorBy(FVEC *from, FVEC *speed, float time)
{
    FVEC r;

    r.x = speed->x * time + from->x;
    r.y = speed->y * time + from->y;
    r.z = speed->z * time + from->z;
    return r;
}

int angleBetween(int a, int b)
{
    return a - b << 16 >> 16;
}

float angleDifference(float a, float b)
{
    float d;

    d = normalAngle(a) - normalAngle(b);
    NORMALIZE(d);
    return d;
}

/* An enemy that flies on its back is turned round instead */
void uprightEnemy(ENEMY *e)
{
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
}

/* What lies between two places, and how far it is */
float vectorBetween(VEC *from, VEC *to, FVEC *v)
{
    v->x = DELTA(to->x, from->x);
    v->y = DELTA(to->y, from->y);
    v->z = DELTA(to->z, from->z);
    return sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

/* Aims an enemy at a place */
void turnTowards(ENEMY *e, VEC *to, float *distance)
{
    FVEC v;

    v.x = DELTA(to->x, e->at.x);
    v.z = DELTA(to->z, e->at.z);
    *distance = sqrt(v.x * v.x + v.z * v.z);
    e->aim.z = atan2(v.x, v.z) * (65536 / TURN);
    v.y = DELTA(to->y, e->at.y);
    e->aim.x = atan2(v.y, *distance) * (-65536 / TURN);
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
}

void clearSpeed(ENEMY *e)
{
    e->unknown154[2] = 0;
    e->unknown154[3] = 0;
    e->unknown154[4] = 0;
}

/* Aims the gun of an enemy at where the player will be when the shot is there */
void aimAhead(ENEMY *e, ENEMYTYPE *t)
{
    float vx, vy, vz, x, y, z, dx, dy, dz, distance, next, closing, time, speed;
    float seconds;
    int pitch, heading;

    seconds = frameTime / 65536.0;
    vx = velocity.x;
    x = DELTA((int)(prey.at.x + vx * seconds), e->at.x);
    vy = velocity.y;
    y = DELTA((int)(prey.at.y + vy * seconds), e->at.y);
    vz = velocity.z;
    z = DELTA((int)(prey.at.z + vz * seconds), e->at.z);
    next = sqrt(x * x + y * y + z * z);
    dx = DELTA(prey.at.x, e->at.x);
    dy = DELTA(prey.at.y, e->at.y);
    dz = DELTA(prey.at.z, e->at.z);
    distance = sqrt(dx * dx + dy * dy + dz * dz);
    closing = (next - distance) / seconds;
    speed = t->fireVelocity;
    if (speed == 0)
        time = 0;
    else
        time = distance / (speed - closing);
    x = vx * time + dx;
    y = vy * time + dy;
    z = vz * time + dz;
    heading = atan2(x, z) * (65536 / TURN);
    pitch = atan2(y, sqrt(x * x + z * z)) * (-65536 / TURN);
    if (pitch > 0x4000) {
        pitch = 0x8000 - pitch;
        heading += 0x8000;
    }
    if (pitch < -0x4000) {
        pitch += 0x8000;
        heading += 0x8000;
    }
    e->gunTurn.z = heading & 0xffff;
    e->gunTurn.x = pitch;
}

/* Whether a body flies about the same way as the player, within 30 degrees */
int fliesAsPlayer(BODY *b)
{
    float turn, pitch;

    turn = angleDifference(prey.heading * (TURN / 65536), b->heading * (TURN / 65536));
    pitch = angleDifference(prey.pitch * (TURN / 65536), b->pitch * (TURN / 65536));
    if (fabs(turn) < PI / 6 && fabs(pitch) < PI / 6)
        return 1;
    return 0;
}

/* Where an enemy is, seen by the player: 1 right in front, 2 in front, -2 behind */
int playerSees(ENEMY *e)
{
    FVEC between, v;
    float turn, pitch, distance;
    double ahead;
    int sees;

    between.x = DELTA(e->at.x, prey.at.x);
    between.y = DELTA(e->at.y, prey.at.y);
    between.z = DELTA(e->at.z, prey.at.z);
    v = vectorToBody(&prey, &between);
    distance = sqrt(v.x * v.x + v.z * v.z);
    ahead = v.z;
    turn = angleOfVector(v.x, v.z);
    pitch = -angleOfVector(v.y, distance);
    if (ahead > 0) {
        sees = 2;
        if (fabs(turn) < PI / 6 && fabs(pitch) < PI / 6)
            sees = 1;
    } else
        sees = -2;
    return sees;
}

/* and where the player is, seen by an enemy */
int enemySees(ENEMY *e)
{
    FVEC between, v;
    float turn, pitch, distance;
    double ahead;
    int sees;

    between.x = DELTA(prey.at.x, e->at.x);
    between.y = DELTA(prey.at.y, e->at.y);
    between.z = DELTA(prey.at.z, e->at.z);
    v = vectorToEnemy(e, &between);
    distance = sqrt(v.x * v.x + v.z * v.z);
    ahead = v.z;
    turn = angleOfVector(v.x, v.z);
    pitch = -angleOfVector(v.y, distance);
    if (ahead > 0) {
        sees = 2;
        if (fabs(turn) < (float)(PI / 12) && fabs(pitch) < (float)(PI / 12))
            sees = 1;
    } else
        sees = -2;
    e->unknown154[15] = sees;
    return sees;
}

void unusedAngles(void)
{
}

/* What an enemy does now, for the display */
void describeState(int state, char *text)
{
    switch (state) {
    case 200:
        strcpy(text, "_ATTACK_");
        break;
    case 201:
        strcpy(text, "RETREAT_");
        break;
    case 2002:
        strcpy(text, "_PURSUE_");
        break;
    case 2000:
        strcpy(text, "_AVOID__");
        break;
    case 2004:
        strcpy(text, "__LEAD__");
        break;
    case 2003:
        strcpy(text, "__TAIL__");
        break;
    case 2006:
        strcpy(text, "__GUARD_");
        break;
    case 2007:
        strcpy(text, "__SEEK__");
        break;
    case 2011:
        strcpy(text, "__LOOP__");
        break;
    case 2009:
        strcpy(text, "__RIGHT_");
        break;
    case 2008:
        strcpy(text, "__LEFT__");
        break;
    case 2005:
        strcpy(text, "KAMIKAZE");
        break;
    case 2013:
        strcpy(text, "__FULL__");
        break;
    case 2014:
        strcpy(text, "__LOS___");
        break;
    default:
        strcpy(text, "********");
        break;
    }
}

/* The short name of an enemy's logic */
void describeLogic(int logic, char *text)
{
    switch (logic) {
    case 7:
        strcpy(text, "AR");
        break;
    case 38:
        strcpy(text, "ARB");
        break;
    case 39:
        strcpy(text, "ARA");
        break;
    case 43:
        strcpy(text, "TGX");
        break;
    case 44:
        strcpy(text, "TGZ");
        break;
    case 45:
        strcpy(text, "CG");
        break;
    case 49:
        strcpy(text, "PF");
        break;
    case 53:
        strcpy(text, "T&B");
        break;
    case 54:
        strcpy(text, "B&R");
        break;
    case 55:
        strcpy(text, "Miner");
        break;
    case 56:
        strcpy(text, "B&Z");
        break;
    case 57:
        strcpy(text, "Bonzi");
        break;
    case 58:
        strcpy(text, "SG");
        break;
    case 59:
        strcpy(text, "CG2");
        break;
    case 60:
        strcpy(text, "S&D");
        break;
    case 61:
        strcpy(text, "SSD");
        break;
    default:
        sprintf(text, "Logic %d", logic);
        break;
    }
}
