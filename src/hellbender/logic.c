#include "game.h"

/* A way through the air or over the ground; loop: from the last point to the first */
typedef struct { int groundCourse, count, periodic; VEC points[150]; } COURSE;

extern unsigned char cavernMarks[128][128];
extern int activeEnemyCount;
extern ENEMY *activeEnemies[];
COURSE *findCourse(int number);
void addBall(VEC *at);
int distance(), enemyPtrToIndex(), findMissileAt(), playSFXPan(), heightBelow(), computeGridX(), computeGridZ();
float vectorLength(FVEC *vector), dotVectors(FVEC *a, FVEC *b);
FVEC directionOf(FVEC *vector);
int enemySees(ENEMY *e);
void logicSeekAndDestroy(ENEMY *e, ENEMYTYPE *t);

COURSE trail;
int trailFirst, trailNext;

static char wayField[21][21];

int trailStarted = 0;
int wayStepX[10] = { 0, 0, 1, 1, 1, 0, -1, -1, -1, 0 };
int wayStepZ[10] = { 0, 1, 1, 0, -1, -1, -1, 0, 1, 0 };
int wayStartX[4] = { 0, 20, 20, 0 };
int wayStartZ[4] = { 0, 0, 20, 20 };
int wayAcross[4] = { 1, -1, -1, 1 };
int wayDown[4] = { 1, 1, -1, -1 };
int wayTry = 0;
int wayOffsetX[3] = { 0, -1, 1 };
int wayOffsetZ[3] = { 0, -1, 1 };

int isNearPoint(VEC *a, VEC *b, int distance);
int nearestCoursePoint(ENEMY *e, COURSE *course);
int passedCoursePoint(ENEMY *e, COURSE *course);
unsigned wrapCoursePoint(COURSE *course, int *number);
void coursePoint(ENEMY *e, COURSE *course, VEC *point);
void nextCoursePoint(ENEMY *e, COURSE *course, VEC *point);
void aimAtPoint(ENEMY *e, VEC *point);
void followCourse(ENEMY *e, ENEMYTYPE *t, COURSE *course);
void followGroundCourse(ENEMY *e, ENEMYTYPE *t, COURSE *course);
void followCourseAttitude(ENEMY *e, ENEMYTYPE *t, COURSE *course);

static VEC lastTrailPoint;

/* Attacks for half a minute, then leaves for the sky */
void logicAttackAndEscape(ENEMY *enemy, ENEMYTYPE *type)
{
    VEC p, ball;
    int size;

    switch (enemy->state) {
    case 0:
        enemy->time = 0;
    case 200:
    case 201:
    case 600:
    case 900:
    case 2000:
    case 2008:
    case 2009:
    case 2011:
    case 2012:
        attackRetreat(enemy, type);
        enemy->time += frameTime;
        if (enemy->time > 30 << 16) {
            enemy->time = 0;
            enemy->state = 3000;
        }
        break;
    case 3000:
        p.x = enemy->at.x;
        p.y = skyHeight;
        p.z = enemy->at.z;
        size = 200000;
        if (isNearPoint(&enemy->at, &p, size)) {
            ball.x = enemy->at.x;
            ball.y = enemy->at.y;
            ball.z = enemy->at.z;
            addBall(&ball);
            enemy->health = 0;
        }
        aimAtPoint(enemy, &p);
        flyEnemy(enemy, type, type->rotationSpeed + enemy->extraTurn, type->thrustSpeed + enemy->extraSpeed, 1);
        break;
    }
}

void logicFollowGroundPath(ENEMY *enemy, ENEMYTYPE *type)
{
    COURSE *course;
    VEC p;

    if (type->path < 0)
        error("Bad course ID passed to logicFollowPath");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    switch (enemy->state) {
    case 0:
        enemy->state = 2;
        enemy->pathPoint = nearestCoursePoint(enemy, course);
        break;
    case 2:
        coursePoint(enemy, course, &p);
        enemy->at.x = p.x;
        enemy->at.y = p.y;
        enemy->at.z = p.z;
        enemy->state = 3;
        break;
    case 3:
        followGroundCourse(enemy, type, course);
        break;
    default:
        error("logicFollowGroundPath: unknown logic phase");
    }
    enemyShootsInTime(enemy, type, 0x200000);
}

void logicFollowPathAttitude(ENEMY *enemy, ENEMYTYPE *type)
{
    COURSE *course;
    VEC p;

    if (type->path < 0)
        error("Bad course ID passed to logicFollowPathAttitude");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    switch (enemy->state) {
    case 0:
        enemy->state = 2;
        enemy->pathPoint = nearestCoursePoint(enemy, course);
        break;
    case 2:
        coursePoint(enemy, course, &p);
        enemy->at.x = p.x;
        enemy->at.y = p.y;
        enemy->at.z = p.z;
        nextCoursePoint(enemy, course, &p);
        enemy->heading = atan2(DELTA(p.x, enemy->at.x), DELTA(p.z, enemy->at.z)) * 32768.0 / PI;
        if (enemy->heading > 0x8000)
            enemy->heading |= 0xffff0000;
        else if (enemy->heading < -0x8000)
            enemy->heading &= 0xffff;
        enemy->state = 3;
        break;
    case 3:
        followCourseAttitude(enemy, type, course);
        break;
    default:
        error("logicFollowGroundPath: unknown logic phase");
    }
    enemyShootsInTime(enemy, type, 0x200000);
}

/* Follows its way, but attacks when the player comes near */
void logicPathDogfight(ENEMY *enemy, ENEMYTYPE *type)
{
    COURSE *course;
    VEC p;
    int speed, turn, size;

    if (type->path < 0)
        error("Bad course ID passed to logicFollowPath");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    size = fixMul(20000, 0x80000);
    switch (enemy->state) {
    case 0:
        attackRetreat(enemy, type);
        enemy->state = 2;
        enemy->pathPoint = nearestCoursePoint(enemy, course);
        break;
    case 2:
        coursePoint(enemy, course, &p);
        aimAtPoint(enemy, &p);
        if (isNearPoint(&enemy->at, &p, size))
            enemy->state = 3;
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        if (course->groundCourse) {
            enemy->at.x = p.x;
            enemy->at.y = p.y;
            enemy->at.z = p.z;
            enemy->state = 3;
        } else
            flyEnemy(enemy, type, turn, speed, 1);
        break;
    case 3:
        followCourse(enemy, type, course);
        if (isNearPoint(&enemy->at, &ship.at, type->attackDistance << 16))
            enemy->state = 200;
        if (enemySees(enemy) == 1)
            enemyShootsInTime(enemy, type, 0);
        if (type->secondWeapon && type->secondWeaponDistance << 16 > enemy->preyDistance) {
            aimAhead(enemy, type);
            fireSecondaryWeapon(enemy, type);
        }
        break;
    case 200:
    case 201:
    case 600:
    case 2000:
        attackRetreat(enemy, type);
        if (!isNearPoint(&enemy->at, &ship.at, type->retreatDistance << 16)) {
            enemy->pathPoint = nearestCoursePoint(enemy, course);
            enemy->state = 3;
        }
        break;
    default:
        error("logicPathDogfight: unknown logic phase");
    }
}

void logicFollowPath(ENEMY *enemy, ENEMYTYPE *type)
{
    COURSE *course;
    VEC p;
    int speed, turn;

    if (type->path < 0)
        error("Bad course ID passed to logicFollowPath");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    switch (enemy->state) {
    case 0:
        enemy->state = 2;
        enemy->pathPoint = nearestCoursePoint(enemy, course);
        break;
    case 2:
        coursePoint(enemy, course, &p);
        if (isNearPoint(&enemy->at, &p, 0x80000))
            enemy->state = 3;
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        if (course->groundCourse) {
            enemy->at.x = p.x;
            enemy->at.y = p.y;
            enemy->at.z = p.z;
            enemy->state = 3;
        } else
            steerEnemy(enemy, type, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        followCourse(enemy, type, course);
        if (enemySees(enemy) == 1)
            enemyShootsInTime(enemy, type, 0);
        if (type->secondWeapon) {
            aimAhead(enemy, type);
            fireSecondaryWeapon(enemy, type);
        }
        break;
    default:
        error("logicFollowPath: unknown logic phase");
    }
}

/* Follows its way to the end and is gone */
void logicTransportDisappear(ENEMY *enemy, ENEMYTYPE *type)
{
    COURSE *course;
    VEC p;
    int speed, turn;

    if (type->path < 0)
        error("Bad course ID passed to logicTransportDisappear");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    switch (enemy->state) {
    case 0:
        enemy->state = 2;
        enemy->pathPoint = nearestCoursePoint(enemy, course);
        break;
    case 2:
        coursePoint(enemy, course, &p);
        if (isNearPoint(&enemy->at, &p, 524000))
            enemy->state = 3;
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        if (course->groundCourse) {
            enemy->at.x = p.x;
            enemy->at.y = p.y;
            enemy->at.z = p.z;
            enemy->state = 3;
        } else
            steerEnemy(enemy, type, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        coursePoint(enemy, course, &p);
        if (course->count - enemy->pathPoint == 1 && isNearPoint(&enemy->at, &p, 524000)) {
            VEC ball;

            enemy->health = 0;
            ball.x = enemy->at.x;
            ball.y = enemy->at.y;
            ball.z = enemy->at.z;
            addBall(&ball);
            sayFile(type->escapeSound);
        }
        followCourse(enemy, type, course);
        break;
    default:
        error("logicTransportDisappear: unknown logic phase");
    }
}

/* Takes off, follows its way, lands and goes back */
void logicTransportTakeoffLand(ENEMY *enemy, ENEMYTYPE *type)
{
    int most, pitchDelta, bankDelta, speed, turn;
    COURSE *course;
    VEC p;

    if (type->path < 0)
        error("Bad course ID passed to logicTransportTakeoffLand");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    turn = type->rotationSpeed + enemy->extraTurn;
    switch (enemy->state) {
    case 0:
        enemy->state = 400;
        enemy->time = 0;
        enemy->pitch = 0;
        break;
    case 2:
        coursePoint(enemy, course, &p);
        if (isNearPoint(&enemy->at, &p, 1572000))
            enemy->state = 3;
        speed = type->thrustSpeed + enemy->extraSpeed;
        steerEnemy(enemy, type, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        coursePoint(enemy, course, &p);
        if (enemy->pathStep == 1) {
            if (course->count - enemy->pathPoint == 1 && isNearPoint(&enemy->at, &p, 1572000)) {
                enemy->state = 1001;
                enemy->aim.x = 0;
            }
        } else if (!enemy->pathPoint && isNearPoint(&enemy->at, &p, 1572000)) {
            enemy->state = 1001;
            enemy->aim.x = 0;
        }
        followCourse(enemy, type, course);
        break;
    case 400:
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        enemy->time += frameTime;
        if (enemy->time > 0x40000) {
            enemy->state = 2;
            enemy->time = 0;
        }
        break;
    case 1000:
        enemy->at.y -= fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        pitchDelta = -enemy->pitch;
        bankDelta = -enemy->bank;
        most = fixMul(turn, frameTime);
        if (pitchDelta > most)
            pitchDelta = most;
        if (pitchDelta < -most)
            pitchDelta = -most;
        enemy->pitch += fixMul(pitchDelta, frameTime);
        enemy->bank += fixMul(bankDelta, frameTime);
        if (heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->groundY > enemy->at.y) {
            enemy->state = 2000;
            enemy->time = 0;
            if (enemy->pathStep == 1)
                enemy->pathStep = -1;
            else
                enemy->pathStep = 1;
        }
        break;
    case 1001:
        p.x = ship.at.x + fixMul(enemy->m[2], 0x80000);
        p.y = ship.at.y + fixMul(enemy->m[5], 0x80000);
        p.z = ship.at.z + fixMul(enemy->m[8], 0x80000);
        steerEnemy(enemy, type, 0, turn, 0.5f, &p, 0);
        if (enemy->velocity.z <= 20) {
            enemy->state = 1000;
            enemy->velocity.z = 0;
        }
        break;
    case 2000:
        enemy->time += frameTime;
        if (enemy->time > 0x40000) {
            enemy->state = 400;
            enemy->time = 0;
        }
        break;
    default:
        error("logicTransportTakeoffLand: unknown logic phase");
    }
}

/* Takes off, follows its way, lands, takes off again and leaves for the sky: then the mission is lost */
void logicTransportTakeoffLandLeave(ENEMY *enemy, ENEMYTYPE *type)
{
    int most, pitchDelta, bankDelta, speed, turn;
    COURSE *course;
    VEC p, ball;

    if (type->path < 0)
        error("Bad course ID passed to logicTransportTakeoffLandLeave");
    course = findCourse(type->path);
    if (!course)
        error("Bad course ID for enemy");
    if (!course->count)
        error("No course points for course");
    turn = type->rotationSpeed + enemy->extraTurn;
    speed = type->thrustSpeed + enemy->extraSpeed;
    switch (enemy->state) {
    case 0:
        enemy->state = 400;
        enemy->time = 0;
        enemy->pitch = 0;
        break;
    case 2:
        coursePoint(enemy, course, &p);
        aimAtPoint(enemy, &p);
        if (isNearPoint(&enemy->at, &p, 524000))
            enemy->state = 3;
        speed = type->thrustSpeed + enemy->extraSpeed;
        turn = type->rotationSpeed + enemy->extraTurn;
        flyEnemy(enemy, type, turn, speed, 1);
        break;
    case 3:
        coursePoint(enemy, course, &p);
        if (course->count - enemy->pathPoint == 1 && isNearPoint(&enemy->at, &p, 524000)) {
            enemy->state = 1001;
            enemy->aim.x = 0;
        }
        followCourse(enemy, type, course);
        break;
    case 400:
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        enemy->time += frameTime;
        if (enemy->time > 0x40000) {
            enemy->state = 2;
            enemy->time = 0;
        }
        break;
    case 1000:
        enemy->at.y -= fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        pitchDelta = -enemy->pitch;
        bankDelta = -enemy->bank;
        most = fixMul(turn, frameTime);
        if (pitchDelta > most)
            pitchDelta = most;
        if (pitchDelta < -most)
            pitchDelta = -most;
        enemy->pitch += fixMul(pitchDelta, frameTime);
        enemy->bank += fixMul(bankDelta, frameTime);
        if (heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->groundY > enemy->at.y) {
            enemy->state = 2000;
            enemy->time = 0;
            if (enemy->pathStep == 1)
                enemy->pathStep = -1;
            else
                enemy->pathStep = 1;
        }
        break;
    case 1001:
        p.x = ship.at.x + fixMul(enemy->m[2], 0x80000);
        p.y = ship.at.y + fixMul(enemy->m[5], 0x80000);
        p.z = ship.at.z + fixMul(enemy->m[8], 0x80000);
        steerEnemy(enemy, type, 0, turn, 0.5f, &p, 0);
        if (enemy->velocity.z <= 20) {
            enemy->state = 1000;
            enemy->velocity.z = 0;
        }
        break;
    case 2000:
        enemy->time += frameTime;
        if (enemy->time > 0x40000) {
            enemy->state = 2001;
            enemy->time = 0;
        }
        break;
    case 2001:
        enemy->at.y += fixMul(0x40000, frameTime);
        enemy->heading += fixMul(0x1000, frameTime);
        enemy->time += frameTime;
        if (enemy->time > 0x40000) {
            enemy->state = 3000;
            enemy->time = 0;
        }
        break;
    case 3000:
        p.x = enemy->at.x;
        p.y = skyHeight;
        p.z = enemy->at.z;
        if (isNearPoint(&enemy->at, &p, 524000)) {
            ball.x = enemy->at.x;
            ball.y = enemy->at.y;
            ball.z = enemy->at.z;
            addBall(&ball);
            enemy->health = 0;
            missionLost = 1;
            sayFile(type->escapeSound);
        }
        steerEnemy(enemy, type, speed, turn, 0.5f, &p, 0);
        break;
    default:
        error("logicTransportTakeoffLandLeave: unknown logic phase");
    }
}

/* Cannot be seen for some seconds when a missile comes */
void cloakEnemy(ENEMY *enemy, ENEMYTYPE *type)
{
    int index;
    int n;
    VEC at;

    attackRetreat(enemy, type);
    index = enemyPtrToIndex(enemy);
    if (findMissileAt(index, &n)) {
        if (!enemy->cloaked) {
            if (missiles[n].clock > 65536) {
                at.x = enemy->at.x;
                at.y = enemy->at.y;
                at.z = enemy->at.z;
                enemy->cloaked = 1;
                enemy->cloakTime = 0;
                playSFXPan("cloak-b.wav", 4, &at);
            }
        } else {
            enemy->cloakTime += frameTime;
            if (enemy->cloakTime > 5 << 16) {
                at.x = enemy->at.x;
                at.y = enemy->at.y;
                at.z = enemy->at.z;
                enemy->cloaked = 0;
                playSFXPan("uncloak2.wav", 4, &at);
                enemy->cloakTime = 0;
            }
        }
    } else if (enemy->cloaked) {
        enemy->cloakTime += frameTime;
        if (enemy->cloakTime > 3 << 16) {
            at.x = enemy->at.x;
            at.y = enemy->at.y;
            at.z = enemy->at.z;
            enemy->cloaked = 0;
            playSFXPan("uncloak2.wav", 4, &at);
            enemy->cloakTime = 0;
        }
    }
}

/* Flies to the point of its way that is next */
void followCourse(ENEMY *enemy, ENEMYTYPE *type, COURSE *course)
{
    int speed, turn;
    VEC p, next;

    speed = type->thrustSpeed + enemy->extraSpeed;
    turn = type->rotationSpeed + enemy->extraTurn;
    coursePoint(enemy, course, &p);
    steerEnemy(enemy, type, speed, turn, 0.5f, &p, 0);
    if (passedCoursePoint(enemy, course))
        nextCoursePoint(enemy, course, &next);
}

/* The same on the ground, always upright */
void followGroundCourse(ENEMY *enemy, ENEMYTYPE *type, COURSE *course)
{
    int speed, turn, difference;
    int sinA, cosA, sinB, cosB, sinC, cosC, aheadX, aheadZ;
    VEC p;

    speed = enemy->extraSpeed + type->thrustSpeed;
    turn = enemy->extraTurn + type->rotationSpeed;
    coursePoint(enemy, course, &p);
    aimAtPoint(enemy, &p);
    enemy->at.y = p.y;
    if (DISTANCE(p.x, enemy->at.x) < 0x80000 && DISTANCE(p.z, enemy->at.z) < 0x80000) {
        nextCoursePoint(enemy, course, &p);
        aimAtPoint(enemy, &p);
    }
    turn = fixMul(turn, frameTime);
    speed = fixMul(speed, frameTime);
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    aheadX = fixMul(sinC, cosA);
    aheadZ = fixMul(cosC, cosA);
    difference = (enemy->aim.z << 16) - (enemy->heading << 16) >> 16;
    if (difference > 0x8000)
        difference |= 0xffff0000;
    else if (difference < -0x8000)
        difference &= 0xffff;
    enemy->heading = enemy->heading + fixMul(difference, turn) & 0xffff;
    enemy->at.x += fixMul(speed, aheadX);
    enemy->at.y = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->groundY;
    enemy->at.z += fixMul(speed, aheadZ);
}

/* The same, but it leans as the ground does */
void followCourseAttitude(ENEMY *enemy, ENEMYTYPE *type, COURSE *course)
{
    int step;
    int speed, turn, pitchDelta, headingDelta, bankDelta, dx, dz, before, behind, right, left, sideX, sideZ;
    int sinA, cosA, sinB, cosB, sinC, cosC, aheadX, aheadZ;
    VEC p;

    speed = enemy->extraSpeed + type->thrustSpeed;
    turn = enemy->extraTurn + type->rotationSpeed;
    coursePoint(enemy, course, &p);
    aimAtPoint(enemy, &p);
    enemy->at.y = p.y;
    if (DISTANCE(p.x, enemy->at.x) < 0x80000 && DISTANCE(p.z, enemy->at.z) < 0x80000) {
        nextCoursePoint(enemy, course, &p);
        aimAtPoint(enemy, &p);
    }
    turn = fixMul(turn, frameTime);
    step = fixMul(speed, frameTime);
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    aheadX = fixMul(sinC, cosA);
    aheadZ = fixMul(cosC, cosA);
    dx = fixMul(type->hitRadius, enemy->m[2]);
    dz = fixMul(type->hitRadius, enemy->m[8]);
    before = heightBelow(enemy->at.z + dz, enemy->at.x + dx, enemy->at.y);
    behind = heightBelow(enemy->at.z - dz, enemy->at.x - dx, enemy->at.y);
    enemy->aim.x = atan2(behind - before, type->hitRadius * 2) * 32768.0 / PI;
    sideX = fixMul(type->hitRadius, enemy->m[0]);
    sideZ = fixMul(type->hitRadius, enemy->m[6]);
    right = heightBelow(enemy->at.z - sideZ, enemy->at.x + sideX, enemy->at.y);
    left = heightBelow(enemy->at.z + sideZ, enemy->at.x - sideX, enemy->at.y);
    enemy->aim.y = atan2(left - right, type->hitRadius * 2) * 32768.0 / PI;
    pitchDelta = enemy->aim.x - enemy->pitch;
    bankDelta = enemy->aim.y - enemy->bank;
    headingDelta = (enemy->aim.z << 16) - (enemy->heading << 16) >> 16;
    if (headingDelta > 0x8000)
        headingDelta |= 0xffff0000;
    else if (headingDelta < -0x8000)
        headingDelta &= 0xffff;
    enemy->pitch += fixMul(pitchDelta, turn);
    enemy->bank += fixMul(bankDelta, turn);
    enemy->heading = enemy->heading + fixMul(headingDelta, turn) & 0xffff;
    enemy->at.x += fixMul(step, aheadX);
    enemy->at.y = heightBelow(enemy->at.z, enemy->at.x, enemy->at.y) + type->groundY;
    enemy->at.z += fixMul(step, aheadZ);
}

/* The point of its way that an enemy goes to */
void coursePoint(ENEMY *enemy, COURSE *course, VEC *point)
{
    *point = course->points[enemy->pathPoint];
}

/* Goes on to the next point */
void nextCoursePoint(ENEMY *enemy, COURSE *course, VEC *point)
{
    if (enemy->pathStep == 1)
        enemy->pathPoint++;
    else
        enemy->pathPoint--;
    if (wrapCoursePoint(course, &enemy->pathPoint) > 0 && !course->periodic)
        enemy->pathStep = -enemy->pathStep;
    *point = course->points[enemy->pathPoint];
}

/* The point some points after the one an enemy goes to */
VEC coursePointAhead(ENEMY *enemy, COURSE *course, int ahead)
{
    int n;

    if (enemy->pathStep == 1)
        n = enemy->pathPoint + ahead;
    else
        n = enemy->pathPoint - ahead;
    wrapCoursePoint(course, &n);
    return course->points[n];
}

/* Behind the end: a round way begins again, any other goes back. True if the number changed */
unsigned wrapCoursePoint(COURSE *course, int *number)
{
    int from = *number, to = from;

    if (course->periodic) {
        if (from < 0)
            to = course->count - abs(from) % course->count;
        if (from >= course->count)
            to = from % course->count;
    } else {
        if (from < 0)
            to = abs(from) % course->count;
        if (from >= course->count)
            to = course->count - from % course->count - 1;
    }
    *number = to;
    return to != from;
}

/* Where an enemy has to look to see a place */
void aimAtPoint(ENEMY *enemy, VEC *point)
{
    float z, x;
    double y;

    x = DELTA(point->x, enemy->at.x);
    z = DELTA(point->z, enemy->at.z);
    enemy->aim.z = atan2(x, z) * 32768.0 / PI;
    y = DELTA(point->y, enemy->at.y);
    enemy->aim.x = -atan2(y, sqrt(x * x + z * z)) * 32768.0 / PI;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
}

int isNearPoint(VEC *a, VEC *b, int distance)
{
    int way;

    way = DISTANCE(b->x, a->x);
    if (way < distance) {
        way = DISTANCE(b->y, a->y);
        if (way < distance) {
            way = DISTANCE(b->z, a->z);
            if (way < distance)
                return 1;
        }
    }
    return 0;
}

/* Is an enemy as far from the last point as the next one is? */
int passedCoursePoint(ENEMY *enemy, COURSE *course)
{
    VEC from;
    FVEC way, gone;
    int x, y, z;
    float length;

    from = coursePointAhead(enemy, course, -1);
    {
        VEC to;

        coursePoint(enemy, course, &to);
        x = enemy->at.x;
        y = enemy->at.y;
        z = enemy->at.z;
        way.x = DELTA(to.x, from.x);
        way.y = DELTA(to.y, from.y);
        way.z = DELTA(to.z, from.z);
    }
    length = vectorLength(&way);
    way = directionOf(&way);
    gone.x = DELTA(x, from.x);
    gone.y = DELTA(y, from.y);
    gone.z = DELTA(z, from.z);
    if (dotVectors(&gone, &way) >= length)
        return 1;
    return 0;
}

void curveSpeeds(float *a, float *b, float *c, float *d, float t), curvePlaces(float *a, float *b, float *c, float *d, float t);

/* Flies in a curve through four points. Nothing calls it */
void fitCurve(ENEMY *enemy, COURSE *course, int speed, int lean)
{
    VEC p1, p2, p3, p0;
    float t, a, b, c2, d, x3, x2, x1, x0, y3, y2, y1, y0, z3, z2, z1, z0, ratio, vx, vy, vz;
    double dx, dy, dz;
    float sz, sy, sx;
    int dh;
    int sinA, cosA, sinB, cosB, sinC, cosC, m[9], minusSinA;
    float step;

    t = enemy->curveTime;
    p0 = coursePointAhead(enemy, course, -1);
    p1 = coursePointAhead(enemy, course, 0);
    p2 = coursePointAhead(enemy, course, 1);
    p3 = coursePointAhead(enemy, course, 2);
    curveSpeeds(&a, &b, &c2, &d, t);
    x0 = p0.x;
    x3 = p3.x;
    x2 = p2.x;
    x1 = p1.x;
    sx = d * x3 + c2 * x2 + b * x1 + a * x0;
    y0 = p0.y;
    y3 = p3.y;
    y2 = p2.y;
    y1 = p1.y;
    sy = d * y3 + c2 * y2 + b * y1 + a * y0;
    z0 = p0.z;
    z3 = p3.z;
    z2 = p2.z;
    z1 = p1.z;
    sz = d * z3 + c2 * z2 + b * z1 + a * z0;
    curvePlaces(&a, &b, &c2, &d, t);
    enemy->at.x = d * x3 + c2 * x2 + b * x1 + a * x0;
    enemy->at.y = d * y3 + c2 * y2 + b * y1 + a * y0;
    enemy->at.z = d * z3 + c2 * z2 + b * z1 + a * z0;
    dx = sx;
    dz = sz;
    enemy->aim.z = atan2(dx, dz) * 32768.0 / PI;
    dy = sy;
    enemy->aim.x = -atan2(dy, sqrt(sx * sx + sz * sz)) * 32768.0 / PI;
    if (enemy->aim.x > 0x4000) {
        enemy->aim.x = 0x8000 - enemy->aim.x;
        enemy->aim.z += 0x8000;
    }
    if (enemy->aim.x < -0x4000) {
        enemy->aim.x += 0x8000;
        enemy->aim.z += 0x8000;
    }
    dh = (enemy->aim.z << 16) - (enemy->heading << 16) >> 16;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    enemy->bank = -fixMul(dh, lean);
    enemy->heading = enemy->aim.z;
    enemy->pitch = enemy->aim.x;
    sinA = sine(enemy->pitch);
    cosA = cosine(enemy->pitch);
    sinB = sine(enemy->bank);
    cosB = cosine(enemy->bank);
    sinC = sine(enemy->heading);
    cosC = cosine(enemy->heading);
    m[2] = fixMul(sinC, cosA);
    minusSinA = -sinA;
    m[5] = minusSinA;
    m[8] = fixMul(cosC, cosA);
    vx = fixMul(speed, m[2]);
    vy = fixMul(speed, m[5]);
    vz = fixMul(speed, m[8]);
    if (dx != 0)
        ratio = vx / sx;
    else if (dy != 0)
        ratio = vy / sy;
    else if (dz != 0)
        ratio = vz / sz;
    else
        ratio = 0;
    step = frameTime * ratio / 65536.0;
    if (step < 0.0 || step >= 1.0)
        error("Curve parameter calculation failed");
    enemy->curveTime += step;
}

/* What the four points of a curve count for how fast it goes. The curve is at the first point at t = 0, at the second at 1/3,
   at the third at 2/3 and at the last at 1 */
void curveSpeeds(float *a, float *b, float *c, float *d, float t)
{
    *a = t * t * -13.5 + t * 18 - 5.5;
    *b = t * t * 40.5 - t * 45 + 9.0;
    *c = t * t * -40.5 + t * 36 - 4.5;
    *d = t * t * 13.5 - t * 9 + 1.0;
}

/* and for where it is */
void curvePlaces(float *a, float *b, float *c, float *d, float t)
{
    *a = t * t * t * -4.5 + t * t * 9 - t * 5.5 + 1.0;
    *b = t * t * t * 13.5 - t * t * 22.5 + t * 9;
    *c = t * t * t * -13.5 + t * t * 18 - t * 4.5;
    *d = t * t * t * 4.5 - t * t * 4.5 + t;
}

int nearestCoursePoint(ENEMY *enemy, COURSE *course)
{
    int i, away, least = 0x40000000, nearest;

    for (i = 0; i < course->count; i++) {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, course->points[i].x, course->points[i].y, course->points[i].z);
        if (away < least) {
            least = away;
            nearest = i;
        }
    }
    return nearest;
}

int distanceToCourse(ENEMY *enemy, COURSE *course)
{
    int i, away, least = 0x40000000;

    for (i = 0; i < course->count; i++) {
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, course->points[i].x, course->points[i].y, course->points[i].z);
        if (away < least)
            least = away;
    }
    return least;
}

void clearTrail(void)
{
    int i;

    for (i = 0; i < 150; i++) {
        trail.points[i].x = 0;
        trail.points[i].y = 0;
        trail.points[i].z = 0;
    }
    trail.count = 0;
    trailFirst = 0;
    trailNext = 0;
}

/* Remembers the last fifty places */
void leaveTrail(VEC *point)
{
    if (trailStarted) {
        if (distance(point->x, point->y, point->z, lastTrailPoint.x, lastTrailPoint.y, lastTrailPoint.z) < 0x80000)
            return;
    } else
        clearTrail();
    trail.points[trailNext].x = point->x;
    trail.points[trailNext].y = point->y;
    trail.points[trailNext].z = point->z;
    lastTrailPoint = trail.points[trailNext];
    trailStarted = 1;
    trailNext++;
    trailNext %= 50;
    if (trail.count < 50)
        trail.count++;
    else
        trailFirst = (trailNext + 1) % 50;
}

/* Is an enemy near that trail? Then it follows it */
int findTrail(ENEMY *enemy, int within)
{
    VEC *point;
    int i, away, least = 0x40000000;

    for (i = 0; i < trail.count; i++) {
        point = &trail.points[i];
        away = distance(enemy->at.x, enemy->at.y, enemy->at.z, point->x, point->y, point->z);
        if (away < least)
            least = away;
    }
    if (least < within) {
        enemy->pathPoint = i;
        enemy->state = 4;
        return 1;
    }
    return 0;
}

void resetWayTry(void)
{
    wayTry = 0;
}

/* Which way to go from a square of the caverns to the player's: 1, 3, 5 or 7, or 0 if there is none. The field around the
   player is filled from the square on. Nothing calls it */
int findWay(int x, int z, int order)
{
    int toZ, top, j, down, toX, changed, startX, way, across, startZ, i, left;

    order &= 3;
    startX = wayStartX[order];
    startZ = wayStartZ[order];
    across = wayAcross[order];
    down = wayDown[order];
    toX = computeGridX(ship.at.x);
    toZ = computeGridZ(ship.at.z);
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
    memset(wayField, 0, sizeof(wayField));
    wayField[z][x] = 1;
    if (cavernMarks[toZ + top & 127][toX + left + wayOffsetX[wayTry] & 127] > 1)
        toX += wayOffsetX[wayTry];
    else if (cavernMarks[toZ + top & 127][left - wayOffsetX[wayTry] * 2 + toX & 127] > 1)
        toX -= wayOffsetX[wayTry] * 2;
    if (cavernMarks[toZ + top + wayOffsetZ[wayTry] & 127][toX + left & 127] > 1)
        toZ += wayOffsetZ[wayTry];
    else if (cavernMarks[top - wayOffsetZ[wayTry] * 2 + toZ & 127][toX + left & 127] > 1)
        toZ -= wayOffsetZ[wayTry] * 2;
    while (!wayField[toZ][toX]) {
        changed = 0;
        for (j = startZ; j < 21 && j >= 0; j += down)
            for (i = startX; i < 21 && i >= 0; i += across)
                if (wayField[j][i]) {
                    if (j < 20 && !wayField[j + 1][i] && cavernMarks[top + j + 1 & 127][i + left & 127] > 1) {
                        wayField[j + 1][i] = 1;
                        changed++;
                    }
                    if (i < 20 && !wayField[j][i + 1] && cavernMarks[top + j & 127][i + left & 127] > 1) {
                        wayField[j][i + 1] = 3;
                        changed++;
                    }
                    if (j > 0 && !wayField[j - 1][i] && cavernMarks[top + j - 1 & 127][i + left & 127] > 1) {
                        wayField[j - 1][i] = 5;
                        changed++;
                    }
                    if (i > 0 && !wayField[j][i - 1] && cavernMarks[top + j & 127][i + left - 1 & 127] > 1) {
                        wayField[j][i - 1] = 7;
                        changed++;
                    }
                }
        if (!changed)
            return 0;
    }
    while ((way = (unsigned char)wayField[toZ][toX]) != 0) {
        toX -= wayStepX[way];
        toZ -= wayStepZ[way];
        if (toX < 0)
            error("Out of it 1!");
        if (toZ < 0)
            error("Out of it 1!");
        if (toX > 20)
            error("Out of it 1!");
        if (toZ > 20)
            error("Out of it 1!");
        if (toX == x && toZ == z)
            return way;
    }
    return 0;
}

void seekAndDestroy(ENEMY *enemy, ENEMYTYPE *type)
{
    logicSeekAndDestroy(enemy, type);
}

void killTunnelGuard(ENEMY *enemy, ENEMYTYPE *type)
{
}

/* Where a shuttle must be escorted, the enemies are after it instead of the player */
void chaseEscortedShip(void)
{
    int i;
    ENEMY *enemy;
    ENEMYTYPE *type;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        type = &enemyTypes[enemy->type];
        if (type->logic == 50 && type->friendly) {
            prey.at.x = enemy->at.x;
            prey.at.y = enemy->at.y;
            prey.at.z = enemy->at.z;
            prey.heading = enemy->heading;
            prey.pitch = enemy->pitch;
            prey.bank = enemy->bank;
            prey.m[0] = enemy->m[0];
            prey.m[1] = enemy->m[1];
            prey.m[2] = enemy->m[2];
            prey.m[3] = enemy->m[3];
            prey.m[4] = enemy->m[4];
            prey.m[5] = enemy->m[5];
            prey.m[6] = enemy->m[6];
            prey.m[7] = enemy->m[7];
            prey.m[8] = enemy->m[8];
            return;
        }
    }
}

int findEscortedShip(ENEMY **e, ENEMYTYPE **t)
{
    int i;
    ENEMY *enemy;
    ENEMYTYPE *type;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        type = &enemyTypes[enemy->type];
        if (type->logic == 50 && type->friendly) {
            *e = enemy;
            *t = type;
            return 1;
        }
    }
    *e = 0;
    *t = 0;
    return 0;
}
