/* Bursts of sparks: from the ship's engines, from hits and from things that blow up */
#include "game.h"

/* A missile: what TRAIL in game.h begins with */
typedef struct { int power, lifeTime, speed, owner, target, weapon; VEC at; int pitch, bank, heading; } FLYER;

BURST bursts[BURSTS];
int nextBurst = 0;

int findGroundQuake(int x, int y, int z, int *found);
int findBoxQuake(int x, int y, int z, int *found);
void clearHit(HIT *hit);
void addLight(VEC *at, int size, int light);
void addSparks(VEC *at, VEC *way, int count, int speed, int life, int bright);
void addTwoColorBall(VEC *at, VEC *way, VEC *speed);
void addHitBall(VEC *at, VEC *way, int unused);
void drawBurst(BURST *burst);
void moveSparks(BURST *burst);
int countSparks(BURST *burst);

/* Over the ground's highest point there is no flame */
void addShipFlame(int *place, int speed)
{
    VEC at, way;
    int count, sparkSpeed;

    at.x = place[0] - place[9] / 2;
    at.y = place[1] - place[12] / 2;
    at.z = place[2] - place[15] / 2;
    if (place[1] + 131072 <= worldTop) {
        way.x = -place[9];
        way.y = -place[12];
        way.z = -place[15];
        count = fixMul(30, mulDiv(speed, 65536, 600000));
        sparkSpeed = speed * 5;
        if (sparkSpeed > 600000)
            sparkSpeed = 600000;
        addSparks(&at, &way, count, sparkSpeed, 32768, 0);
    }
}

void addMissileFlame(FLYER *flyer, int count)
{
    VEC at, way;
    int sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    at.x = flyer->at.x;
    at.y = flyer->at.y;
    at.z = flyer->at.z;
    sinHeading = sine(flyer->heading);
    cosHeading = cosine(flyer->heading);
    sinPitch = sine(flyer->pitch);
    cosPitch = cosine(flyer->pitch);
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
    BURST *burst;
    SPARK *spark;
    int i, sparkSpeed, x, y, z, found;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    burst = &bursts[i];
    burst->unused = 0;
    burst->at.x = at->x;
    burst->at.y = at->y;
    burst->at.z = at->z;
    burst->size = 65536;
    burst->time = 0;
    burst->life = life;
    burst->count = count;
    if (findGroundQuake(burst->at.x, burst->at.y, burst->at.z, &found) || findBoxQuake(burst->at.x, burst->at.y,
        burst->at.z, &found))
        burst->hitsGround = 1;
    else
        burst->hitsGround = 0;
    burst->bright = bright;
    for (i = 0; i < count; i++) {
        spark = &burst->sparks[i];
        spark->used = 1;
        spark->at.x = burst->at.x;
        spark->at.y = burst->at.y;
        spark->at.z = burst->at.z;
        spark->time = 0;
        spark->life = fixMul(burst->life, rand() % 24576 + 8192);
        sparkSpeed = fixMul(rand() % 24576 + 8192, speed);
        x = way->x + rand() % 8192 - 4096;
        y = way->y + rand() % 8192 - 4096;
        z = way->z + rand() % 8192 - 4096;
        spark->speed.x = fixMul(x, sparkSpeed);
        spark->speed.y = fixMul(y, sparkSpeed);
        spark->speed.z = fixMul(z, sparkSpeed);
        spark->color = 7;
    }
}

void addMissileBall(FLYER *flyer)
{
    VEC at, way, speed;
    int sinHeading, cosHeading, sinPitch, cosPitch;
    int x, y, z;

    at.x = flyer->at.x;
    at.y = flyer->at.y;
    at.z = flyer->at.z;
    sinHeading = sine(flyer->heading);
    cosHeading = cosine(flyer->heading);
    sinPitch = sine(flyer->pitch);
    cosPitch = cosine(flyer->pitch);
    x = fixMul(sinHeading, cosPitch);
    y = -sinPitch;
    z = fixMul(cosHeading, cosPitch);
    way.x = -x;
    way.y = -y;
    way.z = -z;
    speed.x = fixMul(x, flyer->speed) / 2;
    speed.y = fixMul(y, flyer->speed) / 2;
    speed.z = fixMul(z, flyer->speed) / 2;
    addTwoColorBall(&at, &way, &speed);
}

/* A ball of sparks in two colours. The way and the speed that it is given are not used */
void addTwoColorBall(VEC *at, VEC *way0, VEC *speed0)
{
    BURST *burst;
    SPARK *spark;
    int i, pitch, heading, sparkSpeed, sinHeading, sinPitch, cosPitch, x, cosHeading, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    burst = &bursts[i];
    burst->unused = 0;
    burst->at.x = at->x;
    burst->at.y = at->y;
    burst->at.z = at->z;
    burst->time = 0;
    burst->size = 65536;
    burst->life = 131072;
    burst->bright = 1;
    burst->hitsGround = 0;
    spark = burst->sparks;
    for (pitch = -32768; pitch < 32768; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            spark->used = 1;
            spark->time = 0;
            spark->at.x = burst->at.x;
            spark->at.y = burst->at.y;
            spark->at.z = burst->at.z;
            spark->life = fixMul(burst->life, rand() % 24576 + 8192);
            sparkSpeed = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = sine(heading);
            cosPitch = cosine(pitch);
            sinPitch = sine(pitch);
            cosHeading = cosine(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            spark->speed.x = fixMul(x, sparkSpeed);
            spark->speed.y = fixMul(y, sparkSpeed);
            spark->speed.z = fixMul(z, sparkSpeed);
            switch (rand() & 1) {
            case 0:
                spark->color = 7;
                break;
            case 1:
                spark->color = 8;
                break;
            }
            spark++;
        }
    burst->count = 255;
}
/* The large ball of something that blows up */
void addBall(VEC *at)
{
    BURST *burst;
    SPARK *spark;
    int i, pitch, heading, sparkSpeed, sinHeading, sinPitch, cosPitch, x, cosHeading, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    burst = &bursts[i];
    burst->unused = 0;
    burst->at.x = at->x;
    burst->at.y = at->y;
    burst->at.z = at->z;
    burst->time = 0;
    burst->size = 65536;
    burst->life = 262144;
    burst->bright = 1;
    burst->hitsGround = 0;
    spark = burst->sparks;
    for (pitch = -32768; pitch < 32768; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            spark->used = 1;
            spark->time = 0;
            spark->at.x = burst->at.x;
            spark->at.y = burst->at.y;
            spark->at.z = burst->at.z;
            spark->life = fixMul(burst->life, rand() % 24576 + 8192);
            sparkSpeed = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = sine(heading);
            cosPitch = cosine(pitch);
            sinPitch = sine(pitch);
            cosHeading = cosine(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            spark->speed.x = fixMul(x, sparkSpeed);
            spark->speed.y = fixMul(y, sparkSpeed);
            spark->speed.z = fixMul(z, sparkSpeed);
            spark->color = 7;
            spark++;
        }
    burst->count = 255;
}
/* Where a line from the old place to the new one hits */
void addHitBallAt(MISSILE *missile, int unused)
{
    VEC to, from;
    HIT hit;

    to.x = missile->at.x;
    to.y = missile->at.y;
    to.z = missile->at.z;
    from.x = missile->last.x;
    from.y = missile->last.y;
    from.z = missile->last.z;
    clearHit(&hit);
    traceLine(&from, &to, 251, &hit);
    if (hit.hit == 1)
        addHitBall(&hit.at, &hit.normal, unused);
}

/* Half as many sparks, once around */
void addHitBall(VEC *at, VEC *way0, int unused)
{
    BURST *burst;
    SPARK *spark;
    int i, pitch, heading, sparkSpeed, sinHeading, cosHeading, sinPitch, cosPitch, x, y, z;

    i = nextBurst++;
    if (nextBurst >= BURSTS)
        nextBurst = 0;
    burst = &bursts[i];
    burst->unused = 0;
    burst->at.x = at->x;
    burst->at.y = at->y;
    burst->at.z = at->z;
    burst->time = 0;
    burst->size = 65536;
    burst->life = 196608;
    burst->bright = 1;
    burst->hitsGround = 0;
    spark = burst->sparks;
    for (pitch = -16384; pitch < 16384; pitch += 4096)
        for (heading = 0; heading < 65536; heading += 4096) {
            spark->used = 1;
            spark->time = 0;
            spark->at.x = burst->at.x;
            spark->at.y = burst->at.y;
            spark->at.z = burst->at.z;
            spark->life = fixMul(burst->life, rand() % 24576 + 8192);
            sparkSpeed = fixMul(rand() % 24576 + 8192, 2000000);
            sinHeading = sine(heading);
            cosPitch = cosine(pitch);
            sinPitch = sine(pitch);
            cosHeading = cosine(heading);
            x = fixMul(sinHeading, cosPitch);
            y = -sinPitch;
            z = fixMul(cosHeading, cosPitch);
            spark->speed.x = fixMul(x, sparkSpeed);
            spark->speed.y = fixMul(y, sparkSpeed);
            spark->speed.z = fixMul(z, sparkSpeed);
            spark->color = 7;
            spark++;
        }
    burst->count = 127;
}
/* The farther in its life, the darker is a spark */
void drawBurst(BURST *burst)
{
    SPARK *spark;
    int i, x, y, z, dx, dy, dz, fade;

    if (burst->life > 0) {
        relockFrame();
        for (i = 0; i < burst->count; i++) {
            spark = &burst->sparks[i];
            if (spark->used == 1) {
                dx = ((spark->at.x - eyeX) << 6) >> 6;
                dy = ((spark->at.y - eyeY) << 6) >> 6;
                dz = ((spark->at.z - eyeZ) << 6) >> 6;
                z = fixMul(dx, m02) + fixMul(dy, m12) + fixMul(dz, m22);
                if (z > 0) {
                    y = fixMul(dx, m01) + fixMul(dy, m11) + fixMul(dz, m21);
                    if (-z < y && z > y) {
                        x = fixMul(dx, m00) + fixMul(dy, m10) + fixMul(dz, m20);
                        if (-z < x && z > x) {
                            fade = mulDiv(spark->life - spark->time, 65536, spark->life + 1);
                            penColor = shadeColor(spark->color, fade);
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
    BURST *burst;
    VEC at;
    int light;

    for (burst = bursts; burst < bursts + BURSTS; burst++)
        if (burst->life > 0) {
            at.x = burst->at.x;
            at.y = burst->at.y;
            at.z = burst->at.z;
            burst->time += frameTime;
            if (burst->life < burst->time)
                burst->life = 0;
            else {
                moveSparks(burst);
                light = mulDiv(countSparks(burst), 65536, burst->count + 1);
                addDrawing(drawBurst, (int)burst, &at, burst->size);
                if (burst->bright)
                    addLight(&at, 92662, light);
            }
        }
}

/* They fall, or rather lose an eighth of their upward speed */
void moveSparks(BURST *burst)
{
    SPARK *spark;
    int i;

    for (i = 0; i < burst->count; i++) {
        spark = &burst->sparks[i];
        if (spark->used == 1) {
            spark->time += frameTime;
            if (spark->life < spark->time)
                spark->used = 0;
            else {
                spark->speed.y -= fixMul(spark->speed.y, 8192);
                spark->at.x += fixMul(spark->speed.x, frameTime);
                spark->at.y += fixMul(spark->speed.y, frameTime);
                spark->at.z += fixMul(spark->speed.z, frameTime);
                if (burst->hitsGround && (heightBelow(spark->at.z, spark->at.x, spark->at.y) > spark->at.y
                        || ceilingHeight(spark->at.z, spark->at.x, spark->at.y) < spark->at.y))
                    spark->used = 0;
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

int countSparks(BURST *burst)
{
    int i, count = 0;

    for (i = 0; i < burst->count; i++)
        if (burst->sparks[i].used == 1)
            count++;
    return count;
}
