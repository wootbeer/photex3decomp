#include "game.h"
void addObject();
int playSoundAt();
void fireWeapon(void);
void popMatrix(void);
int setTexture();
void playExplosionSound(VEC *at);
int shipHitBy();
int setModelPlace();
int drawMaskedFace();
int scaleView();
void moveShots(void);
void stopAfterburner(void);
int hitEnemies();
void startTint();
int touchesTunnel(VEC *p, int damage);
int groundHeight();
int ceilingHeight();
void freeModel();
void recordKey();
void sendShot();
void addFlashes();
void addPart();
void moveParts();
void addPuffs();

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

extern PUFF puffs[8];

extern VEC velocity;
extern int afterburnerOn, afterburnerVoice;

void drawPuff(PUFF *p);
void addDrawing(void (*draw)(), void *p, VEC *at, int size);

typedef struct { int power, lifeTime, speed, owner, model; VEC at; int turn[3], m[9], lastDistance, heard, mustDraw; } SHOT;
extern SHOT shots[256];
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
extern BLAST explosions[16];

extern int *shotModels[18], *fireballModel, *missileModel;
typedef struct { VEC at; int turnAndType[4], health, logicState[17], state, logicTimers[7], alive, matrixAndGun[11]; } TARGET;
extern TARGET *enemies;
typedef struct { int time; VEC at; int model; } FLASH;
void drawFlash(FLASH *p);
typedef struct { int power, clock, used, owner, target; VEC at; int turn[3], speed, smokeClock; } TRAIL;
extern int weaponUsable[23];
extern int shotPowers[18], *partModels[4];

VEC enemyTarget(TARGET *);

/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
typedef struct { int command; VEC at; } CAMERA;
int worldToView(int, VEC *);
void drawExplosion(BLAST *p);
int pushTurnedMatrix(int, int, int, int, int, int);

typedef struct { VEC at; int pitch, bank, heading, speed, owner, power, gravity, vx, vy, vz, time; } BOMB;
extern BOMB bombs[64];
/* A part of something that exploded */
typedef struct { int time; VEC at, speed; int gravity; VEC turn, spin; int unused38, model; } PART;
extern PART parts[32];

typedef struct { VEC at; int pitch, bank, heading, model; int m[9]; } AIMED;
typedef struct { int ammo, guns; } GUNS;
extern GUNS weapons[23];
SHOT *addShot(PLACE *from, int a, int b, int owner, int model);
void addPuff(VEC *at, int model);

/* declared by address */
extern int chaseView, developerFlag, inTunnel, ceilingFlag, skyHeight, otherWing, spreadPlace, lastMissileTarget, missileWing, nextPart, demoRecording, typingMessage,
    playerNumber, playerCount, shipPitch, shipBank, shipHeading, shipRightX, shipUpX, shipForwardX, shipRightY, shipUpY, shipForwardY, shipRightZ,
    shipUpZ, shipForwardZ, netGame, weaponButton, fireButton, shield, cameraHeading, cameraPitch, weaponBefore,
    fireClock, currentWeapon, enemyCount;

extern TRAIL missiles[16];
extern char *shotModelNames[18], *partModelNames[4], explosionPicture1[24], explosionPicture2[16];

void loadWeaponModels(void)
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
        missiles[i].used = 0;
    fireballModel = loadModel("fireball.bin");
    for (i = 0; i < 4; i++)
        partModels[i] = loadModel(partModelNames[i]);
    if (playerCount > 1)
        for (i = 0; i < 18; i++)
            shotPowers[i] *= 2;
}

void freeWeaponModels(void)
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

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

void drawModelAlone();

/* The pictures of the explosions are loaded before they are wanted */
void loadExplosionTextures(void)
{
    int i;
    GROUNDTEXTURE t;

    for (i = 0; i < 256; i++)
        shots[i].speed = 0;
    for (i = 0; i < 16; i++)
        missiles[i].used = 0;
    for (i = 0; i < 16; i++)
        explosions[i].kind = 0;
    for (i = 0; i < 16; i++) {
        t.changed = 0;
        sprintf(t.name, "blast%d.raw", i + 1);
        setTexture(&t);
        t.changed = 0;
        sprintf(t.name, "bigex%d.raw", i + 1);
        setTexture(&t);
        t.changed = 0;
        sprintf(t.name, "billow%d.raw", i + 1);
        setTexture(&t);
    }
    for (i = 0; i < 4; i++) {
        t.changed = 0;
        sprintf(t.name, "puff%d.raw", i + 1);
        setTexture(&t);
    }
    if (partsFlag)
        for (i = 0; i < 4; i++)
            drawModelAlone(partModels[i]);
}

/* Fires: b is whose shot it is */
SHOT *addShot(PLACE *from, int a, int b, int owner, int model)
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
    p->power = a;
    p->speed = b;
    if (!owner && !netGame)
        p->mustDraw = 1;
    else
        p->mustDraw = 0;
    p->model = model;
    if (netGame && owner == playerNumber)
        sendShot(p);
    p->heard = 0;
    p->lastDistance = 0x7fffffff;
    return p;
}

int shotHitsPlayer(VEC *at, int b, int from);
void explodeSmall(VEC *at, int size);
void drawLaser(SHOT *s);

BLAST *startExplosion(VEC *p, int size, int kind, int flags);

/* Moves what was shot, in eight small steps, and draws it */
void moveShots(void)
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
                    if (shotHitsPlayer(&at, s->power, s->owner)) {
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
                    if (inTunnel == 1 && touchesTunnel(&at, s->power)) {
                        s->speed = 0;
                        explodeSmall(&at, 65536);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, s->power)) {
                        s->speed = 0;
                        continue;
                    }
                    if (inTunnel == 1 && touchesTunnel(&at, s->power)) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            startExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
                        continue;
                    }
                }
                x = s->at.x += fixMul(speed, fixMul(s->m[2], frameTime / 8));
                y = s->at.y += fixMul(speed, fixMul(s->m[5], frameTime / 8));
                z = s->at.z += fixMul(speed, fixMul(s->m[8], frameTime / 8));
                if (inTunnel != 1) {
                    if (groundHeight(z, x) > y) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            startExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        s->speed = 0;
                        if (s->model == 17) {
                            PLACE p;

                            p.at.x = at.x;
                            p.at.y = at.y;
                            p.at.z = at.z;
                            startExplosion(&p.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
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
                playSoundAt("missile.wav", 3, &at);
            else
                playSoundAt("whiz3.wav", 2, &at);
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
        addObject(&p, shotModels[model], 65536);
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
        addObject(&p, shotModels[model], 65536);
        break;
    }
}

void playExplosionSound(VEC *at)
{
    switch (rand() * 5 / RAND_MAX) {
    case 0:
        playSoundAt("exp1.wav", 0, at);
        break;
    case 1:
        playSoundAt("exp2.wav", 0, at);
        break;
    case 2:
        playSoundAt("exp3.wav", 0, at);
        break;
    case 3:
        playSoundAt("exp4.wav", 0, at);
        break;
    case 4:
        playSoundAt("exp5.wav", 0, at);
        break;
    }
}

/* Starts an explosion: kind 0 and 3 on the ground, 1 in the air, 2 the same and not as fast.
   flags: 1 parts fly away, 2 no sound, and faster */
BLAST *startExplosion(VEC *p, int size, int kind, int flags)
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
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                addPart(p, 0);
    } else {
        explosions[slot].at.y = p->y;
        explosions[slot].size = size;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                addPart(p, 1);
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
    setTexture(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setModelPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    light.scale = 256;
    scaleView(&light);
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
    drawMaskedFace(&face);
    popMatrix();
}

void drawBillow(BLAST *p)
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
    setTexture(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setModelPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    light.scale = 256;
    scaleView(&light);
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
    drawMaskedFace(&face);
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
    setTexture(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setModelPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0xfb0000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0xfb0000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0x40000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0x40000;
    light.scale = 256;
    scaleView(&light);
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
    drawMaskedFace(&face);
    popMatrix();
}

void drawExplosion(BLAST *p)
{
    switch ((unsigned)p->kind) {
    case 0:
        drawGroundExplosion(p);
        break;
    case 3:
        drawBillow(p);
        break;
    default:
        drawAirExplosion(p);
        break;
    }
}

void moveExplosions(void)
{
    BLAST *p;
    VEC at;
    int i;

    for (i = 0; i < 16; i++) {
        p = &explosions[i];
        if (p->end > 0) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            p->time += fixMul(frameTime, p->speed);
            if (p->time > p->end)
                p->end = 0;
            else
                addDrawing(drawExplosion, p, &at, p->size);
        }
    }
}

/* A missile leaves */
TRAIL *fireMissile(PLACE *from, int target, int a, int speed, int owner, int time)
{
    int i, found;
    VEC at;
    TRAIL *p;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!missiles[i].used) {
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
    p->power = a;
    p->clock = 0x30000;
    p->used = time;
    p->speed = speed;
    p->owner = owner;
    p->target = target;
    if (!owner) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        playSoundAt("missile.wav", 2, &at);
    }
    return p;
}

/* The guided missiles fly */
void moveMissiles(void)
{
    VEC at;
    PLACE o, shape;
    float dx;
    int sinH;
    float dy;
    VEC v;
    TRAIL *p;
    int i, j, pitch, x, y, z, heading, speed, fx, fz, cosH, sinP;
    float dz, d;
    int fy;
    PLACE smoke;
    int cosP;
    TARGET *t;

    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        speed = p->used;
        if (speed)
            for (j = 0; j < 4; j++) {
                if (!p->used)
                    break;
                at.x = p->at.x;
                at.y = p->at.y;
                at.z = p->at.z;
                if (!p->owner) {
                    if (hitEnemies(&at, p->power)) {
                        p->used = 0;
                        continue;
                    }
                    if (inTunnel == 1 && touchesTunnel(&at, p->power)) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        startExplosion(&o, 0x10000, 1, 1);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, p->power)) {
                        p->used = 0;
                        continue;
                    }
                    if (inTunnel == 1 && touchesTunnel(&at, p->power)) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        startExplosion(&o, 0x10000, 1, 1);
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
                    v = enemyTarget(t);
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
                if (speed > p->speed)
                    speed = p->speed;
                p->turn[0] = pitch;
                p->turn[1] = 0;
                p->turn[2] = heading;
                p->used = speed;
                sinH = fixSin(heading);
                cosH = fixCos(heading);
                sinP = fixSin(pitch);
                cosP = fixCos(pitch);
                fx = fixMul(sinH, cosP);
                fy = -sinP;
                fz = fixMul(cosH, cosP);
                x += fixMul(speed, fixMul(fx, frameTime / 4));
                y += fixMul(speed, fixMul(fy, frameTime / 4));
                z += fixMul(speed, fixMul(fz, frameTime / 4));
                p->at.x = x;
                p->at.y = y;
                p->at.z = z;
                if (inTunnel != 1) {
                    if (groundHeight(z, x) > y) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        startExplosion(&o, 0x10000, 1, 1);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        p->used = 0;
                        o.at.x = at.x;
                        o.at.y = at.y;
                        o.at.z = at.z;
                        startExplosion(&o, 0x10000, 1, 1);
                    }
                }
            }
    }
    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        speed = p->used;
        if (speed) {
            shape.at.x = p->at.x;
            shape.at.y = p->at.y;
            shape.at.z = p->at.z;
            shape.turnAndMatrix[0] = p->turn[0];
            shape.turnAndMatrix[1] = p->turn[1];
            shape.turnAndMatrix[2] = p->turn[2];
            addObject(&shape, missileModel, 0x10000);
            p->clock -= frameTime;
            if (p->clock < 0)
                p->used = 0;
            p->smokeClock -= frameTime;
            if (p->smokeClock < 0) {
                p->smokeClock += 0x4000;
                smoke.at.x = p->at.x;
                smoke.at.y = p->at.y;
                smoke.at.z = p->at.z;
                addPuff(&smoke, 0x10000);
            }
        }
    }
}

/* How much light a piece of the tunnel gets from shots and explosions */
int tunnelShotLight(int n)
{
    SHOT *p;
    BLAST *q;
    int from = n << 20, to = (n + 1) << 20, i, light = 0;

    for (i = 0; i < 256; i++) {
        p = &shots[i];
        if (p->speed && p->at.z > from && p->at.z < to)
            light += 4096;
    }
    for (i = 0; i < 16; i++) {
        q = &explosions[i];
        if (q->end > 0 && q->at.z > from && q->at.z < to)
            light += 16384;
    }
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
        if (q[i].end > 0)
            light += 16384;
    return light;
}

/* The player's guns shoot straight ahead */
void fireStraight(int kind, int speed, int model)
{
    AIMED shot;
    GUNS *w;
    int d;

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
    } else {
        shot.at.x -= fixMul(d / 2, shipForwardX);
        shot.at.y -= fixMul(d / 2, shipForwardY);
        shot.at.z -= fixMul(d / 2, shipForwardZ);
    }
    shot.at.x += shipForwardX / 2;
    shot.at.y += shipForwardY / 2;
    shot.at.z += shipForwardZ / 2;
    w = &weapons[kind];
    if (w->guns == 1) {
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
        addShot(&shot, model, speed, playerNumber, kind);
    } else if (w->guns == 2) {
        shot.at.x += shipRightX / 2;
        shot.at.y += shipRightY / 2;
        shot.at.z += shipRightZ / 2;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
    } else if (w->guns == 4) {
        shot.at.x += (shipRightX + shipUpX) / 2;
        shot.at.y += (shipRightY + shipUpY) / 2;
        shot.at.z += (shipRightZ + shipUpZ) / 2;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipUpX;
        shot.at.y -= shipUpY;
        shot.at.z -= shipUpZ;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x += shipRightX;
        shot.at.y += shipRightY;
        shot.at.z += shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
    }
}

void fireBelow(int kind, int speed, int model)
{
    AIMED shot;
    int d;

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
    } else {
        shot.at.x -= fixMul(d / 2, shipForwardX);
        shot.at.y -= fixMul(d / 2, shipForwardY);
        shot.at.z -= fixMul(d / 2, shipForwardZ);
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
        addShot(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 2) {
        shot.at.x += shipRightX / 2;
        shot.at.y += shipRightY / 2;
        shot.at.z += shipRightZ / 2;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 4) {
        shot.at.x += (shipRightX + shipUpX) / 2;
        shot.at.y += (shipRightY + shipUpY) / 2;
        shot.at.z += (shipRightZ + shipUpZ) / 2;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipRightX;
        shot.at.y -= shipRightY;
        shot.at.z -= shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x -= shipUpX;
        shot.at.y -= shipUpY;
        shot.at.z -= shipUpZ;
        addShot(&shot, model, speed, playerNumber, kind);
        shot.at.x += shipRightX;
        shot.at.y += shipRightY;
        shot.at.z += shipRightZ;
        addShot(&shot, model, speed, playerNumber, kind);
    }
}

extern int spreadHeading[5], spreadPitch[5], spreadSide[5], shotSpeeds[18], fireRates[23];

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
        sinA = fixSin(shot.pitch);
        cosA = fixCos(shot.pitch);
        sinB = fixSin(shot.bank);
        cosB = fixCos(shot.bank);
        sinC = fixSin(shot.heading);
        cosC = fixCos(shot.heading);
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
        addShot(&shot, model, speed, playerNumber, kind);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
    }
}

int isMissileTarget(int model)
{
    TRAIL *p = missiles;
    int found = 0, i;

    for (i = 0; i < 16; i++) {
        if (p->used && p->target == model) {
            found = 1;
            break;
        }
        p++;
    }
    return found;
}

/* The next enemy to aim at, or -1 */
int nextMissileTarget(void)
{
    int i, n = lastMissileTarget, found = -1;
    TARGET *p;

    for (i = 0; i < enemyCount; i++) {
        p = enemies + n;
        if (p->alive && p->state != 301 && inSight(p->at.x, p->at.y, p->at.z, 0)) {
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
void fireWingMissile(int a, int b, int c)
{
    PLACE p;
    int d;

    p = *(PLACE *)&ship;
    d = fixMul(0x200000, frameTime);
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
    fireMissile(&p, a, b, 0x400000, 0, c + 1);
}

/* Everybody is hit */
void fireAnnihilation(void)
{
    int i;
    TARGET *p;
    VEC at;

    for (i = 0; i < enemyCount; i++) {
        p = &enemies[i];
        if (p->alive) {
            at = enemyTarget(p);
            hitEnemies(&at, 65536);
        }
    }
    startTint(2);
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
        playSoundAt("laser.wav", 1, &from);
        break;
    case 1:
        fireBelow(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser2.wav", 1, &from);
        break;
    case 2:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser3.wav", 1, &from);
        break;
    case 3:
        fireBelow(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser4.wav", 1, &from);
        break;
    case 4:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser5.wav", 1, &from);
        break;
    case 5:
        fireSpread(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser6.wav", 1, &from);
        break;
    case 6:
        fireBelow(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser7.wav", 1, &from);
        break;
    case 7:
        fireBelow(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
        playSoundAt("laser8.wav", 1, &from);
        break;
    case 18:
        fireWingMissile(-1, 0x4000, speed);
        break;
    case 19:
        fireWingMissile(nextMissileTarget(), 0x8000, speed);
        break;
    case 20:
        fireWingMissile(nextMissileTarget(), 0x10000, speed);
        break;
    case 21:
        fireAnnihilation();
        shield = 65535;
        break;
    case 22:
        if (!afterburnerOn) {
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            playSoundAt("blast7.wav", 3, &at);
            afterburnerVoice = playSoundAt("engine4.wav", 1, &at);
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

void nextWeapon(void)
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
    fatalError("Weapon hose");
}

extern char keys[128];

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
                recordKey(fireKey);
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
            playSoundAt("shut-dn7.wav", 3, &at);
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
BOMB *throwBomb(VEC *from, VEC *to, int hit, int owner, int speed)
{
    float vy, v;
    int i;
    BOMB *p;
    int s;
    float z, x, d, t, y;
    int n;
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
    p->gravity = -0x100000;
    d = sqrt(x * x + z * z);
    v = speed * (1 / 256.0);
    t = d / v;
    p->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    vy = (y2 - -4096.0f * t * t * 0.5 - y) / t;
    p->vx = v * 256.0;
    p->vz = p->vx;
    s = fixSin(p->heading);
    c = fixCos(p->heading);
    p->vx = fixMul(p->vx, s);
    p->vz = fixMul(p->vz, c);
    p->vy = vy * 256.0;
    p->at.x = from->x;
    p->at.y = from->y;
    p->at.z = from->z;
    p->speed = speed;
    p->owner = owner;
    p->power = hit;
    p->bank = 0;
    p->time = 0x80000;
    return p;
}

/* What was thrown */
void moveBombs(void)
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
            addObject(&place, fireballModel, 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->speed = 0;
        }
    }
}

void moveWeapons(void)
{
    moveShots();
    moveExplosions();
    moveMissiles();
    moveBombs();
    moveParts();
    addPuffs();
    addFlashes();
}

extern FLASH flashes[8];

void addFlashes(void)
{
    int i;
    FLASH *p;
    VEC at;

    for (i = 0, p = flashes; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            addDrawing(drawFlash, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

/* A part flies away */
void addPart(VEC *at, unsigned kind)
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
        p->speed.x = fixMul(1000000, fixCos(b));
        p->speed.z = fixMul(1000000, fixSin(b));
        p->speed.y = fixMul(1000000, fixSin(a));
        c = fixCos(a);
        p->speed.x = fixMul(p->speed.x, c);
        p->speed.z = fixMul(p->speed.z, c);
        p->turn.x = p->turn.y = p->turn.z = 0;
        p->spin.x = rand() * 4 - 65536;
        p->spin.y = rand() * 4 - 65536;
        p->spin.z = rand() * 4 - 65536;
        p->model = rand() * 4 / RAND_MAX;
        p->time = 0x30000;
    }
}

VEC groundNormal(int, int), tunnelPush(VEC *, int), unitVectorFloat(VEC *);

/* It bounces on the ground, or in a tunnel on the walls */
void bouncePart(PART *p)
{
    int d2, hit, d;
    VEC n, r;
    int y;
    VEC at, v;

    if (inTunnel != 1) {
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
        n = tunnelPush(&at, 0);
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
void moveParts(void)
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
            bouncePart(p);
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.turnAndMatrix[0] = p->turn.x;
            place.turnAndMatrix[1] = p->turn.y;
            place.turnAndMatrix[2] = p->turn.z;
            addObject(&place, partModels[p->model], 65536);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

/* A puff of smoke, if there is room for one */
void addPuff(VEC *at, int model)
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

int drawMixedFace();

/* A puff of smoke */
void drawPuff(PUFF *p)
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
    setTexture(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setModelPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    scale.scale = 256;
    scaleView(&scale);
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

void addPuffs(void)
{
    PUFF *p;
    int i;
    VEC at;

    for (i = 0, p = puffs; i < 8; i++, p++)
        if (p->time) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            addDrawing(drawPuff, p, &at, p->model);
            p->time -= frameTime;
            if (p->time < 0)
                p->time = 0;
        }
}

void explodeSmall(VEC *at, int size)
{
    PLACE p;

    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    startExplosion(&p.at, 60000, 1, 2);
}

/* An explosion on the ground */
void drawFlash(FLASH *p)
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
    setTexture(&texture);
    camera.at.x = p->at.x;
    camera.at.y = p->at.y;
    camera.at.z = p->at.z;
    setModelPlace(&camera);
    vertices[0].texture[0] = 0x40000;
    vertices[0].texture[1] = 0x40000;
    vertices[1].texture[0] = 0xfb0000;
    vertices[1].texture[1] = 0x40000;
    vertices[2].texture[0] = 0xfb0000;
    vertices[2].texture[1] = 0xfb0000;
    vertices[3].texture[0] = 0x40000;
    vertices[3].texture[1] = 0xfb0000;
    scale.scale = 256;
    scaleView(&scale);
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
    drawMaskedFace(&face);
    popMatrix();
}

void explodeBig(VEC *at, int size)
{
    PLACE p;
    int i;

    for (i = 0; i < 10; i++) {
        p.at.x = at->x + fixMul(size * 4, rand() - 16384);
        p.at.y = at->y + fixMul(size * 4, rand() - 16384);
        p.at.z = at->z + fixMul(size * 4, rand() - 16384);
        startExplosion(&p.at, size * 2, 2, 0);
    }
    p.at.x = at->x;
    p.at.y = at->y;
    p.at.z = at->z;
    startExplosion(&p.at, size * 4, 2, 1);
}

void stopAfterburner(void)
{
    if (afterburnerOn) {
        afterburnerOn = 0;
        voices[afterburnerVoice].used = 0;
    }
}
