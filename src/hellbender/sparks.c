/* Bursts of sparks: from the ship's engines, from hits and from things that blow up */
#include "game.h"

enum { BURSTS = 50, SPARKS = 400 };

typedef struct { int used; VEC at, speed; int time, life, color; } SPARK;
/* hitsGround: the sparks go out where they touch the ground or a ceiling. bright: it lights its surroundings */
typedef struct {
    int unused;
    VEC at;
    int size, time, life, count, hitsGround, bright;
    SPARK sparks[SPARKS];
} BURST;

/* An enemy or a thing that flies: only what is used here */
typedef struct { int unknown[2], speed, unknown2[3]; VEC at; int pitch, bank, heading; } FLYER;

BURST bursts[BURSTS];
int nextBurst = 0;

int findGroundQuake(int x, int y, int z, int *found);
int findBoxQuake(int x, int y, int z, int *found);
void clearHit(HIT *hit);
void addFlash(VEC *at, int size, int light);
void addSparks(VEC *at, VEC *way, int count, int speed, int life, int bright);
void addTwoColorBall(VEC *at, VEC *way, VEC *speed);
void addHitBall(VEC *at, VEC *way, int unused);
void drawBurst(BURST *b);
void moveSparks(BURST *b);
int countSparks(BURST *b);

/* Over the ground's highest point there is no flame */
void addShipFlame(int *place, int speed)
{
    VEC at, way;
    int count, much;

    at.x = place[0] - place[9] / 2;
    at.y = place[1] - place[12] / 2;
    at.z = place[2] - place[15] / 2;
    if (place[1] + 131072 <= worldTop) {
        way.x = -place[9];
        way.y = -place[12];
        way.z = -place[15];
        count = fixMul(30, mulDiv(speed, 65536, 600000));
        much = speed * 5;
        if (much > 600000)
            much = 600000;
        addSparks(&at, &way, count, much, 32768, 0);
    }
}

void addMissileFlame(FLYER *p, int count)
{
    VEC at, way;
    int sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    sinHeading = fixSin(p->heading);
    cosHeading = fixCos(p->heading);
    sinPitch = fixSin(p->pitch);
    cosPitch = fixCos(p->pitch);
    x = fixMul(sinHeading, cosPitch);
    y = -sinPitch;
    z = fixMul(cosHeading, cosPitch);
    way.x = -x;
    way.y = -y;
    way.z = -z;
    addSparks(&at, &way, count, 500000, 131072, 1);
}

/* Where a shot hits: its old and its new place are in it */
void addHitSparks(int *shot, int count)
{
    VEC to, from;
    HIT hit;

    to.x = shot[5];
    to.y = shot[6];
    to.z = shot[7];
    from.x = shot[23];
    from.y = shot[24];
    from.z = shot[25];
    clearHit(&hit);
    traceLine(&from, &to, 251, &hit);
    if (hit.hit == 1)
        addSparks(&hit.at, &hit.normal, count, 500000, 131072, 1);
}

void addSparks(VEC *at, VEC *way, int count, int speed, int life, int bright)
{
    BURST *b;
    SPARK *s;
    int i, much, x, y, z, found;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    b = &bursts[i];
    b->unused = 0;
    b->at.x = at->x;
    b->at.y = at->y;
    b->at.z = at->z;
    b->size = 65536;
    b->time = 0;
    b->life = life;
    b->count = count;
    if (findGroundQuake(b->at.x, b->at.y, b->at.z, &found) || findBoxQuake(b->at.x, b->at.y, b->at.z, &found))
        b->hitsGround = 1;
    else
        b->hitsGround = 0;
    b->bright = bright;
    s = b->sparks;
    for (i = 0; i < count; i++, s++) {
        s->used = 1;
        s->at.x = b->at.x;
        s->at.y = b->at.y;
        s->at.z = b->at.z;
        s->time = 0;
        s->life = fixMul(b->life, rand() % 24576 + 8192);
        much = fixMul(rand() % 24576 + 8192, speed);
        x = way->x + rand() % 8192 - 4096;
        y = way->y + rand() % 8192 - 4096;
        z = way->z + rand() % 8192 - 4096;
        s->speed.x = fixMul(x, much);
        s->speed.y = fixMul(y, much);
        s->speed.z = fixMul(z, much);
        s->color = 7;
    }
}

void addMissileBall(FLYER *p)
{
    VEC at, way, speed;
    int sinHeading, cosHeading, sinPitch, cosPitch;
    int x, y, z;

    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    sinHeading = fixSin(p->heading);
    cosHeading = fixCos(p->heading);
    sinPitch = fixSin(p->pitch);
    cosPitch = fixCos(p->pitch);
    x = fixMul(sinHeading, cosPitch);
    y = -sinPitch;
    z = fixMul(cosHeading, cosPitch);
    way.x = -x;
    way.y = -y;
    way.z = -z;
    speed.x = fixMul(x, p->speed) / 2;
    speed.y = fixMul(y, p->speed) / 2;
    speed.z = fixMul(z, p->speed) / 2;
    addTwoColorBall(&at, &way, &speed);
}

/* A ball of sparks in two colours. The way and the speed that it is given are not used */
void addTwoColorBall(VEC *at, VEC *way0, VEC *speed0)
{
    BURST *b;
    SPARK *s;
    int i, pitch, heading, much, sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    b = &bursts[i];
    b->unused = 0;
    b->at.x = at->x;
    b->at.y = at->y;
    b->at.z = at->z;
    b->time = 0;
    b->size = 65536;
    b->life = 131072;
    b->bright = 1;
    b->hitsGround = 0;
    s = b->sparks;
    for (pitch = -32768; pitch < 32768; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            s->used = 1;
            s->time = 0;
            s->at.x = b->at.x;
            s->at.y = b->at.y;
            s->at.z = b->at.z;
            s->life = fixMul(b->life, rand() % 24576 + 8192);
            much = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = fixSin(heading);
            cosPitch = fixCos(pitch);
            sinPitch = fixSin(pitch);
            cosHeading = fixCos(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            s->speed.x = fixMul(x, much);
            s->speed.y = fixMul(y, much);
            s->speed.z = fixMul(z, much);
            switch (rand() & 1) {
            case 0:
                s->color = 7;
                break;
            case 1:
                s->color = 8;
                break;
            }
            s++;
        }
    b->count = 255;
}
/* The large ball of something that blows up */
void addBall(VEC *at)
{
    BURST *b;
    SPARK *s;
    int i, pitch, heading, much, sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    b = &bursts[i];
    b->unused = 0;
    b->at.x = at->x;
    b->at.y = at->y;
    b->at.z = at->z;
    b->time = 0;
    b->size = 65536;
    b->life = 262144;
    b->bright = 1;
    b->hitsGround = 0;
    s = b->sparks;
    for (pitch = -32768; pitch < 32768; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            s->used = 1;
            s->time = 0;
            s->at.x = b->at.x;
            s->at.y = b->at.y;
            s->at.z = b->at.z;
            s->life = fixMul(b->life, rand() % 24576 + 8192);
            much = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = fixSin(heading);
            cosPitch = fixCos(pitch);
            sinPitch = fixSin(pitch);
            cosHeading = fixCos(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            s->speed.x = fixMul(x, much);
            s->speed.y = fixMul(y, much);
            s->speed.z = fixMul(z, much);
            s->color = 7;
            s++;
        }
    b->count = 255;
}
/* Where a line from the old place to the new one hits */
void addHitBallAt(int *shot, int unused)
{
    VEC to, from;
    HIT hit;

    to.x = shot[6];
    to.y = shot[7];
    to.z = shot[8];
    from.x = shot[19];
    from.y = shot[20];
    from.z = shot[21];
    clearHit(&hit);
    traceLine(&from, &to, 251, &hit);
    if (hit.hit == 1)
        addHitBall(&hit.at, &hit.normal, unused);
}

/* Half as many sparks, once around */
void addHitBall(VEC *at, VEC *way0, int unused)
{
    BURST *b;
    SPARK *s;
    int i, pitch, heading, much, sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    b = &bursts[i];
    b->unused = 0;
    b->at.x = at->x;
    b->at.y = at->y;
    b->at.z = at->z;
    b->time = 0;
    b->size = 65536;
    b->life = 196608;
    b->bright = 1;
    b->hitsGround = 0;
    s = b->sparks;
    for (pitch = -16384; pitch < 16384; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            s->used = 1;
            s->time = 0;
            s->at.x = b->at.x;
            s->at.y = b->at.y;
            s->at.z = b->at.z;
            s->life = fixMul(b->life, rand() % 24576 + 8192);
            much = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = fixSin(heading);
            cosPitch = fixCos(pitch);
            sinPitch = fixSin(pitch);
            cosHeading = fixCos(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            s->speed.x = fixMul(x, much);
            s->speed.y = fixMul(y, much);
            s->speed.z = fixMul(z, much);
            s->color = 7;
            s++;
        }
    b->count = 127;
}
/* The farther in its life, the darker is a spark */
void drawBurst(BURST *b)
{
    SPARK *s;
    int i, dx, dy, dz, x, y, z;

    if (b->life > 0) {
        relockFrame();
        for (i = 0; i < b->count; i++) {
            s = &b->sparks[i];
            if (s->used == 1) {
                dx = ((s->at.x - eyeX) << 6) >> 6;
                dy = ((s->at.y - eyeY) << 6) >> 6;
                dz = ((s->at.z - eyeZ) << 6) >> 6;
                z = fixMul(dx, m02) + fixMul(dy, m12) + fixMul(dz, m22);
                if (z > 0) {
                    y = fixMul(dx, m01) + fixMul(dy, m11) + fixMul(dz, m21);
                    if (-z < y && z > y) {
                        x = fixMul(dx, m00) + fixMul(dy, m10) + fixMul(dz, m20);
                        if (-z < x && z > x) {
                            penColor = shadeColor(s->color, mulDiv(s->life - s->time, 65536, s->life + 1));
                            drawSizedDot(x, y, z);
                        }
                    }
                }
            }
        }
    }
}

void moveBursts(void)
{
    BURST *b;
    VEC at;
    int light;

    for (b = bursts; b < bursts + BURSTS; b++)
        if (b->life > 0) {
            at.x = b->at.x;
            at.y = b->at.y;
            at.z = b->at.z;
            b->time += frameTime;
            if (b->life < b->time)
                b->life = 0;
            else {
                moveSparks(b);
                light = mulDiv(countSparks(b), 65536, b->count + 1);
                addDrawing(drawBurst, (int)b, &at, b->size);
                if (b->bright)
                    addFlash(&at, 92662, light);
            }
        }
}

/* They fall, or rather lose an eighth of their upward speed */
void moveSparks(BURST *b)
{
    SPARK *s;
    int i;

    for (i = 0; i < b->count; i++) {
        s = &b->sparks[i];
        if (s->used == 1) {
            s->time += frameTime;
            if (s->life < s->time)
                s->used = 0;
            else {
                s->speed.y -= fixMul(s->speed.y, 8192);
                s->at.x += fixMul(s->speed.x, frameTime);
                s->at.y += fixMul(s->speed.y, frameTime);
                s->at.z += fixMul(s->speed.z, frameTime);
                if (b->hitsGround && (heightBelow(s->at.z, s->at.x, s->at.y) > s->at.y
                        || ceilingHeight(s->at.z, s->at.x, s->at.y) < s->at.y))
                    s->used = 0;
            }
        }
    }
}

void clearBursts(void)
{
    int i;

    for (i = 0; i < BURSTS; i++)
        bursts[i].life = 0;
}

int countSparks(BURST *b)
{
    int i, count = 0;

    for (i = 0; i < b->count; i++)
        if (b->sparks[i].used == 1)
            count++;
    return count;
}
