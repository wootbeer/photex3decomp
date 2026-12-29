#include "game.h"

/* declared by address */
extern VOICE voices[12];
extern VEC velocity;
extern int chaseView, developerFlag, levelKind, ceilingFlag, skyHeight, demoRecording, typingMessage, playerNumber,
    playerCount, shipPitch, shipBank, shipHeading, shipRightX, shipUpX, shipForwardX, shipRightY, shipUpY, shipForwardY,
    shipRightZ, shipUpZ, shipForwardZ, netGame, weaponButton, fireButton, shield, cameraHeading, cameraPitch, enemyCount;
void addObjectToWorld();
int playSFXPan();
void popMatrix();
int setTex();
int shipHitBy();
int setPlace();
int maskFace();
int resize();
int drawMixedFace();
void processLaser(void);
int checkPlayerHit();
int hitEnemies();
void addColorFlash();
int touchesTunnel();
int groundHeight();
int ceilingHeight();
void freeModel();
void drawModelSimple();
void recordDemoKey();
void sendLaserFire();
void processSpark();
void newFlyingPart();
void processFlyingPart();
void processSmoke();
void stopAfterburner();

typedef struct {
    int time;
    VEC at;
    int model;
} PUFF;

/* The start of an enemy, or something made to look like one. */
typedef struct {
    VEC at;
    int turnAndMatrix[13];
} PLACE;

void drawSmokePuff(PUFF *p);
void addDrawing(void (*draw)(), void *p, VEC *at, int size);

typedef struct { int power, lifeTime, speed, owner, model; VEC at; int turn[3], m[9], lastDistance, heard, mustDraw; } SHOT;
int *shotModels[18];
SHOT shots[256];
void explodeSmall(VEC *at);
void drawLaser(SHOT *s);
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
BLAST *newExplosion(VEC *p, int size, int kind, int flags);
typedef struct { VEC at; int turnAndType[4], health, logicState[17], state, logicTimers[7], active, matrixAndGun[11]; } TARGET;
extern TARGET *enemies;
typedef struct { int time; VEC at; int model; } FLASH;
void drawSpark(FLASH *p);
typedef struct { int power, lifeTime, speed, owner, target; VEC at; int turn[3], topSpeed, smokeClock; } MISSILE;

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;
BLAST explosions[16];

VEC enemyPlayer(TARGET *);

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
typedef struct { int command; VEC at; } CAMERA;
extern VERTEX vertices[];
int worldToView(int, VEC *);
int pushTurnedMatrix(int, int, int, int, int, int);

typedef struct { VEC at; int pitch, bank, heading, speed, owner, power, gravity, vx, vy, vz, time; } BOMB;
/* A part of something that exploded */
typedef struct { int time; VEC at, speed; int gravity; VEC turn, spin; int unused38, model; } PART;
VEC groundNormal(int, int), tunnelCollision(VEC *, int), unitVectorFloat(VEC *);

typedef struct { VEC at; int pitch, bank, heading, model; int m[9]; } AIMED;
typedef struct { int ammo, guns; } GUNS;

extern char keys[128];
SHOT *newLaser(PLACE *from, int a, int b, int owner, int model);
void newSmoke(VEC *at, int model);

char *weaponNames[] = {
    "Purple Laser", "Plasma", "Antimatter", "Laser Beam", "Fire Ball", "Green Laser", "Red Laser", "Blue Laser", "Bullet",
    "Purple Ball for Mine", "Blue Fire Ball for Artic", "Gold Ball for Canyon", "Atom Weapon for Asteroid", "Purple Ring",
    "Boss W6", "Boss W7", "Boss W8", "Enemy Missile", "Missile", "Guided Missile", "Super Missile", "Smart Bomb",
    "Afterburner"
};
struct { int ammo, guns; } weapons[24];
char explosionPicture1[24];
char explosionPicture2[16];
int *partModels[5], *fireballModel, *missileModel, unusedWeapon1, currentWeapon;
char *shotModelNames[18] = {
    "laser.bin", "laser3.bin", "laser4.bin", "laser5.bin", "laser6.bin", "laser7.bin", "laser8.bin", "laser9.bin",
    "bullet.bin", "wboss1.bin", "wboss2.bin", "wboss3.bin", "wboss4.bin", "wboss5.bin", "wboss6.bin", "wboss7.bin",
    "wboss8.bin", "missile.bin"
};
BOMB bombs[64];
int afterburnerOn, afterburnerVoice;
int shotSpeeds[18] = {
    0x400000, 0x200000, 0x180000, 0x400000, 0x200000, 0x200000, 0x200000, 0x200000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
int shotPowers[18] = {
    4096, 4096, 8192, 4096, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384,
    16384
};
int weaponUsable[23] = { 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1 };
int fireRates[23] = { 0, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 6, 6 };
char *weaponCodes[25] = {
    "", "PAC", "ION", "RTL", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "MAM", "SAD", "SWT", "DAM", "FLY", 0,
    0
};
PUFF puffs[8];
MISSILE missiles[16];
int fireClock;
char *partModelNames[6] = { "frag1.bin", "frag2.bin", "frag3.bin", "pipe.bin", "chunk.bin", 0 };
int otherWing = 0, spreadPlace = 0;
int spreadHeading[5] = { 0, -2048, 0, 2048, 0 };
int spreadPitch[5] = { -2048, 0, 0, 0, 2048 };
int spreadSide[5] = { -1, -1, 0, 1, 1 };
int lastMissileTarget = 0, missileWing = 0, nextPart = 0;

FLASH flashes[8];
PART parts[32];
int weaponBefore;

void initWeapons(void)
{
    int i;

    sprintf(explosionPicture1, "exp1.raw");
    sprintf(explosionPicture2, "exp2.raw");
    for (i = 0; i < 18; i++)
        shotModels[i] = loadModel(shotModelNames[i]);
    for (i = 0; i < 256; i++)
        shots[i].speed = 0;
    for (i = 0; i < 16; i++)
        explosions[i].kind = 0;
    missileModel = loadModel("bradmis.bin");
    for (i = 0; i < 16; i++)
        missiles[i].speed = 0;
    fireballModel = loadModel("fireball.bin");
    for (i = 0; i < 4; i++)
        partModels[i] = loadModel(partModelNames[i]);
    if (playerCount > 1)
        for (i = 0; i < 18; i++)
            shotPowers[i] *= 2;
}

void freeWeapons(void)
{
    int i;

    for (i = 0; i < 18; i++) {
        freeModel(shotModels[i]);
        shotModels[i] = 0;
    }
    freeModel(missileModel);
    missileModel = 0;
    freeModel(fireballModel);
    fireballModel = 0;
}

/* The pictures of the explosions are loaded before they are wanted */
void loadTexturesExplosion(void)
{
    int i;
    GROUNDTEXTURE t;

    for (i = 0; i < 256; i++)
        shots[i].speed = 0;
    for (i = 0; i < 16; i++)
        missiles[i].speed = 0;
    for (i = 0; i < 16; i++)
        explosions[i].kind = 0;
    for (i = 0; i < 16; i++) {
        t.changed = 0;
        sprintf(t.name, "blast%d.raw", i + 1);
        setTex(&t);
        t.changed = 0;
        sprintf(t.name, "bigex%d.raw", i + 1);
        setTex(&t);
        t.changed = 0;
        sprintf(t.name, "billow%d.raw", i + 1);
        setTex(&t);
    }
    for (i = 0; i < 4; i++) {
        t.changed = 0;
        sprintf(t.name, "puff%d.raw", i + 1);
        setTex(&t);
    }
    if (partsFlag)
        for (i = 0; i < 4; i++)
            drawModelSimple(partModels[i]);
}

/* A shot leaves; owner 0 is the player */
SHOT *newLaser(PLACE *from, int power, int speed, int owner, int model)
{
    int i, found;
    SHOT *p;

    if (!owner)
        found = 0;
    else
        found = 128;
    for (i = found; i < found + 128; i++)
        if (!shots[i].speed) {
            found = i;
            break;
        }
    p = &shots[found];
    p->at.x = from->at.x;
    p->at.y = from->at.y;
    p->at.z = from->at.z;
    p->turn[0] = from->turnAndMatrix[0];
    p->turn[1] = from->turnAndMatrix[1];
    p->turn[2] = from->turnAndMatrix[2];
    p->m[0] = from->turnAndMatrix[4];
    p->m[1] = from->turnAndMatrix[5];
    p->m[2] = from->turnAndMatrix[6];
    p->m[3] = from->turnAndMatrix[7];
    p->m[4] = from->turnAndMatrix[8];
    p->m[5] = from->turnAndMatrix[9];
    p->m[6] = from->turnAndMatrix[10];
    p->m[7] = from->turnAndMatrix[11];
    p->m[8] = from->turnAndMatrix[12];
    p->lifeTime = 0x20000;
    p->owner = owner;
    p->power = power;
    p->speed = speed;
    if (!owner && !netGame)
        p->mustDraw = 1;
    else
        p->mustDraw = 0;
    p->model = model;
    if (netGame && owner == playerNumber)
        sendLaserFire(p);
    p->heard = 0;
    p->lastDistance = 0x7fffffff;
    return p;
}

/* Draws something that was shot, and lets it be heard when it passes by */
void drawLaser(SHOT *s)
{
    PLACE p;
    VEC at;
    int n, model;

    if ((s->owner != 2 || playerCount != 1) && s->owner != playerNumber && !s->heard) {
        n = distance(eyeX, eyeY, eyeZ, s->at.x, s->at.y, s->at.z) / 65536.0;
        if (n < s->lastDistance && n < 16) {
            at.x = s->at.x;
            at.y = s->at.y;
            at.z = s->at.z;
            if (s->model == 17)
                playSFXPan("missile.wav", 3, &at);
            else
                playSFXPan("whiz3.wav", 2, &at);
            s->heard = 1;
        }
        s->lastDistance = n;
    }
    p.at.x = s->at.x;
    p.at.y = s->at.y;
    p.at.z = s->at.z;
    p.turnAndMatrix[0] = s->turn[0];
    p.turnAndMatrix[1] = s->turn[1];
    p.turnAndMatrix[2] = s->turn[2];
    model = s->model;
    switch (model) {
    case 0:
    case 1:
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 17:
        addObjectToWorld(&p, shotModels[model], 65536);
        break;
    case 2:
    case 4:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
        p.turnAndMatrix[0] = cameraPitch;
        p.turnAndMatrix[1] = 0;
        p.turnAndMatrix[2] = cameraHeading;
        addObjectToWorld(&p, shotModels[model], 65536);
        break;
    }
}

/* Moves what was shot, in eight small steps, and draws it */
void processLaser(void)
{
    int j;
    SHOT *s;
    int y, z, x;
    VEC at;
    int speed, i;

    for (i = 0; i < 256; i++) {
        s = &shots[i];
        speed = s->speed;
        if (speed)
            for (j = 0; j < 8; j++) {
                if (!s->speed)
                    break;
                at.x = s->at.x;
                at.y = s->at.y;
                at.z = s->at.z;
                if (netGame) {
                    if (checkPlayerHit(&at, s->power, s->owner)) {
                        s->speed = 0;
                        continue;
                    }
                    if (s->owner == playerNumber && hitEnemies(&at, s->power)) {
                        s->speed = 0;
                        continue;
                    }
                } else if (!s->owner) {
                    if (hitEnemies(&at, s->power)) {
                        s->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, s->power)) {
                        s->speed = 0;
                        explodeSmall(&at);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, s->power)) {
                        s->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, s->power)) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            newExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at);
                        continue;
                    }
                }
                x = s->at.x += fixMul(speed, fixMul(s->m[2], frameTime / 8));
                y = s->at.y += fixMul(speed, fixMul(s->m[5], frameTime / 8));
                z = s->at.z += fixMul(speed, fixMul(s->m[8], frameTime / 8));
                if (levelKind != 1) {
                    if (groundHeight(z, x) > y) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            newExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            newExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at);
                    }
                }
            }
    }
    for (i = 0; i < 256; i++) {
        s = &shots[i];
        speed = s->speed;
        if (speed || s->mustDraw) {
            drawLaser(s);
            s->lifeTime -= frameTime;
            if (s->lifeTime < 0)
                s->speed = 0;
            s->mustDraw = 0;
        }
    }
}

void playExplosionSound(VEC *at)
{
    switch (rand() * 5U / 32767) {
    case 0:
        playSFXPan("exp1.wav", 0, at);
        break;
    case 1:
        playSFXPan("exp2.wav", 0, at);
        break;
    case 2:
        playSFXPan("exp3.wav", 0, at);
        break;
    case 3:
        playSFXPan("exp4.wav", 0, at);
        break;
    case 4:
        playSFXPan("exp5.wav", 0, at);
        break;
    }
}

/* Starts an explosion: kind 0 and 3 on the ground, 1 in the air, 2 the same and not as fast.
   flags: 1 parts fly away, 2 no sound, and faster */
BLAST *newExplosion(VEC *p, int size, int kind, int flags)
{
    int i;
    int n;
    int quiet;
    int slot;
    VEC at;

    quiet = flags & 2;
    flags &= 1;
    slot = 0;
    for (i = 0; i < 16; i++)
        if (!explosions[i].end) {
            slot = i;
            break;
        }
    explosions[slot].speed = 65536;
    if (kind == 2) {
        kind = 1;
        explosions[slot].speed = rand() + 0x4000;
    }
    explosions[slot].at.x = p->x;
    explosions[slot].at.z = p->z;
    if (kind == 0 || kind == 3) {
        explosions[slot].at.y = groundHeight(p->z, p->x);
        explosions[slot].size = size * 2;
        n = rand() * 8U / 32767 + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(p, 0);
    } else {
        explosions[slot].at.y = p->y;
        explosions[slot].size = size;
        n = rand() * 8U / 32767 + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(p, 1);
    }
    explosions[slot].end = 0x20000;
    explosions[slot].time = 0;
    explosions[slot].kind = kind;
    if (!quiet) {
        at.x = p->x;
        at.y = p->y;
        at.z = p->z;
        playExplosionSound(&at);
    } else
        explosions[slot].speed *= 2;
    return &explosions[slot];
}

void drawAirExplosion(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 4096;
    if (n > 15) {
        p->end = 0;
        return;
    }
    if (n < 0) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "blast%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    light.scale = 256;
    resize(&light);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    v.x = -p->size / 256;
    v.y = -p->size / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->size / 256;
    v.y = -p->size / 256;
    worldToView(1, &v);
    v.x = p->size / 256;
    v.y = p->size / 256;
    worldToView(2, &v);
    v.x = -p->size / 256;
    v.y = p->size / 256;
    worldToView(3, &v);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    maskFace(&face);
    popMatrix();
}

void drawBillowExplosion(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 4096;
    if (n > 15) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "billow%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    light.scale = 256;
    resize(&light);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    w = p->size / 256;
    v.x = -w;
    v.y = w + w / 2;
    v.z = 0;
    worldToView(0, &v);
    v.x = w;
    v.y = w + w / 2;
    worldToView(1, &v);
    v.x = w;
    v.y = w / 2 - w;
    worldToView(2, &v);
    v.x = -w;
    v.y = w / 2 - w;
    worldToView(3, &v);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    maskFace(&face);
    popMatrix();
}

void drawGroundExplosion(BLAST *p)
{
    FACE face;
    struct { int unknown, id; char name[16]; } texture;
    CAMERA camera;
    VEC v;
    struct { int unknown, scale; } light;
    int n, w;

    n = p->time;
    n /= 6144;
    if (n > 15) {
        p->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "bigex%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0xfb0000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0xfb0000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0x40000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0x40000;
    light.scale = 256;
    resize(&light);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    v.x = -p->size / 512;
    v.y = 0;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->size / 512;
    v.y = 0;
    worldToView(1, &v);
    v.x = p->size / 512;
    v.y = p->size / 256;
    worldToView(2, &v);
    v.x = -p->size / 512;
    v.y = p->size / 256;
    worldToView(3, &v);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    maskFace(&face);
    popMatrix();
}

void drawExplosion(BLAST *p)
{
    switch ((unsigned)p->kind) {
    case 0:
        drawGroundExplosion(p);
        break;
    case 3:
        drawBillowExplosion(p);
        break;
    default:
        drawAirExplosion(p);
        break;
    }
}

void processExplosion(void)
{
    BLAST *p = explosions;
    VEC at;
    int i;

    for (i = 0; i < 16; i++) {
        if (p[i].end > 0) {
            at.x = p[i].at.x;
            at.y = p[i].at.y;
            at.z = p[i].at.z;
            p[i].time += fixMul(frameTime, p[i].speed);
            if (p[i].time > p[i].end)
                p[i].end = 0;
            else
                addDrawing(drawExplosion, &p[i], &at, p[i].size);
        }
    }
}

/* A missile leaves */
MISSILE *newMissile(PLACE *from, int target, int power, int topSpeed, int owner, int speed)
{
    int i, found;
    VEC at;
    MISSILE *p;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!missiles[i].speed) {
            found = i;
            break;
        }
    p = &missiles[found];
    p->at.x = from->at.x;
    p->at.y = from->at.y;
    p->at.z = from->at.z;
    p->turn[0] = from->turnAndMatrix[0];
    p->turn[1] = from->turnAndMatrix[1];
    p->turn[2] = from->turnAndMatrix[2];
    p->lifeTime = 0x30000;
    p->smokeClock = 0x4000;
    p->power = power;
    p->speed = speed;
    p->topSpeed = topSpeed;
    p->owner = owner;
    p->target = target;
    if (!owner) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        playSFXPan("missile.wav", 2, &at);
    }
    return p;
}

/* The guided missiles fly */
void processMissile(void)
{
    VEC at;
    PLACE o, shape;
    float dx;
    int sinH;
    float dy;
    VEC v;
    MISSILE *p;
    int i, j, pitch, x, y, z, heading, speed, fx, fz, cosH, sinP;
    float dz, d;
    int fy;
    PLACE smoke;
    int cosP;
    TARGET *t;

    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        speed = p->speed;
        if (speed)
            for (j = 0; j < 4; j++) {
                if (!p->speed)
                    break;
                at.x = p->at.x;
                at.y = p->at.y;
                at.z = p->at.z;
                if (!p->owner) {
                    if (hitEnemies(&at, p->power)) {
                        p->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, p->power)) {
                        p->speed = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        newExplosion(&o, 0x10000, 1, 1);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, p->power)) {
                        p->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, p->power)) {
                        p->speed = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        newExplosion(&o, 0x10000, 1, 1);
                        continue;
                    }
                }
                x = p->at.x;
                y = p->at.y;
                z = p->at.z;
                if (p->target == -1) {
                    heading = p->turn[2];
                    pitch = p->turn[0];
                } else {
                    t = &enemies[p->target];
                    if (t->health <= 0)
                        p->target = -1;
                    v = enemyPlayer(t);
                    dx = DELTA(v.x, x);
                    dy = DELTA(v.y, y);
                    dz = DELTA(v.z, z);
                    d = sqrt(dx * dx + dz * dz);
                    heading = atan2(dx, dz) / PI * 32768.0;
                    pitch = -atan2(dy, d) / PI * 32768.0;
                    if (pitch > 0x4000) {
                        pitch = 0x8000 - pitch;
                        heading += 0x8000;
                    }
                    if (pitch < -0x4000) {
                        pitch += 0x8000;
                        heading += 0x8000;
                    }
                }
                speed += fixMul(0x100000, frameTime);
                if (speed > p->topSpeed)
                    speed = p->topSpeed;
                p->turn[0] = pitch;
                p->turn[1] = 0;
                p->turn[2] = heading;
                p->speed = speed;
                sinH = sine(heading);
                cosH = cosine(heading);
                sinP = sine(pitch);
                cosP = cosine(pitch);
                fx = fixMul(sinH, cosP);
                fy = -sinP;
                fz = fixMul(cosH, cosP);
                x += fixMul(speed, fixMul(fx, frameTime / 4));
                y += fixMul(speed, fixMul(fy, frameTime / 4));
                z += fixMul(speed, fixMul(fz, frameTime / 4));
                p->at.x = x;
                p->at.y = y;
                p->at.z = z;
                if (levelKind != 1) {
                    if (groundHeight(z, x) > y) {
                        p->speed = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        newExplosion(&o, 0x10000, 1, 1);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        p->speed = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        newExplosion(&o, 0x10000, 1, 1);
                    }
                }
            }
    }
    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        speed = p->speed;
        if (speed) {
            shape.at.x = p->at.x;
            shape.at.y = p->at.y;
            shape.at.z = p->at.z;
            shape.turnAndMatrix[0] = p->turn[0];
            shape.turnAndMatrix[1] = p->turn[1];
            shape.turnAndMatrix[2] = p->turn[2];
            addObjectToWorld(&shape, missileModel, 0x10000);
            p->lifeTime -= frameTime;
            if (p->lifeTime < 0)
                p->speed = 0;
            p->smokeClock -= frameTime;
            if (p->smokeClock < 0) {
                p->smokeClock += 0x4000;
                smoke.at.x = p->at.x;
                smoke.at.y = p->at.y;
                smoke.at.z = p->at.z;
                newSmoke(&smoke, 0x10000);
            }
        }
    }
}

/* How much light a piece of the tunnel gets from shots and explosions */
int tunnelShotLight(int section)
{
    SHOT *p = shots;
    BLAST *q;
    int from = section << 20, to = (section + 1) << 20, i, light = 0;

    for (i = 0; i < 256; i++)
        if (p[i].speed && from < p[i].at.z && to > p[i].at.z)
            light += 4096;
    q = explosions;
    for (i = 0; i < 16; i++)
        if (q[i].kind && from < q[i].at.z && to > q[i].at.z)
            light += 16384;
    return light;
}

int allShotLight(void)
{
    SHOT *p = shots;
    BLAST *q;
    int i, light = 0;

    for (i = 0; i < 256; i++)
        if (p[i].speed)
            light += 4096;
    q = explosions;
    for (i = 0; i < 16; i++)
        if (q[i].kind)
            light += 16384;
    return light;
}

/* The player's guns shoot straight ahead */
void fireStraight(int kind, int speed, int model)
{
    AIMED shot;
    int d, x, y, z;

    x = ship.x;
    shot.at.x = x;
    y = ship.y;
    shot.at.y = y;
    z = ship.z;
    shot.at.z = z;
    shot.pitch = shipPitch;
    shot.bank = shipBank;
    shot.heading = shipHeading;
    shot.m[0] = shipRightX;
    shot.m[1] = shipUpX;
    shot.m[2] = shipForwardX;
    shot.m[3] = shipRightY;
    shot.m[4] = shipUpY;
    shot.m[5] = shipForwardY;
    shot.m[6] = shipRightZ;
    shot.m[7] = shipUpZ;
    shot.m[8] = shipForwardZ;
    d = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(d, shipForwardX);
        shot.at.y -= fixMul(d, shipForwardY);
        shot.at.z -= fixMul(d, shipForwardZ);
    } else {
        shot.at.x -= fixMul(d / 2, shipForwardX);
        shot.at.y -= fixMul(d / 2, shipForwardY);
        shot.at.z -= fixMul(d / 2, shipForwardZ);
    }
    shot.at.x += shipForwardX / 2;
    shot.at.y += shipForwardY / 2;
    shot.at.z += shipForwardZ / 2;
    if (weapons[kind].guns == 1) {
        otherWing = 1 - otherWing;
        if (otherWing) {
            shot.at.x += shipRightX / 2;
            shot.at.y += shipRightY / 2;
            shot.at.z += shipRightZ / 2;
        } else {
            shot.at.x -= shipRightX / 2;
            shot.at.y -= shipRightY / 2;
            shot.at.z -= shipRightZ / 2;
        }
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 2) {
        shot.at.x += shipRightX / 2;
        shot.at.y += shipRightY / 2;
        shot.at.z += shipRightZ / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 4) {
        x = shipRightX + shipUpX;
        shot.at.x += x / 2;
        y = shipRightY + shipUpY;
        shot.at.y += y / 2;
        shot.at.z += (shipRightZ + shipUpZ) / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipUpX;
        shot.at.y -= shipUpY;
        shot.at.z -= shipUpZ;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x += shipRightX;
        shot.at.y += shipRightY;
        shot.at.z += shipRightZ;
        newLaser(&shot, model, speed, playerNumber, kind);
    }
}

void newPlayerLaser(int kind, int speed, int model)
{
    AIMED shot;
    int d;
    int x, y, z, z2;

    shot.at.x = ship.x;
    shot.at.y = ship.y;
    shot.at.z = ship.z;
    shot.pitch = shipPitch;
    shot.bank = shipBank;
    shot.heading = shipHeading;
    shot.m[0] = shipRightX;
    shot.m[1] = shipUpX;
    shot.m[2] = shipForwardX;
    shot.m[3] = shipRightY;
    shot.m[4] = shipUpY;
    shot.m[5] = shipForwardY;
    shot.m[6] = shipRightZ;
    shot.m[7] = shipUpZ;
    shot.m[8] = shipForwardZ;
    d = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(d, shipForwardX);
        shot.at.y -= fixMul(d, shipForwardY);
        shot.at.z -= fixMul(d, shipForwardZ);
    }
    shot.at.x += shipForwardX / 2;
    shot.at.y += shipForwardY / 2;
    shot.at.z += shipForwardZ / 2;
    if (weapons[kind].guns != 4) {
        shot.at.x -= shipUpX / 4;
        shot.at.y -= shipUpY / 4;
        shot.at.z -= shipUpZ / 4;
    }
    if (weapons[kind].guns == 1) {
        otherWing = 1 - otherWing;
        if (otherWing) {
            shot.at.x += shipRightX / 2;
            shot.at.y += shipRightY / 2;
            shot.at.z += shipRightZ / 2;
        } else {
            shot.at.x -= shipRightX / 2;
            shot.at.y -= shipRightY / 2;
            shot.at.z -= shipRightZ / 2;
        }
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 2) {
        shot.at.x += shipRightX / 2;
        shot.at.y += shipRightY / 2;
        shot.at.z += shipRightZ / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        y = shipRightY;
        shot.at.y -= y;
        z = shipRightZ;
        shot.at.z -= z;
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 4) {
        x = shipRightX + shipUpX;
        shot.at.x += x / 2;
        shot.at.y += (shipRightY + shipUpY) / 2;
        z2 = (shipRightZ + shipUpZ) / 2;
        shot.at.z += z2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipUpX;
        shot.at.y -= shipUpY;
        shot.at.z -= shipUpZ;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x += shipRightX;
        shot.at.y += shipRightY;
        shot.at.z += shipRightZ;
        newLaser(&shot, model, speed, playerNumber, kind);
    }
}

/* The shots spread from five places in turn */
void fireSpread(int kind, int speed, int model)
{
    AIMED shot;
    int i, d, sinA, cosA, sinB, cosB, sinC, cosC;

    for (i = 0; i < weapons[kind].guns; i++) {
        shot.at.x = ship.x;
        shot.at.y = ship.y;
        shot.at.z = ship.z;
        shot.pitch = shipPitch + spreadPitch[spreadPlace];
        shot.bank = shipBank;
        shot.heading = shipHeading + spreadHeading[spreadPlace];
        sinA = sine(shot.pitch);
        cosA = cosine(shot.pitch);
        sinB = sine(shot.bank);
        cosB = cosine(shot.bank);
        sinC = sine(shot.heading);
        cosC = cosine(shot.heading);
        shot.m[0] = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        shot.m[1] = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        shot.m[2] = fixMul(sinC, cosA);
        shot.m[3] = fixMul(sinB, cosA);
        shot.m[4] = fixMul(cosB, cosA);
        shot.m[5] = -sinA;
        shot.m[6] = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        shot.m[7] = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        shot.m[8] = fixMul(cosC, cosA);
        d = fixMul(speed, frameTime);
        if (!chaseView) {
            shot.at.x -= fixMul(d, shipForwardX);
            shot.at.y -= fixMul(d, shipForwardY);
            shot.at.z -= fixMul(d, shipForwardZ);
        }
        shot.at.x += shipForwardX / 2;
        shot.at.y += shipForwardY / 2;
        shot.at.z += shipForwardZ / 2;
        shot.at.x -= shipUpX / 2;
        shot.at.y -= shipUpY / 2;
        shot.at.z -= shipUpZ / 2;
        shot.at.x += fixMul(spreadSide[spreadPlace], shipRightX / 2);
        shot.at.y += fixMul(spreadSide[spreadPlace], shipRightY / 2);
        shot.at.z += fixMul(spreadSide[spreadPlace], shipRightZ / 2);
        newLaser(&shot, model, speed, playerNumber, kind);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
    }
}

int isMissileTarget(int model)
{
    MISSILE *p = missiles;
    int found = 0, i;

    for (i = 0; i < 16; i++, p++)
        if (p->speed && model == p->target) {
            found = 1;
            break;
        }
    return found;
}

/* The next enemy to aim at, or -1 */
int findMissileTarget(void)
{
    int i, n = lastMissileTarget, found = -1;
    TARGET *p;

    for (i = 0; i < enemyCount; i++) {
        p = enemies + n;
        if (p->active && p->state != 301 && isObjectVisible(p->at.x, p->at.y, p->at.z, 0)) {
            found = n;
            break;
        }
        n++;
        if (n >= enemyCount)
            n = 0;
    }
    n++;
    if (n >= enemyCount)
        n = 0;
    lastMissileTarget = n;
    return found;
}

/* A shot from under a wing, the left one and the right one in turn */
void fireMissile(int target, int power, int speed)
{
    PLACE p;
    int d;

    p = *(PLACE *)&ship;
    d = fixMul(0x200000, frameTime);
    p.at.x -= fixMul(d, shipForwardX);
    p.at.y -= fixMul(d, shipForwardY);
    p.at.z -= fixMul(d, shipForwardZ);
    p.at.x += shipForwardX / 2;
    p.at.y += shipForwardY / 2;
    p.at.z += shipForwardZ / 2;
    missileWing = 1 - missileWing;
    if (missileWing) {
        p.at.x += shipRightX;
        p.at.y += shipRightY;
        p.at.z += shipRightZ;
    } else {
        p.at.x -= shipRightX;
        p.at.y -= shipRightY;
        p.at.z -= shipRightZ;
    }
    p.at.x -= shipUpX;
    p.at.y -= shipUpY;
    p.at.z -= shipUpZ;
    newMissile(&p, target, power, 0x400000, 0, speed + 1);
}

/* Everybody is hit */
void fireSmartBomb(void)
{
    int i;
    TARGET *p;
    VEC at;

    for (i = 0; i < enemyCount; i++) {
        p = &enemies[i];
        if (p->active) {
            at = enemyPlayer(p);
            hitEnemies(&at, 65536);
        }
    }
    addColorFlash(2);
}

/* Shoots with the weapon the player has chosen */
void fireWeapon(void)
{
    VEC at, from;
    int speed;
    float x, y, z;
    GUNS *p;

    if (typingMessage)
        return;
    p = &weapons[currentWeapon];
    if (!p->ammo)
        currentWeapon = 1;
    x = velocity.x;
    y = velocity.y;
    z = velocity.z;
    from.x = ship.x;
    from.y = ship.y;
    from.z = ship.z;
    speed = sqrt(x * x + y * y + z * z);
    switch (currentWeapon) {
    case 0:
        fireStraight(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser.wav", 1, &from);
        break;
    case 1:
        newPlayerLaser(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser2.wav", 1, &from);
        break;
    case 2:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser3.wav", 1, &from);
        break;
    case 3:
        fireStraight(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser4.wav", 1, &from);
        break;
    case 4:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser5.wav", 1, &from);
        break;
    case 5:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser6.wav", 1, &from);
        break;
    case 6:
        newPlayerLaser(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser7.wav", 1, &from);
        break;
    case 7:
        newPlayerLaser(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSFXPan("laser8.wav", 1, &from);
        break;
    case 18:
        fireMissile(-1, 0x4000, speed);
        break;
    case 19:
        fireMissile(findMissileTarget(), 0x8000, speed);
        break;
    case 20:
        fireMissile(findMissileTarget(), 0x10000, speed);
        break;
    case 21:
        fireSmartBomb();
        shield = 65535;
        break;
    case 22:
        if (!afterburnerOn) {
            at.x = from.x;
            at.y = from.y;
            at.z = from.z;
            playSFXPan("blast7.wav", 3, &at);
            afterburnerVoice = playSFXPan("engine4.wav", 1, &at);
            if (afterburnerVoice != -1) {
                afterburnerOn = 1;
                voices[afterburnerVoice].loop = 1;
            }
        }
        if (afterburnerOn) {
            voices[afterburnerVoice].rate += 200;
            if (voices[afterburnerVoice].rate > 22050)
                voices[afterburnerVoice].rate = 22050;
        }
        break;
    }
    if (p->ammo != -1) {
        p->ammo--;
        if (!p->ammo) {
            if (p->guns > 1) {
                p->guns = 1;
                p->ammo = -1;
            } else
                currentWeapon = 1;
        }
    }
}

void findPlayerWeapon(void)
{
    int n = 0;

    do {
        currentWeapon++;
        if (currentWeapon >= 23)
            currentWeapon = 0;
        n++;
        if (weaponUsable[currentWeapon])
            return;
    } while (n < 23);
    error("Weapon hose");
}

/* The keys that choose weapons and shoot */
void checkWeaponKeys(void)
{
    VEC at;

    if (shield > 0 && frameTime) {
        if (keys[weaponKey] || weaponButton == 1) {
            if (currentWeapon != 22 && weapons[22].ammo > 0) {
                weaponBefore = currentWeapon;
                currentWeapon = 22;
            }
        } else if (currentWeapon == 22)
            currentWeapon = weaponBefore;
        if (currentWeapon == 22 && weapons[currentWeapon].ammo <= 0)
            currentWeapon = weaponBefore;
        if (!keys[fireKey] && !fireButton && currentWeapon != 22)
            fireClock = 65536;
        if (keys[fireKey] || fireButton == 1 || currentWeapon == 22) {
            if (demoRecording && fireButton == 1)
                recordDemoKey(fireKey);
            fireClock += frameTime * fireRates[currentWeapon];
            if (fireClock > 65536) {
                fireWeapon();
                fireClock -= 65536;
            }
        }
        if (currentWeapon != 22 && afterburnerOn) {
            stopAfterburner();
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            playSFXPan("shut-dn7.wav", 3, &at);
        }
        if (keys[25] && keys[29] && developerFlag) {
            weapons[currentWeapon].guns *= 2;
            if (weapons[currentWeapon].guns > 4)
                weapons[currentWeapon].guns = 1;
        }
        if (!typingMessage) {
            if (keys[2]) {
                keys[2] = 0;
                if (weapons[1].ammo)
                    currentWeapon = 1;
            }
            if (keys[3]) {
                keys[3] = 0;
                if (weapons[2].ammo)
                    currentWeapon = 2;
            }
            if (keys[4]) {
                keys[4] = 0;
                if (weapons[3].ammo)
                    currentWeapon = 3;
            }
            if (keys[5]) {
                keys[5] = 0;
                if (weapons[18].ammo)
                    currentWeapon = 18;
            }
            if (keys[6]) {
                keys[6] = 0;
                if (weapons[19].ammo)
                    currentWeapon = 19;
            }
            if (keys[7]) {
                keys[7] = 0;
                if (weapons[20].ammo)
                    currentWeapon = 20;
            }
            if (keys[8]) {
                keys[8] = 0;
                if (weapons[21].ammo)
                    currentWeapon = 21;
            }
        }
    }
}

/* Throws something so that it comes down at a place */
BOMB *newFireBall(VEC *from, VEC *to, int hit, int owner, int speed)
{
    /* wording found by trying; the original's is not known */
    float vy, v;
    int speed1, speed2, i;
    BOMB *p;
    int down4, s, speed3, fromZ, vx;
    float z, x, d, t, y;
    int down2, down1, down3, speed4, n;
    unsigned vz;
    float y2;
    int c;

    p = 0;
    for (i = 0; i < 64; i++)
        if (!bombs[i].speed) {
            p = &bombs[i];
            break;
        }
    if (!p)
        p = bombs;
    n = to->x - from->x;
    x = n * (1 / 256.0);
    n = to->z - from->z;
    z = n * (1 / 256.0);
    d = sqrt(x * x + z * z);
    v = speed * (1 / 256.0);
    t = d;
    t /= v;
    p->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    vy = (y2 - -4096.0f * t * t * 0.5 - y) / t;
    p->vx = v * 256.0;
    p->gravity = down4 = down3 = down2 = down1 = -0x100000;
    p->vz = p->vx;
    s = sine(p->heading);
    c = cosine(p->heading);
    speed4 = speed3 = speed2 = speed1 = p->vx;
    vx = fixMul(speed4, s);
    p->vx = vx;
    vz = fixMul(p->vz, c);
    p->vy = vy * 256.0;
    p->vz = vz;
    p->at.x = from->x;
    p->at.y = from->y;
    fromZ = from->z;
    p->bank = 0;
    p->at.z = fromZ;
    p->speed = speed;
    p->time = 0x80000;
    p->speed = speed;
    p->owner = owner;
    p->power = hit;
    return p;
}

/* What was thrown */
void processFireBall(void)
{
    VEC at;
    int time;
    PLACE place;
    int i;
    BOMB *p;

    time = frameTime;
    for (i = 0; i < 64; i++) {
        p = &bombs[i];
        if (p->speed) {
            int j;

            p->vy += fixMul(p->gravity, time);
            p->at.x += fixMul(p->vx, time);
            p->at.y += fixMul(p->vy, time);
            p->at.z += fixMul(p->vz, time);
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            for (j = 0; j < 1; j++)
                if (shipHitBy(&at, p->power))
                    p->speed = 0;
            p->pitch = -atan2(p->vy, p->speed) / 3.1415926535 * 32768.0;
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.turnAndMatrix[0] = cameraPitch;
            place.turnAndMatrix[1] = 0;
            place.turnAndMatrix[2] = cameraHeading;
            addObjectToWorld(&place, fireballModel, 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->speed = 0;
        }
    }
}

void updateWeaponStuff(void)
{
    processLaser();
    processExplosion();
    processMissile();
    processFireBall();
    processFlyingPart();
    processSmoke();
    processSpark();
}

void processSpark(void)
{
    int i;
    FLASH *p;
    VEC at;

    for (i = 0, p = flashes; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            addDrawing(drawSpark, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

/* A part flies away */
void newFlyingPart(VEC *at, unsigned kind)
{
    int v982, i, a, b, c;
    PART *p;

    if (partsFlag) {
        i = nextPart;
        nextPart++;
        if (nextPart >= 32)
            nextPart = 0;
        p = &parts[i];
        p->gravity = -0x100000;
        p->at.x = at->x;
        v982 = at->y;
        p->at.y = v982;
        p->at.z = at->z;
        switch (kind) {
        case 0:
            a = rand() / 4 + 0x2000;
            break;
        case 1:
            a = rand();
            a -= 0x4000;
            break;
        }
        b = rand() * 2;
        p->speed.x = fixMul(1000000, cosine(b));
        p->speed.z = fixMul(1000000, sine(b));
        p->speed.y = fixMul(1000000, sine(a));
        c = cosine(a);
        p->speed.x = fixMul(p->speed.x, c);
        p->speed.z = fixMul(p->speed.z, c);
        p->turn.x = p->turn.y = p->turn.z = 0;
        p->spin.x = rand() * 4 - 65536;
        p->spin.y = rand() * 4 - 65536;
        p->spin.z = rand() * 4 - 65536;
        p->model = rand() * 4U / 32767;
        p->time = 0x30000;
    }
}

/* It bounces on the ground, or in a tunnel on the walls */
void bounceFlyingPart(PART *p)
{
    int d2, hit, d;
    VEC n, r;
    int y;
    VEC at, v;

    if (levelKind != 1) {
        if (eyeY > skyHeight && skyHeight > p->at.y) {
            p->time = 0;
            return;
        }
        y = groundHeight(p->at.z, p->at.x);
        if (y > p->at.y) {
            p->at.y = y;
            n = groundNormal(p->at.z, p->at.x);
            v.x = p->speed.x;
            v.x = -v.x;
            v.y = p->speed.y;
            v.y = -v.y;
            v.z = p->speed.z;
            v.z = -v.z;
            d = fixMul(n.x, v.x) + fixMul(n.y, v.y) + fixMul(n.z, v.z);
            d *= 2;
            r.x = fixMul(d, n.x) - v.x;
            r.y = fixMul(d, n.y) - v.y;
            r.z = fixMul(d, n.z) - v.z;
            p->speed.x = r.x;
            p->speed.y = r.y;
            p->speed.z = r.z;
        }
    } else {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        n = tunnelCollision(&at, 0);
        hit = n.x | n.y | n.z;
        if (hit) {
            n = unitVectorFloat(&n);
            p->at.x += n.x;
            p->at.y += n.y;
            p->at.z += n.z;
            v.x = p->speed.x;
            v.x = -v.x;
            v.y = p->speed.y;
            v.y = -v.y;
            v.z = p->speed.z;
            v.z = -v.z;
            d2 = fixMul(n.x, v.x) + fixMul(n.y, v.y) + fixMul(n.z, v.z);
            d2 *= 2;
            r.x = fixMul(d2, n.x) - v.x;
            r.y = fixMul(d2, n.y) - v.y;
            r.z = fixMul(d2, n.z) - v.z;
            p->speed.x = r.x;
            p->speed.y = r.y;
            p->speed.z = r.z;
        }
    }
}

/* The parts */
void processFlyingPart(void)
{
    int i;
    PART *p;
    PLACE place;

    p = parts;
    for (i = 0; i < 32; i++, p++)
        if (p->time) {
            p->speed.y += fixMul(p->gravity, frameTime);
            p->at.x += fixMul(p->speed.x, frameTime);
            p->at.y += fixMul(p->speed.y, frameTime);
            p->at.z += fixMul(p->speed.z, frameTime);
            p->turn.x += fixMul(p->spin.x, frameTime);
            p->turn.y += fixMul(p->spin.y, frameTime);
            p->turn.z += fixMul(p->spin.z, frameTime);
            bounceFlyingPart(p);
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.turnAndMatrix[0] = p->turn.x;
            place.turnAndMatrix[1] = p->turn.y;
            place.turnAndMatrix[2] = p->turn.z;
            addObjectToWorld(&place, partModels[p->model], 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

/* A puff of smoke, if there is room for one */
void newSmoke(VEC *at, int model)
{
    int i, slot;
    PUFF *p;

    slot = -1;
    for (i = 0; i < 8; i++)
        if (!puffs[i].time) {
            slot = i;
            break;
        }
    if (slot != -1) {
        p = &puffs[slot];
        p->at.x = at->x;
        p->at.y = at->y;
        p->at.z = at->z;
        p->time = 0x8000;
        p->model = model;
    }
}

/* A puff of smoke */
void drawSmokePuff(PUFF *p)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC v;
    struct { int kind, scale; } scale;
    int n;

    n = (0x8000 - p->time) / 0x2000;
    if (n > 3) {
        p->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "puff%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    scale.scale = 256;
    resize(&scale);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    v.x = -p->model / 256;
    v.y = -p->model / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->model / 256;
    v.y = -p->model / 256;
    worldToView(1, &v);
    v.x = p->model / 256;
    v.y = p->model / 256;
    worldToView(2, &v);
    v.x = -p->model / 256;
    v.y = p->model / 256;
    worldToView(3, &v);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    drawMixedFace(&face);
    popMatrix();
}

void processSmoke(void)
{
    PUFF *p;
    int i;
    VEC at;

    for (i = 0, p = puffs; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            addDrawing(drawSmokePuff, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void explodeSmall(VEC *at)
{
    PLACE p;

    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    newExplosion(&p.at, 60000, 1, 2);
}

/* An explosion on the ground */
void drawSpark(FLASH *p)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC v;
    struct { int kind, scale; } scale;
    int n;

    n = (0x4000 - p->time) / 0x800;
    if (n > 7) {
        p->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "splode%d.raw", n);
    setTex(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    scale.scale = 256;
    resize(&scale);
    pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
    v.x = -p->model / 256;
    v.y = -p->model / 256;
    v.z = 0;
    worldToView(0, &v);
    v.x = p->model / 256;
    v.y = -p->model / 256;
    worldToView(1, &v);
    v.x = p->model / 256;
    v.y = p->model / 256;
    worldToView(2, &v);
    v.x = -p->model / 256;
    v.y = p->model / 256;
    worldToView(3, &v);
    face.count = 4;
    face.normalX = 0;
    face.normalY = 0;
    face.normalZ = -65535;
    face.distance = 0;
    face.v[0] = 0;
    face.v[1] = 1;
    face.v[2] = 2;
    face.v[3] = 3;
    maskFace(&face);
    popMatrix();
}

void bigExplosion(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(size * 4, rand() - 16384);
        p.at.y = at->y + fixMul(size * 4, rand() - 16384);
        p.at.z = at->z + fixMul(size * 4, rand() - 16384);
        newExplosion(&p.at, size * 2, 2, 0);
    }
    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    newExplosion(&p.at, size * 4, 2, 1);
}

void stopAfterburner(void)
{
    if (afterburnerOn) {
        afterburnerOn = 0;
        voices[afterburnerVoice].used = 0;
    }
}
