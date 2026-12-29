/* Fury3's weapon.c, but with explosionPictures as they must have been */
#include "game.h"

typedef struct { int time; VEC at; int model; } FLASH;

int afterburnerOn, afterburnerVoice, unusedWeapon1, unusedWeapon2[10];
void addDrawing(void (*draw)(), void *p, VEC *at, int size);
int *shotModels[18], *fireballModel, *missileModel;

int *partModels[5];

int weaponBefore, fireClock;

/* As in GROUNDTEXTURE, and 8 bytes more */
struct { void *data; int changed; char name[24]; } explosionPictures[2];

FLASH flashes[8];

BOMB bombs[64];
PUFF puffs[8];
MISSILE missiles[16];
GUNS weapons[23];
BLAST explosions[16];
SHOT shots[256];
PART parts[32];
int currentWeapon;

char *weaponNames[24] = {
    "Purple Laser", "ServoKinetic Laser", "Dispersion Cannon 14", "Rapid-Fire Laser 20", "Fire Ball", "Green Laser",
    "Red Laser", "Blue Laser", "Bullet", "Purple Ball for Mine", "Blue Fire Ball for Artic", "Gold Ball for Canyon",
    "Atom Weapon for Asteroid", "Purple Ring", "Boss W6", "Boss W7", "Boss W8", "Enemy Missile", "Dead-On Missile",
    "Viper", "Bion Fury Missile", "F3", "Turbo Thrust", 0
};
char *shotModelNames[18] = {
    "laser.bin", "laser3.bin", "laser4.bin", "laser5.bin", "laser6.bin", "laser7.bin", "laser8.bin", "laser9.bin",
    "bullet.bin", "wboss1.bin", "wboss2.bin", "wboss3.bin", "wboss4.bin", "wboss5.bin", "wboss6.bin", "wboss7.bin",
    "wboss8.bin", "missile.bin"
};
int shotSpeeds[18] = {
    4194304, 2097152, 1572864, 4194304, 2097152, 2097152, 2097152, 2097152, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
int shotPowers[18] = {
    4096, 4096, 8192, 4096, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384, 16384,
    16384
};
int weaponUsable[23] = { 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1 };
int fireRates[23] = { 0, 6, 6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 6, 6 };
char *weaponCodes[26] = {
    "", "SKL", "DC14", "RFL20", "", "", "", "", "", "", "", "", "", "", "", "", "", "", "DOM", "VIP", "BFM", "FFF",
    "TURBO", 0, 0, 0
};
char *partModelNames[6] = { "frag1.bin", "frag2.bin", "frag3.bin", "pipe.bin", "chunk.bin", 0 };
int otherWing = 0, spreadPlace = 0;
int spreadHeading[5] = { 0, -2048, 0, 2048, 0 };
int spreadPitch[5] = { -2048, 0, 0, 0, 2048 };
int spreadSide[5] = { -1, -1, 0, 1, 1 };
int lastMissileTarget = 0, missileWing = 0, nextPart = 0;

void initWeapons(void)
{
    int i;

    sprintf(explosionPictures[0].name, "exp1.raw");
    sprintf(explosionPictures[1].name, "exp2.raw");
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
    GROUNDTEXTURE texture;

    for (i = 0; i < 256; i++)
        shots[i].speed = 0;
    for (i = 0; i < 16; i++)
        missiles[i].speed = 0;
    for (i = 0; i < 16; i++)
        explosions[i].kind = 0;
    for (i = 0; i < 16; i++) {
        texture.changed = 0;
        sprintf(texture.name, "blast%d.raw", i + 1);
        setTex(&texture);
        texture.changed = 0;
        sprintf(texture.name, "bigex%d.raw", i + 1);
        setTex(&texture);
        texture.changed = 0;
        sprintf(texture.name, "billow%d.raw", i + 1);
        setTex(&texture);
    }
    for (i = 0; i < 4; i++) {
        texture.changed = 0;
        sprintf(texture.name, "puff%d.raw", i + 1);
        setTex(&texture);
    }
    if (partsFlag)
        for (i = 0; i < 4; i++)
            drawModelSimple(partModels[i]);
}

/* A shot leaves; owner 0 is the player */
SHOT *newLaser(BODY *from, int power, int speed, int owner, int model)
{
    int i, found;
    SHOT *shot;

    if (!owner)
        found = 0;
    else
        found = 128;
    for (i = found; i < found + 128; i++)
        if (!shots[i].speed) {
            found = i;
            break;
        }
    shot = &shots[found];
    shot->at.x = from->at.x;
    shot->at.y = from->at.y;
    shot->at.z = from->at.z;
    shot->turn[0] = from->pitch;
    shot->turn[1] = from->bank;
    shot->turn[2] = from->heading;
    shot->m[0] = from->m[0];
    shot->m[1] = from->m[1];
    shot->m[2] = from->m[2];
    shot->m[3] = from->m[3];
    shot->m[4] = from->m[4];
    shot->m[5] = from->m[5];
    shot->m[6] = from->m[6];
    shot->m[7] = from->m[7];
    shot->m[8] = from->m[8];
    shot->power = power;
    shot->lifeTime = 0x20000;
    shot->speed = speed;
    shot->owner = owner;
    if (!owner && !netGame)
        shot->mustDraw = 1;
    else
        shot->mustDraw = 0;
    shot->model = model;
    if (netGame && owner == playerNumber)
        sendLaserFire(shot);
    shot->heard = 0;
    shot->lastDistance = 0x7fffffff;
    return shot;
}

/* Draws something that was shot, and lets it be heard when it passes by */
void drawLaser(SHOT *shot)
{
    BODY body;
    int n, model;

    if ((shot->owner != 2 || playerCount != 1) && shot->owner != playerNumber && !shot->heard) {
        n = distance(eyeX, eyeY, eyeZ, shot->at.x, shot->at.y, shot->at.z) / 65536.0;
        if (n < shot->lastDistance && n < 16) {
            VEC at;

            at.x = shot->at.x;
            at.y = shot->at.y;
            at.z = shot->at.z;
            if (shot->model == 17)
                playSFXPan("missile.wav", 3, &at);
            else
                playSFXPan("whiz3.wav", 2, &at);
            shot->heard = 1;
        }
        shot->lastDistance = n;
    }
    body.at.x = shot->at.x;
    body.at.y = shot->at.y;
    body.at.z = shot->at.z;
    body.pitch = shot->turn[0];
    body.bank = shot->turn[1];
    body.heading = shot->turn[2];
    model = shot->model;
    switch (model) {
    case 0:
    case 1:
    case 3:
    case 5:
    case 6:
    case 7:
    case 8:
    case 17:
        addObjectToWorld(&body, shotModels[model], 65536);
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
        body.pitch = cameraPitch;
        body.bank = 0;
        body.heading = cameraHeading;
        addObjectToWorld(&body, shotModels[model], 65536);
        break;
    }
}

/* Moves what was shot, in eight small steps, and draws it */
void processLaser(void)
{
    int j;
    SHOT *shot;
    int y, z, x;
    VEC at;
    int speed, i;

    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        speed = shot->speed;
        if (speed)
            for (j = 0; j < 8; j++) {
                if (!shot->speed)
                    break;
                at.x = shot->at.x;
                at.y = shot->at.y;
                at.z = shot->at.z;
                if (netGame) {
                    if (checkPlayerHit(&at, shot->power, shot->owner)) {
                        shot->speed = 0;
                        continue;
                    }
                    if (shot->owner == playerNumber && hitEnemies(&at, shot->power)) {
                        shot->speed = 0;
                        continue;
                    }
                } else if (!shot->owner) {
                    if (hitEnemies(&at, shot->power)) {
                        shot->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, shot->power)) {
                        shot->speed = 0;
                        explodeSmall(&at, 65536);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, shot->power)) {
                        shot->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, shot->power)) {
                        shot->speed = 0;
                        if (shot->model == 17) {
                            BODY body;

                            body.at.x = at.x;
                            body.at.y = at.y;
                            body.at.z = at.z;
                            newExplosion(&body.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
                        continue;
                    }
                }
                x = shot->at.x += fixMul(speed, fixMul(shot->m[2], frameTime / 8));
                y = shot->at.y += fixMul(speed, fixMul(shot->m[5], frameTime / 8));
                z = shot->at.z += fixMul(speed, fixMul(shot->m[8], frameTime / 8));
                if (levelKind != 1) {
                    if (groundHeight(z, x) > y) {
                        shot->speed = 0;
                        if (shot->model == 17) {
                            BODY body;

                            body.at.x = at.x;
                            body.at.y = at.y;
                            body.at.z = at.z;
                            newExplosion(&body.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        shot->speed = 0;
                        if (shot->model == 17) {
                            BODY body;

                            body.at.x = at.x;
                            body.at.y = at.y;
                            body.at.z = at.z;
                            newExplosion(&body.at, 65536, 1, 1);
                        } else
                            explodeSmall(&at, 65536);
                    }
                }
            }
    }
    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        speed = shot->speed;
        if (speed || shot->mustDraw) {
            drawLaser(shot);
            shot->lifeTime -= frameTime;
            if (shot->lifeTime < 0)
                shot->speed = 0;
            shot->mustDraw = 0;
        }
    }
}

void playExplosionSound(VEC *at)
{
    switch (rand() * 5 / RAND_MAX) {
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
BLAST *newExplosion(VEC *place, int size, int kind, int flags)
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
    explosions[slot].at.x = place->x;
    explosions[slot].at.z = place->z;
    if (kind == 0 || kind == 3) {
        explosions[slot].at.y = groundHeight(place->z, place->x);
        explosions[slot].size = size * 2;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(place, 0);
    } else {
        explosions[slot].at.y = place->y;
        explosions[slot].size = size;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(place, 1);
    }
    explosions[slot].end = 0x20000;
    explosions[slot].time = 0;
    explosions[slot].kind = kind;
    if (!quiet) {
        at.x = place->x;
        at.y = place->y;
        at.z = place->z;
        playExplosionSound(&at);
    } else
        explosions[slot].speed *= 2;
    return &explosions[slot];
}

void drawAirExplosion(BLAST *blast)
{
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC corner;
    SCALE light;
    int n, width;

    n = blast->time;
    n /= 4096;
    if (n > 15) {
        blast->end = 0;
        return;
    }
    if (n < 0) {
        blast->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "blast%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = blast->at.x;
    camera.at.y = blast->at.y;
    camera.at.z = blast->at.z;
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
    corner.x = -blast->size / 256;
    corner.y = -blast->size / 256;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = blast->size / 256;
    corner.y = -blast->size / 256;
    worldToView(1, &corner);
    corner.x = blast->size / 256;
    corner.y = blast->size / 256;
    worldToView(2, &corner);
    corner.x = -blast->size / 256;
    corner.y = blast->size / 256;
    worldToView(3, &corner);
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

void drawBillowExplosion(BLAST *blast)
{
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC corner;
    SCALE light;
    int n, width;

    n = blast->time;
    n /= 4096;
    if (n > 15) {
        blast->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "billow%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = blast->at.x;
    camera.at.y = blast->at.y;
    camera.at.z = blast->at.z;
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
    width = blast->size / 256;
    corner.x = -width;
    corner.y = width + width / 2;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = width;
    corner.y = width + width / 2;
    worldToView(1, &corner);
    corner.x = width;
    corner.y = width / 2 - width;
    worldToView(2, &corner);
    corner.x = -width;
    corner.y = width / 2 - width;
    worldToView(3, &corner);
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

void drawGroundExplosion(BLAST *blast)
{
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC corner;
    SCALE light;
    int n, width;

    n = blast->time;
    n /= 6144;
    if (n > 15) {
        blast->end = 0;
        return;
    }
    texture.id = 0;
    sprintf(texture.name, "bigex%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = blast->at.x;
    camera.at.y = blast->at.y;
    camera.at.z = blast->at.z;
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
    corner.x = -blast->size / 512;
    corner.y = 0;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = blast->size / 512;
    corner.y = 0;
    worldToView(1, &corner);
    corner.x = blast->size / 512;
    corner.y = blast->size / 256;
    worldToView(2, &corner);
    corner.x = -blast->size / 512;
    corner.y = blast->size / 256;
    worldToView(3, &corner);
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

void drawExplosion(BLAST *blast)
{
    switch ((unsigned)blast->kind) {
    case 0:
        drawGroundExplosion(blast);
        break;
    case 3:
        drawBillowExplosion(blast);
        break;
    default:
        drawAirExplosion(blast);
        break;
    }
}

void processExplosion(void)
{
    BLAST *blast;
    VEC at;
    int i;

    for (i = 0; i < 16; i++) {
        blast = &explosions[i];
        if (blast->end > 0) {
            at.x = blast->at.x;
            at.y = blast->at.y;
            at.z = blast->at.z;
            blast->time += fixMul(frameTime, blast->speed);
            if (blast->time > blast->end)
                blast->end = 0;
            else
                addDrawing(drawExplosion, blast, &at, blast->size);
        }
    }
}

/* A missile leaves */
MISSILE *newMissile(BODY *from, int target, int power, int topSpeed, int owner, int speed)
{
    int i, found;
    VEC at;
    MISSILE *missile;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!missiles[i].speed) {
            found = i;
            break;
        }
    missile = &missiles[found];
    missile->at.x = from->at.x;
    missile->at.y = from->at.y;
    missile->at.z = from->at.z;
    missile->turn[0] = from->pitch;
    missile->turn[1] = from->bank;
    missile->turn[2] = from->heading;
    missile->power = power;
    missile->lifeTime = 0x30000;
    missile->speed = speed;
    missile->topSpeed = topSpeed;
    missile->owner = owner;
    missile->target = target;
    missile->smokeClock = 0x4000;
    if (!owner) {
        at.x = missile->at.x;
        at.y = missile->at.y;
        at.z = missile->at.z;
        playSFXPan("missile.wav", 2, &at);
    }
    return missile;
}

/* The guided missiles fly */
void processMissile(void)
{
    VEC at;
    BODY body, shape;
    float dx;
    int sinH;
    float dy;
    VEC target;
    MISSILE *missile;
    int i, j, pitch, x, y, z, heading, speed, forwardZ, cosH, sinP;
    float dz, distance;
    int forwardY;
    BODY smoke;
    int cosP;
    ENEMY *enemy;

    for (i = 0; i < 16; i++) {
        missile = &missiles[i];
        speed = missile->speed;
        if (speed)
            for (j = 0; j < 4; j++) {
                int forwardX;

                if (!missile->speed)
                    break;
                at.x = missile->at.x;
                at.y = missile->at.y;
                at.z = missile->at.z;
                if (!missile->owner) {
                    if (hitEnemies(&at, missile->power)) {
                        missile->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, missile->power)) {
                        missile->speed = 0;
                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        newExplosion(&body, 0x10000, 1, 1);
                        continue;
                    }
                } else {
                    if (shipHitBy(&at, missile->power)) {
                        missile->speed = 0;
                        continue;
                    }
                    if (levelKind == 1 && touchesTunnel(&at, missile->power)) {
                        missile->speed = 0;
                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        newExplosion(&body, 0x10000, 1, 1);
                        continue;
                    }
                }
                x = missile->at.x;
                y = missile->at.y;
                z = missile->at.z;
                if (missile->target == -1) {
                    heading = missile->turn[2];
                    pitch = missile->turn[0];
                } else {
                    enemy = &enemies[missile->target];
                    if (enemy->health <= 0)
                        missile->target = -1;
                    target = enemyPlayer(enemy);
                    dx = DELTA(target.x, x);
                    dy = DELTA(target.y, y);
                    dz = DELTA(target.z, z);
                    distance = sqrt(dx * dx + dz * dz);
                    heading = atan2(dx, dz) / PI * 32768.0;
                    pitch = -atan2(dy, distance) / PI * 32768.0;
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
                if (speed > missile->topSpeed)
                    speed = missile->topSpeed;
                missile->speed = speed;
                missile->turn[0] = pitch;
                missile->turn[1] = 0;
                missile->turn[2] = heading;
                sinH = sine(heading);
                cosH = cosine(heading);
                sinP = sine(pitch);
                cosP = cosine(pitch);
                forwardX = fixMul(sinH, cosP);
                forwardY = -sinP;
                forwardZ = fixMul(cosH, cosP);
                x += fixMul(speed, fixMul(forwardX, frameTime / 4));
                y += fixMul(speed, fixMul(forwardY, frameTime / 4));
                z += fixMul(speed, fixMul(forwardZ, frameTime / 4));
                missile->at.x = x;
                missile->at.y = y;
                missile->at.z = z;
                if (levelKind != 1) {
                    if (groundHeight(z, x) > y) {
                        missile->speed = 0;
                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        newExplosion(&body, 0x10000, 1, 1);
                    }
                    if (ceilingFlag && ceilingHeight(z, x) < y) {
                        missile->speed = 0;
                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        newExplosion(&body, 0x10000, 1, 1);
                    }
                }
            }
    }
    for (i = 0; i < 16; i++) {
        missile = &missiles[i];
        speed = missile->speed;
        if (speed) {
            shape.at.x = missile->at.x;
            shape.at.y = missile->at.y;
            shape.at.z = missile->at.z;
            shape.pitch = missile->turn[0];
            shape.bank = missile->turn[1];
            shape.heading = missile->turn[2];
            addObjectToWorld(&shape, missileModel, 0x10000);
            missile->lifeTime -= frameTime;
            if (missile->lifeTime < 0)
                missile->speed = 0;
            missile->smokeClock -= frameTime;
            if (missile->smokeClock < 0) {
                missile->smokeClock += 0x4000;
                smoke.at.x = missile->at.x;
                smoke.at.y = missile->at.y;
                smoke.at.z = missile->at.z;
                newSmoke(&smoke, 0x10000);
            }
        }
    }
}

/* How much light a piece of the tunnel gets from shots and explosions */
int tunnelShotLight(int section)
{
    SHOT *shot;
    SHOT *lit;
    BLAST *blast;
    int from = section << 20, i, light = 0, to = (section + 1) << 20;

    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        lit = shot;
        if (lit->speed && lit->at.z > from && lit->at.z < to)
            light += 4096;
    }
    for (i = 0; i < 16; i++) {
        blast = &explosions[i];
        if (blast->end > 0 && blast->at.z > from && blast->at.z < to)
            light += 16384;
    }
    return light;
}

int allShotLight(void)
{
    SHOT *shot = shots;
    BLAST *blast;
    int i, light = 0;

    for (i = 0; i < 256; i++)
        if (shot[i].speed)
            light += 4096;
    blast = explosions;
    for (i = 0; i < 16; i++)
        if (blast[i].end > 0)
            light += 16384;
    return light;
}

/* The player's guns shoot straight ahead */
void fireStraight(int kind, int speed, int model)
{
    BODY shot;
    GUNS *weapon;
    int moved;

    shot.at.x = ship.at.x;
    shot.at.y = ship.at.y;
    shot.at.z = ship.at.z;
    shot.pitch = ship.pitch;
    shot.bank = ship.bank;
    shot.heading = ship.heading;
    shot.m[0] = ship.m[0];
    shot.m[1] = ship.m[1];
    shot.m[2] = ship.m[2];
    shot.m[3] = ship.m[3];
    shot.m[4] = ship.m[4];
    shot.m[5] = ship.m[5];
    shot.m[6] = ship.m[6];
    shot.m[7] = ship.m[7];
    shot.m[8] = ship.m[8];
    moved = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(moved, ship.m[2]);
        shot.at.y -= fixMul(moved, ship.m[5]);
        shot.at.z -= fixMul(moved, ship.m[8]);
    } else {
        shot.at.x -= fixMul(moved / 2, ship.m[2]);
        shot.at.y -= fixMul(moved / 2, ship.m[5]);
        shot.at.z -= fixMul(moved / 2, ship.m[8]);
    }
    shot.at.x += ship.m[2] / 2;
    shot.at.y += ship.m[5] / 2;
    shot.at.z += ship.m[8] / 2;
    weapon = &weapons[kind];
    if (weapon->guns == 1) {
        otherWing = 1 - otherWing;
        if (otherWing) {
            shot.at.x += ship.m[0] / 2;
            shot.at.y += ship.m[3] / 2;
            shot.at.z += ship.m[6] / 2;
        } else {
            shot.at.x -= ship.m[0] / 2;
            shot.at.y -= ship.m[3] / 2;
            shot.at.z -= ship.m[6] / 2;
        }
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapon->guns == 2) {
        shot.at.x += ship.m[0] / 2;
        shot.at.y += ship.m[3] / 2;
        shot.at.z += ship.m[6] / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapon->guns == 4) {
        shot.at.x += (ship.m[0] + ship.m[1]) / 2;
        shot.at.y += (ship.m[3] + ship.m[4]) / 2;
        shot.at.z += (ship.m[6] + ship.m[7]) / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[1];
        shot.at.y -= ship.m[4];
        shot.at.z -= ship.m[7];
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x += ship.m[0];
        shot.at.y += ship.m[3];
        shot.at.z += ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
    }
}

void newPlayerLaser(int kind, int speed, int model)
{
    BODY shot;
    int moved;

    shot.at.x = ship.at.x;
    shot.at.y = ship.at.y;
    shot.at.z = ship.at.z;
    shot.pitch = ship.pitch;
    shot.bank = ship.bank;
    shot.heading = ship.heading;
    shot.m[0] = ship.m[0];
    shot.m[1] = ship.m[1];
    shot.m[2] = ship.m[2];
    shot.m[3] = ship.m[3];
    shot.m[4] = ship.m[4];
    shot.m[5] = ship.m[5];
    shot.m[6] = ship.m[6];
    shot.m[7] = ship.m[7];
    shot.m[8] = ship.m[8];
    moved = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(moved, ship.m[2]);
        shot.at.y -= fixMul(moved, ship.m[5]);
        shot.at.z -= fixMul(moved, ship.m[8]);
    } else {
        shot.at.x -= fixMul(moved / 2, ship.m[2]);
        shot.at.y -= fixMul(moved / 2, ship.m[5]);
        shot.at.z -= fixMul(moved / 2, ship.m[8]);
    }
    shot.at.x += ship.m[2] / 2;
    shot.at.y += ship.m[5] / 2;
    shot.at.z += ship.m[8] / 2;
    if (weapons[kind].guns != 4) {
        shot.at.x -= ship.m[1] / 4;
        shot.at.y -= ship.m[4] / 4;
        shot.at.z -= ship.m[7] / 4;
    }
    if (weapons[kind].guns == 1) {
        otherWing = 1 - otherWing;
        if (otherWing) {
            shot.at.x += ship.m[0] / 2;
            shot.at.y += ship.m[3] / 2;
            shot.at.z += ship.m[6] / 2;
        } else {
            shot.at.x -= ship.m[0] / 2;
            shot.at.y -= ship.m[3] / 2;
            shot.at.z -= ship.m[6] / 2;
        }
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 2) {
        shot.at.x += ship.m[0] / 2;
        shot.at.y += ship.m[3] / 2;
        shot.at.z += ship.m[6] / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
    } else if (weapons[kind].guns == 4) {
        shot.at.x += (ship.m[0] + ship.m[1]) / 2;
        shot.at.y += (ship.m[3] + ship.m[4]) / 2;
        shot.at.z += (ship.m[6] + ship.m[7]) / 2;
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x -= ship.m[1];
        shot.at.y -= ship.m[4];
        shot.at.z -= ship.m[7];
        newLaser(&shot, model, speed, playerNumber, kind);
        shot.at.x += ship.m[0];
        shot.at.y += ship.m[3];
        shot.at.z += ship.m[6];
        newLaser(&shot, model, speed, playerNumber, kind);
    }
}

/* The shots spread from five places in turn */
void fireSpread(int kind, int speed, int model)
{
    BODY shot;
    int i, moved, sinA, cosA, sinB, cosB, sinC, cosC;

    for (i = 0; i < weapons[kind].guns; i++) {
        shot.at.x = ship.at.x;
        shot.at.y = ship.at.y;
        shot.at.z = ship.at.z;
        shot.pitch = ship.pitch + spreadPitch[spreadPlace];
        shot.bank = ship.bank;
        shot.heading = ship.heading + spreadHeading[spreadPlace];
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
        moved = fixMul(speed, frameTime);
        if (!chaseView) {
            shot.at.x -= fixMul(moved, ship.m[2]);
            shot.at.y -= fixMul(moved, ship.m[5]);
            shot.at.z -= fixMul(moved, ship.m[8]);
        }
        shot.at.x += ship.m[2] / 2;
        shot.at.y += ship.m[5] / 2;
        shot.at.z += ship.m[8] / 2;
        shot.at.x -= ship.m[1] / 2;
        shot.at.y -= ship.m[4] / 2;
        shot.at.z -= ship.m[7] / 2;
        shot.at.x += fixMul(spreadSide[spreadPlace], ship.m[0] / 2);
        shot.at.y += fixMul(spreadSide[spreadPlace], ship.m[3] / 2);
        shot.at.z += fixMul(spreadSide[spreadPlace], ship.m[6] / 2);
        newLaser(&shot, model, speed, playerNumber, kind);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
    }
}

int isMissileTarget(int model)
{
    MISSILE *missile = missiles;
    int found = 0, i;

    for (i = 0; i < 16; i++) {
        if (missile->speed && missile->target == model) {
            found = 1;
            break;
        }
        missile++;
    }
    return found;
}

/* The next enemy to aim at, or -1 */
int findMissileTarget(void)
{
    ENEMY *enemy;
    int n, i, found;

    found = -1;
    n = lastMissileTarget;
    for (i = 0; i < enemyCount; i++) {
        enemy = enemies + n;
        if (enemy->active && enemy->state != 301 && isObjectVisible(enemy->at.x, enemy->at.y, enemy->at.z, 0)) {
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
    BODY body;
    int moved;

    body = ship;
    moved = fixMul(0x200000, frameTime);
    body.at.x += ship.m[2] / 2;
    body.at.y += ship.m[5] / 2;
    body.at.z += ship.m[8] / 2;
    missileWing = 1 - missileWing;
    if (missileWing) {
        body.at.x += ship.m[0];
        body.at.y += ship.m[3];
        body.at.z += ship.m[6];
    } else {
        body.at.x -= ship.m[0];
        body.at.y -= ship.m[3];
        body.at.z -= ship.m[6];
    }
    body.at.x -= ship.m[1];
    body.at.y -= ship.m[4];
    body.at.z -= ship.m[7];
    newMissile(&body, target, power, 0x400000, 0, speed + 1);
}

/* Everybody is hit */
void fireSmartBomb(void)
{
    ENEMY *enemy;
    VEC at;
    int i;

    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (enemy->active) {
            at = enemyPlayer(enemy);
            hitEnemies(&at, 65536);
        }
    }
    addColorFlash(2);
}

/* Shoots with the weapon the player has chosen */
void fireWeapon(void)
{
    VEC from;
    int speed;
    float x, y, z;
    GUNS *weapon;

    if (typingMessage)
        return;
    weapon = &weapons[currentWeapon];
    if (!weapon->ammo)
        currentWeapon = 1;
    x = velocity.x;
    y = velocity.y;
    z = velocity.z;
    from.x = ship.at.x;
    from.y = ship.at.y;
    from.z = ship.at.z;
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
        newPlayerLaser(currentWeapon, speed + shotSpeeds[currentWeapon], shotPowers[currentWeapon]);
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
            VEC at;

            at.x = ship.at.x;
            at.y = ship.at.y;
            at.z = ship.at.z;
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
    if (weapon->ammo != -1) {
        weapon->ammo--;
        if (!weapon->ammo) {
            if (weapon->guns > 1) {
                weapon->guns = 1;
                weapon->ammo = -1;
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
            at.x = ship.at.x;
            at.y = ship.at.y;
            at.z = ship.at.z;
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
    float speedY, flat;
    int i;
    BOMB *bomb;
    int sinH;
    float z, x, distance, time, y;
    int n;
    float y2;
    int cosH;

    bomb = 0;
    for (i = 0; i < 64; i++)
        if (!bombs[i].speed) {
            bomb = &bombs[i];
            break;
        }
    if (!bomb)
        bomb = bombs;
    n = to->x - from->x;
    x = n * (1 / 256.0);
    n = to->z - from->z;
    z = n * (1 / 256.0);
    distance = sqrt(x * x + z * z);
    flat = speed * (1 / 256.0);
    time = distance / flat;
    bomb->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    speedY = (y2 - -4096.0f * time * time * 0.5 - y) / time;
    bomb->gravity = -0x100000;
    bomb->vx = flat * 256.0;
    bomb->vz = bomb->vx;
    sinH = sine(bomb->heading);
    cosH = cosine(bomb->heading);
    bomb->vx = fixMul(bomb->vx, sinH);
    bomb->vz = fixMul(bomb->vz, cosH);
    bomb->vy = speedY * 256.0;
    bomb->at.x = from->x;
    bomb->at.y = from->y;
    bomb->at.z = from->z;
    bomb->speed = speed;
    bomb->owner = owner;
    bomb->power = hit;
    bomb->bank = 0;
    bomb->time = 0x80000;
    return bomb;
}

/* What was thrown */
void processFireBall(void)
{
    BOMB *bomb;
    VEC at;
    int time;
    BODY place;
    int i;

    time = frameTime;
    for (i = 0; i < 64; i++) {
        bomb = &bombs[i];
        if (bomb->speed) {
            int j;

            for (j = 0; j < 1; j++) {
                bomb->vy += fixMul(bomb->gravity, time);
                bomb->at.x += fixMul(bomb->vx, time);
                bomb->at.y += fixMul(bomb->vy, time);
                bomb->at.z += fixMul(bomb->vz, time);
                at.x = bomb->at.x;
                at.y = bomb->at.y;
                at.z = bomb->at.z;
                if (shipHitBy(&at, bomb->power))
                    bomb->speed = 0;
            }
            bomb->pitch = -atan2(bomb->vy, bomb->speed) / 3.1415926535 * 32768.0;
            place.at.x = bomb->at.x;
            place.at.y = bomb->at.y;
            place.at.z = bomb->at.z;
            place.pitch = cameraPitch;
            place.bank = 0;
            place.heading = cameraHeading;
            addObjectToWorld(&place, fireballModel, 65536);
            bomb->time -= frameTime;
            if (bomb->time < 0)
                bomb->speed = 0;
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

/* A part flies away */
void newFlyingPart(VEC *at, unsigned kind)
{
    int y, i, b, cosA, angle;
    PART *part;

    if (partsFlag) {
        i = nextPart;
        nextPart++;
        if (nextPart >= 32)
            nextPart = 0;
        part = &parts[i];
        part->gravity = -0x100000;
        part->at.x = at->x;
        y = at->y;
        part->at.y = y;
        part->at.z = at->z;
        switch (kind) {
        case 0:
            angle = rand() / 4 + 0x2000;
            break;
        case 1:
            angle = rand();
            angle -= 0x4000;
            break;
        }
        b = rand() * 2;
        part->speed.x = fixMul(1000000, cosine(b));
        part->speed.z = fixMul(1000000, sine(b));
        part->speed.y = fixMul(1000000, sine(angle));
        cosA = cosine(angle);
        part->speed.x = fixMul(part->speed.x, cosA);
        part->speed.z = fixMul(part->speed.z, cosA);
        part->turn.x = part->turn.y = part->turn.z = 0;
        part->spin.x = rand() * 4 - 65536;
        part->spin.y = rand() * 4 - 65536;
        part->spin.z = rand() * 4 - 65536;
        part->model = rand() * 4 / RAND_MAX;
        part->time = 0x30000;
    }
}

/* It bounces on the ground, or in a tunnel on the walls */
void bounceFlyingPart(PART *part)
{
    int into2, hit, into;
    VEC normal, bounced;
    int y;
    VEC at, speed;

    if (levelKind != 1) {
        if (eyeY > skyHeight && skyHeight > part->at.y) {
            part->time = 0;
            return;
        }
        y = groundHeight(part->at.z, part->at.x);
        if (y > part->at.y) {
            part->at.y = y;
            normal = groundNormal(part->at.z, part->at.x);
            speed.x = part->speed.x;
            speed.x = -speed.x;
            speed.y = part->speed.y;
            speed.y = -speed.y;
            speed.z = part->speed.z;
            speed.z = -speed.z;
            into = fixMul(normal.x, speed.x) + fixMul(normal.y, speed.y) + fixMul(normal.z, speed.z);
            into *= 2;
            bounced.x = fixMul(into, normal.x) - speed.x;
            bounced.y = fixMul(into, normal.y) - speed.y;
            bounced.z = fixMul(into, normal.z) - speed.z;
            part->speed.x = bounced.x;
            part->speed.y = bounced.y;
            part->speed.z = bounced.z;
        }
    } else {
        at.x = part->at.x;
        at.y = part->at.y;
        at.z = part->at.z;
        normal = tunnelCollision(&at, 0);
        hit = normal.x | normal.y | normal.z;
        if (hit) {
            normal = unitVectorFloat(&normal);
            part->at.x += normal.x;
            part->at.y += normal.y;
            part->at.z += normal.z;
            speed.x = part->speed.x;
            speed.x = -speed.x;
            speed.y = part->speed.y;
            speed.y = -speed.y;
            speed.z = part->speed.z;
            speed.z = -speed.z;
            into2 = fixMul(normal.x, speed.x) + fixMul(normal.y, speed.y) + fixMul(normal.z, speed.z);
            into2 *= 2;
            bounced.x = fixMul(into2, normal.x) - speed.x;
            bounced.y = fixMul(into2, normal.y) - speed.y;
            bounced.z = fixMul(into2, normal.z) - speed.z;
            part->speed.x = bounced.x;
            part->speed.y = bounced.y;
            part->speed.z = bounced.z;
        }
    }
}

/* The parts */
void processFlyingPart(void)
{
    int i;
    PART *part;
    BODY place;

    part = parts;
    for (i = 0; i < 32; i++, part++)
        if (part->time) {
            part->speed.y += fixMul(part->gravity, frameTime);
            part->at.x += fixMul(part->speed.x, frameTime);
            part->at.y += fixMul(part->speed.y, frameTime);
            part->at.z += fixMul(part->speed.z, frameTime);
            part->turn.x += fixMul(part->spin.x, frameTime);
            part->turn.y += fixMul(part->spin.y, frameTime);
            part->turn.z += fixMul(part->spin.z, frameTime);
            bounceFlyingPart(part);
            place.at.x = part->at.x;
            place.at.y = part->at.y;
            place.at.z = part->at.z;
            place.pitch = part->turn.x;
            place.bank = part->turn.y;
            place.heading = part->turn.z;
            addObjectToWorld(&place, partModels[part->model], 65536);
            part->time -= frameTime;
            if (part->time < 0)
                part->time = 0;
        }
}

/* A puff of smoke, if there is room for one */
void newSmoke(VEC *at, int model)
{
    int i, slot;
    PUFF *puff;

    slot = -1;
    for (i = 0; i < 8; i++)
        if (!puffs[i].time) {
            slot = i;
            break;
        }
    if (slot != -1) {
        puff = &puffs[slot];
        puff->at.x = at->x;
        puff->at.y = at->y;
        puff->at.z = at->z;
        puff->model = model;
        puff->time = 0x8000;
    }
}

/* A puff of smoke */
void drawSmokePuff(PUFF *puff)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC corner;
    struct { int kind, scale; } scale;
    int n;

    n = (0x8000 - puff->time) / 0x2000;
    if (n > 3) {
        puff->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "puff%d.raw", n + 1);
    setTex(&texture);
    camera.at.x = puff->at.x;
    camera.at.y = puff->at.y;
    camera.at.z = puff->at.z;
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
    corner.x = -puff->model / 256;
    corner.y = -puff->model / 256;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = puff->model / 256;
    corner.y = -puff->model / 256;
    worldToView(1, &corner);
    corner.x = puff->model / 256;
    corner.y = puff->model / 256;
    worldToView(2, &corner);
    corner.x = -puff->model / 256;
    corner.y = puff->model / 256;
    worldToView(3, &corner);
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
    PUFF *puff;
    int i;
    VEC at;

    for (i = 0, puff = puffs; i < 8; i++, puff++)
        if (puff->time) {
            at.x = puff->at.x;
            at.y = puff->at.y;
            at.z = puff->at.z;
            addDrawing(drawSmokePuff, puff, &at, puff->model);
            puff->time -= frameTime;
            if (puff->time < 0)
                puff->time = 0;
        }
}

void explodeSmall(VEC *at, int size)
{
    BODY body;

    body.at.x = at->x;
    body.at.y = at->y;
    body.at.z = at->z;
    newExplosion(&body.at, 60000, 1, 2);
}

/* An explosion on the ground */
void drawSpark(FLASH *flash)
{
    FACE face;
    GROUNDTEXTURE texture;
    CAMERA camera;
    VEC corner;
    struct { int kind, scale; } scale;
    int n;

    n = (0x4000 - flash->time) / 0x800;
    if (n > 7) {
        flash->time = 0;
        return;
    }
    texture.changed = 0;
    sprintf(texture.name, "splode%d.raw", n);
    setTex(&texture);
    camera.at.x = flash->at.x;
    camera.at.y = flash->at.y;
    camera.at.z = flash->at.z;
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
    corner.x = -flash->model / 256;
    corner.y = -flash->model / 256;
    corner.z = 0;
    worldToView(0, &corner);
    corner.x = flash->model / 256;
    corner.y = -flash->model / 256;
    worldToView(1, &corner);
    corner.x = flash->model / 256;
    corner.y = flash->model / 256;
    worldToView(2, &corner);
    corner.x = -flash->model / 256;
    corner.y = flash->model / 256;
    worldToView(3, &corner);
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

void processSpark(void)
{
    int i;
    FLASH *flash;
    VEC at;

    for (i = 0, flash = flashes; i < 8; i++, flash++)
        if (flash->time) {
            at.x = flash->at.x;
            at.y = flash->at.y;
            at.z = flash->at.z;
            addDrawing(drawSpark, flash, &at, flash->model);
            flash->time -= frameTime;
            if (flash->time < 0)
                flash->time = 0;
        }
}

void bigExplosion(VEC *at, int size)
{
    BODY body;
    int i;

    for (i = 0; i < 10; i++) {
        body.at.x = at->x + fixMul(size * 4, rand() - 16384);
        body.at.y = at->y + fixMul(size * 4, rand() - 16384);
        body.at.z = at->z + fixMul(size * 4, rand() - 16384);
        newExplosion(&body.at, size * 2, 2, 0);
    }
    body.at.x = at->x;
    body.at.y = at->y;
    body.at.z = at->z;
    newExplosion(&body.at, size * 4, 2, 1);
}

void stopAfterburner(void)
{
    if (afterburnerOn) {
        afterburnerOn = 0;
        voices[afterburnerVoice].used = 0;
    }
}
