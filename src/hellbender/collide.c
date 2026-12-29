/* collide.c: what a line hits first: the ground, the caverns, the boxes on them and the enemies that stand still.
   The world repeats every 128 squares, so differences of places are taken in 26 bits */

#include "game.h"

#define WRAP(n) ((n) << 6 >> 6)

HIT shipHit;
extern ENEMY *activeEnemies[];
extern int activeEnemyCount;

/* Moves a point out of the walls, its eight corners one after the other, at most ten times. In vain: back to where it was */
int keepOutOfWalls(VEC *point, VEC *from)
{
    VEC to, old;
    int i;

    old.x = from->x;
    old.y = from->y;
    old.z = from->z;
    to.x = point->x;
    to.y = point->y;
    to.z = point->z;
    memset(&shipHit, 0, sizeof(shipHit));
    for (i = 0; i < 10; i++) {
        shipHit.hit = 0;
        moveCornerOut(&old, &to, 65536, -65536, 65536, &shipHit);
        moveCornerOut(&old, &to, 65536, -65536, -65536, &shipHit);
        moveCornerOut(&old, &to, -65536, -65536, 65536, &shipHit);
        moveCornerOut(&old, &to, -65536, -65536, -65536, &shipHit);
        moveCornerOut(&old, &to, 65536, 65536, 65536, &shipHit);
        moveCornerOut(&old, &to, 65536, 65536, -65536, &shipHit);
        moveCornerOut(&old, &to, -65536, 65536, 65536, &shipHit);
        moveCornerOut(&old, &to, -65536, 65536, -65536, &shipHit);
        if (!shipHit.hit)
            break;
    }
    if (shipHit.hit) {
        point->x = from->x;
        point->y = from->y;
        point->z = from->z;
    } else {
        point->x = to.x;
        point->y = to.y;
        point->z = to.z;
    }
    return shipHit.hit;
}

void moveCornerOut(VEC *from, VEC *to, int dx, int dy, int dz, HIT *hit)
{
    if (!hit->hit) {
        to->x = WRAP(to->x + dx);
        to->y = WRAP(to->y + dy);
        to->z = WRAP(to->z + dz);
        moveOut(from, to, hit);
        to->x = WRAP(to->x - dx);
        to->y = WRAP(to->y - dy);
        to->z = WRAP(to->z - dz);
    }
}

/* Back along the way the wall looks, and a little more */
void moveToSurface(VEC *from, VEC *to, HIT *hit)
{
    int dx, dy, dz, depth;

    dx = DELTA(to->x, hit->at.x);
    dy = to->y - hit->at.y;
    dz = DELTA(to->z, hit->at.z);
    depth = -(fixMul(dx, hit->normal.x) + fixMul(dy, hit->normal.y) + fixMul(dz, hit->normal.z));
    depth = fixMul(depth, 66536);
    to->x += fixMul(depth, hit->normal.x);
    to->y += fixMul(depth, hit->normal.y);
    to->z += fixMul(depth, hit->normal.z);
}

void moveOut(VEC *from, VEC *to, HIT *hit)
{
    memset(hit, 0, sizeof(HIT));
    hit->hit = 0;
    hit->distance = 65536;
    traceLine(from, to, 255, hit);
    if (hit->hit)
        moveToSurface(from, to, hit);
}

void clearHit(HIT *hit)
{
    memset(hit, 0, sizeof(HIT));
    hit->distance = 65536;
}

int lineHits(int x1, int y1, int z1, int x2, int y2, int z2, int layers, HIT *hit)
{
    VEC from, to;

    from.x = x1;
    from.y = y1;
    from.z = z1;
    to.x = x2;
    to.y = y2;
    to.z = z2;
    memset(hit, 0, sizeof(HIT));
    hit->distance = 65536;
    traceLine(&from, &to, layers, hit);
    return hit->hit;
}

/* The squares of both ends and, on a slanting way, the two beside them. layers: 1 the ground, 2 its boxes, 4 the edges of
   the cavern, 16 its floor and ceiling, 32 its boxes, 64 enemies */
void traceLine(VEC *from, VEC *to, int layers, HIT *hit)
{
    int x1, z1, x2, z2;

    x1 = computeGridX(from->x);
    z1 = computeGridZ(from->z);
    x2 = computeGridX(to->x);
    z2 = computeGridZ(to->z);
    hitSquare(from, to, x1, z1, layers, hit);
    hitSquare(from, to, x2, z2, layers, hit);
    if (x2 < x1 && z2 > z1) {
        hitSquare(from, to, x1 - 1, z1, layers, hit);
        hitSquare(from, to, x1, z1 + 1, layers, hit);
    } else if (x2 > x1 && z2 > z1) {
        hitSquare(from, to, x1 + 1, z1, layers, hit);
        hitSquare(from, to, x1, z1 + 1, layers, hit);
    } else if (x2 < x1 && z2 < z1) {
        hitSquare(from, to, x1 - 1, z1, layers, hit);
        hitSquare(from, to, x1, z1 - 1, layers, hit);
    } else if (x2 > x1 && z2 < z1) {
        hitSquare(from, to, x1 + 1, z1, layers, hit);
        hitSquare(from, to, x1, z1 - 1, layers, hit);
    }
    if (layers & 64)
        lineHitsEnemies(from, to, hit);
}

static int floors[4];

void lineHitsEnemies(VEC *from, VEC *to, HIT *hit)
{
    int i;
    ENEMY *enemy;
    ENEMYTYPE *type;

    for (i = 0; i < activeEnemyCount; i++) {
        enemy = activeEnemies[i];
        type = &enemyTypes[enemy->type];
        if (enemy->active && (type->logic == 0 || type->logic == 9))
            lineHitsEnemy(from, to, enemy, type, hit);
    }
}

/* The line is turned into the enemy's own directions, and what it hits back */
void lineHitsEnemy(VEC *from, VEC *to, ENEMY *enemy, ENEMYTYPE *type, HIT *hit)
{
    BOX box;
    VEC start, end;
    int dx, dy, dz, toX, toY, toZ, x, y, z, normalX, normalY, normalZ, x1, z1, x2, z2;

    if (enemy->state == 301)
        box = *(BOX *)type->simpleBox;
    else
        box = *(BOX *)&type->low;
    x1 = WRAP(enemy->at.x - box.size);
    z1 = WRAP(enemy->at.z - box.size);
    x2 = WRAP(enemy->at.x + box.size);
    z2 = WRAP(enemy->at.z + box.size);
    if (!rectanglesMeet(from->x, from->z, to->x, to->z, x1, z1, x2, z2))
        return;
    dx = DELTA(from->x, enemy->at.x);
    dy = DELTA(from->y, enemy->at.y);
    dz = DELTA(from->z, enemy->at.z);
    start.x = fixMul(enemy->m[0], dx) + fixMul(enemy->m[3], dy) + fixMul(enemy->m[6], dz);
    start.y = fixMul(enemy->m[1], dx) + fixMul(enemy->m[4], dy) + fixMul(enemy->m[7], dz);
    start.z = fixMul(enemy->m[2], dx) + fixMul(enemy->m[5], dy) + fixMul(enemy->m[8], dz);
    toX = DELTA(to->x, enemy->at.x);
    toY = DELTA(to->y, enemy->at.y);
    toZ = DELTA(to->z, enemy->at.z);
    end.x = fixMul(enemy->m[0], toX) + fixMul(enemy->m[3], toY) + fixMul(enemy->m[6], toZ);
    end.y = fixMul(enemy->m[1], toX) + fixMul(enemy->m[4], toY) + fixMul(enemy->m[7], toZ);
    end.z = fixMul(enemy->m[2], toX) + fixMul(enemy->m[5], toY) + fixMul(enemy->m[8], toZ);
    if (lineHitsBox(&start, &end, &box.low, &box.high, hit)) {
        hit->hit = 1;
        hit->layer = 64;
        x = hit->at.x;
        y = hit->at.y;
        z = hit->at.z;
        hit->at.x = WRAP(enemy->at.x + fixMul(enemy->m[0], x) + fixMul(enemy->m[1], y) + fixMul(enemy->m[2], z));
        hit->at.y = WRAP(enemy->at.y + fixMul(enemy->m[3], x) + fixMul(enemy->m[4], y) + fixMul(enemy->m[5], z));
        hit->at.z = WRAP(enemy->at.z + fixMul(enemy->m[6], x) + fixMul(enemy->m[7], y) + fixMul(enemy->m[8], z));
        normalX = hit->normal.x;
        normalY = hit->normal.y;
        normalZ = hit->normal.z;
        hit->normal.x = fixMul(enemy->m[0], normalX) + fixMul(enemy->m[1], normalY) + fixMul(enemy->m[2], normalZ);
        hit->normal.y = fixMul(enemy->m[3], normalX) + fixMul(enemy->m[4], normalY) + fixMul(enemy->m[5], normalZ);
        hit->normal.z = fixMul(enemy->m[6], normalX) + fixMul(enemy->m[7], normalY) + fixMul(enemy->m[8], normalZ);
        hit->x = computeGridX(hit->at.x);
        hit->z = computeGridZ(hit->at.z);
    }
}

/* Is a corner of one of two rectangles inside the other? */
int rectanglesMeet(int ax1, int az1, int ax2, int az2, int bx1, int bz1, int bx2, int bz2)
{
    if (isInside(bx1, bz1, bx2, bz2, ax1, az1))
        return 1;
    if (isInside(bx1, bz1, bx2, bz2, ax2, az1))
        return 1;
    if (isInside(bx1, bz1, bx2, bz2, ax1, az2))
        return 1;
    if (isInside(bx1, bz1, bx2, bz2, ax2, az2))
        return 1;
    if (isInside(ax1, az1, ax2, az2, bx1, bz1))
        return 1;
    if (isInside(ax1, az1, ax2, az2, bx2, bz1))
        return 1;
    if (isInside(ax1, az1, ax2, az2, bx1, bz2))
        return 1;
    if (isInside(ax1, az1, ax2, az2, bx2, bz2))
        return 1;
    return 0;
}

int isInside(int x1, int z1, int x2, int z2, int x, int z)
{
    if (x - x1 << 6 < 0)
        return 0;
    if (x - x2 << 6 > 0)
        return 0;
    if (z - z1 << 6 < 0)
        return 0;
    if (z - z2 << 6 > 0)
        return 0;
    return 1;
}

/* Where the ground and the cavern's ceiling are both at 0 there is a hole */
int isHole(int x, int z)
{
    if (groundSquares[z][x].height == 0 && groundSquares[z + 1 & 127][x].height == 0
        && groundSquares[z][x + 1 & 127].height == 0 && groundSquares[z + 1 & 127][x + 1 & 127].height == 0
        && cavernSquares[z][x].ceiling == 0 && cavernSquares[z + 1 & 127][x].ceiling == 0
        && cavernSquares[z][x + 1 & 127].ceiling == 0 && cavernSquares[z + 1 & 127][x + 1 & 127].ceiling == 0)
        return 1;
    return 0;
}

void hitSquare(VEC *from, VEC *to, int x, int z, int layers, HIT *hit)
{
    int hole;

    x &= 127;
    z &= 127;
    hole = isHole(x, z);
    if (from->y >= 0 || to->y >= 0) {
        if (!hole && layers & 1) {
            groundTriangleInt(from, to, x, z, 0, 0, hit);
            groundTriangleInt(from, to, x, z, 0, 1, hit);
        }
        if (layers & 2)
            intersectingBoxSurface(from, to, x, z, 1, hit);
    }
    if (from->y < 0 || to->y < 0) {
        if (layers & 4)
            hitCavernEdge(from, to, x, z, hit);
        if (!hole && layers & 16) {
            groundTriangleInt(from, to, x, z, 3, 0, hit);
            groundTriangleInt(from, to, x, z, 3, 1, hit);
        }
        if (layers & 16) {
            groundTriangleInt(from, to, x, z, 2, 0, hit);
            groundTriangleInt(from, to, x, z, 2, 1, hit);
        }
        if (layers & 32)
            intersectingBoxSurface(from, to, x, z, 4, hit);
    }
}

int squareToX(int square)
{
    return square << 25 >> 6;
}

int squareToZ(int square)
{
    return square << 25 >> 6;
}

/* A point in the middle of one of the two triangles of a square */
VEC groundTriangleMidpoint(int squareX, int squareZ, int half, int layer)
{
    VEC v;
    int x, z;

    x = squareToX(squareX);
    z = squareToZ(squareZ);
    if ((squareX & 1) == (squareZ & 1)) {
        if (half == 0) {
            x += fixMul(0x5555, 0x80000);
            z += fixMul(0xabb9, 0x80000);
        } else {
            x += fixMul(0xabb9, 0x80000);
            z += fixMul(0x5555, 0x80000);
        }
    } else {
        if (half == 0) {
            x += fixMul(0xabb9, 0x80000);
            z += fixMul(0xabb9, 0x80000);
        } else {
            x += fixMul(0x5555, 0x80000);
            z += fixMul(0x5555, 0x80000);
        }
    }
    if (layer == 0)
        v.y = groundHeight(z, x);
    else if (layer == 3)
        v.y = cavernTop(z, x);
    else if (layer == 2)
        v.y = cavernHeight(z, x);
    else
        error("groundTriangleMidpoint: bad value passed for parameter layer");
    v.x = x;
    v.z = z;
    return v;
}

void groundTriangleInt(VEC *from, VEC *to, int x, int z, int layer, int half, HIT *hit)
{
    VEC middle, normal, at;
    int along;

    middle = groundTriangleMidpoint(x, z, half, layer);
    if (layer == 0)
        normal = groundNormal(middle.z, middle.x);
    else if (layer == 3)
        normal = cavernCeilingNormal(middle.z, middle.x);
    else if (layer == 2)
        normal = cavernFloorNormal(middle.z, middle.x);
    else
        error("groundTriangleInt: illegal layer passed");
    along = lineHitsPlane(from, to, &middle, &normal, &at);
    if (along < 0 || !isInTriangle(x, z, half, &at))
        along = 65536;
    if (along < hit->distance) {
        hit->distance = along;
        hit->normal = normal;
        hit->at = at;
        hit->x = x;
        hit->z = z;
        hit->half = half;
        hit->layer = layer;
        hit->hit = 1;
    }
}

int heightAtGrid(int x, int z, int layer)
{
    x &= 127;
    z &= 127;
    if (layer == 0)
        return groundSquares[z][x].height << 8;
    if (layer == 3)
        return cavernSquares[z][x].ceiling << 8;
    if (layer == 2)
        return cavernSquares[z][x].floor << 8;
    error("heightAtGrid: bad value passed for parameter layer");
    return -1;
}

/* Are two points above the same triangle? */
int inSameTriangle(VEC *a, VEC *b)
{
    int z1, x1, x2, z2, fx1, fz1, fx2, fz2, half1, half2;

    x1 = computeGridX(a->x);
    z1 = computeGridZ(a->z);
    x2 = computeGridX(b->x);
    z2 = computeGridZ(b->z);
    if (x2 == x1 && z2 == z1) {
        fx1 = mulDiv(a->x & 0x7ffff, 65536, 0x80000);
        fz1 = mulDiv(a->z & 0x7ffff, 65536, 0x80000);
        fx2 = mulDiv(b->x & 0x7ffff, 65536, 0x80000);
        fz2 = mulDiv(b->z & 0x7ffff, 65536, 0x80000);
        if ((x1 & 1) == (z1 & 1))
            half1 = fx1 > fz1;
        else
            half1 = 65536 - fx1 > fz1;
        if ((x2 & 1) == (z2 & 1))
            half2 = fx2 > fz2;
        else
            half2 = 65536 - fx2 > fz2;
        return half1 == half2;
    }
    return 0;
}

/* A point on the line between the two is in both; in every other square 0x1000 stands where 0x10000 must have been meant */
int isInTriangle(int x, int z, int half, VEC *point)
{
    int px, pz, fx, fz, side;

    px = computeGridX(point->x);
    pz = computeGridZ(point->z);
    if (px == x && pz == z) {
        fx = mulDiv(point->x & 0x7ffff, 65536, 0x80000);
        fz = mulDiv(point->z & 0x7ffff, 65536, 0x80000);
        if ((px & 1) == (pz & 1)) {
            if (fx > fz)
                side = 1;
            else if (fx < fz)
                side = 0;
            else
                return 1;
        } else {
            if (65536 - fx > fz)
                side = 1;
            else if (0x1000 - fx < fz)
                side = 0;
            else
                return 1;
        }
        return side == half;
    }
    return 0;
}

/* Which part of the line, in 65536ths, lies before the plane, or -1; at: where it goes through */
int lineHitsPlane(VEC *from, VEC *to, VEC *middle, VEC *normal, VEC *at)
{
    VEC way, back;
    int down, high, part;
    double f;

    way.x = DELTA(to->x, from->x);
    way.y = to->y - from->y;
    way.z = DELTA(to->z, from->z);
    down = fixMul(normal->x, way.x) + fixMul(normal->y, way.y) + fixMul(normal->z, way.z);
    if (!down)
        return 0;
    back.x = DELTA(from->x, middle->x);
    back.y = from->y - middle->y;
    back.z = DELTA(from->z, middle->z);
    high = fixMul(normal->x, back.x) + fixMul(normal->y, back.y) + fixMul(normal->z, back.z);
    part = -(int)((double)high / down * 65536.0);
    if (part > 65536 || part < 0)
        part = -1;
    if (part >= 0) {
        f = part / 65536.0;
        at->x = from->x + (int)(way.x * f);
        at->y = from->y + (int)(way.y * f);
        at->z = from->z + (int)(way.z * f);
    }
    return part;
}

static int ceilings[4];

/* Where the cavern ends, on two or three corners of a square floor and ceiling meet: a wall */
void hitCavernEdge(VEC *from, VEC *to, int x, int z, HIT *hit)
{
    VEC low, high;
    int i, n;

    n = 0;
    floors[0] = cavernSquares[z][x].floor << 8;
    floors[1] = cavernSquares[z + 1 & 127][x].floor << 8;
    floors[2] = cavernSquares[z][x + 1 & 127].floor << 8;
    floors[3] = cavernSquares[z + 1 & 127][x + 1 & 127].floor << 8;
    ceilings[0] = cavernSquares[z][x].ceiling << 8;
    ceilings[1] = cavernSquares[z + 1 & 127][x].ceiling << 8;
    ceilings[2] = cavernSquares[z][x + 1 & 127].ceiling << 8;
    ceilings[3] = cavernSquares[z + 1 & 127][x + 1 & 127].ceiling << 8;
    for (i = 0; i < 4; i++)
        if (floors[i] == ceilings[i])
            n++;
    switch (n) {
    case 2: {
        int i;

        low.y = floors[0];
        high.y = ceilings[0];
        for (i = 1; i < 4; i++) {
            if (floors[i] < low.y)
                low.y = floors[i];
            if (ceilings[i] > high.y)
                high.y = ceilings[i];
        }
        if (floors[0] == ceilings[0] && floors[1] == ceilings[1]) {
            low.x = squareToX(x);
            low.z = squareToZ(z);
            high.x = WRAP(low.x + 0x20000);
            high.z = WRAP(low.z + 0x80000);
        } else if (floors[1] == ceilings[1] && floors[3] == ceilings[3]) {
            low.x = squareToX(x);
            low.z = WRAP((z << 19) + 0x60000);
            high.x = squareToX(x + 1);
            high.z = squareToZ(z + 1);
        } else if (floors[3] == ceilings[3] && floors[2] == ceilings[2]) {
            low.x = WRAP((x << 19) + 0x60000);
            low.z = squareToZ(z);
            high.x = squareToX(x + 1);
            high.z = squareToZ(z + 1);
        } else if (floors[2] == ceilings[2] && floors[0] == ceilings[0]) {
            low.x = squareToX(x);
            low.z = squareToZ(z);
            high.x = WRAP(low.x + 0x80000);
            high.z = WRAP(low.z + 0x20000);
        }
        if (lineHitsBox(from, to, &low, &high, hit)) {
            hit->x = x;
            hit->z = z;
            hit->layer = 4;
            hit->hit = 1;
        }
        break;
    }
    case 3: {
        int i;

        low.y = floors[0];
        high.y = ceilings[0];
        for (i = 1; i < 4; i++) {
            if (floors[i] < low.y)
                low.y = floors[i];
            if (ceilings[i] > high.y)
                high.y = ceilings[i];
        }
        low.x = squareToX(x);
        low.z = squareToZ(z);
        high.x = WRAP(low.x + 0x80000);
        high.z = WRAP(low.z + 0x80000);
        if (lineHitsBox(from, to, &low, &high, hit)) {
            hit->x = x;
            hit->z = z;
            hit->hit = 1;
            hit->layer = 4;
            hit->unused = 0;
        }
        break;
    }
    }
}

void intersectingBoxSurface(VEC *from, VEC *to, int x, int z, int layer, HIT *hit)
{
    VEC low, high;

    if (layer == 1) {
        low.y = groundBoxes[z][x].bottom << 8;
        high.y = groundBoxes[z][x].top << 8;
    } else if (layer == 4) {
        low.y = cavernBoxes[z][x].bottom << 8;
        high.y = cavernBoxes[z][x].top << 8;
    } else
        error("intersectingBoxSurface: bad layer passed");
    if (low.y != high.y) {
        low.x = squareToX(x);
        low.z = squareToZ(z);
        high.x = squareToX(x + 1);
        high.z = squareToZ(z + 1);
        if (lineHitsBox(from, to, &low, &high, hit)) {
            hit->x = x;
            hit->z = z;
            hit->layer = layer;
            hit->hit = 1;
        }
    }
}

/* A guess: only their 8 bytes are in the program, all 0, and nothing refers to them */
int unusedPlace1 = 0, unusedPlace2 = 0;

/* The sides of a box for x, y and z, first the high one, and which way they look */
static int sides[3][2] = {{2, 3}, {4, 5}, {1, 0}};
static int sideNormals[6][3] = {
    {0, 0, -65535}, {0, 0, 65535}, {65535, 0, 0}, {-65535, 0, 0}, {0, 65535, 0}, {0, -65535, 0}
};

enum { AFTER, BEFORE, WITHIN };

/* Andrew Woo's way (Graphics Gems): of the three planes the line may enter by, the farthest */
int lineHitsBox(VEC *from, VEC *to, VEC *low, VEC *high, HIT *hit)
{
    VEC way, plane, p;
    int part[3], side[3], i, n, inside;

    inside = 1;
    way.x = DELTA(to->x, from->x);
    way.y = to->y - from->y;
    way.z = DELTA(to->z, from->z);
    if (from->x - low->x << 6 < 0) {
        side[0] = BEFORE;
        plane.x = low->x;
        inside = 0;
    } else if (from->x - high->x << 6 > 0) {
        side[0] = AFTER;
        plane.x = high->x;
        inside = 0;
    } else
        side[0] = WITHIN;
    if (from->y < low->y) {
        side[1] = BEFORE;
        plane.y = low->y;
        inside = 0;
    } else if (from->y > high->y) {
        side[1] = AFTER;
        plane.y = high->y;
        inside = 0;
    } else
        side[1] = WITHIN;
    if (from->z - low->z << 6 < 0) {
        side[2] = BEFORE;
        plane.z = low->z;
        inside = 0;
    } else if (from->z - high->z << 6 > 0) {
        side[2] = AFTER;
        plane.z = high->z;
        inside = 0;
    } else
        side[2] = WITHIN;
    if (inside)
        return 0;
    if (side[0] != WITHIN && way.x)
        part[0] = (double)DELTA(plane.x, from->x) / way.x * 65536.0;
    else
        part[0] = -1;
    if (side[1] != WITHIN && way.y)
        part[1] = (double)(plane.y - from->y) / way.y * 65536.0;
    else
        part[1] = -1;
    if (side[2] != WITHIN && way.z)
        part[2] = (double)DELTA(plane.z, from->z) / way.z * 65536.0;
    else
        part[2] = -1;
    n = 0;
    for (i = 1; i < 3; i++)
        if (part[n] < part[i])
            n = i;
    if (part[n] < 0 || part[n] >= 65536)
        return 0;
    if (hit->distance <= part[n])
        return 0;
    if (n == 0)
        p.x = plane.x;
    else {
        p.x = from->x + (int)(part[n] * (way.x / 65536.0));
        if (p.x - low->x << 6 < 0 || p.x - high->x << 6 > 0)
            return 0;
    }
    if (n == 1)
        p.y = plane.y;
    else {
        p.y = from->y + (int)(part[n] * (way.y / 65536.0));
        if (p.y < low->y || p.y > high->y)
            return 0;
    }
    if (n == 2)
        p.z = plane.z;
    else {
        p.z = from->z + (int)(part[n] * (way.z / 65536.0));
        if (p.z - low->z << 6 < 0 || p.z - high->z << 6 > 0)
            return 0;
    }
    hit->side = sides[n][side[n]];
    hit->normal.x = sideNormals[hit->side][0];
    hit->normal.y = sideNormals[hit->side][1];
    hit->normal.z = sideNormals[hit->side][2];
    hit->distance = part[n];
    hit->at = p;
    hit->hit = 1;
    hit->unused = 0;
    return 1;
}

/* Between a floor that rises and a ceiling that sinks. With the cheat it is the other way round than one would think */
void checkCrushed(VEC *point)
{
    int n, height;

    n = 0;
    height = ceilingHeight(point->z, point->x, point->y - 65536);
    if (point->y + 65536 > height) {
        point->y = height - 65536;
        n = 1;
    }
    height = heightBelow(point->z, point->x, point->y + 65536);
    if (point->y - 65536 < height) {
        point->y = height + 65536;
        n++;
    }
    if (n > 1 && shield > 0) {
        displayMessage("You have been crushed", 0x30000);
        if (invincibleCheat)
            shield = 0;
        else
            hitShip(0x30000);
    }
}

int keepBelowCeiling(VEC *point, int dx, int dy, int dz)
{
    int height;

    height = ceilingHeight(point->z + dz, point->x + dx, point->y - dy);
    if (point->y + dy > height) {
        point->y = height - dy;
        return 1;
    }
    return 0;
}

int keepAboveGround(VEC *point, int dx, int dy, int dz)
{
    int ground;

    ground = heightBelow(point->z + dz, point->x + dx, point->y - dy);
    if (point->y + dy < ground) {
        point->y = ground - dy;
        return 1;
    }
    return 0;
}

/* How long the search below takes */
void timeWallSearch(VEC *from, VEC *to)
{
    char s[60];
    int i, start, hit;

    start = getTime();
    for (i = 0; i < 1000; i++)
        hit = wallBetween(from, to, 0x40000);
    sprintf(s, "binary = %4.2f", (getTime() - start) / 65536.0);
    drawBrightText(s, 0, 80);
}

/* Is something between two points? Looks in the middle, then in the middles of the halves and so on, until the points are
   about a step apart */
int wallBetween(VEC *to, VEC *from, int step)
{
    int dx, dy, dz, x, y, z, dx2, dy2, dz2, i, n, count, done, level;

    if (isInWall(from->x, from->y, from->z))
        return 1;
    if (isInWall(to->x, to->y, to->z))
        return 1;
    dx = from->x - to->x << 6 >> 7;
    dy = from->y - to->y << 6 >> 7;
    dz = from->z - to->z << 6 >> 7;
    count = distance(from->x, from->y, from->z, to->x, to->y, to->z) / step;
    done = 0;
    level = 0;
    while (done < count) {
        x = to->x + dx;
        y = to->y + dy;
        z = to->z + dz;
        dx2 = dx * 2;
        dy2 = dy * 2;
        dz2 = dz * 2;
        n = 1 << level;
        for (i = 0; i < n; i++) {
            if (isInWall(x, y, z))
                return 1;
            x += dx2;
            y += dy2;
            z += dz2;
        }
        done += n;
        dx >>= 1;
        dy >>= 1;
        dz >>= 1;
        level++;
    }
    return 0;
}

int isInWall(int x, int y, int z)
{
    int height;

    x = WRAP(x);
    y = WRAP(y);
    z = WRAP(z);
    height = ceilingHeight(z, x, y);
    if (y >= height)
        return 1;
    height = heightBelow(z, x, y);
    if (y <= height)
        return 1;
    return 0;
}
