#include "game.h"

/* declared by address */
extern int viewPitch, viewHeading, chaseView, developerFlag, crossHairFlag, inTunnel, lookPitch, lookHeading, deadTime, invisibleTime, invincibleTime, speedRight,
    speedUp, speedForward, turnPitch, turnBank, turnHeading, shieldHitTime, shipBlink, crossWave, crossWaveStep, skyHeight, playerCount, shipPitch,
    shipBank, shipHeading, shipForwardX, shipForwardY, shipForwardZ, netGame, shieldTime, shield, velocityX, velocityY, velocityZ, faceColor,
    cameraHeading, cameraPitch, shipFalling;
void playExplosionSound();
void popMatrix();
int setTexture();
int setModelPlace();
int drawSubModel();
int scaleView();
int drawMixedFace();
void drawModel();
void explodeBig();
void setCameraMatrix();
void pushTurnedMatrix();
void addShadow();
void startTint();
int groundHeight();
void resetWeapons();
void freeModel();
void sendExplosion();
void worldToView();

typedef struct { int kind; float m[9]; } TEN;
extern TEN shipMatrix;
extern int *shipModel, *targetModel;
TEN anglesToMatrix(int, int, int);

TEN multiplyMatrices(TEN, TEN);

#ifndef PI
#define PI 3.1415926535
#endif

typedef struct { VEC at; int pitch, bank, heading, model; int m[9]; } TURNED;

typedef struct { int command; VEC at; } CAMERA;
/* A command that draws another model, turned: its address is relative to the command */
typedef struct { int command, offset, pitch, bank, heading, x, y, z; } PIECE;
typedef struct { int command, scale; } SCALE;
/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
extern struct { int u, v, unknown[6]; } faceTexture[4];
void drawShieldHit(void);

/* A matrix out of three angles */
TEN anglesToMatrix(int pitch, int bank, int heading)
{
    TEN out;
    float a, sinA, cosA, sinB, cosB, sinC, cosC, t;

    a = pitch / 32768.0 * PI;
    sinA = sin(a);
    cosA = cos(a);
    a = bank / 32768.0 * PI;
    sinB = sin(a);
    cosB = cos(a);
    a = heading / 32768.0 * PI;
    sinC = sin(a);
    cosC = cos(a);
    out.kind = 0;
    t = sinC * sinA;
    out.m[0] = t * sinB + cosC * cosB;
    out.m[1] = t * cosB + -cosC * sinB;
    out.m[2] = sinC * cosA;
    out.m[3] = sinB * cosA;
    out.m[4] = cosB * cosA;
    out.m[5] = -sinA;
    t = cosC * sinA;
    out.m[6] = t * sinB + -sinC * cosB;
    out.m[7] = t * cosB + sinB * sinC;
    out.m[8] = cosC * cosA;
    return out;
}

TEN multiplyMatrices(TEN a, TEN b)
{
    TEN out;

    out.m[0] = a.m[0] * b.m[0] + a.m[1] * b.m[3] + a.m[2] * b.m[6];
    out.m[1] = a.m[0] * b.m[1] + a.m[1] * b.m[4] + a.m[2] * b.m[7];
    out.m[2] = a.m[0] * b.m[2] + a.m[1] * b.m[5] + a.m[2] * b.m[8];
    out.m[3] = a.m[3] * b.m[0] + a.m[4] * b.m[3] + a.m[5] * b.m[6];
    out.m[4] = a.m[3] * b.m[1] + a.m[4] * b.m[4] + a.m[5] * b.m[7];
    out.m[5] = a.m[3] * b.m[2] + a.m[4] * b.m[5] + a.m[5] * b.m[8];
    out.m[6] = a.m[6] * b.m[0] + a.m[7] * b.m[3] + a.m[8] * b.m[6];
    out.m[7] = a.m[6] * b.m[1] + a.m[7] * b.m[4] + a.m[8] * b.m[7];
    out.m[8] = a.m[6] * b.m[2] + a.m[7] * b.m[5] + a.m[8] * b.m[8];
    return out;
}

void loadShipModel(void)
{
    speedRight = 0;
    speedUp = 0;
    speedForward = 0;
    turnPitch = 0;
    turnBank = 0;
    turnHeading = 0;
    shipModel = loadModel("ship.bin");
    targetModel = loadModel("target.bin");
}

void freeShipModel(void)
{
    freeModel(shipModel);
    freeModel(targetModel);
}

/* The three angles of a matrix */
VEC matrixToAngles(TEN *t)
{
    float cosH;
    int c, b, a;
    float sinH, sinP, heading, pitch, bank;
    VEC out;
    float cosB, cosP, sinB;

    sinP = -t->m[5];
    cosP = sqrt(1.0 - sinP * sinP);
    if (sinP > -1.0 && sinP < 1.0)
        pitch = asin(sinP);
    else if (sinP <= -1.0)
        pitch = -16383.0;
    else
        pitch = 16383.0;
    sinH = t->m[2] / cosP;
    cosH = t->m[8] / cosP;
    if (cosH > 1.0)
        cosH = 1.0;
    if (cosH < -1.0)
        cosH = -1.0;
    if (sinH < 0.707 && sinH > -0.707) {
        heading = asin(sinH);
        if (cosH < 0)
            heading = PI - heading;
    } else {
        heading = acos(cosH);
        if (sinH < 0)
            heading = -heading;
    }
    sinB = t->m[3] / cosP;
    cosB = t->m[4] / cosP;
    if (cosB > 1.0)
        cosB = 1.0;
    if (cosB < -1.0)
        cosB = -1.0;
    if (sinB < 0.707 && sinB > -0.707) {
        bank = asin(sinB);
        if (cosB < 0)
            bank = PI - bank;
    } else {
        bank = acos(cosB);
        if (sinB < 0)
            bank = -bank;
    }
    a = pitch / PI * 32768.0;
    b = bank / PI * 32768.0;
    c = heading / PI * 32767.0;
    out.x = a & 65535;
    out.x = out.x << 16 >> 16;
    out.y = b & 65535;
    out.z = c & 65535;
    return out;
}

/* The matrix of an object's angles */
void setObjectMatrix(TURNED *o)
{
    int sinP = fixSin(o->pitch), cosP = fixCos(o->pitch);
    int sinB = fixSin(o->bank), cosB = fixCos(o->bank);
    int sinH = fixSin(o->heading), cosH = fixCos(o->heading);

    o->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    o->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    o->m[2] = fixMul(sinH, cosP);
    o->m[3] = fixMul(sinB, cosP);
    o->m[4] = fixMul(cosB, cosP);
    o->m[5] = -sinP;
    o->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    o->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    o->m[8] = fixMul(cosH, cosP);
}

void setShipMatrix(void)
{
    shipMatrix = anglesToMatrix(shipPitch, shipBank, shipHeading);
    setObjectMatrix(&ship);
}

void explodeShip(void)
{
    explodeBig(&ship, 65536);
    resetWeapons(1);
}

/* The ship that was hit falls, until it is on the ground */
void crashShip(void)
{
    int d, y;

    velocityX = 0;
    velocityY = 0;
    velocityZ = 0;
    shipPitch += frameTime / 4;
    if (shipPitch > 0x1fff)
        shipPitch = 0x1fff;
    shipBank += frameTime / 4;
    viewPitch = shipPitch;
    setObjectMatrix(&ship);
    d = fixMul(500000, frameTime);
    ship.x += fixMul(d, shipForwardX);
    ship.y += fixMul(d, shipForwardY);
    ship.z += fixMul(d, shipForwardZ);
    y = groundHeight(ship.z, ship.x) + 65536;
    if (y > ship.y) {
        ship.y = y;
        shipFalling = 0;
        explodeBig(&ship, 65536);
        resetWeapons(1);
        deadTime = 65536;
    } else
        addShadow(&ship, 65536, shipModel);
}

/* The shield, seen for a moment after a hit */
void drawShieldHit(void)
{
    struct { int kind, loaded; char name[16]; } t;
    CAMERA c;
    SCALE scale;
    VEC v;
    FACE f;
    int n;

    if (shieldHitTime != -1 && shield > 0) {
        n = shieldHitTime / 4096;
        if (n > 3)
            shieldHitTime = -1;
        else if (chaseView) {
            shieldHitTime += frameTime;
            t.loaded = 0;
            switch ((unsigned)n) {
            case 0:
                strcpy(t.name, "sheild0.raw");
                break;
            case 1:
                strcpy(t.name, "sheild1.raw");
                break;
            case 2:
                strcpy(t.name, "sheild2.raw");
                break;
            case 3:
                strcpy(t.name, "sheild3.raw");
                break;
            }
            setTexture(&t);
            c.at.x = ship.x;
            c.at.y = ship.y;
            c.at.z = ship.z;
            setModelPlace(&c);
            faceTexture[0].u = 0x40000;
            faceTexture[0].v = 0x40000;
            faceTexture[1].u = 0xfb0000;
            faceTexture[1].v = 0x40000;
            faceTexture[2].u = 0xfb0000;
            faceTexture[2].v = 0xfb0000;
            faceTexture[3].u = 0x40000;
            faceTexture[3].v = 0xfb0000;
            scale.scale = 256;
            scaleView(&scale);
            pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
            v.x = -256;
            v.y = -256;
            v.z = 0;
            worldToView(0, &v);
            v.x = 256;
            v.y = -256;
            worldToView(1, &v);
            v.x = 256;
            v.y = 256;
            worldToView(2, &v);
            v.x = -256;
            v.y = 256;
            worldToView(3, &v);
            f.count = 4;
            f.normalX = 0;
            f.normalY = 0;
            f.normalZ = 0xffff0001;
            f.distance = 0;
            f.v[0] = 0;
            f.v[1] = 1;
            f.v[2] = 2;
            f.v[3] = 3;
            drawMixedFace(&f);
            popMatrix();
        }
    }
}

/* Draws the player's ship and its shadow */
void drawShip(void)
{
    CAMERA c;
    PIECE m;

    if (deadTime > 65536)
        return;
    if (shield <= 0 && !shipFalling)
        return;
    c.at.x = ship.x;
    c.at.y = ship.y;
    c.at.z = ship.z;
    setModelPlace(&c);
    if (crossHairFlag) {
        crossWave += crossWaveStep;
        if (crossWave > 63) {
            crossWaveStep = -1;
            crossWave += crossWaveStep;
        }
        if (crossWave < 32) {
            crossWaveStep = 1;
            crossWave += crossWaveStep;
        }
        faceColor = crossWave;
        faceColor = -faceColor;
        if (!chaseView && !lookHeading && !lookPitch) {
            pushTurnedMatrix(0, 0, 0, 0, 0, 0);
            setCameraMatrix(0, 0, 0);
            setModelPlace(&c);
            drawModel(targetModel);
            popMatrix();
        } else {
            m.offset = (char *)targetModel - (char *)&m;
            m.pitch = shipPitch;
            m.bank = shipBank;
            m.heading = shipHeading;
            m.x = 0;
            m.y = 0;
            m.z = 0;
            drawSubModel(&m);
        }
    }
    if (shieldTime)
        shipBlink = 1 - shipBlink;
    if (playerCount <= 1) {
        if (chaseView && (!shieldTime || !shipBlink)) {
            m.offset = (char *)shipModel - (char *)&m;
            m.pitch = shipPitch;
            m.bank = shipBank;
            m.heading = shipHeading;
            m.x = 0;
            m.y = 0;
            m.z = 0;
            drawSubModel(&m);
        }
        drawShieldHit();
    }
}

/* The player was hit */
void hitShip(int damage)
{
    VEC at;
    int height, a, b, c;

    if (!invincibleTime && !invisibleTime) {
        startTint(0);
        if (!difficulty)
            damage = damage / 2 + 1;
        shieldHitTime = 0;
        if (!developerFlag) {
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            playExplosionSound(&at);
            shield -= damage;
            if (shield <= 0) {
                shield = 0;
                deadTime = 0;
                height = ship.y - groundHeight(ship.z, ship.x);
                if (inTunnel != 1 && rand() > 16384 && height < skyHeight / 2 && !netGame) {
                    shipFalling = 1;
                    return;
                }
                shipFalling = 0;
                viewPitch = 0;
                viewHeading = 0;
                explodeBig(&ship, 65536);
                resetWeapons(1);
                if (netGame)
                    sendExplosion();
            }
            shieldTime = 65536;
            a = rand() * 2 - 32768;
            b = rand() * 2 - 32768;
            c = rand() * 2 - 32768;
            turnPitch += mulDiv(b, 8192, frameTime + 1);
            turnBank += mulDiv(c, 8192, frameTime + 1);
            turnHeading += mulDiv(a, 8192, frameTime + 1);
        }
    }
}

/* Is something so near the ship that it hits? */
int shipHitBy(VEC *at, int hit)
{
    if (!shieldTime && !deadTime && !developerFlag && DISTANCE(ship.x, at->x) < 65536 && DISTANCE(ship.y, at->y) < 65536
        && DISTANCE(ship.z, at->z) < 65536) {
        hitShip(hit);
        return 1;
    }
    return 0;
}

/* Turns the ship */
void turnShip(int a, int b, int c)
{
    TEN turn = anglesToMatrix(a, b, c);
    int first = shipMatrix.kind;

    shipMatrix = multiplyMatrices(shipMatrix, turn);
    shipMatrix.kind = first;
}

void setShipTurn(TEN *p)
{
    int a = shipMatrix.kind;

    shipMatrix = *p;
    shipMatrix.kind = a;
}

void addShipShadow(void)
{
    if (shield > 0)
        addShadow(&ship, 65536, shipModel);
}
