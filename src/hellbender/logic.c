#include "game.h"

/* A way through the air or over the ground; loop: from the last point to the first */
typedef struct { int groundCourse, count, periodic; VEC points[150]; } COURSE;

extern unsigned char cavernMarks[128][128];
extern int liveEnemyCount;
extern ENEMY *liveEnemies[];
COURSE *findCourse(int n);
void addBall(VEC *at);
int distance(), enemyPtrToIndex(), findMissileAt(), playSFXPan(), heightBelow(), computeGridX(), computeGridZ();
float vectorLength(FVEC *v), dotVectors(FVEC *a, FVEC *b);
FVEC directionOf(FVEC *v);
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

int isNearPoint(VEC *a, VEC *b, int d);
int nearestCoursePoint(ENEMY *e, COURSE *c);
int passedCoursePoint(ENEMY *e, COURSE *c);
unsigned wrapCoursePoint(COURSE *c, int *n);
void coursePoint(ENEMY *e, COURSE *c, VEC *p);
void nextCoursePoint(ENEMY *e, COURSE *c, VEC *p);
void aimAtPoint(ENEMY *e, VEC *p);
void followCourse(ENEMY *e, ENEMYTYPE *t, COURSE *c);
void followGroundCourse(ENEMY *e, ENEMYTYPE *t, COURSE *c);
void followCourseAttitude(ENEMY *e, ENEMYTYPE *t, COURSE *c);

static VEC lastTrailPoint;

/* Attacks for half a minute, then leaves for the sky */
void logicAttackAndLeave(ENEMY *e, ENEMYTYPE *t)
{
    VEC p, q;

    switch (e->state) {
    case 0:
        e->time = 0;
    case 200:
    case 201:
    case 600:
    case 900:
    case 2000:
    case 2008:
    case 2009:
    case 2011:
    case 2012:
        attackRetreat(e, t);
        e->time += frameTime;
        if (e->time > 30 << 16) {
            e->time = 0;
            e->state = 3000;
        }
        break;
    case 3000:
        p.x = e->at.x;
        p.y = skyHeight;
        p.z = e->at.z;
        if (isNearPoint(&e->at, &p, 200000)) {
            q.x = e->at.x;
            q.y = e->at.y;
            q.z = e->at.z;
            addBall(&q);
            e->health = 0;
        }
        aimAtPoint(e, &p);
        flyEnemy(e, t, t->rotationSpeed + e->extraTurn, t->thrustSpeed + e->extraSpeed, 1);
        break;
    }
}

void logicFollowGroundPath(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;

    if (t->path < 0)
        error("Bad course ID passed to logicFollowPath");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    switch (e->state) {
    case 0:
        e->state = 2;
        e->pathPoint = nearestCoursePoint(e, c);
        break;
    case 2:
        coursePoint(e, c, &p);
        e->at.x = p.x;
        e->at.y = p.y;
        e->at.z = p.z;
        e->state = 3;
        break;
    case 3:
        followGroundCourse(e, t, c);
        break;
    default:
        error("logicFollowGroundPath: unknown logic phase");
    }
    enemyShootsInTime(e, t, 0x200000);
}

void logicFollowPathAttitude(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;

    if (t->path < 0)
        error("Bad course ID passed to logicFollowPathAttitude");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    switch (e->state) {
    case 0:
        e->state = 2;
        e->pathPoint = nearestCoursePoint(e, c);
        break;
    case 2:
        coursePoint(e, c, &p);
        e->at.x = p.x;
        e->at.y = p.y;
        e->at.z = p.z;
        nextCoursePoint(e, c, &p);
        e->heading = atan2(DELTA(p.x, e->at.x), DELTA(p.z, e->at.z)) * 32768.0 / PI;
        if (e->heading > 0x8000)
            e->heading |= 0xffff0000;
        else if (e->heading < -0x8000)
            e->heading &= 0xffff;
        e->state = 3;
        break;
    case 3:
        followCourseAttitude(e, t, c);
        break;
    default:
        error("logicFollowGroundPath: unknown logic phase");
    }
    enemyShootsInTime(e, t, 0x200000);
}

/* Follows its way, but attacks when the player comes near */
void logicPathDogfight(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;
    int speed, turn, size;

    if (t->path < 0)
        error("Bad course ID passed to logicFollowPath");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    size = fixMul(20000, 0x80000);
    switch (e->state) {
    case 0:
        attackRetreat(e, t);
        e->state = 2;
        e->pathPoint = nearestCoursePoint(e, c);
        break;
    case 2:
        coursePoint(e, c, &p);
        aimAtPoint(e, &p);
        if (isNearPoint(&e->at, &p, size))
            e->state = 3;
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        if (c->groundCourse) {
            e->at.x = p.x;
            e->at.y = p.y;
            e->at.z = p.z;
            e->state = 3;
        } else
            flyEnemy(e, t, turn, speed, 1);
        break;
    case 3:
        followCourse(e, t, c);
        if (isNearPoint(&e->at, &ship.at, t->attackDistance << 16))
            e->state = 200;
        if (enemySees(e) == 1)
            enemyShootsInTime(e, t, 0);
        if (t->secondWeapon && t->secondWeaponDistance << 16 > e->preyDistance) {
            aimAhead(e, t);
            fireSecondaryWeapon(e, t);
        }
        break;
    case 200:
    case 201:
    case 600:
    case 2000:
        attackRetreat(e, t);
        if (!isNearPoint(&e->at, &ship.at, t->retreatDistance << 16)) {
            e->pathPoint = nearestCoursePoint(e, c);
            e->state = 3;
        }
        break;
    default:
        error("logicPathDogfight: unknown logic phase");
    }
}

void logicFollowPath(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;
    int speed, turn;

    if (t->path < 0)
        error("Bad course ID passed to logicFollowPath");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    switch (e->state) {
    case 0:
        e->state = 2;
        e->pathPoint = nearestCoursePoint(e, c);
        break;
    case 2:
        coursePoint(e, c, &p);
        if (isNearPoint(&e->at, &p, 0x80000))
            e->state = 3;
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        if (c->groundCourse) {
            e->at.x = p.x;
            e->at.y = p.y;
            e->at.z = p.z;
            e->state = 3;
        } else
            steerEnemy(e, t, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        followCourse(e, t, c);
        if (enemySees(e) == 1)
            enemyShootsInTime(e, t, 0);
        if (t->secondWeapon) {
            aimAhead(e, t);
            fireSecondaryWeapon(e, t);
        }
        break;
    default:
        error("logicFollowPath: unknown logic phase");
    }
}

/* Follows its way to the end and is gone */
void logicTransportDisappear(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;
    int speed, turn;

    if (t->path < 0)
        error("Bad course ID passed to logicTransportDisappear");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    switch (e->state) {
    case 0:
        e->state = 2;
        e->pathPoint = nearestCoursePoint(e, c);
        break;
    case 2:
        coursePoint(e, c, &p);
        if (isNearPoint(&e->at, &p, 524000))
            e->state = 3;
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        if (c->groundCourse) {
            e->at.x = p.x;
            e->at.y = p.y;
            e->at.z = p.z;
            e->state = 3;
        } else
            steerEnemy(e, t, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        coursePoint(e, c, &p);
        if (c->count - e->pathPoint == 1 && isNearPoint(&e->at, &p, 524000)) {
            VEC q;

            e->health = 0;
            q.x = e->at.x;
            q.y = e->at.y;
            q.z = e->at.z;
            addBall(&q);
            sayFile(t->escapeSound);
        }
        followCourse(e, t, c);
        break;
    default:
        error("logicTransportDisappear: unknown logic phase");
    }
}

/* Takes off, follows its way, lands and goes back */
void logicTransportTakeoffLand(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p;
    int speed, turn, dp, db, most;

    if (t->path < 0)
        error("Bad course ID passed to logicTransportTakeoffLand");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    turn = t->rotationSpeed + e->extraTurn;
    switch (e->state) {
    case 0:
        e->state = 400;
        e->time = 0;
        e->pitch = 0;
        break;
    case 2:
        coursePoint(e, c, &p);
        if (isNearPoint(&e->at, &p, 1572000))
            e->state = 3;
        speed = t->thrustSpeed + e->extraSpeed;
        steerEnemy(e, t, speed, turn, 0.5f, &p, 0);
        break;
    case 3:
        coursePoint(e, c, &p);
        if (e->pathStep == 1) {
            if (c->count - e->pathPoint == 1 && isNearPoint(&e->at, &p, 1572000)) {
                e->state = 1001;
                e->aim.x = 0;
            }
        } else if (!e->pathPoint && isNearPoint(&e->at, &p, 1572000)) {
            e->state = 1001;
            e->aim.x = 0;
        }
        followCourse(e, t, c);
        break;
    case 400:
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        e->time += frameTime;
        if (e->time > 0x40000) {
            e->state = 2;
            e->time = 0;
        }
        break;
    case 1000:
        e->at.y -= fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        dp = -e->pitch;
        db = -e->bank;
        most = fixMul(turn, frameTime);
        if (dp > most)
            dp = most;
        if (dp < -most)
            dp = -most;
        e->pitch += fixMul(dp, frameTime);
        e->bank += fixMul(db, frameTime);
        if (heightBelow(e->at.z, e->at.x, e->at.y) + t->groundY > e->at.y) {
            e->state = 2000;
            e->time = 0;
            if (e->pathStep == 1)
                e->pathStep = -1;
            else
                e->pathStep = 1;
        }
        break;
    case 1001:
        p.x = ship.at.x + fixMul(e->m[2], 0x80000);
        p.y = ship.at.y + fixMul(e->m[5], 0x80000);
        p.z = ship.at.z + fixMul(e->m[8], 0x80000);
        steerEnemy(e, t, 0, turn, 0.5f, &p, 0);
        if (e->velocity.z <= 20) {
            e->state = 1000;
            e->velocity.z = 0;
        }
        break;
    case 2000:
        e->time += frameTime;
        if (e->time > 0x40000) {
            e->state = 400;
            e->time = 0;
        }
        break;
    default:
        error("logicTransportTakeoffLand: unknown logic phase");
    }
}

/* Takes off, follows its way, lands, takes off again and leaves for the sky: then the mission is lost */
void logicTransportTakeoffLandLeave(ENEMY *e, ENEMYTYPE *t)
{
    COURSE *c;
    VEC p, q;
    int speed, turn, most, dp, db;

    if (t->path < 0)
        error("Bad course ID passed to logicTransportTakeoffLandLeave");
    c = findCourse(t->path);
    if (!c)
        error("Bad course ID for enemy");
    if (!c->count)
        error("No course points for course");
    turn = t->rotationSpeed + e->extraTurn;
    speed = t->thrustSpeed + e->extraSpeed;
    switch (e->state) {
    case 0:
        e->state = 400;
        e->time = 0;
        e->pitch = 0;
        break;
    case 2:
        coursePoint(e, c, &p);
        aimAtPoint(e, &p);
        if (isNearPoint(&e->at, &p, 524000))
            e->state = 3;
        speed = t->thrustSpeed + e->extraSpeed;
        turn = t->rotationSpeed + e->extraTurn;
        flyEnemy(e, t, turn, speed, 1);
        break;
    case 3:
        coursePoint(e, c, &p);
        if (c->count - e->pathPoint == 1 && isNearPoint(&e->at, &p, 524000)) {
            e->state = 1001;
            e->aim.x = 0;
        }
        followCourse(e, t, c);
        break;
    case 400:
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        e->time += frameTime;
        if (e->time > 0x40000) {
            e->state = 2;
            e->time = 0;
        }
        break;
    case 1000:
        e->at.y -= fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        dp = -e->pitch;
        db = -e->bank;
        most = fixMul(turn, frameTime);
        if (dp > most)
            dp = most;
        if (dp < -most)
            dp = -most;
        e->pitch += fixMul(dp, frameTime);
        e->bank += fixMul(db, frameTime);
        if (heightBelow(e->at.z, e->at.x, e->at.y) + t->groundY > e->at.y) {
            e->state = 2000;
            e->time = 0;
            if (e->pathStep == 1)
                e->pathStep = -1;
            else
                e->pathStep = 1;
        }
        break;
    case 1001:
        p.x = ship.at.x + fixMul(e->m[2], 0x80000);
        p.y = ship.at.y + fixMul(e->m[5], 0x80000);
        p.z = ship.at.z + fixMul(e->m[8], 0x80000);
        steerEnemy(e, t, 0, turn, 0.5f, &p, 0);
        if (e->velocity.z <= 20) {
            e->state = 1000;
            e->velocity.z = 0;
        }
        break;
    case 2000:
        e->time += frameTime;
        if (e->time > 0x40000) {
            e->state = 2001;
            e->time = 0;
        }
        break;
    case 2001:
        e->at.y += fixMul(0x40000, frameTime);
        e->heading += fixMul(0x1000, frameTime);
        e->time += frameTime;
        if (e->time > 0x40000) {
            e->state = 3000;
            e->time = 0;
        }
        break;
    case 3000:
        p.x = e->at.x;
        p.y = skyHeight;
        p.z = e->at.z;
        if (isNearPoint(&e->at, &p, 524000)) {
            q.x = e->at.x;
            q.y = e->at.y;
            q.z = e->at.z;
            addBall(&q);
            e->health = 0;
            missionLost = 1;
            sayFile(t->escapeSound);
        }
        steerEnemy(e, t, speed, turn, 0.5f, &p, 0);
        break;
    default:
        error("logicTransportTakeoffLandLeave: unknown logic phase");
    }
}

/* Cannot be seen for some seconds when a missile comes */
void cloakEnemy(ENEMY *e, ENEMYTYPE *t)
{
    int index;
    int n;
    VEC at;

    attackRetreat(e, t);
    index = enemyPtrToIndex(e);
    if (findMissileAt(index, &n)) {
        if (!e->cloaked) {
            if (missiles[n].clock > 65536) {
                at.x = e->at.x;
                at.y = e->at.y;
                at.z = e->at.z;
                e->cloaked = 1;
                e->cloakTime = 0;
                playSFXPan("cloak-b.wav", 4, &at);
            }
        } else {
            e->cloakTime += frameTime;
            if (e->cloakTime > 5 << 16) {
                at.x = e->at.x;
                at.y = e->at.y;
                at.z = e->at.z;
                e->cloaked = 0;
                playSFXPan("uncloak2.wav", 4, &at);
                e->cloakTime = 0;
            }
        }
    } else if (e->cloaked) {
        e->cloakTime += frameTime;
        if (e->cloakTime > 3 << 16) {
            at.x = e->at.x;
            at.y = e->at.y;
            at.z = e->at.z;
            e->cloaked = 0;
            playSFXPan("uncloak2.wav", 4, &at);
            e->cloakTime = 0;
        }
    }
}

/* Flies to the point of its way that is next */
void followCourse(ENEMY *e, ENEMYTYPE *t, COURSE *c)
{
    int speed, turn;
    VEC p, next;

    speed = t->thrustSpeed + e->extraSpeed;
    turn = t->rotationSpeed + e->extraTurn;
    coursePoint(e, c, &p);
    steerEnemy(e, t, speed, turn, 0.5f, &p, 0);
    if (passedCoursePoint(e, c))
        nextCoursePoint(e, c, &next);
}

/* The same on the ground, always upright */
void followGroundCourse(ENEMY *e, ENEMYTYPE *t, COURSE *c)
{
    int speed, turn, d;
    int sinA, cosA, sinB, cosB, sinC, cosC, aheadX, aheadZ;
    VEC p;

    speed = e->extraSpeed + t->thrustSpeed;
    turn = e->extraTurn + t->rotationSpeed;
    coursePoint(e, c, &p);
    aimAtPoint(e, &p);
    e->at.y = p.y;
    if (DISTANCE(p.x, e->at.x) < 0x80000 && DISTANCE(p.z, e->at.z) < 0x80000) {
        nextCoursePoint(e, c, &p);
        aimAtPoint(e, &p);
    }
    turn = fixMul(turn, frameTime);
    speed = fixMul(speed, frameTime);
    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
    aheadX = fixMul(sinC, cosA);
    aheadZ = fixMul(cosC, cosA);
    d = (e->aim.z << 16) - (e->heading << 16) >> 16;
    if (d > 0x8000)
        d |= 0xffff0000;
    else if (d < -0x8000)
        d &= 0xffff;
    e->heading = e->heading + fixMul(d, turn) & 0xffff;
    e->at.x += fixMul(speed, aheadX);
    e->at.y = heightBelow(e->at.z, e->at.x, e->at.y) + t->groundY;
    e->at.z += fixMul(speed, aheadZ);
}

/* The same, but it leans as the ground does */
void followCourseAttitude(ENEMY *e, ENEMYTYPE *t, COURSE *c)
{
    int step;
    int speed, turn, dp, db, dh, dx, dz, before, behind, right, left, sideX, sideZ;
    int sinA, cosA, sinB, cosB, sinC, cosC, aheadX, aheadZ;
    VEC p;

    speed = e->extraSpeed + t->thrustSpeed;
    turn = e->extraTurn + t->rotationSpeed;
    coursePoint(e, c, &p);
    aimAtPoint(e, &p);
    e->at.y = p.y;
    if (DISTANCE(p.x, e->at.x) < 0x80000 && DISTANCE(p.z, e->at.z) < 0x80000) {
        nextCoursePoint(e, c, &p);
        aimAtPoint(e, &p);
    }
    turn = fixMul(turn, frameTime);
    step = fixMul(speed, frameTime);
    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
    aheadX = fixMul(sinC, cosA);
    aheadZ = fixMul(cosC, cosA);
    dx = fixMul(t->hitRadius, e->m[2]);
    dz = fixMul(t->hitRadius, e->m[8]);
    before = heightBelow(e->at.z + dz, e->at.x + dx, e->at.y);
    behind = heightBelow(e->at.z - dz, e->at.x - dx, e->at.y);
    e->aim.x = atan2(behind - before, t->hitRadius * 2) * 32768.0 / PI;
    sideX = fixMul(t->hitRadius, e->m[0]);
    sideZ = fixMul(t->hitRadius, e->m[6]);
    right = heightBelow(e->at.z - sideZ, e->at.x + sideX, e->at.y);
    left = heightBelow(e->at.z + sideZ, e->at.x - sideX, e->at.y);
    e->aim.y = atan2(left - right, t->hitRadius * 2) * 32768.0 / PI;
    dp = e->aim.x - e->pitch;
    db = e->aim.y - e->bank;
    dh = (e->aim.z << 16) - (e->heading << 16) >> 16;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->pitch += fixMul(dp, turn);
    e->bank += fixMul(db, turn);
    e->heading = e->heading + fixMul(dh, turn) & 0xffff;
    e->at.x += fixMul(step, aheadX);
    e->at.y = heightBelow(e->at.z, e->at.x, e->at.y) + t->groundY;
    e->at.z += fixMul(step, aheadZ);
}

/* The point of its way that an enemy goes to */
void coursePoint(ENEMY *e, COURSE *c, VEC *p)
{
    *p = c->points[e->pathPoint];
}

/* Goes on to the next point */
void nextCoursePoint(ENEMY *e, COURSE *c, VEC *p)
{
    if (e->pathStep == 1)
        e->pathPoint++;
    else
        e->pathPoint--;
    if (wrapCoursePoint(c, &e->pathPoint) > 0 && !c->periodic)
        e->pathStep = -e->pathStep;
    *p = c->points[e->pathPoint];
}

/* The point some points after the one an enemy goes to */
VEC coursePointAhead(ENEMY *e, COURSE *c, int ahead)
{
    int n;

    if (e->pathStep == 1)
        n = e->pathPoint + ahead;
    else
        n = e->pathPoint - ahead;
    wrapCoursePoint(c, &n);
    return c->points[n];
}

/* Behind the end: a round way begins again, any other goes back. True if the number changed */
unsigned wrapCoursePoint(COURSE *c, int *n)
{
    int from = *n, to = from;

    if (c->periodic) {
        if (from < 0)
            to = c->count - abs(from) % c->count;
        if (from >= c->count)
            to = from % c->count;
    } else {
        if (from < 0)
            to = abs(from) % c->count;
        if (from >= c->count)
            to = c->count - from % c->count - 1;
    }
    *n = to;
    return to != from;
}

/* Where an enemy has to look to see a place */
void aimAtPoint(ENEMY *e, VEC *p)
{
    float x, z;
    double y;

    x = DELTA(p->x, e->at.x);
    z = DELTA(p->z, e->at.z);
    e->aim.z = atan2(x, z) * 32768.0 / PI;
    y = DELTA(p->y, e->at.y);
    e->aim.x = -atan2(y, sqrt(x * x + z * z)) * 32768.0 / PI;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
}

int isNearPoint(VEC *a, VEC *b, int d)
{
    int way;

    way = DISTANCE(b->x, a->x);
    if (way < d) {
        way = DISTANCE(b->y, a->y);
        if (way < d) {
            way = DISTANCE(b->z, a->z);
            if (way < d)
                return 1;
        }
    }
    return 0;
}

/* Is an enemy as far from the last point as the next one is? */
int passedCoursePoint(ENEMY *e, COURSE *c)
{
    VEC from;
    FVEC way, gone;
    int x, y, z;
    float length;

    from = coursePointAhead(e, c, -1);
    {
        VEC to;

        coursePoint(e, c, &to);
        x = e->at.x;
        y = e->at.y;
        z = e->at.z;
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
void fitCurve(ENEMY *e, COURSE *c, int speed, int lean)
{
    VEC p1, p2, p3, p0;
    float t, a, b, c2, d, x3, x2, x1, x0, y3, y2, y1, y0, z3, z2, z1, z0, ratio, vx, vy, vz;
    double dx, dy, dz;
    float sz, sy, sx;
    int dh;
    int sinA, cosA, sinB, cosB, sinC, cosC, m[9], tmp;
    float step;

    t = e->curveTime;
    p0 = coursePointAhead(e, c, -1);
    p1 = coursePointAhead(e, c, 0);
    p2 = coursePointAhead(e, c, 1);
    p3 = coursePointAhead(e, c, 2);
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
    e->at.x = d * x3 + c2 * x2 + b * x1 + a * x0;
    e->at.y = d * y3 + c2 * y2 + b * y1 + a * y0;
    e->at.z = d * z3 + c2 * z2 + b * z1 + a * z0;
    dx = sx;
    dz = sz;
    e->aim.z = atan2(dx, dz) * 32768.0 / PI;
    dy = sy;
    e->aim.x = -atan2(dy, sqrt(sx * sx + sz * sz)) * 32768.0 / PI;
    if (e->aim.x > 0x4000) {
        e->aim.x = 0x8000 - e->aim.x;
        e->aim.z += 0x8000;
    }
    if (e->aim.x < -0x4000) {
        e->aim.x += 0x8000;
        e->aim.z += 0x8000;
    }
    dh = (e->aim.z << 16) - (e->heading << 16) >> 16;
    if (dh > 0x8000)
        dh |= 0xffff0000;
    else if (dh < -0x8000)
        dh &= 0xffff;
    e->bank = -fixMul(dh, lean);
    e->heading = e->aim.z;
    e->pitch = e->aim.x;
    sinA = sine(e->pitch);
    cosA = cosine(e->pitch);
    sinB = sine(e->bank);
    cosB = cosine(e->bank);
    sinC = sine(e->heading);
    cosC = cosine(e->heading);
    m[2] = fixMul(sinC, cosA);
    tmp = -sinA;
    m[5] = tmp;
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
    e->curveTime += step;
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

int nearestCoursePoint(ENEMY *e, COURSE *c)
{
    int i, d, least = 0x40000000, nearest;

    for (i = 0; i < c->count; i++) {
        d = distance(e->at.x, e->at.y, e->at.z, c->points[i].x, c->points[i].y, c->points[i].z);
        if (d < least) {
            least = d;
            nearest = i;
        }
    }
    return nearest;
}

int distanceToCourse(ENEMY *e, COURSE *c)
{
    int i, d, least = 0x40000000;

    for (i = 0; i < c->count; i++) {
        d = distance(e->at.x, e->at.y, e->at.z, c->points[i].x, c->points[i].y, c->points[i].z);
        if (d < least)
            least = d;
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
void leaveTrail(VEC *p)
{
    if (trailStarted) {
        if (distance(p->x, p->y, p->z, lastTrailPoint.x, lastTrailPoint.y, lastTrailPoint.z) < 0x80000)
            return;
    } else
        clearTrail();
    trail.points[trailNext].x = p->x;
    trail.points[trailNext].y = p->y;
    trail.points[trailNext].z = p->z;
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
int findTrail(ENEMY *e, int d)
{
    VEC *p;
    int i, n, least = 0x40000000;

    for (i = 0; i < trail.count; i++) {
        p = &trail.points[i];
        n = distance(e->at.x, e->at.y, e->at.z, p->x, p->y, p->z);
        if (n < least)
            least = n;
    }
    if (least < d) {
        e->pathPoint = i;
        e->state = 4;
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
int findWay(int x, int z, int n)
{
    int toZ, top, j, down, toX, changed, startX, way, across, startZ, i, left;

    n &= 3;
    startX = wayStartX[n];
    startZ = wayStartZ[n];
    across = wayAcross[n];
    down = wayDown[n];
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

void seekAndDestroy(ENEMY *e, ENEMYTYPE *t)
{
    logicSeekAndDestroy(e, t);
}

void killTunnelGuard(ENEMY *e, ENEMYTYPE *t)
{
}

/* A friendly decoy is what the enemies are after instead of the player */
void chaseDecoy(void)
{
    int i;
    ENEMY *e;
    ENEMYTYPE *t;

    for (i = 0; i < liveEnemyCount; i++) {
        e = liveEnemies[i];
        t = &enemyTypes[e->type];
        if (t->logic == 50 && t->friendly) {
            prey.at.x = e->at.x;
            prey.at.y = e->at.y;
            prey.at.z = e->at.z;
            prey.heading = e->heading;
            prey.pitch = e->pitch;
            prey.bank = e->bank;
            prey.m[0] = e->m[0];
            prey.m[1] = e->m[1];
            prey.m[2] = e->m[2];
            prey.m[3] = e->m[3];
            prey.m[4] = e->m[4];
            prey.m[5] = e->m[5];
            prey.m[6] = e->m[6];
            prey.m[7] = e->m[7];
            prey.m[8] = e->m[8];
            return;
        }
    }
}

int findDecoy(ENEMY **e, ENEMYTYPE **t)
{
    int i;
    ENEMY *p;
    ENEMYTYPE *q;

    for (i = 0; i < liveEnemyCount; i++) {
        p = liveEnemies[i];
        q = &enemyTypes[p->type];
        if (q->logic == 50 && q->friendly) {
            *e = p;
            *t = q;
            return 1;
        }
    }
    *e = 0;
    *t = 0;
    return 0;
}
