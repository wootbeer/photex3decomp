#include "game.h"
#include <string.h>

/* How the later enemies fly: they push and turn as something that has weight. The file's second half is their logic */

#define RADIANS (PI / 32768)
#define TURN 6.283185307
#define FAR_AWAY 0x8000000

typedef struct { int used; VEC at; int pitch, heading, distance, owner, power, lifeTime, time, awake; } MINE;

/* States of an enemy, with the names that describeState writes */
enum { ATTACK = 200, RETREAT = 201, FALL = 600, STOP = 900, AVOID = 2000, PURSUE = 2002, TAIL, LEAD, KAMIKAZE, GUARD, SEEK,
    LEFT, RIGHT, LOOP = 2011, FLY_TO = 2012, FULL, LINE_OF_SIGHT };
/* What an enemy and the player see of each other */
enum { APART, HEAD_ON, BEHIND_PREY, CROSSING, PREY_BEHIND, PREY_IS_BEHIND, PREY_AHEAD };
/* How to steer: to a place, away from it, backwards, on the spot (turn as the gun), backwards as the gun */
enum { TO, AWAY, BACKWARDS, ON_SPOT, AIM_BACKWARDS };

extern unsigned char cavernMarks[128][128];
extern VEC velocity;
extern int *mineModel, speedForward;
extern BOX mineBox;
FVEC copyVector(FVEC *from), addVectors(FVEC *a, FVEC *b), scaleVector(FVEC *vector, float a),
    directionOf(FVEC *vector), crossVectors(FVEC *a, FVEC *b), vectorFromEnemy(ENEMY *e, FVEC *vector),
        vectorToEnemy(ENEMY *e, FVEC *vector), vectorFromBody(BODY *body, FVEC *vector), vectorToBody(BODY *body, FVEC *vector);
float vectorLength(FVEC *vector);
int distance(), heightBelow(), computeGridX(), computeGridZ(), isNear();
void clearHit(HIT *hit), logicSeekAndDestroy(ENEMY *e, ENEMYTYPE *t);

MINE enemyMines[100];
static char cavernWayField[21][21];

int keepApartSide = 1;
int seekStepX[10] = { 0, 0, 1, 1, 1, 0, -1, -1, -1, 0 };
int seekStepZ[10] = { 0, 1, 1, 0, -1, -1, -1, 0, 1, 0 };
int seekStartX[4] = { 0, 20, 20, 0 };
int seekStartZ[4] = { 0, 0, 20, 20 };
int seekAcross[4] = { 1, -1, -1, 1 };
int seekDown[4] = { 1, 1, -1, -1 };
int seekTry = 0;
int seekOffsetX[3] = { 0, -1, 1 };
int seekOffsetZ[3] = { 0, -1, 1 };

/* Leaves an angle between -PI and PI */
#define NORMALIZE(a) \
    while ((a) > PI) \
        (a) -= TURN; \
    while ((a) < -PI) \
        (a) += TURN

/* Empty in the program, and nothing calls it; the name is ours */
void emptyAngles(float x, float y, float z)
{
}

__inline float normalAngle(float angle)
{
    NORMALIZE(angle);
    return angle;
}

float angleOfVector(float y, float x)
{
    double side = y;

    if (y == 0.0) {
        if (x < 0.0)
            return 3.1415927f;
        return 0;
    }
    if (x == 0.0) {
        if (side < 0.0)
            return -1.5707964f;
        return 1.5707964f;
    }
    return atan2(y, x);
}

/* No more than so much to either side */
float limitTo(float value, float most)
{
    double limit = most;

    if (most > 0) {
        if (value > most)
            return most;
        if (value < -most)
            return -most;
    }
    if (limit < 0) {
        if (value < most)
            return most;
        if (value > -most)
            return -most;
    }
    if (limit == 0)
        value = 0;
    return value;
}

float normalizeAngle(float angle)
{
    NORMALIZE(angle);
    return angle;
}

FVEC normalizeAngles(FVEC *vector)
{
    FVEC r;

    r.x = normalAngle(vector->x);
    r.y = normalAngle(vector->y);
    r.z = normalAngle(vector->z);
    return r;
}

VEC vectorToInt(FVEC *vector)
{
    VEC r;

    r.x = (int)vector->x;
    r.y = (int)vector->y;
    r.z = (int)vector->z;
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

float fixToFloat(int number)
{
    return number / 65536.0;
}

float moveBy(float from, float speed, float time)
{
    return time * speed + from;
}

/* Follows something, the slower the smaller the rate is */
float lag(float to, float from, float rate, float time)
{
    float part;

    if (rate < 0)
        error("invalid K in lag");
    part = time * rate;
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

int turnBetween(int a, int b)
{
    return a - b << 16 >> 16;
}

float angleDifference(float a, float b)
{
    float difference;

    difference = normalAngle(a) - normalAngle(b);
    NORMALIZE(difference);
    return difference;
}

/* An enemy that flies on its back is turned round instead */
void uprightEnemy(ENEMY *enemy)
{
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
}

/* What lies between two places, and how far it is */
float vectorBetween(VEC *from, VEC *to, FVEC *vector)
{
    vector->x = DELTA(to->x, from->x);
    vector->y = DELTA(to->y, from->y);
    vector->z = DELTA(to->z, from->z);
    return sqrt(vector->x * vector->x + vector->z * vector->z);
}

/* Aims an enemy at a place */
void turnTowards(ENEMY *enemy, VEC *to, float *distance)
{
    FVEC v;

    v.x = DELTA(to->x, enemy->at.x);
    v.z = DELTA(to->z, enemy->at.z);
    *distance = sqrt(v.x * v.x + v.z * v.z);
    enemy->aim.z = atan2(v.x, v.z) * (65536 / TURN);
    v.y = DELTA(to->y, enemy->at.y);
    enemy->aim.x = atan2(v.y, *distance) * (-65536 / TURN);
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
}

void clearVelocity(ENEMY *enemy)
{
    enemy->velocity.x = 0;
    enemy->velocity.y = 0;
    enemy->velocity.z = 0;
}

/* Aims the gun at the place where the player will be when the shot gets there */
void aimAhead(ENEMY *enemy, ENEMYTYPE *type)
{
    float y, x, z, vx, vy, vz, distance, next, closing, time, speed;
    float seconds;
    int pitch, heading;

    seconds = frameTime / 65536.0;
    vx = velocity.x;
    x = DELTA((int)(prey.at.x + vx * seconds), enemy->at.x);
    vy = velocity.y;
    y = DELTA((int)(prey.at.y + vy * seconds), enemy->at.y);
    vz = velocity.z;
    z = DELTA((int)(prey.at.z + vz * seconds), enemy->at.z);
    next = sqrt(x * x + y * y + z * z);
    x = DELTA(prey.at.x, enemy->at.x);
    y = DELTA(prey.at.y, enemy->at.y);
    z = DELTA(prey.at.z, enemy->at.z);
    distance = sqrt(x * x + y * y + z * z);
    closing = (next - distance) / seconds;
    speed = type->fireVelocity;
    if (speed == 0)
        time = 0;
    else
        time = distance / (speed - closing);
    x += vx * time;
    y += vy * time;
    z += vz * time;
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
    enemy->gunTurn.z = heading & 0xffff;
    enemy->gunTurn.x = pitch;
}

/* Do the player and an enemy fly in the same direction? */
int fliesAsPlayer(BODY *body)
{
    int same;
    float turn, pitch;

    turn = angleDifference(prey.heading * (TURN / 65536), body->heading * (TURN / 65536));
    pitch = angleDifference(prey.pitch * (TURN / 65536), body->pitch * (TURN / 65536));
    if (fabs(turn) < PI / 6 && fabs(pitch) < PI / 6)
        same = 1;
    else
        same = 0;
    return same;
}

/* 1 if the player has the enemy in front of the guns, 2 if it is only before the player, -2 if it is behind */
int playerSees(ENEMY *enemy)
{
    FVEC between, v;
    float turn, pitch, distance;
    int sees;

    between.x = DELTA(enemy->at.x, prey.at.x);
    between.y = DELTA(enemy->at.y, prey.at.y);
    between.z = DELTA(enemy->at.z, prey.at.z);
    v = vectorToBody(&prey, &between);
    distance = sqrt(v.x * v.x + v.z * v.z);
    turn = angleOfVector(v.x, v.z);
    pitch = -angleOfVector(v.y, distance);
    if (v.z > 0.0) {
        sees = 2;
        if (fabs(turn) < PI / 6 && fabs(pitch) < PI / 6)
            sees = 1;
    } else
        sees = -2;
    return sees;
}

/* The same the other way round */
int enemySees(ENEMY *enemy)
{
    FVEC between, v;
    float turn, pitch, distance;
    int sees;

    between.x = DELTA(prey.at.x, enemy->at.x);
    between.y = DELTA(prey.at.y, enemy->at.y);
    between.z = DELTA(prey.at.z, enemy->at.z);
    v = vectorToEnemy(enemy, &between);
    distance = sqrt(v.x * v.x + v.z * v.z);
    turn = angleOfVector(v.x, v.z);
    pitch = -angleOfVector(v.y, distance);
    if (v.z > 0.0) {
        sees = 2;
        if ((float)fabs(turn) < 0.2617994f && (float)fabs(pitch) < 0.2617994f)
            sees = 1;
    } else
        sees = -2;
    enemy->preySeen = sees;
    return sees;
}

void unusedAngles(float angle)
{
}

/* The name of a state, for the developer */
void describeState(int state, char *text)
{
    switch (state) {
    case ATTACK:
        strcpy(text, "_ATTACK_");
        break;
    case RETREAT:
        strcpy(text, "RETREAT_");
        break;
    case PURSUE:
        strcpy(text, "_PURSUE_");
        break;
    case AVOID:
        strcpy(text, "_AVOID__");
        break;
    case LEAD:
        strcpy(text, "__LEAD__");
        break;
    case TAIL:
        strcpy(text, "__TAIL__");
        break;
    case GUARD:
        strcpy(text, "__GUARD_");
        break;
    case SEEK:
        strcpy(text, "__SEEK__");
        break;
    case LOOP:
        strcpy(text, "__LOOP__");
        break;
    case RIGHT:
        strcpy(text, "__RIGHT_");
        break;
    case LEFT:
        strcpy(text, "__LEFT__");
        break;
    case KAMIKAZE:
        strcpy(text, "KAMIKAZE");
        break;
    case FULL:
        strcpy(text, "__FULL__");
        break;
    case LINE_OF_SIGHT:
        strcpy(text, "__LOS___");
        break;
    default:
        strcpy(text, "********");
        break;
    }
}

/* The short name of a logic */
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
    }
}

/* Empty in the program, and nothing calls them; the names are ours */
void emptyLogic1(ENEMY *enemy)
{
}

void emptyLogic2(ENEMY *enemy)
{
}

int noAnswer1(ENEMY *enemy, ENEMYTYPE *type)
{
    return 0;
}

int noAnswer2(ENEMY *enemy, ENEMYTYPE *type)
{
    return 0;
}

void emptySteering(void)
{
}

/* How an enemy and the player are to each other: one of APART to PREY_AHEAD */
int getDogfightPosition(ENEMY *enemy)
{
    int same, seen, sees, how;

    same = fliesAsPlayer(enemy);
    seen = playerSees(enemy);
    sees = enemySees(enemy);
    if (seen == 1 && sees == 1)
        how = HEAD_ON;
    else if (same && sees == 1)
        how = BEHIND_PREY;
    else if (same && seen == 1)
        how = PREY_BEHIND;
    else if (sees == -2)
        how = PREY_IS_BEHIND;
    else if (sees == 2)
        how = PREY_AHEAD;
    else if (!same && seen != 1 && sees != 1)
        how = CROSSING;
    else
        how = APART;
    return how;
}

void hitPreyNear(VEC *at, int range, int damage)
{
    if (DISTANCE(at->x, prey.at.x) <= range && DISTANCE(at->y, prey.at.y) <= range && DISTANCE(at->z, prey.at.z) <= range)
        hitShip(damage);
}

/* Pushes an enemy to one side and the other when it is near another one. It is always near itself */
void keepEnemiesApart(ENEMY *e)
{
    int i;
    ENEMY *enemy;

    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (enemies[i].active)
            switch (enemyTypes[enemy->type].logic) {
            case 7:
            case 38:
            case 39:
            case 49:
            case 53:
            case 54:
            case 55:
            case 56:
            case 57:
            case 58:
            case 64:
                if (DISTANCE(e->at.x, enemy->at.x) <= 0x80000 && DISTANCE(e->at.y, enemy->at.y) <= 0x80000
                    && DISTANCE(e->at.z, enemy->at.z) <= 0x80000) {
                    keepApartSide = !keepApartSide;
                    if (keepApartSide)
                        e->push.x += rand() * 8;
                    else
                        e->push.x -= rand() * 8;
                }
                break;
            }
    }
}

/* Turns to where it aims and goes on, without any weight */
void flyInFormation(ENEMY *enemy, ENEMYTYPE *type, int turn, int speed)
{
    VEC last;
    int d, away, pitchDelta, headingDelta;
    int sinA, sinB, sinC, cosA, cosB, cosC, aheadX, aheadY, aheadZ;
    int y, rise;

    last.x = enemy->at.x;
    last.y = enemy->at.y;
    last.z = enemy->at.z;
    enemy->last = turn;
    d = (speed - enemy->speed) * 4.0f;
    enemy->speed += fixMul(d, frameTime);
    if (d > 0) {
        if (enemy->speed > speed)
            enemy->speed = speed;
    } else if (d < 0 && enemy->speed < speed)
        enemy->speed = speed;
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    aheadX = fixMul(sinC, cosA);
    aheadY = -sinA;
    aheadZ = fixMul(cosC, cosA);
    pitchDelta = enemy->aim.x - enemy->pitch;
    headingDelta = (enemy->aim.z - enemy->heading) << 16 >> 16;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    if (enemy->state != 203)
        enemy->pitch += fixMul(pitchDelta, enemy->last);
    if (enemy->state != 202)
        enemy->bank = -(fixMul(headingDelta, enemy->last) / 2);
    enemy->heading = enemy->heading + fixMul(headingDelta, enemy->last) & 0xffff;
    enemy->speed = fixMul(enemy->speed, frameTime);
    enemy->at.x += fixMul(enemy->speed, aheadX);
    enemy->at.y += fixMul(enemy->speed, aheadY);
    enemy->at.z += fixMul(enemy->speed, aheadZ);
    y = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->modelRadius;
    if (enemy->at.y < y)
        enemy->at.y = y;
    rise = DELTA(enemy->at.y, last.y);
    away = distance(enemy->at.x, last.x, 0, 0, enemy->at.z, last.z);
    enemy->spin.x = -(int)(atan2(rise, away) * 32768.0 / PI);
}

/* Goes to a place that is fixed to the player's ship. Returns 1 when it is there */
int keepFormation(ENEMY *enemy, ENEMYTYPE *type, FVEC *offset, float *range)
{
    FVEC v, way;
    VEC p;
    int turn, speed, there;

    turn = type->rotationSpeed;
    v = vectorFromBody(&prey, offset);
    p = vectorToInt(&v);
    p.x += prey.at.x;
    p.y += prey.at.y;
    p.z += prey.at.z;
    way.x = DELTA(p.x, enemy->at.x);
    way.z = DELTA(p.z, enemy->at.z);
    *range = sqrt(way.x * way.x + way.z * way.z);
    enemy->aim.z = atan2(way.x, way.z) * 32768.0 / PI;
    enemy->aim.x = -atan2(DELTA(p.y, enemy->at.y), *range) * 32768.0 / PI;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    if ((int)*range < 0xcccc) {
        there = 1;
        turn = 0;
        enemy->aim.x = prey.pitch;
        enemy->aim.y = prey.bank;
        speed = speedForward;
        enemy->aim.z = prey.heading;
    } else {
        there = 0;
        speed = type->thrustSpeed + enemy->extraSpeed;
    }
    flyInFormation(enemy, type, turn, speed);
    return there;
}

/* Flies before the player. Nothing calls it */
void logicLead(ENEMY *enemy, ENEMYTYPE *type)
{
    FVEC offset;
    float range;

    if (enemy->state == 0) {
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    offset.x = 0;
    offset.y = 0;
    offset.z = 32 * 65536;
    keepFormation(enemy, type, &offset, &range);
    if (enemy->state == ATTACK)
        enemyShootsInTime(enemy, type, range);
    if (type->secondWeapon && range / 65536 < type->secondWeaponDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

/* Flies behind the player. Nothing calls it */
void logicTail(ENEMY *enemy, ENEMYTYPE *type)
{
    FVEC offset;
    float range;

    if (enemy->state == 0) {
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    offset.x = 0;
    offset.y = 0;
    offset.z = -16 * 65536;
    keepFormation(enemy, type, &offset, &range);
    if (enemy->state == ATTACK)
        enemyShootsInTime(enemy, type, range);
    if (type->secondWeapon && range / 65536 < type->secondWeaponDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void clearPush(ENEMY *enemy)
{
    enemy->push.x = 0;
    enemy->push.y = 0;
    enemy->push.z = 0;
    enemy->twist.x = 0;
    enemy->twist.y = 0;
    enemy->twist.z = 0;
}

/* Something hits an enemy at arm from its middle: it is pushed and turns */
void pushEnemy(ENEMY *enemy, ENEMYTYPE *type, VEC *arm, VEC *way, int power)
{
    FVEC f, v, lever, most, twist;
    float size;

    lever = vectorToFloats(arm);
    lever = scaleVector(&lever, 1.0f / 67108864);
    size = power;
    f = vectorToFloats(way);
    f = directionOf(&f);
    f = scaleVector(&f, size);
    v = scaleVector(&f, PI / 65536);
    twist = crossVectors(&v, &lever);
    enemy->push = vectorToInt(&f);
    twist = scaleVector(&twist, 32768.0 / PI);
    most = directionOf(&twist);
    most = scaleVector(&most, 65536);
    twist.x = limitTo(twist.x, most.x);
    twist.y = limitTo(twist.y, most.y);
    twist.z = limitTo(twist.z, most.z);
    enemy->twist = vectorToInt(&twist);
}

/* Not more than this, in either direction */
static float clamp(float value, float most)
{
    if (value > most)
        return most;
    if (value < -most)
        return -most;
    return value;
}

/* The same with a force that says itself how strong it is */
void pushEnemyWithForce(ENEMY *enemy, ENEMYTYPE *type, VEC *arm, VEC *way)
{
    float size, power;
    FVEC lever, f, v, twist, most;

    lever = vectorToFloats(arm);
    lever = scaleVector(&lever, 1.0f / 65536);
    f = vectorToFloats(way);
    size = vectorLength(&f);
    power = clamp(size, 65536) * 32;
    f = directionOf(&f);
    f = scaleVector(&f, power);
    v = scaleVector(&f, PI / 65536 / 32);
    twist = crossVectors(&v, &lever);
    enemy->push = vectorToInt(&f);
    twist = scaleVector(&twist, 32768.0 / PI);
    most = directionOf(&twist);
    most = scaleVector(&most, 65536);
    twist.x = limitTo(twist.x, most.x);
    twist.y = limitTo(twist.y, most.y);
    twist.z = limitTo(twist.z, most.z);
    enemy->twist = vectorToInt(&twist);
}

/* How low an enemy may fly at a place */
int lowestHeight(VEC *at, ENEMYTYPE *type, int y)
{
    int low, least;

    switch (type->logic) {
    case 7:
    case 38:
    case 39:
    case 53:
    case 54:
    case 55:
    case 56:
    case 57:
    case 58:
    case 64:
        low = heightBelow(at->z, at->x, y) + type->modelRadius;
        least = type->modelRadius;
        if (low < least)
            low = least;
        return low;
    case 43:
    case 44:
    case 45:
    case 59:
    case 60:
    case 61:
        low = heightBelow(at->z, at->x, y) + type->modelRadius;
        return low;
    }
    return at->y;
}

/* Does an enemy with this logic look out for the ground? */


/* Turns and pushes an enemy to a place, as something that has weight. world is used before it has a value */
void steerEnemy(ENEMY *enemy, ENEMYTYPE *type, float speed, float turn, float strength, VEC *to, int mode)
{
    VEC ahead;
    FVEC acceleration, at, going, angle, rate, push, twist, way, v, world, thrust, wrong, next, spin;
    float step, most, range, flat, r, c, s, wishPitch, wishHeading, wishBank, wishPitchMost, wishHeadingMost, power, high, low, y;
    int closeBy, how, height;

    step = fixToFloat(frameTime);
    power = 524288;
    keepEnemiesApart(enemy);
    at.x = enemy->at.x;
    at.y = enemy->at.y;
    at.z = enemy->at.z;
    going.x = enemy->velocity.x;
    going.y = enemy->velocity.y;
    going.z = enemy->velocity.z;
    angle.z = enemy->bank * RADIANS;
    angle.x = enemy->pitch * RADIANS;
    angle.y = enemy->heading * RADIANS;
    rate.z = enemy->spinRate.x * RADIANS;
    rate.x = enemy->spinRate.y * RADIANS;
    rate.y = enemy->spinRate.z * RADIANS;
    push = vectorToFloats(&enemy->push);
    twist = vectorToFloats(&enemy->twist);
    twist = scaleVector(&twist, PI / 32768 * 10);
    most = turn * RADIANS;
    most = 0.5236f + (most - 0.5236f) * 1.0f;
    way.x = DELTA(to->x, enemy->at.x);
    way.y = DELTA(to->y, enemy->at.y);
    way.z = DELTA(to->z, enemy->at.z);
    range = vectorLength(&way);
    if (type->logic == 60 || type->logic == 43 || type->logic == 44 || type->logic == 61 || type->logic == 59 || type->logic == 50)
        how = 0;
    else
        how = 1;
    if (how) {
        ahead.x = enemy->at.x + step * world.x;
        ahead.y = enemy->at.y + step * world.y;
        ahead.z = enemy->at.z + step * world.z;
        height = heightBelow(ahead.z, ahead.x, ahead.y) + type->modelRadius;
        if (to->y < height) {
            VEC from;
            HIT hit;
            from.x = enemy->at.x;
            from.y = enemy->at.y;
            from.z = enemy->at.z;
            to->y = height;
            way.y = DELTA(height, enemy->at.y);
            clearHit(&hit);
            traceLine(&from, &ahead, 0xfb, &hit);
            if (hit.hit) {
                to->x = hit.at.x;
                to->z = hit.at.z;
                way.x = DELTA(to->x, enemy->at.x);
                way.z = DELTA(to->z, enemy->at.z);
            }
        }
    }
    if (mode == AWAY)
        way = scaleVector(&way, -1);
    flat = sqrt(way.x * way.x + way.z * way.z);
    v = vectorToEnemy(enemy, &way);
    r = sqrt(v.x * v.x + v.y * v.y);
    if (r == 0.0) {
        c = 1;
        s = 0;
    } else {
        c = v.y / r;
        s = v.x / r;
    }
    if (r < 65536 || going.z < 65536 || enemy->state == AVOID && range < 524288)
        closeBy = 1;
    else
        closeBy = 0;
    how = closeBy ? 1 : 2;
    if (how == 1) {
        wishBank = 0;
        wishHeading = angleOfVector(way.x, way.z);
        wishPitch = -angleOfVector(way.y, flat);
        if (mode == ON_SPOT || mode == AIM_BACKWARDS) {
            aimAhead(enemy, type);
            wishHeading = enemy->gunTurn.z * RADIANS;
            wishPitch = enemy->gunTurn.x * RADIANS;
        }
        wishPitchMost = most;
        wishHeadingMost = most;
    }
    if (how == 2) {
        wishBank = -angleOfVector(v.x, fabs(v.y));
        wishHeading = angleOfVector(way.x, way.z);
        wishPitch = -angleOfVector(way.y, flat);
        if (mode == ON_SPOT || mode == AIM_BACKWARDS) {
            aimAhead(enemy, type);
            wishHeading = enemy->gunTurn.z * RADIANS;
            wishPitch = enemy->gunTurn.x * RADIANS;
        }
        wishPitchMost = -(most * c);
        wishHeadingMost = s * most;
    }
    wrong.x = (wishPitch - angle.x) * 4.0;
    wrong.y = angleDifference(wishHeading, angle.y) * 4.0;
    wrong.z = angleDifference(wishBank, angle.z) * 5.0;
    wrong.x += rate.x * -2.5;
    wrong.y += rate.y * -2.5;
    wrong.z -= rate.z * 2.5;
    if (rate.x >= wishPitchMost) {
        if (wrong.x > 0)
            wrong.x = 0;
    } else if (rate.x <= -wishPitchMost) {
        if (wrong.x < 0)
            wrong.x = 0;
    }
    if (rate.y >= wishHeadingMost) {
        if (wrong.y > 0)
            wrong.y = 0;
    } else if (rate.y <= -wishHeadingMost) {
        if (wrong.y < 0)
            wrong.y = 0;
    }
    wrong = addVectors(&twist, &wrong);
    acceleration = copyVector(&wrong);
    spin = moveVectorBy(&rate, &acceleration, step);
    next = moveVectorBy(&angle, &spin, step);
    angle.x = normalAngle(next.x);
    angle.y = normalAngle(next.y);
    angle.z = normalAngle(next.z);
    thrust = scaleVector(&thrust, 0);
    if (mode == BACKWARDS || mode == AIM_BACKWARDS) {
        if (speed > 0)
            speed = -speed;
        power = -524288;
    }
    thrust.z = strength * power;
    if (going.z >= speed && thrust.z > 0)
        thrust.z = -going.z;
    if (going.z <= speed && thrust.z < 0)
        thrust.z = -going.z;
    thrust.x += going.x * -0.1;
    thrust.y += going.y * -0.1;
    thrust = addVectors(&push, &thrust);
    acceleration = copyVector(&thrust);
    going = moveVectorBy(&going, &acceleration, step);
    world = vectorFromEnemy(enemy, &going);
    next = moveVectorBy(&at, &world, step);
    enemy->at.x = next.x;
    enemy->at.y = next.y;
    enemy->at.z = next.z;
    enemy->velocity.x = going.x;
    enemy->velocity.y = going.y;
    enemy->velocity.z = going.z;
    enemy->bank = angle.z * 32768.0 / PI;
    enemy->pitch = angle.x * 32768.0 / PI;
    enemy->heading = angle.y * 32768.0 / PI;
    enemy->spinRate.x = spin.z * 32768.0 / PI;
    enemy->spinRate.y = spin.x * 32768.0 / PI;
    enemy->spinRate.z = spin.y * 32768.0 / PI;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    enemy->preyDistance = range;
    low = lowestHeight(&enemy->at, type, enemy->at.y);
    high = ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y) - type->modelRadius;
    if (high < low)
        low = lowestHeight(&enemy->at, type, high - 1);
    y = enemy->at.y;
    if (y < low && y > high)
        enemy->at.y = (low + high) * 0.5f;
    else if (y < low) {
        if (low < high)
            enemy->at.y = low;
        else
            enemy->at.y = (low + high) * 0.5f;
    } else if (y > high) {
        if (high > low)
            enemy->at.y = high;
        else
            enemy->at.y = (low + high) * 0.5f;
    }
    clearPush(enemy);
}

/* How far away something must be if an enemy that turns so fast is not to touch it */
int turnDistance(ENEMY *enemy, ENEMYTYPE *type, int turn)
{
    float r, away;

    r = fabs(enemy->velocity.z / (turn * RADIANS));
    away = r + type->hitRadius + 131072.0f;
    return sqrt(away * away - r * r);
}

int isTooClose(ENEMY *enemy, ENEMYTYPE *type, int turn)
{
    int close = 0;

    if (turnDistance(enemy, type, turn) >= enemy->preyDistance)
        close = 1;
    return close;
}

/* Flies to the player and keeps a distance. Only the test below calls it */
void logicPursue(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    FVEC offset;
    int turn, speed, mode, ways;
    float strength = 1;

    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    if (type->fireStrength <= 16) {
        offset.x = 0;
        offset.y = 0;
        offset.z = (type->fireStrength - 1) << 19;
        offset = vectorFromBody(&prey, &offset);
        to = vectorToInt(&offset);
        to.x += prey.at.x;
        to.y += prey.at.y;
        to.z += prey.at.z;
    } else {
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
    }
    ways = getDogfightPosition(enemy);
    switch (enemy->state) {
    case ATTACK:
        mode = TO;
        if (type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = PURSUE;
        break;
    case RETREAT:
        mode = AWAY;
        strength = 0.25f;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case AVOID:
        enemy->state = PURSUE;
        break;
    case PURSUE:
        if (type->retreatDistance << 16 > enemy->preyDistance)
            mode = BACKWARDS;
        else {
            mode = TO;
            if (enemy->preyDistance < 0x80000)
                speed = speedForward;
        }
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
}

void tryPursue(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x100000;
    type->attackDistance = 48;
    type->retreatDistance = 8;
    logicPursue(enemy, type);
}

void moveEnemyMines(void)
{
    MINE *mine;
    int away, n;

    for (mine = enemyMines; mine < &enemyMines[100]; mine++)
        if (mine->used) {
            BODY shape;

            shape.at.x = mine->at.x;
            shape.at.y = mine->at.y;
            shape.at.z = mine->at.z;
            shape.pitch = mine->pitch;
            shape.bank = 0;
            shape.heading = mine->heading;
            addObjectToWorld(&shape.at, (int)mineModel, mineBox.size);
            if (isNear(mine, ship.at.x, ship.at.y, ship.at.z, &away)) {
                n = mulDiv(abs(mine->distance - away), 65536, mine->distance);
                if (n < 0x4000)
                    n = 0x4000;
                hitShip(fixMul(n, mine->power));
                mine->used = 0;
            }
            if (!mine->used)
                newExplosion(&shape.at, 100000, 1, 1);
            mine->time += frameTime;
            if (mine->time > mine->lifeTime) {
                BODY body;

                body.at.x = mine->at.x;
                body.at.y = mine->at.y;
                body.at.z = mine->at.z;
                newExplosion(&body.at, 100000, 1, 1);
                mine->used = 0;
                mine->lifeTime = 0;
            }
        }
}

/* Nothing calls it */
MINE *addEnemyMine(int x, int y, int z, int owner, int range, int power, int lifeTime)
{
    int i;
    MINE *mine;

    for (i = 0; i < 100; i++)
        if (!enemyMines[i].used)
            break;
    if (i == 100)
        return 0;
    mine = &enemyMines[i];
    mine->at.x = x;
    mine->at.y = y;
    mine->at.z = z;
    mine->used = 1;
    mine->pitch = 0;
    mine->heading = 0;
    mine->owner = owner;
    mine->distance = range;
    mine->power = power;
    mine->lifeTime = lifeTime;
    mine->time = 0;
    mine->awake = 0;
    return mine;
}

MINE *dropEnemyMine(VEC *at, int range, int power, int lifeTime)
{
    int i;
    MINE *mine;

    for (i = 0; i < 100; i++)
        if (!enemyMines[i].used)
            break;
    if (i == 100)
        return 0;
    mine = &enemyMines[i];
    mine->used = 1;
    mine->at.x = at->x;
    mine->at.y = at->y;
    mine->at.z = at->z;
    mine->pitch = 0;
    mine->heading = 0;
    mine->owner = 0x10000;
    mine->distance = range;
    mine->power = power;
    mine->lifeTime = lifeTime;
    mine->time = 0;
    mine->awake = 0;
    return mine;
}

/* "Miner": flies past the player and leaves a mine */
void logicMiner(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int turn, speed, power, range, mode, ways;
    float strength = 1;

    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
        enemy->last = FAR_AWAY;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    power = type->fireStrength;
    range = type->retreatDistance << 16;
    if (enemy->state != AVOID && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    ways = getDogfightPosition(enemy);
    switch (enemy->state) {
    case ATTACK:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        strength = 1;
        mode = TO;
        if (ways == PREY_AHEAD)
            enemy->state = PURSUE;
        break;
    case RETREAT:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        speed *= 2;
        strength = 1;
        mode = AWAY;
        turn /= 2;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case AVOID:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        speed *= 2;
        strength = 1;
        mode = AWAY;
        turn /= 2;
        if (enemy->preyDistance > 0x80000)
            enemy->state = PURSUE;
        break;
    case PURSUE:
        to.x = prey.at.x + fixMul(prey.m[2], 0x180000);
        to.y = prey.at.y;
        to.z = prey.at.z + fixMul(prey.m[8], 0x180000);
        mode = TO;
        strength = 1;
        if (enemy->last < enemy->preyDistance) {
            enemy->state = RETREAT;
            if (shield > 0) {
                float x, z;
                int away;

                x = DELTA(prey.at.x, enemy->at.x);
                z = DELTA(prey.at.z, enemy->at.z);
                away = sqrt(x * x + z * z);
                if (away > 0x80000)
                    dropEnemyMine(&enemy->at, range, power, 0x80000);
            }
            enemy->last = FAR_AWAY;
        } else
            enemy->last = enemy->preyDistance;
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (enemy->state == ATTACK && type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void tryMiner(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x100000;
    type->retreatDistance = 16;
    type->attackDistance = 32;
    logicMiner(enemy, type);
}

/* "T&B", what most enemies do: comes near, turns away, gets out of the player's sights in different ways */
void attackRetreat(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int turn, speed, mode = TO, ways;
    float strength = 1;
    int x, y, z;

    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
        enemy->speed = type->fireVelocity;
        return;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    if (enemy->state == ATTACK && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    x = prey.at.x;
    y = prey.at.y;
    z = prey.at.z;
    to.x = x;
    to.y = y;
    to.z = z;
    ways = getDogfightPosition(enemy);
    switch (ways) {
    case HEAD_ON:
        if (enemy->preyDistance < 0x200000)
            enemy->state = RETREAT;
        break;
    case PREY_BEHIND:
        if (enemy->state != FLY_TO) {
            double bank;

            if (speedForward * 2 > speed) {
                strength = 2;
                speed = speedForward * 2;
            }
            bank = enemy->bank;
            if (bank < 30 * (32768 / 180.0) && bank > -30 * (32768 / 180.0))
                enemy->state = LOOP;
            else if (enemy->bank > 0)
                enemy->state = LEFT;
            else
                enemy->state = RIGHT;
        }
        break;
    case PREY_AHEAD:
        if (type->attackDistance << 16 > enemy->preyDistance)
            speed = speedForward;
        break;
    }
    switch (enemy->state) {
    case ATTACK:
        if (ways == PREY_AHEAD)
            mode = ON_SPOT;
        else
            mode = TO;
        if (type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = RETREAT;
        break;
    case RETREAT:
        if (speedForward * 2 > speed)
            speed = speedForward * 2;
        turn /= 8;
        mode = AWAY;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case STOP:
        speed = 0;
        mode = ON_SPOT;
        break;
    case AVOID:
        if (speedForward * 2 > speed)
            speed = speedForward * 2;
        mode = AWAY;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case LEFT:
        enemy->flyTo.x = prey.at.x - fixMul(0x100000, cosine(prey.heading));
        enemy->flyTo.y = prey.at.y;
        enemy->flyTo.z = prey.at.z + fixMul(0x100000, sine(prey.heading));
        mode = TO;
        enemy->state = FLY_TO;
        enemy->last = FAR_AWAY;
        break;
    case RIGHT:
        enemy->flyTo.x = prey.at.x + fixMul(0x100000, cosine(prey.heading));
        enemy->flyTo.y = prey.at.y;
        enemy->flyTo.z = prey.at.z - fixMul(0x100000, sine(prey.heading));
        mode = TO;
        enemy->state = FLY_TO;
        enemy->last = FAR_AWAY;
        break;
    case LOOP:
        enemy->flyTo.x = prey.at.x;
        enemy->flyTo.y = prey.at.y + 0x100000;
        enemy->flyTo.z = prey.at.z;
        mode = TO;
        enemy->state = FLY_TO;
        enemy->last = FAR_AWAY;
        break;
    case FLY_TO:
        mode = TO;
        to.x = enemy->flyTo.x;
        to.y = enemy->flyTo.y;
        to.z = enemy->flyTo.z;
        if (enemy->last > enemy->preyDistance)
            enemy->last = enemy->preyDistance;
        else
            enemy->state = RETREAT;
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (type->attackDistance << 16 > enemy->preyDistance && enemy->preySeen == 1) {
        type->fireVelocity = speed * 2;
        enemyShootsInTime(enemy, type, 0);
        type->fireVelocity = enemy->speed;
    }
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

/* attackRetreat with short distances. Nothing calls it */
void attackRetreatClose(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x100000;
    type->retreatDistance = 8;
    type->attackDistance = 48;
    attackRetreat(enemy, type);
}

/* "B&Z": dives at the player and climbs to the sky again */
void logicBoomAndZoom(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int ways, turn, speed, mode;
    float strength = 1;

    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->flyTo.x = enemy->at.x;
        enemy->state = ATTACK;
        enemy->flyTo.y = enemy->at.y;
        enemy->preyDistance = FAR_AWAY;
        enemy->flyTo.z = enemy->at.z;
        enemy->speed = type->fireVelocity;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    enemy->preySeen = 0;
    if (enemy->state == ATTACK && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    ways = getDogfightPosition(enemy);
    switch (enemy->state) {
    case ATTACK:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        if (speed < speedForward * 2)
            speed = speedForward * 2;
        strength = 1;
        mode = TO;
        if (ways == PREY_AHEAD && enemy->preyDistance < 0x200000)
            enemy->state = PURSUE;
        else if (ways == PREY_IS_BEHIND || type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = RETREAT;
        break;
    case RETREAT:
        to.x = prey.at.x;
        to.y = skyHeight;
        to.z = prey.at.z;
        if (speed < speedForward * 2)
            speed = speedForward * 2;
        mode = TO;
        strength = 1;
        if (enemy->at.y > skyHeight || enemy->preyDistance > 0x300000)
            enemy->state = ATTACK;
        break;
    case AVOID:
        mode = AWAY;
        if (enemy->preyDistance > 0x80000)
            enemy->state = RETREAT;
        break;
    case PURSUE:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        if (speedForward > speed)
            speed = speedForward;
        mode = ON_SPOT;
        turn = 0x8000;
        strength = 1;
        if (ways == PREY_IS_BEHIND || type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = RETREAT;
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (enemy->preySeen == 1) {
        type->fireVelocity = speed * 2;
        enemyShootsInTime(enemy, type, 0);
        type->fireVelocity = enemy->speed;
    }
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void tryBoomAndZoom(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x4000;
    type->thrustSpeed = 0x100000;
    type->retreatDistance = 16;
    type->attackDistance = 48;
    logicBoomAndZoom(enemy, type);
}

/* "SG": stays near the place where it began */
void logicSurfaceGuard(ENEMY *enemy, ENEMYTYPE *type)
{
    int speed, turn, mode, homeX, homeZ, changed, range, meets;
    double fromHome;
    VEC to;
    float z, x, strength;

    strength = 1;

    changed = 0;

    if (FALL == enemy->state) {
        fallEnemy(enemy, type);
        return;
    }
    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = GUARD;
        enemy->preyDistance = FAR_AWAY;
        enemy->last = GUARD;
        enemy->flyTo.x = enemy->at.x;
        enemy->flyTo.y = enemy->at.y;
        enemy->flyTo.z = enemy->at.z;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    range = type->attackDistance << 16;
    homeX = enemy->flyTo.x;
    x = DELTA(homeX, enemy->at.x);
    homeZ = enemy->flyTo.z;
    z = DELTA(homeZ, enemy->at.z);
    fromHome = sqrt(x * x + z * z);
    if (range < fromHome)
        speed = 0;
    if (enemy->state == ATTACK && speed && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    if (enemy->last != enemy->state) {
        changed = 1;
        enemy->last = enemy->state;
    }
    switch (enemy->state) {
    case ATTACK:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        strength = 1;
        mode = TO;
        if (!speed) {
            if (playerSees(enemy) < 0)
                enemy->state = RETREAT;
        } else if (!changed && type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = PURSUE;
        break;
    case RETREAT:
        to.x = homeX;
        to.y = enemy->flyTo.y;
        to.z = homeZ;
        strength = 1;
        mode = TO;
        speed = fromHome;
        if (fromHome < 524288)
            enemy->state = GUARD;
        break;
    case AVOID:
        mode = AWAY;
        if (!changed && enemy->preyDistance > 0x80000)
            enemy->state = RETREAT;
        break;
    case PURSUE:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        strength = 1;
        if (!speed) {
            mode = TO;
            if (playerSees(enemy) < 0)
                enemy->state = RETREAT;
        } else if (!changed && type->retreatDistance << 16 > enemy->preyDistance) {
            mode = BACKWARDS;
            if (speedForward > speed)
                speed = speedForward;
        }
        break;
    case GUARD:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        speed = 0;
        mode = ON_SPOT;
        if (!changed && enemy->preyDistance < range)
            enemy->state = ATTACK;
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (enemySees(enemy) == 1)
        enemyShootsInTime(enemy, type, 0);
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
    meets = enemy->state == PURSUE || enemy->state == ATTACK || enemy->state == GUARD;
    meets *= enemy->preyDistance < 0x40000;
    meets *= !changed;
    if (meets) {
        damageEnemy(enemy, type, 0x10000, 1000, to);
        hitPreyNear(&to, 0x80000, 0x8000);
    }
}

void trySurfaceGuard(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x80000;
    type->retreatDistance = 8;
    type->attackDistance = 32;
    logicSurfaceGuard(enemy, type);
}

int facesPlace(ENEMY *e, VEC *to);

/* "CG" and "CG2": the same in the caverns, half way between floor and ceiling */
void logicChamberGuard2(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int homeX, homeZ, range, speed, turn, mode, changed = 0, meets;
    float strength = 1, x, z;
    double fromHome;

    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = GUARD;
        enemy->preyDistance = FAR_AWAY;
        enemy->last = GUARD;
        enemy->flyTo.x = enemy->at.x;
        enemy->at.y = (ceilingHeight(enemy->at.z, enemy->at.x, enemy->at.y) + heightBelow(enemy->at.z, enemy->at.x, enemy->at.y)) / 2;
        enemy->flyTo.y = enemy->at.y;
        switch (enemy->hash) {
        case 1:
            enemy->flyTo.y = type->hitRadius / 2 + enemy->at.y;
            break;
        case 2:
            enemy->flyTo.y = type->hitRadius + enemy->at.y;
            break;
        case 3:
            enemy->flyTo.y = enemy->at.y - type->hitRadius / 2;
            break;
        }
        enemy->flyTo.z = enemy->at.z;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    range = type->attackDistance << 16;
    homeX = enemy->flyTo.x;
    x = DELTA(homeX, enemy->at.x);
    homeZ = enemy->flyTo.z;
    z = DELTA(homeZ, enemy->at.z);
    fromHome = sqrt(x * x + z * z);
    if (range < fromHome)
        speed = 0;
    if (enemy->state == ATTACK && speed && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    if (enemy->last != enemy->state) {
        changed = 1;
        enemy->last = enemy->state;
    }
    switch (enemy->state) {
    case ATTACK:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        strength = 1;
        mode = TO;
        if (!speed) {
            if (playerSees(enemy) < 0)
                enemy->state = RETREAT;
        } else if (!changed && type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = PURSUE;
        break;
    case RETREAT:
        to.x = homeX;
        to.y = enemy->flyTo.y;
        to.z = homeZ;
        strength = 1;
        mode = TO;
        speed = fromHome;
        if (fromHome < 524288)
            enemy->state = GUARD;
        break;
    case AVOID:
        enemy->state = GUARD;
        enemy->velocity.x = 0;
        enemy->velocity.y = 0;
        enemy->velocity.z = 0;
        break;
    case PURSUE:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        strength = 1;
        if (!speed) {
            mode = TO;
            if (playerSees(enemy) < 0)
                enemy->state = RETREAT;
        } else if (!changed && type->retreatDistance << 16 > enemy->preyDistance) {
            mode = ON_SPOT;
            speed = 0;
        }
        break;
    case GUARD:
        to.x = prey.at.x;
        to.y = prey.at.y;
        to.z = prey.at.z;
        speed = 0;
        mode = ON_SPOT;
        if (!changed && enemy->preyDistance < range)
            enemy->state = ATTACK;
        break;
    }
    if (!facesPlace(enemy, &to)) {
        speed = 0;
        enemy->velocity.x = 0;
        enemy->velocity.y = 0;
        enemy->velocity.z = 0;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (enemySees(enemy) == 1)
        enemyShootsInTime(enemy, type, 0);
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
    meets = enemy->state == PURSUE || enemy->state == ATTACK || enemy->state == GUARD;
    meets *= enemy->preyDistance < 0x40000;
    meets *= !changed;
    if (meets) {
        damageEnemy(enemy, type, 0x10000, 1000, to);
        hitPreyNear(&to, 0x80000, 0x8000);
    }
}

void tryChamberGuard2(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x80000;
    type->retreatDistance = 8;
    type->attackDistance = 32;
    logicChamberGuard2(enemy, type);
}

/* "B&R": flies backwards into a slow player; when it is hit there, it explodes */
void logicBackAndRam(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int turn, speed, mode, ram = 0;
    float strength = 1;

    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = ATTACK;
        enemy->preyDistance = FAR_AWAY;
        enemy->last = enemy->health;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    if (enemy->state != AVOID && isTooClose(enemy, type, turn))
        enemy->state = AVOID;
    to.x = prey.at.x;
    to.y = prey.at.y;
    to.z = prey.at.z;
    if (enemy->state != AVOID)
        switch (getDogfightPosition(enemy)) {
        case HEAD_ON:
            if (type->attackDistance << 16 > enemy->preyDistance)
                enemy->state = RETREAT;
            break;
        case BEHIND_PREY:
            if (enemy->preyDistance < 0x180000 && speedForward > speed)
                speed = speedForward;
            break;
        case PREY_BEHIND:
            if (speed < speedForward * 2)
                speed = speedForward * 2;
            break;
        }
    switch (enemy->state) {
    case ATTACK:
        mode = TO;
        if (type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = RETREAT;
        else {
            int least = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->modelRadius + 16;

            if (enemy->at.y < least)
                enemy->state = RETREAT;
        }
        break;
    case RETREAT:
        mode = AWAY;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case AVOID:
        strength = 1;
        if (speedForward < 0x20000 && enemy->preyDistance < 0x200000) {
            mode = BACKWARDS;
            if (enemy->velocity.z > 0)
                enemy->velocity.z = 0;
            ram = 1;
        } else
            mode = AWAY;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    case PURSUE:
        speed = speedForward;
        mode = ON_SPOT;
        if (type->attackDistance << 16 < enemy->preyDistance)
            enemy->state = ATTACK;
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (enemy->preyDistance < 0x400000 && enemy->preySeen == 1)
        enemyShootsInTime(enemy, type, 0);
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
    if (ram && enemy->last != enemy->health) {
        VEC at;

        at.x = enemy->at.x;
        at.y = enemy->at.y;
        at.z = enemy->at.z;
        damageEnemy(enemy, type, 0x10000, 1000, at);
        hitPreyNear(&at, 0x200000, 0x4000);
    }
    enemy->last = enemy->health;
}

void tryBackAndRam(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x80000;
    type->retreatDistance = 2;
    type->attackDistance = 48;
    logicBackAndRam(enemy, type);
}

/* "Bonzi": a kamikaze. The first hit does not kill it, it only makes it come */
void logicKamikaze(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int turn, mode, speed;
    float strength = 1;

    if (enemy->state == 0) {
        clearPush(enemy);
        enemy->state = ATTACK;
        enemy->speed = type->fireVelocity;
        enemy->preyDistance = FAR_AWAY;
        enemy->health = 0x10000;
        enemy->last = 0x10000;
    }
    if (enemy->state == FALL) {
        fallEnemy(enemy, type);
        return;
    }
    turn = type->rotationSpeed;
    speed = type->thrustSpeed;
    to.x = prey.at.x;
    to.y = prey.at.y;
    to.z = prey.at.z;
    if (enemy->preyDistance < 0x40000 && enemy->preyDistance % 5 == 0)
        enemy->state = KAMIKAZE;
    switch (enemy->state) {
    case ATTACK:
        strength = 1;
        to.y = 0x100000 + to.y;
        mode = TO;
        if (type->retreatDistance << 16 > enemy->preyDistance)
            enemy->state = PURSUE;
        break;
    case PURSUE:
        strength = 1;
        speed = speedForward;
        mode = ON_SPOT;
        if (type->retreatDistance << 16 > enemy->preyDistance) {
            mode = AIM_BACKWARDS;
            speed = 0x80000;
        }
        if (enemy->last != enemy->health) {
            enemy->state = KAMIKAZE;
            enemy->health = 0x10000;
        }
        break;
    case KAMIKAZE:
        speed = 0x200000;
        if (enemy->preyDistance <= speed)
            speed = enemy->preyDistance * 4;
        mode = ON_SPOT;
        enemy->health = 0x10000;
        if (enemy->preyDistance < 0x40000) {
            damageEnemy(enemy, type, 0x10000, 1000, to);
            hitPreyNear(&to, 0x80000, 0x4000);
        }
        break;
    }
    steerEnemy(enemy, type, speed, turn, strength, &to, mode);
    if (type->retreatDistance << 16 > enemy->preyDistance && enemySees(enemy) == 1) {
        if (type->fireVelocity < speed * 2)
            type->fireVelocity = speed * 2;
        enemyShootsInTime(enemy, type, 0);
        type->fireVelocity = enemy->speed;
    }
    if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void tryKamikaze(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x80000;
    type->retreatDistance = 32;
    type->attackDistance = 48;
    logicKamikaze(enemy, type);
}

/* Is there room beside the box in a square of the caverns? 1 above it, -1 below it or there is no box, 0 nowhere */
int roomPastBox(int x, int z)
{
    int floors[4], ceilings[4], z2, n, bottom, top;

    x &= 127;
    z &= 127;
    floors[0] = cavernSquares[z][x].floor;
    floors[1] = cavernSquares[z][x + 1 & 127].floor;
    z2 = z + 1 & 127;
    floors[2] = cavernSquares[z2][x + 1 & 127].floor;
    floors[3] = cavernSquares[z2][x].floor;
    ceilings[0] = cavernSquares[z][x].ceiling;
    ceilings[1] = cavernSquares[z][x + 1 & 127].ceiling;
    ceilings[2] = cavernSquares[z2][x + 1 & 127].ceiling;
    ceilings[3] = cavernSquares[z2][x].ceiling;
    n = 0;
    if (ceilings[0] - floors[0] > 0x500)
        n++;
    if (ceilings[1] - floors[1] > 0x500)
        n++;
    if (ceilings[2] - floors[2] > 0x500)
        n++;
    if (ceilings[3] - floors[3] > 0x500)
        n++;
    if (n > 1) {
        bottom = cavernBoxes[z][x].bottom;
        top = cavernBoxes[z][x].top;
        n = 0;
        if (top == bottom)
            return -1;
        if (bottom - floors[0] > 0x500)
            n++;
        if (bottom - floors[1] > 0x500)
            n++;
        if (bottom - floors[2] > 0x500)
            n++;
        if (bottom - floors[3] > 0x500)
            n++;
        if (n > 2)
            return -1;
        n = 0;
        if (ceilings[0] - top > 0x500)
            n++;
        if (ceilings[1] - top > 0x500)
            n++;
        if (ceilings[2] - top > 0x500)
            n++;
        if (ceilings[3] - top > 0x500)
            n++;
        if (n > 2)
            return 1;
    }
    return 0;
}

/* The corner of a square with the most room between the floor and the ceiling. Nothing calls it */
int roomiestCorner(int *x, int *z)
{
    int n, room, i, most = 0, same = 0, ceilings[4], floors[4], xs[4], zs[4], bottom, top;

    xs[0] = *x & 127;
    zs[0] = *z & 127;
    xs[1] = *x + 1 & 127;
    zs[1] = *z & 127;
    xs[2] = *x + 1 & 127;
    zs[2] = *z + 1 & 127;
    xs[3] = *x & 127;
    zs[3] = *z + 1 & 127;
    floors[0] = cavernSquares[zs[0]][xs[0]].floor;
    floors[1] = cavernSquares[zs[1]][xs[1]].floor;
    floors[2] = cavernSquares[zs[2]][xs[2]].floor;
    floors[3] = cavernSquares[zs[3]][xs[3]].floor;
    ceilings[0] = cavernSquares[zs[0]][xs[0]].ceiling;
    ceilings[1] = cavernSquares[zs[1]][xs[1]].ceiling;
    ceilings[2] = cavernSquares[zs[2]][xs[2]].ceiling;
    ceilings[3] = cavernSquares[zs[3]][xs[3]].ceiling;
    n = -1;
    for (i = 0; i < 4; i++) {
        room = ceilings[i] - floors[i];
        if (room > most) {
            most = room;
            n = i;
        }
        if (room == most)
            same++;
    }
    if (n < 0)
        return 0;
    *x = xs[n];
    *z = zs[n];
    if (same == 4)
        return -2;
    bottom = cavernBoxes[*z][*x].bottom;
    top = cavernBoxes[*z][*x].top;
    if (top == bottom)
        return -1;
    return 1;
}

void resetSeekTry(void)
{
    seekTry = 0;
}

/* Marks where an enemy can pass a box in the caverns: 5 without a box, 4 above it */
void markCavernBoxes(void)
{
    int x, z;

    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++)
            if (cavernMarks[z][x] == 2)
                switch (roomPastBox(x, z)) {
                case -1:
                    cavernMarks[z][x] = 5;
                    break;
                case 0:
                    cavernMarks[z][x] = 0;
                    break;
                case 1:
                    cavernMarks[z][x] = 4;
                    break;
                }
}

/* Which way to go from a square of the caverns to the player's: 1, 3, 5 or 7, or 0 if there is none. The field around the
   player is filled from the square on; squares with a mark up to least are closed */
int findCavernWay(int x, int z, int order, int least)
{
    int left, top, i, j, k, changed, startX, across, down, toX, toZ, way, startZ;

    if (invisibleTime)
        return 0;
    order &= 3;
    startX = seekStartX[order];
    startZ = seekStartZ[order];
    across = seekAcross[order];
    down = seekDown[order];
    toX = computeGridX(prey.at.x);
    toZ = computeGridZ(prey.at.z);
    if (cavernMarks[toZ][toX] < 2)
        return 0;
    if (toX == x && toZ == z)
        return 0;
    left = toX - 10 & 127;
    top = toZ - 10 & 127;
    x = x - left & 127;
    z = z - top & 127;
    toX = toX - left & 127;
    toZ = toZ - top & 127;
    memset(cavernWayField, 0, sizeof(cavernWayField));
    cavernWayField[z][x] = 1;
    k = seekOffsetX[seekTry];
    i = toX + k;
    if (cavernMarks[toZ + top & 127][left + i & 127] > least)
        toX = i;
    else {
        i = toX - k * 2;
        if (cavernMarks[toZ + top & 127][left + i & 127] > least)
            toX = i;
    }
    k = seekOffsetZ[seekTry];
    if (cavernMarks[toZ + top + k & 127][toX + left & 127] > least)
        toZ += k;
    else if (cavernMarks[top - k * 2 + toZ & 127][toX + left & 127] > least)
        toZ -= k * 2;
    while (!cavernWayField[toZ][toX]) {
        changed = 0;
        for (j = startZ; j < 21 && j >= 0; j += down)
            for (i = startX; i < 21 && i >= 0; i += across)
                if (cavernWayField[j][i]) {
                    if (j < 20 && !cavernWayField[j + 1][i] && cavernMarks[top + j + 1 & 127][i + left & 127] > least) {
                        cavernWayField[j + 1][i] = 1;
                        changed++;
                    }
                    if (i < 20 && !cavernWayField[j][i + 1] && cavernMarks[top + j & 127][i + left + 1 & 127] > least) {
                        cavernWayField[j][i + 1] = 3;
                        changed++;
                    }
                    if (j > 0 && !cavernWayField[j - 1][i] && cavernMarks[top + j - 1 & 127][i + left & 127] > least) {
                        cavernWayField[j - 1][i] = 5;
                        changed++;
                    }
                    if (i > 0 && !cavernWayField[j][i - 1] && cavernMarks[top + j & 127][i + left - 1 & 127] > least) {
                        cavernWayField[j][i - 1] = 7;
                        changed++;
                    }
                }
        if (!changed)
            return 0;
    }
    for (i = 0; i < 256; i++) {
        way = (unsigned char)cavernWayField[toZ][toX];
        if (!way)
            return 0;
        toX -= seekStepX[way];
        toZ -= seekStepZ[way];
        if (toX < 0)
            error("Out of it 1!");
        if (toZ < 0)
            error("Out of it 1!");
        if (toX > 20)
            error("Out of it 1!");
        if (toZ > 20)
            error("Out of it 1!");
        if (toX == x && toZ == z)
            break;
    }
    return i == 256 ? 0 : way;
}

void fireAtPrey(ENEMY *enemy, ENEMYTYPE *type)
{
    if (type->logic != 61) {
        if (enemySees(enemy) == 1)
            enemyShootsInTime(enemy, type, 0);
        if (type->secondWeaponDistance << 16 > enemy->preyDistance) {
            aimAhead(enemy, type);
            fireSecondaryWeapon(enemy, type);
        }
    }
}

/* Does an enemy look at a place, up to 5 degrees? */
int facesPlace(ENEMY *enemy, VEC *to)
{
    FVEC way;
    float heading, pitch, range, dp;

    way.x = DELTA(to->x, enemy->at.x);
    way.y = DELTA(to->y, enemy->at.y);
    way.z = DELTA(to->z, enemy->at.z);
    range = sqrt(way.x * way.x + way.z * way.z);
    heading = angleOfVector(way.x, way.z);
    pitch = -angleOfVector(way.y, range);
    heading = angleDifference(heading, enemy->heading * RADIANS);
    dp = pitch - enemy->pitch * RADIANS;
    if (fabs(heading) < PI / 36 && fabs(dp) < PI / 36)
        return 1;
    return 0;
}

/* Are all the squares between two in the caverns? */
int lineIsOpen(int z1, int x1, int z2, int x2)
{
    int dx, dz, d, i, step = 1, n, z, x;

    if (x2 < x1) {
        n = z1;
        z1 = z2;
        z2 = n;
        n = x1;
        x1 = x2;
        x2 = n;
    }
    dx = x2 - x1;
    dz = z2 - z1;
    x = x1;
    z = z1;
    if (dz < 0) {
        dz = -dz;
        step = -1;
    }
    if (dx < dz) {
        d = dx * 2 - dz;
        for (i = 0; i <= dz; i++) {
            if (cavernMarks[z % 128][x % 128] < 2)
                return 0;
            if (d > 0) {
                x++;
                d -= dz;
            }
            z += step;
            d += dx;
        }
    } else {
        d = dz * 2 - dx;
        for (i = 0; i <= dx; i++) {
            if (cavernMarks[z % 128][x % 128] < 2)
                return 0;
            if (d > 0) {
                z += step;
                d -= dx;
            }
            x++;
            d += dz;
        }
    }
    return 1;
}

/* Is the way through the caverns straight to the player? Nothing calls it */
int seesThroughCavern(ENEMY *enemy)
{
    int dx, dz, x, z, x2, z2;

    x = computeGridX(enemy->at.x);
    z = computeGridZ(enemy->at.z);
    x2 = computeGridX(prey.at.x);
    z2 = computeGridZ(prey.at.z);
    dx = x2 - x;
    dz = z2 - z;
    if (abs(dx) > 64) {
        if (dx < 0)
            x2 = x + dx + 128;
        else
            x = x2 - dx + 128;
    }
    if (abs(dz) > 64) {
        if (dz < 0)
            z2 = z + dz + 128;
        else
            z = z2 - dz + 128;
    }
    return lineIsOpen(z, x, z2, x2);
}

/* "S&D": finds its way through the caverns to the player and explodes there. It stays away as far as *closest, which gets
   less while it does not hurt the player */
void logicSeekAndDestroy(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC to;
    int away, x, z, way, floor, ceiling, speed = 0, turn = 32768;
    int *closest = &enemy->last, *wait = &enemy->speed, *lastShield = &enemy->pathStep;

    to.x = prey.at.x;
    to.y = prey.at.y;
    to.z = prey.at.z;
    if (enemy->state == 0) {
        clearPush(enemy);
        *closest = 0x400000;
        *wait = 0x20000;
        *lastShield = shield;
    }
    if (seekTry >= 3) {
        enemy->velocity.x = 0;
        enemy->velocity.y = 0;
        enemy->velocity.z = 0;
        enemy->state = FULL;
        steerEnemy(enemy, type, 0, turn, 1, &to, TO);
    } else {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, prey.at.x + (seekOffsetX[seekTry] << 19), prey.at.y, prey.at.z + (seekOffsetZ[seekTry] << 19));
        if (away < 0x40000) {
            to.x = enemy->at.x;
            to.y = enemy->at.y;
            to.z = enemy->at.z;
            damageEnemy(enemy, type, 0x10000, 1000, to);
            hitPreyNear(&to, 0x80000, 0x8000);
        }
        if (*closest > away) {
            enemy->state = LINE_OF_SIGHT;
            enemy->velocity.x = 0;
            enemy->velocity.y = 0;
            enemy->velocity.z = 0;
            steerEnemy(enemy, type, 0, turn, 1, &to, TO);
            seekTry++;
            *wait -= frameTime;
            if (*wait < 0) {
                *wait = 0x30000;
                if (*lastShield <= shield) {
                    *closest -= 0x80000;
                    if (*closest < 0)
                        *closest = 0;
                } else
                    *lastShield = shield;
            }
        } else {
            x = computeGridX(enemy->at.x);
            z = computeGridZ(enemy->at.z);
            if (type->logic != 61)
                way = findCavernWay(x, z, enemy->hash, 3);
            else
                way = findCavernWay(x, z, enemy->hash, 4);
            if (!way) {
                enemy->velocity.x = 0;
                enemy->velocity.y = 0;
                enemy->velocity.z = 0;
                enemy->state = GUARD;
                steerEnemy(enemy, type, 0, turn, 1, &to, TO);
            } else {
                enemy->state = SEEK;
                to.x = ((seekStepX[way] + x & 127) << 19) + 0x40000;
                to.z = ((seekStepZ[way] + z & 127) << 19) + 0x40000;
                floor = heightBelow(to.z, to.x, enemy->at.y);
                ceiling = ceilingHeight(to.z, to.x, enemy->at.y);
                if (floor > 0)
                    to.y = enemy->at.y;
                else if (ceiling > 0)
                    to.y = enemy->at.y;
                else
                    to.y = (ceiling + floor) / 2;
                if (facesPlace(enemy, &to))
                    speed = type->thrustSpeed;
                else {
                    enemy->velocity.x = 0;
                    enemy->velocity.y = 0;
                    enemy->velocity.z = 0;
                }
                steerEnemy(enemy, type, speed, turn, 1, &to, TO);
            }
            seekTry++;
        }
    }
    fireAtPrey(enemy, type);
}

void trySeekAndDestroy(ENEMY *enemy, ENEMYTYPE *type)
{
    type->rotationSpeed = 0x8000;
    type->thrustSpeed = 0x80000;
    type->retreatDistance = 32;
    type->attackDistance = 48;
    logicSeekAndDestroy(enemy, type);
}

/* "SSD": the same on the floor */
void logicSurfaceSeekAndDestroy(ENEMY *enemy, ENEMYTYPE *type)
{
    seekAndDestroy(enemy, type);
    enemy->pitch = 0;
    enemy->spinRate.y = 0;
    enemy->bank = 0;
    enemy->spinRate.x = 0;
    enemy->at.y = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y);
    if (enemySees(enemy) == 1)
        enemyShootsInTime(enemy, type, 0);
    if (type->secondWeaponDistance << 16 > enemy->preyDistance) {
        aimAhead(enemy, type);
        fireSecondaryWeapon(enemy, type);
    }
}

void endOfSeekAndDestroy(ENEMY *enemy, ENEMYTYPE *type)
{
}

/* Turns as the gun and shoots. Nothing calls it */
void turnAndShoot(ENEMY *enemy, ENEMYTYPE *type)
{
    aimAhead(enemy, type);
    enemy->heading = enemy->gunTurn.z;
    enemy->pitch = enemy->gunTurn.x;
    enemyShootsInTime(enemy, type, 0);
}

void logicPathFollow(ENEMY *enemy, ENEMYTYPE *type)
{
}
