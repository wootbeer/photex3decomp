#include "game.h"

/* A trail of light between two places; it is seen from the time begins until the time end */
typedef struct { VEC from, to; int pitch, heading, size, time, begins, end; } SMOKETRAIL;
/* A floating mine: once something came near it is awake, and explodes at whoever is near then */
typedef struct { int used; VEC at; int pitch, heading, distance, owner, power, lifeTime, time, awake; } MINE;
typedef struct { int time; VEC at; int model; } FLASH;

/* The weapons the program names */
enum { SERVO_LASER = 1, DISPERSION_CANNON, RAPID_LASER, ENEMY_MISSILE = 17, DEAD_ON, VIPER, AFTERBURNER = 22, VALKYRIE,
       CRUISE_MISSILE, CLUSTER_MISSILE, MIRV, GUIDED_MIRV, FLOATING_MINE, CLOAK, SUPER_WEAPON };

extern int debugTextY, speedForward, infoClock, activeEnemyCount;
extern ENEMY *activeEnemies[];
VEC playerPlace(int player);
MINE *layMine(int owner, int distance, int power, int lifeTime), *addMine(int x, int y, int z, int owner, int distance, int power, int lifeTime);
void burstMirv(MISSILE *missile), burstGuidedMirv(MISSILE *missile), superWeaponHits(MISSILE *missile),
    burstMissile(MISSILE *missile), drawMissiles(void);
void aimMissile(MISSILE *missile, int *heading, int *pitch), steerMissile(MISSILE *missile, int heading, int pitch);
void moveCruiseMissile(MISSILE *missile, int heading, int pitch, int number);
void addSmokeTrail(VEC *from, VEC *to, int end, int begins, int size), wrapTurn(int *pitch, int *heading);
void hitAround(VEC *at, int distance, int power, int weapon), fireCluster(int speed), nearestPlayer(void);
int nextTarget(int weapon);
void fireSpread(int x, int y, int z, int pitch, int bank, int heading, int kind, int speed, int power, int owner);
void drawTargetingBox3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName);
void drawTargetingDiamond3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName);
void drawHealthBar(int x, int y, int width, int health, int full), toggleCloak(int on);
void selectNextWeapon(void), selectPrevWeapon(void), showWeaponDisplay(void);

SMOKETRAIL smokeTrails[100];
int afterburnerVoice;
MISSILE missiles[16];
int *fireballModel, fireClock, weaponBefore;
char explosionPicture2[32], explosionPicture1[24];
PART parts[32];
PUFF puffs[8];
SHOT shots[256];
int *muzzleModels[3], afterburnerOn;
BOX mineBox;
int *mineModel;
FLASH flashes[8];
BOMB bombs[64];
int *shotModels[32];
GUNS weapons[32];
MINE mines[100];
int *partModels[6];                     /* 4 of them; newFlyingPart can also choose the empty fifth */
BLAST explosions[16];
int currentWeapon;

int nextSmokeTrail = 0, trackedEnemy = -1;
char *weaponNames[32] = {
    "Purple Laser", "Servo Kinetic Laser", "Dispersion Cannon 14", "Rapid Fire Laser", "Fire Ball", "Green Laser",
    "Red Laser", "Blue Laser", "Bullet", "Purple Ball for Mine", "Blue Fireball for Artic", "Gold ball for Canyon",
    "Atom Weapon for asteroid", "Purple Ring", "Boss W6", "Boss W7", "Boss W8", "Enemy missile", "Dead On Missile",
    "Viper Missile", "Super missile", "Smart bomb", "Afterburner", "Valkyrie Cannon", "Cruise Missile",
    "Cluster Missile", "MIRV Missile", "Guided MIRV Missile", "Floating Mine", "Cloak", "Super Weapon",
    "Course Point (not a weapon)"
};
WEAPONTYPE weaponTypes[32] = {
    { 0, "laser.bin", "", 2097152, 4096, 0, 0, "" },
    { 0, "laser3.bin", "SKL", 2097152, 4096, 1, 6, "laser4.wav" },
    { 0, "laser4.bin", "DIS", 1572864, 8192, 1, 2, "laser3.wav" },
    { 0, "laser5.bin", "RFL", 4194304, 4096, 1, 6, "laser5.wav" },
    { 0, "laser6.bin", "", 2097152, 16384, 0, 0, "" },
    { 0, "laser7.bin", "", 2097152, 16384, 0, 0, "" },
    { 0, "laser8.bin", "", 2097152, 16384, 0, 0, "" },
    { 0, "laser9.bin", "", 2097152, 16384, 0, 0, "" },
    { 0, "bullet.bin", "", 2097152, 16384, 0, 0, "" },
    { 0, "wboss1.bin", "Boss1", 0, 16384, 0, 0, "" },
    { 0, "wboss2.bin", "Boss2", 0, 16384, 0, 0, "" },
    { 0, "wboss3.bin", "Boss3", 0, 16384, 0, 0, "" },
    { 0, "wboss4.bin", "Boss4", 0, 16384, 0, 0, "" },
    { 0, "wboss5.bin", "Boss5", 0, 16384, 0, 0, "" },
    { 0, "wboss6.bin", "Boss6", 0, 16384, 0, 0, "" },
    { 0, "wboss7.bin", "Boss7", 0, 16384, 0, 0, "" },
    { 0, "wboss8.bin", "Boss8", 0, 16384, 0, 0, "" },
    { 1, "missile.bin", "", 0, 16384, 0, 0, "" },
    { 1, "rocket4.bin", "HAM", 4194304, 65536, 1, 1, "missile.wav" },
    { 1, "viper6.bin", "VIP", 4194304, 65536, 1, 1, "missl-2.wav" },
    { 2, "", " ", 0, 0, 0, 0, "" },
    { 2, "", " ", 0, 0, 0, 0, "" },
    { 2, "", "FLY", 0, 8192, 0, 6, "" },
    { 2, "", "VAL", 8388608, 8192, 1, 6, "m-gun-r.wav" },
    { 1, "cruise5.bin", "SCR", 4194304, 65536, 1, 1, "missl-1.wav" },
    { 1, "cluster7.bin", "LGN", 4194304, 65536, 1, 1, "missl-3.wav" },
    { 1, "mirv8.bin", "TIM", 4194304, 65536, 0, 1, "missl-4.wav" },
    { 1, "gmirv9.bin", "HEL", 4194304, 65536, 0, 1, "missl-4.wav" },
    { 2, "mine.bin", "DDM", 4194304, 65536, 0, 1, "mines-x8.wav" },
    { 2, "", "CLOK", 0, 0, 0, 1, "cloak-b.wav" },
    { 1, "mine.bin", "TEX", 3145728, 65536, 0, 1, "missile.wav" },
    { 2, "", "COURSE", 3145728, 65536, 0, 1, "" }
};
int unusedWeapons[2] = { 0, 0 };        /* unused, as unusedLight and unusedMissile: they have a place, no use */
char *partModelNames[6] = { "frag1.bin", "frag2.bin", "frag3.bin", "pipe.bin", "chunk.bin", 0 };
int cloakEnergy = 0, cannonModel = 0, shotLightCount = 0, unusedLight = 0;
int nextMirvTarget = 0, otherWing = 0, spreadPlace = 0;
int spreadHeading[5] = { 0, -1024, 0, 1024, 0 };
int spreadPitch[5] = { -1024, 0, 0, 0, 1024 };
int spreadSide[5] = { -1, -1, 0, 1, 1 };
int lastMissileTarget = 0, missileWing = 0, unusedMissile = 0, nextPart = 0;

void initWeapons(void)
{
    int i;

    sprintf(explosionPicture1, "exp1.raw");
    sprintf(explosionPicture2, "exp2.raw");
    for (i = 0; i < 32; i++)
        if (weaponTypes[i].kind >= 0 && weaponTypes[i].kind <= 1)
            shotModels[i] = loadModel(weaponTypes[i].model);
    muzzleModels[0] = loadModel("muzzle.bin");
    muzzleModels[1] = loadModel("muzzle2.bin");
    muzzleModels[2] = loadModel("muzzle3.bin");
    for (i = 0; i < 256; i++)
        shots[i].speed = 0;
    for (i = 0; i < 16; i++)
        explosions[i].kind = 0;
    for (i = 0; i < 16; i++)
        missiles[i].speed = 0;
    fireballModel = loadModel("fireball.bin");
    for (i = 0; i < 4; i++)
        partModels[i] = loadModel(partModelNames[i]);
    for (i = 0; i < 100; i++)
        smokeTrails[i].end = 0;
    for (i = 0; i < 100; i++)
        mines[i].used = 0;
    mineModel = loadModel("mine.bin");
    mineBox = computeModelSize(mineModel);
}

void freeWeapons(void)
{
    int i;

    for (i = 0; i < 32; i++)
        if (weaponTypes[i].kind >= 0 && weaponTypes[i].kind <= 1) {
            freeModel(shotModels[i]);
            shotModels[i] = 0;
        }
    for (i = 0; i < 3; i++)
        freeModel(muzzleModels[i]);
    for (i = 0; i < 4; i++)
        freeModel(partModels[i]);
    freeModel(fireballModel);
    freeModel(mineModel);
    fireballModel = 0;
}

/* The pictures of the explosions are loaded before they are wanted */
void loadWeaponPictures(void)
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
            loadTexturesOfModel(partModels[i]);
    for (i = 0; i < 100; i++)
        smokeTrails[i].end = 0;
    for (i = 0; i < 100; i++)
        mines[i].used = 0;
}

/* Fires: the player's shots are in the first half of the list, all others in the second */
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
    if (owner == playerNumber && netGame)
        shot->mustDraw = 1;
    shot->model = model;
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
            if (shot->model == ENEMY_MISSILE)
                playSFXPan("missile.wav", 4, &at);
            else if (!strcmp(weaponTypes[shot->model].sound, ""))
                playSFXPan("whiz3.wav", 2, &at);
            else
                playSFXPan(weaponTypes[shot->model].sound, 2, &at);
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
    default:
        error("drawLaser: should not need default case");
        break;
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
    case VALKYRIE:
        cannonModel++;
        if (cannonModel >= 3)
            cannonModel = 0;
        addObjectToWorld(&body, muzzleModels[cannonModel], 65536);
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
                    if (shot->owner == playerNumber) {
                        if (checkPlayerHit(&at, shot->power, shot->owner)) {
                            shot->speed = 0;
                            continue;
                        }
                        if (hitEnemies(&at, shot->power, shot->model)) {
                            shot->speed = 0;
                            continue;
                        }
                    }
                } else if (!shot->owner) {
                    if (hitEscortedShip(&at, shot->power, shot->model)) {
                        shot->speed = 0;
                        shotPushesEnemy(shot, lastHitEnemy, lastHitType);
                        continue;
                    }
                    if (hitEnemies(&at, shot->power, shot->model)) {
                        shot->speed = 0;
                        shotPushesEnemy(shot, lastHitEnemy, lastHitType);
                        continue;
                    }
                } else {
                    if (hitEscortedShip(&at, shot->power, shot->model)) {
                        shot->speed = 0;
                        shotPushesEnemy(shot, lastHitEnemy, lastHitType);
                        continue;
                    }
                    if (shipHitBy(&at, shot->power)) {
                        shot->speed = 0;
                        continue;
                    }
                }
                shot->last.x = shot->at.x;
                shot->last.y = shot->at.y;
                shot->last.z = shot->at.z;
                x = shot->at.x += fixMul(speed, fixMul(shot->m[2], frameTime / 8));
                y = shot->at.y += fixMul(speed, fixMul(shot->m[5], frameTime / 8));
                z = shot->at.z += fixMul(speed, fixMul(shot->m[8], frameTime / 8));
                if (!shot->mustDraw && (heightBelow(z, x, y) > y || ceilingHeight(z, x, y) < y)) {
                    shot->speed = 0;
                    if (!shot->power)
                        break;
                    if (shot->model == ENEMY_MISSILE) {
                        BODY body;

                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        shotHitsLamp(z, x, y, shot->last.z, shot->last.x, shot->last.y);
                        newExplosion(&body.at, 65536, 0, 1);
                    } else if (shotHitsLamp(z, x, y, shot->last.z, shot->last.x, shot->last.y)) {
                        BODY body;

                        body.at.x = at.x;
                        body.at.y = at.y;
                        body.at.z = at.z;
                        newExplosion(&body.at, 65536, 1, 1);
                    } else if (shot->model == VALKYRIE)
                        addHitSparks(shot, 20);
                    else
                        explodeSmall(&at, 65536);
                    if (shot->owner == playerNumber)
                        hitQuakes(z, x, y, shot->model);
                }
            }
    }
    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        if (shot->speed || shot->mustDraw) {
            drawLaser(shot);
            if (!(shotLightCount++ & 3)) {
                at.x = shot->at.x;
                at.y = shot->at.y;
                at.z = shot->at.z;
                addLight(&at, 0x169f6, 0x3fff);
            }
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
    default:
        playSFXPan("exp5.wav", 0, at);
        break;
    }
}

/* Starts an explosion: kind 0 and 3 on the ground, 1 in the air, 2 the same and not as fast.
   flags: 1 parts fly away, 2 no sound, and faster */
BLAST *newExplosion(VEC *point, int size, int kind, int flags)
{
    int i;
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
    explosions[slot].at.x = point->x;
    explosions[slot].at.z = point->z;
    if (kind == 0 || kind == 3) {
        int n;
        explosions[slot].at.y = heightBelow(point->z, point->x, point->y);
        explosions[slot].size = size * 2;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(point, 0);
    } else {
        int n;
        explosions[slot].at.y = point->y;
        explosions[slot].size = size;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(point, 1);
    }
    explosions[slot].end = 0x20000;
    explosions[slot].time = 0;
    explosions[slot].kind = kind;
    if (!quiet) {
        at.x = point->x;
        at.y = point->y;
        at.z = point->z;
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
    setTextureDetail(0xffff);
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
    setTextureDetail(0xffff);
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
    setTextureDetail(0xffff);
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
    switch (blast->kind) {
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

/* The explosions go on, and throw less and less light */
void processExplosion(void)
{
    int next;
    BLAST *blast;
    VEC at;
    int i, light;

    for (i = 0; i < 16; i++) {
        next = &explosions[i];
        blast = next;
        if (blast->end > 0) {
            at.x = blast->at.x;
            at.y = blast->at.y;
            at.z = blast->at.z;
            blast->time += fixMul(frameTime, blast->speed);
            if (blast->time > blast->end)
                blast->end = 0;
            else {
                light = mulDiv(blast->end - blast->time, 65536, blast->end);
                addDrawing(drawExplosion, blast, &at, blast->size);
                addLight(&at, 0x169f6, light);
            }
        }
    }
}

/* A missile leaves */
MISSILE *newMissile(BODY *from, int target, int power, int topSpeed, int owner, int speed, int weapon, int turnRate)
{
    VEC at;
    MISSILE *missile;
    int i, found;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!missiles[i].speed) {
            found = i;
            break;
        }
    missile = &missiles[found];
    missile->weapon = weapon;
    missile->at.x = from->at.x;
    missile->at.y = from->at.y;
    missile->at.z = from->at.z;
    missile->turn[0] = from->pitch;
    missile->turn[1] = from->bank;
    missile->turn[2] = from->heading;
    missile->power = power;
    missile->lifeTime = 0x60000;
    if (weapon == CRUISE_MISSILE)
        missile->lifeTime = 0xa0000;
    missile->clock = 0;
    missile->turnRate = turnRate;
    missile->speed = speed;
    missile->topSpeed = topSpeed;
    missile->owner = owner;
    missile->target = target;
    missile->smokeClock = 0x3000;
    missile->smokeAt.x = missile->at.x;
    missile->smokeAt.y = missile->at.y;
    missile->smokeAt.z = missile->at.z;
    if (owner != playerNumber) {
        at.x = missile->at.x;
        at.y = missile->at.y;
        at.z = missile->at.z;
        playSFXPan(weaponTypes[weapon].sound, 2, &at);
    }
    if (netGame && owner == playerNumber)
        sendMissile(missile);
    return missile;
}

/* The guided missiles fly, in four small steps */
void processMissile(void)
{
    int i, heading, pitch;

    for (i = 0; i < 16; i++) {
        MISSILE *missile;
        int j;
        missile = &missiles[i];
        if (missile->speed)
            for (j = 0; j < 4; j++) {
                if (!missile->speed)
                    break;
                if (missile->weapon == MIRV) {
                    burstMirv(missile);
                    if (!missile->speed)
                        break;
                } else if (missile->weapon == GUIDED_MIRV) {
                    burstGuidedMirv(missile);
                    if (!missile->speed)
                        break;
                } else if (missile->weapon == SUPER_WEAPON) {
                    superWeaponHits(missile);
                    if (!missile->speed)
                        break;
                }
                /* It loses whoever can't be seen any more */
                if (missile->target >= 0) {
                    if (!netGame) {
                        if (!missile->owner) {
                            if (enemies[missile->target].cloaked)
                                missile->target = -1;
                        } else if (invisibleTime)
                            missile->target = -1;
                    } else if (players[missile->target].flags & 2)
                        missile->target = -1;
                }
                aimMissile(missile, &heading, &pitch);
                if (missile->weapon == CRUISE_MISSILE)
                    moveCruiseMissile(missile, heading, pitch, i);
                else
                    steerMissile(missile, heading, pitch);
                if (missileHits(missile) && netGame)
                    sendMissileGone(i);
                else if (missileHitsGround(missile) && netGame)
                    sendMissileGone(i);
            }
    }
    drawMissiles();
}

/* A MIRV after its first second: ten Dead Ons in all directions */
void burstMirv(MISSILE *missile)
{
    BODY from;
    VEC at;
    int i;

    if (missile->clock > 65536 && frameTime > 0) {
        at.x = missile->at.x;
        at.y = missile->at.y;
        at.z = missile->at.z;
        addBall(&at);
        for (i = 0; i < 10; i++) {
            from.at.x = missile->at.x;
            from.at.y = missile->at.y;
            from.at.z = missile->at.z;
            from.pitch = rand() % 0x8000 - 0x4000;
            from.heading = rand() & 0xffff;
            from.bank = 0;
            newMissile(&from, -1, missile->power, missile->topSpeed, missile->owner, missile->speed / 2, DEAD_ON, 0);
        }
        missile->speed = 0;
        hitAround(&at, 0x200000, 0x8000, MIRV);
        if (netGame)
            damagePlayers(&at, 0x200000, missile->owner, 0x8000);
    }
}

/* It damages everything it passes */
void superWeaponHits(MISSILE *missile)
{
    VEC at;
    int power;

    at.x = missile->at.x;
    at.y = missile->at.y;
    at.z = missile->at.z;
    power = missile->power / 4;
    hitAround(&at, 0x100000, power, SUPER_WEAPON);
    if (netGame)
        damagePlayers(&at, 0x100000, playerNumber, power);
}

/* A Viper for everybody there is, and Dead Ons so that it is eight */
void burstGuidedMirv(MISSILE *missile)
{
    BODY from;
    VEC at;
    int count, j, n, i;

    if (missile->clock > 65536 && frameTime > 0) {
        at.x = missile->at.x;
        at.y = missile->at.y;
        at.z = missile->at.z;
        addBall(&at);
        from.at.x = missile->at.x;
        from.at.y = missile->at.y;
        from.at.z = missile->at.z;
        if (netGame)
            count = playerCount;
        else
            count = activeEnemyCount;
        for (i = 0; i < count; i++) {
            if (!netGame) {
                n = nextMirvTarget;
                for (j = 0; enemyCount > j; j++) {
                    if (enemies[n].active && enemies[n].state != 301)
                        break;
                    n++;
                    if (n >= enemyCount)
                        n = 0;
                }
                nextMirvTarget = n + 1;
                if (nextMirvTarget >= enemyCount)
                    nextMirvTarget = 0;
            } else {
                n = i;
                if (playerNumber == n)
                    continue;
            }
            from.pitch = rand() % 0x8000 - 0x4000;
            from.heading = rand() & 0xffff;
            from.bank = 0;
            newMissile(&from, n, missile->power, missile->topSpeed, missile->owner, missile->speed / 2, VIPER, 0x30000);
        }
        for (i = 0; i < 8 - count; i++) {
            from.at.x = missile->at.x;
            from.at.y = missile->at.y;
            from.at.z = missile->at.z;
            from.pitch = rand() % 0x8000 - 0x4000;
            from.heading = rand() & 0xffff;
            from.bank = 0;
            newMissile(&from, -1, missile->power, missile->topSpeed, missile->owner, missile->speed / 2, DEAD_ON, 0);
        }
        missile->speed = 0;
    }
}

/* Where the missile has to look to see its target */
void aimMissile(MISSILE *missile, int *heading, int *pitch)
{
    VEC to;
    ENEMY *enemy;
    double dx, dy, dz;

    if (missile->target == -1) {
        *heading = missile->turn[2];
        *pitch = missile->turn[0];
        return;
    }
    if (!netGame) {
        if (!missile->owner) {
            enemy = &enemies[missile->target];
            if (enemy->health <= 0) {
                missile->target = -1;
                *heading = missile->turn[2];
                *pitch = missile->turn[0];
                return;
            }
            to = enemyPlayer(enemy);
        } else {
            to.x = prey.at.x;
            to.y = prey.at.y;
            to.z = prey.at.z;
        }
    } else
        to = playerPlace(missile->target);
    dx = DELTA(to.x, missile->at.x);
    dz = DELTA(to.z, missile->at.z);
    *heading = atan2(dx, dz) / PI * 32768.0;
    dy = DELTA(to.y, missile->at.y);
    *pitch = -atan2(dy, sqrt(dx * dx + dz * dz)) / PI * 32768.0;
    wrapTurn(pitch, heading);
}

/* An angle between half a turn to the left and half a turn to the right */
#define SHORT_WAY(a) \
    if (a > 0x8000) \
        a |= 0xffff0000; \
    else if (a < -0x8000) \
        a &= 0xffff

/* The cruise missile glides along the ground and the ceiling, and explodes only when it flies straight into them */
void moveCruiseMissile(MISSILE *missile, int heading, int pitch, int number)
{
    int x;
    int hitGround, hitCeiling;
    ENEMY *enemy;
    ENEMYTYPE *type;
    int speed, rate, dPitch, dHeading, sinH, cosH, sinP, cosP, half, ground, ceiling, forwardX, forwardY, forwardZ, topSpeed;

    hitGround = 0;
    hitCeiling = 0;

    enemy = &enemies[missile->target];
    type = &enemyTypes[enemy->type];
    speed = missile->speed + fixMul(0x100000, frameTime);
    if (missile->clock < 65536)
        rate = fixMul(mulDiv(missile->clock, 65536, 65536), missile->turnRate);
    else if (missile->clock > 0x30000) {
        missile->turn[0] = pitch;
        missile->turn[2] = heading;
        rate = 0;
    } else
        rate = missile->turnRate;
    topSpeed = weaponTypes[missile->weapon].speed;
    missile->topSpeed = topSpeed;
    if (speed > topSpeed)
        speed = topSpeed;
    missile->speed = speed;
    dPitch = pitch - missile->turn[0];
    dHeading = heading - missile->turn[2] << 16 >> 16;
    SHORT_WAY(dHeading);
    missile->turn[0] += fixMul(dPitch, fixMul(rate, frameTime / 4));
    missile->turn[2] += fixMul(dHeading, fixMul(rate, frameTime / 4));
    sinH = sine(missile->turn[2]);
    cosH = cosine(missile->turn[2]);
    sinP = sine(missile->turn[0]);
    cosP = cosine(missile->turn[0]);
    forwardX = fixMul(sinH, cosP);
    forwardY = -sinP;
    forwardZ = fixMul(cosH, cosP);
    missile->last.x = missile->at.x;
    missile->last.y = missile->at.y;
    missile->last.z = missile->at.z;
    missile->at.x += fixMul(speed, fixMul(forwardX, frameTime / 4));
    missile->at.y += fixMul(speed, fixMul(forwardY, frameTime / 4));
    missile->at.z += fixMul(speed, fixMul(forwardZ, frameTime / 4));
    ground = heightBelow(missile->at.z, missile->at.x, missile->at.y);
    half = type->modelRadius / 2;
    if (missile->at.y < ground + half) {
        hitGround = 1;
        missile->at.y = ground + half;
    }
    ceiling = ceilingHeight(missile->at.z, missile->at.x, missile->at.y) - half;
    if (missile->at.y > ceiling) {
        hitCeiling = 1;
        missile->at.y = ceiling;
    }
    if (abs(forwardY) > 64000 && (hitGround || hitCeiling)) {
        BODY body;
        VEC from;
        HIT hit;

        body.at.x = missile->at.x;
        if (hitGround)
            body.at.y = heightBelow(missile->at.z, missile->at.x, missile->at.y);
        else
            body.at.y = ceilingHeight(missile->at.z, missile->at.x, missile->at.y);
        body.at.z = missile->at.z;
        x = body.at.x;
        from.x = x;
        from.y = body.at.y;
        from.z = body.at.z;
        missile->speed = 0;
        newExplosion(&body.at, 65536, 1, 1);
        explodeMissile(&body.at, 65536, 3);
        if (!lineHits(missile->at.x, missile->at.y, missile->at.z, enemy->at.x, enemy->at.y, enemy->at.z, 251, &hit))
            hitAround(&from, 0x100000, missile->power, CRUISE_MISSILE);
        if (netGame)
            sendMissileGone(number);
    }
}

/* Turns to the target, slowly in the first second, and flies on */
void steerMissile(MISSILE *missile, int heading, int pitch)
{
    int dPitch, dHeading, rate;
    VEC dir;
    int sinP, cosP, sinH, cosH;

    missile->speed += fixMul(0x100000, frameTime);
    if (missile->speed > missile->topSpeed)
        missile->speed = missile->topSpeed;
    dPitch = pitch - missile->turn[0];
    dHeading = heading - missile->turn[2] << 16 >> 16;
    SHORT_WAY(dHeading);
    if (missile->clock < 65536)
        rate = fixMul(mulDiv(missile->clock, 65536, 65536), missile->turnRate);
    else if (missile->clock > 0x18000) {
        missile->turn[0] = pitch;
        missile->turn[2] = heading;
        rate = 0;
    } else
        rate = missile->turnRate;
    missile->turn[0] += fixMul(dPitch, fixMul(rate, frameTime / 4));
    missile->turn[2] += fixMul(dHeading, fixMul(rate, frameTime / 4));
    sinH = sine(missile->turn[2]);
    cosH = cosine(missile->turn[2]);
    sinP = sine(missile->turn[0]);
    cosP = cosine(missile->turn[0]);
    dir.x = fixMul(sinH, cosP);
    dir.y = -sinP;
    dir.z = fixMul(cosH, cosP);
    missile->last.x = missile->at.x;
    missile->last.y = missile->at.y;
    missile->last.z = missile->at.z;
    missile->at.x += fixMul(missile->speed, fixMul(dir.x, frameTime / 4));
    missile->at.y += fixMul(missile->speed, fixMul(dir.y, frameTime / 4));
    missile->at.z += fixMul(missile->speed, fixMul(dir.z, frameTime / 4));
}

/* Is it in the ground, or above the ceiling? */
int missileHitsGround(MISSILE *missile)
{
    BODY body;
    int x, z, y;

    if (heightBelow(missile->at.z, missile->at.x, missile->at.y) <= missile->at.y && ceilingHeight(missile->at.z,
        missile->at.x, missile->at.y) >= missile->at.y)
        return 0;
    burstMissile(missile);
    x = missile->at.x;
    y = missile->at.y;
    z = missile->at.z;
    body.at.x = x;
    body.at.y = y;
    body.at.z = z;
    missile->speed = 0;
    if (shotHitsLamp(z, x, y, missile->last.z, missile->last.x, missile->last.y))
        newExplosion(&body.at, 65536, 1, 1);
    else {
        newExplosion(&body.at, 65536, 1, 1);
        explodeMissile(&body.at, 65536, 3);
    }
    if (missile->owner == playerNumber)
        hitQuakes(missile->at.z, missile->at.x, missile->at.y, missile->weapon);
    if (missile->target == playerNumber) {
        missile->target = -1;
        warnMissileLock();
    }
    return 1;
}

/* A MIRV that hits something bursts at once, a little before the place */
void burstMissile(MISSILE *missile)
{
    HIT hit;

    if (missile->weapon >= MIRV && missile->weapon <= GUIDED_MIRV) {
        if (lineHits(missile->last.x, missile->last.y, missile->last.z, missile->at.x, missile->at.y, missile->at.z, 251, &hit)) {
            missile->at.x = hit.normal.x + hit.at.x;
            missile->at.y = hit.normal.y + hit.at.y;
            missile->at.z = hit.normal.z + hit.at.z;
        }
        missile->clock = 0x1fffff;
        if (missile->weapon == MIRV)
            burstMirv(missile);
        else
            burstGuidedMirv(missile);
    }
}

int missileHits(MISSILE *missile)
{
    VEC at;
    int hit = 0;

    at.x = missile->at.x;
    at.y = missile->at.y;
    at.z = missile->at.z;
    if (netGame) {
        if (checkPlayerHit(&at, missile->power, missile->owner)) {
            missile->speed = 0;
            hit = 1;
        }
        if (hitEnemies(&at, missile->power, missile->weapon)) {
            missile->speed = 0;
            hit = 1;
        }
    } else if (!missile->owner) {
        if (hitEscortedShip(&at, missile->power, missile->weapon) || hitEnemies(&at, missile->power, missile->weapon)) {
            missile->speed = 0;
            hit = 1;
        }
    } else if (hitEscortedShip(&at, missile->power, missile->weapon) || shipHitBy(&at, missile->power)) {
        missile->speed = 0;
        hit = 1;
    }
    if (hit) {
        burstMissile(missile);
        if (missile->target == playerNumber) {
            missile->target = -1;
            warnMissileLock();
        }
    }
    return hit;
}

void drawMissiles(void)
{
    MISSILE *missile;
    int i;
    BODY shape;

    for (i = 0; i < 16; i++) {
        missile = &missiles[i];
        if (missile->speed) {
            shape.at.x = missile->at.x;
            shape.at.y = missile->at.y;
            shape.at.z = missile->at.z;
            shape.pitch = missile->turn[0];
            shape.bank = missile->turn[1];
            shape.heading = missile->turn[2];
            addObjectToWorld(&shape, shotModels[missile->weapon], 65536);
            if (missile->lifeTime < missile->clock)
                missile->speed = 0;
            else
                missile->clock += frameTime;
            missile->smokeClock -= frameTime;
            if (missile->smokeClock < 0)
                switch (missile->weapon) {
                case DEAD_ON:
                case MIRV:
                case GUIDED_MIRV:
                    missile->smokeClock += 0x1000;
                    addMissileFlame(missile, 25);
                    break;
                case VIPER:
                case CRUISE_MISSILE:
                case CLUSTER_MISSILE: {
                    VEC from, to;

                    from.x = missile->smokeAt.x;
                    from.y = missile->smokeAt.y;
                    from.z = missile->smokeAt.z;
                    to.x = missile->at.x;
                    to.y = missile->at.y;
                    to.z = missile->at.z;
                    addSmokeTrail(&from, &to, 0x20000, 0x2000, 25000);
                    missile->smokeAt.x = missile->at.x;
                    missile->smokeAt.y = missile->at.y;
                    missile->smokeAt.z = missile->at.z;
                    break;
                }
                case SUPER_WEAPON:
                    missile->smokeClock += 0x1000;
                    addMissileBall(missile);
                    break;
                }
        }
    }
}

void addSmokeTrail(VEC *from, VEC *to, int end, int begins, int size)
{
    SMOKETRAIL *smoke;
    double dx, dy, dz;
    int n;

    n = nextSmokeTrail++;
    if (nextSmokeTrail >= 100)
        nextSmokeTrail = 0;
    smoke = &smokeTrails[n];
    smoke->end = end;
    smoke->begins = begins;
    smoke->size = size;
    smoke->from = *from;
    smoke->to = *to;
    smoke->time = 0;
    dx = DELTA(to->x, from->x);
    dz = DELTA(to->z, from->z);
    smoke->heading = atan2(dx, dz) / PI * 32768.0;
    dy = DELTA(to->y, from->y);
    smoke->pitch = -atan2(dy, sqrt(dx * dx + dz * dz)) / PI * 32768.0;
    wrapTurn(&smoke->pitch, &smoke->heading);
}

/* Three long faces between the two places, thinner and thinner */
void drawSmokeTrail(SMOKETRAIL *smoke)
{
    int apart;
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC corner;
    int n, length, width, height;

    if (smoke->end > 0) {
        n = mulDiv(smoke->end - smoke->time, 65536, smoke->end);
        apart = distance(smoke->from.x, smoke->from.y, smoke->from.z, smoke->to.x, smoke->to.y, smoke->to.z);
        length = fixMul(apart, 66191);
        camera.at.x = smoke->from.x;
        camera.at.y = smoke->from.y;
        camera.at.z = smoke->from.z;
        setPlace(&camera);
        pushTurnedMatrix(smoke->pitch, 0, smoke->heading, 0, 0, 0);
        width = fixMul(smoke->size, n);
        height = fixMul(width, 56755);
        texture.id = 0;
        sprintf(texture.name, "puff4.raw");
        setTex(&texture);
        setTextureDetail(0xffff);
        corner.x = 0;
        corner.y = height;
        corner.z = 0;
        worldToView(0, &corner);
        corner.x = width;
        corner.y = -height;
        corner.z = 0;
        worldToView(1, &corner);
        corner.x = -width;
        corner.y = -height;
        corner.z = 0;
        worldToView(2, &corner);
        corner.x = 0;
        corner.y = height;
        corner.z = length;
        worldToView(3, &corner);
        corner.x = width;
        corner.y = -height;
        corner.z = length;
        worldToView(4, &corner);
        corner.x = -width;
        corner.y = -height;
        corner.z = length;
        worldToView(5, &corner);
        vertices[0].texture[0] = 0x40000;
        vertices[0].texture[1] = 0x40000;
        vertices[1].texture[0] = 0xfb0000;
        vertices[1].texture[1] = 0x40000;
        vertices[4].texture[0] = 0xfb0000;
        vertices[4].texture[1] = 0xfb0000;
        vertices[3].texture[0] = 0x40000;
        vertices[3].texture[1] = 0xfb0000;
        face.count = 4;
        face.normalX = 56755;
        face.normalY = 0x8000;
        face.normalZ = 0;
        face.distance = -fixMul(0x8000, height);
        face.v[0] = 0;
        face.v[1] = 1;
        face.v[2] = 4;
        face.v[3] = 3;
        drawMixedFace(&face);
        vertices[0].texture[0] = 0x40000;
        vertices[0].texture[1] = 0x40000;
        vertices[2].texture[0] = 0xfb0000;
        vertices[2].texture[1] = 0x40000;
        vertices[5].texture[0] = 0xfb0000;
        vertices[5].texture[1] = 0xfb0000;
        vertices[3].texture[0] = 0x40000;
        vertices[3].texture[1] = 0xfb0000;
        face.count = 4;
        face.normalX = -56755;
        face.normalY = 0x8000;
        face.normalZ = 0;
        face.distance = -fixMul(0x8000, height);
        face.v[0] = 0;
        face.v[1] = 2;
        face.v[2] = 5;
        face.v[3] = 3;
        drawMixedFace(&face);
        vertices[1].texture[0] = 0x40000;
        vertices[1].texture[1] = 0x40000;
        vertices[2].texture[0] = vertices[0].texture[0] + 0xf70000;
        vertices[2].texture[1] = vertices[0].texture[1];
        vertices[5].texture[0] = vertices[0].texture[0] + 0xf70000;
        vertices[5].texture[1] = vertices[0].texture[1] + 0xf70000;
        vertices[4].texture[0] = vertices[0].texture[0];
        vertices[4].texture[1] = vertices[0].texture[1] + 0xf70000;
        face.count = 4;
        face.normalX = 0;
        face.normalY = -65536;
        face.normalZ = 0;
        face.distance = -fixMul(-65536, height);
        face.v[0] = 1;
        face.v[1] = 2;
        face.v[2] = 5;
        face.v[3] = 4;
        drawMixedFace(&face);
        popMatrix();
    }
}

void moveSmokeTrails(void)
{
    SMOKETRAIL *smoke;
    int i;
    VEC at;

    for (i = 0; i < 100; i++) {
        smoke = &smokeTrails[i];
        if (smoke->end > 0) {
            smoke->time += frameTime;
            if (smoke->time > smoke->end)
                smoke->end = 0;
            else {
                at.x = smoke->to.x;
                at.y = smoke->to.y;
                at.z = smoke->to.z;
                if (smoke->time > smoke->begins)
                    addDrawing(drawSmokeTrail, smoke, &at, 65536);
            }
        }
    }
}

/* The ship leaves a mine behind, if it is fast enough to get away */
MINE *layMine(int owner, int distance, int power, int lifeTime)
{
    char s[40];
    int x, y, z;

    if (speedForward < 400000) {
        sprintf(s, "Go Faster to Deploy Mine");
        displayMessage(s, 0x20000);
        return 0;
    }
    x = ship.at.x - ship.m[2];
    y = ship.at.y - ship.m[5];
    z = ship.at.z - ship.m[8];
    return addMine(x, y, z, owner, distance, power, lifeTime);
}

MINE *addMine(int x, int y, int z, int owner, int distance, int power, int lifeTime)
{
    int i;
    MINE *mine;

    for (i = 0; i < 100; i++)
        if (!mines[i].used)
            break;
    if (i == 100)
        return 0;
    mine = &mines[i];
    mine->used = 1;
    mine->at.x = x;
    mine->at.y = y;
    mine->at.z = z;
    mine->pitch = 0;
    mine->heading = 0;
    mine->owner = owner;
    mine->distance = distance;
    mine->power = power;
    mine->lifeTime = lifeTime;
    mine->time = 0;
    mine->awake = 0;
    return mine;
}

/* Mines wait until the ship has left them, then turn and wait for it to come back */
void moveMines(void)
{
    int z;
    int i, j, away, damage;
    MINE *mine;
    BODY shape;

    for (i = 0; i < 100; i++) {
        mine = &mines[i];
        if (mine->used) {
            shape.at.x = mine->at.x;
            shape.at.y = mine->at.y;
            z = mine->at.z;
            shape.at.z = z;
            shape.pitch = mine->pitch;
            shape.bank = 0;
            shape.heading = mine->heading;
            addObjectToWorld(&shape, mineModel, mineBox.size);
            if (mine->awake) {
                mine->pitch += fixMul(0x4000, frameTime);
                mine->heading += fixMul(0x2000, frameTime);
            } else if (!isNear(mine, ship.at.x, ship.at.y, ship.at.z, &away))
                mine->awake = 1;
            if (mine->awake && isNear(mine, ship.at.x, ship.at.y, ship.at.z, &away)) {
                VEC at;

                damage = mulDiv(abs(mine->distance - away), 65536, mine->distance);
                if (damage < 0x4000)
                    damage = 0x4000;
                damage = fixMul(damage, mine->power);
                at.x = mine->at.x;
                at.y = mine->at.y;
                at.z = mine->at.z;
                hitAround(&at, 0x200000, mine->power, MIRV);
                if (netGame) {
                    struct { int kind, damage, player; } packet;

                    packet.kind = 6;
                    packet.damage = damage;
                    packet.player = mine->owner;
                    receiveHit(&packet);
                    damagePlayers(&at, 0x200000, mine->owner, mine->power);
                    sendMineGone(i);
                } else
                    hitShip(damage);
                mine->used = 0;
            }
            for (j = 0; j < activeEnemyCount; j++) {
                ENEMY *enemy = activeEnemies[j];
                ENEMYTYPE *type = &enemyTypes[enemy->type];

                if (isNear(mine, enemy->at.x, enemy->at.y, enemy->at.z, &away)) {
                    VEC at;
                    int damage;

                    damage = mulDiv(abs(mine->distance - away), 65536, mine->distance);
                    if (damage < 0x4000)
                        damage = 0x4000;
                    at.x = enemy->at.x;
                    at.y = enemy->at.y;
                    at.z = enemy->at.z;
                    damageEnemy(enemy, type, fixMul(damage, mine->power), 1000, at);
                    mine->used = 0;
                }
            }
            if (!mine->used)
                newExplosion(&shape.at, 100000, 1, 1);
            mine->time += frameTime;
            if (mine->time > mine->lifeTime) {
                BODY smoke;

                smoke.at.x = mine->at.x;
                smoke.at.y = mine->at.y;
                smoke.at.z = mine->at.z;
                newSmoke(&smoke.at, 65536);
                mine->lifeTime = 0;
                mine->used = 0;
            }
        }
    }
}

int isNear(MINE *mine, int x, int y, int z, int *away)
{
    if (DISTANCE(mine->at.x, x) < mine->distance && DISTANCE(mine->at.y, y) < mine->distance
        && DISTANCE(mine->at.z, z) < mine->distance) {
        *away = distance(mine->at.x, mine->at.y, mine->at.z, x, y, z);
        return 1;
    }
    return 0;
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

int allShotLight(VEC *at)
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

/* The next weapon that the player has and may use */
void findPlayerWeapon(void)
{
    do {
        currentWeapon++;
        if (currentWeapon >= 32)
            currentWeapon = 0;
    } while (!weapons[currentWeapon].ammo || !weaponTypes[currentWeapon].usable);
}

#define COPY_BODY(to, from) \
    to.at.x = from.at.x; \
    to.at.y = from.at.y; \
    to.at.z = from.at.z; \
    to.pitch = from.pitch; \
    to.bank = from.bank; \
    to.heading = from.heading; \
    to.m[0] = from.m[0]; \
    to.m[1] = from.m[1]; \
    to.m[2] = from.m[2]; \
    to.m[3] = from.m[3]; \
    to.m[4] = from.m[4]; \
    to.m[5] = from.m[5]; \
    to.m[6] = from.m[6]; \
    to.m[7] = from.m[7]; \
    to.m[8] = from.m[8]

/* The player's guns shoot straight ahead */
void fireStraight(int kind, int speed, int power)
{
    BODY shot;
    int step, guns;

    COPY_BODY(shot, ship);
    step = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(step, ship.m[2]);
        shot.at.y -= fixMul(step, ship.m[5]);
        shot.at.z -= fixMul(step, ship.m[8]);
    } else {
        shot.at.x -= fixMul(step / 2, ship.m[2]);
        shot.at.y -= fixMul(step / 2, ship.m[5]);
        shot.at.z -= fixMul(step / 2, ship.m[8]);
    }
    if (kind != VALKYRIE) {
        shot.at.x += ship.m[2] / 2;
        shot.at.y += ship.m[5] / 2;
        shot.at.z += ship.m[8] / 2;
    }
    guns = gunCount();
    if (guns == 1) {
        otherWing = 1 - otherWing;
        if (otherWing) {
            shot.at.x += ship.m[0] * 3 / 4 - ship.m[1] / 2;
            shot.at.y += ship.m[3] * 3 / 4 - ship.m[4] / 2;
            shot.at.z += ship.m[6] * 3 / 4 - ship.m[7] / 2;
        } else {
            shot.at.x -= ship.m[0] * 3 / 4 + ship.m[1] / 2;
            shot.at.y -= ship.m[3] * 3 / 4 + ship.m[4] / 2;
            shot.at.z -= ship.m[6] * 3 / 4 + ship.m[7] / 2;
        }
        newLaser(&shot, power, speed, playerNumber, kind);
    } else if (guns == 2) {
        shot.at.x -= ship.m[1] / 2;
        shot.at.y -= ship.m[4] / 2;
        shot.at.z -= ship.m[7] / 2;
        shot.at.x += ship.m[0] / 2;
        shot.at.y += ship.m[3] / 2;
        shot.at.z += ship.m[6] / 2;
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        addWeaponEnergy(-256);
    } else if (guns == 4) {
        shot.at.x += (ship.m[0] + ship.m[1]) / 2;
        shot.at.y += (ship.m[3] + ship.m[4]) / 2;
        shot.at.z += (ship.m[6] + ship.m[7]) / 2;
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[1];
        shot.at.y -= ship.m[4];
        shot.at.z -= ship.m[7];
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x += ship.m[0];
        shot.at.y += ship.m[3];
        shot.at.z += ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        addWeaponEnergy(-512);
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

/* Another player's guns do the same */
void netFireStraight(BODY *body, int power, int speed, int owner, int kind, int guns, int wing)
{
    int step;

    step = fixMul(speed, frameTime);       /* the program computes it too, and doesn't use it */
    if (kind != VALKYRIE) {
        body->at.x += body->m[2] / 2;
        body->at.y += body->m[5] / 2;
        body->at.z += body->m[8] / 2;
    }
    if (guns == 1) {
        if (wing) {
            body->at.x += body->m[0] * 3 / 4 - body->m[1] / 2;
            body->at.y += body->m[3] * 3 / 4 - body->m[4] / 2;
            body->at.z += body->m[6] * 3 / 4 - body->m[7] / 2;
        } else {
            body->at.x -= body->m[0] * 3 / 4 + body->m[1] / 2;
            body->at.y -= body->m[3] * 3 / 4 + body->m[4] / 2;
            body->at.z -= body->m[6] * 3 / 4 + body->m[7] / 2;
        }
        newLaser(body, power, speed, owner, kind);
    } else if (guns == 2) {
        body->at.x -= body->m[1] / 2;
        body->at.y -= body->m[4] / 2;
        body->at.z -= body->m[7] / 2;
        body->at.x += body->m[0] / 2;
        body->at.y += body->m[3] / 2;
        body->at.z += body->m[6] / 2;
        newLaser(body, power, speed, owner, kind);
        body->at.x -= body->m[0];
        body->at.y -= body->m[3];
        body->at.z -= body->m[6];
        newLaser(body, power, speed, owner, kind);
    } else if (guns == 4) {
        body->at.x += (body->m[0] + body->m[1]) / 2;
        body->at.y += (body->m[3] + body->m[4]) / 2;
        body->at.z += (body->m[6] + body->m[7]) / 2;
        newLaser(body, power, speed, owner, kind);
        body->at.x -= body->m[0];
        body->at.y -= body->m[3];
        body->at.z -= body->m[6];
        newLaser(body, power, speed, owner, kind);
        body->at.x -= body->m[1];
        body->at.y -= body->m[4];
        body->at.z -= body->m[7];
        newLaser(body, power, speed, owner, kind);
        body->at.x += body->m[0];
        body->at.y += body->m[3];
        body->at.z += body->m[6];
        newLaser(body, power, speed, owner, kind);
    }
}

void newPlayerLaser(int kind, int speed, int power)
{
    BODY shot;
    int step, guns;

    COPY_BODY(shot, ship);
    step = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(step, ship.m[2]);
        shot.at.y -= fixMul(step, ship.m[5]);
        shot.at.z -= fixMul(step, ship.m[8]);
    } else {
        shot.at.x -= fixMul(step / 2, ship.m[2]);
        shot.at.y -= fixMul(step / 2, ship.m[5]);
        shot.at.z -= fixMul(step / 2, ship.m[8]);
    }
    shot.at.x += ship.m[2] / 2;
    shot.at.y += ship.m[5] / 2;
    shot.at.z += ship.m[8] / 2;
    guns = gunCount();
    if (guns != 4) {
        shot.at.x -= ship.m[1] / 4;
        shot.at.y -= ship.m[4] / 4;
        shot.at.z -= ship.m[7] / 4;
    }
    if (guns == 1) {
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
        newLaser(&shot, power, speed, playerNumber, kind);
    } else if (guns == 2) {
        shot.at.x += ship.m[0] / 2;
        shot.at.y += ship.m[3] / 2;
        shot.at.z += ship.m[6] / 2;
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        addWeaponEnergy(-256);
    } else if (guns == 4) {
        shot.at.x += (ship.m[0] + ship.m[1]) / 2;
        shot.at.y += (ship.m[3] + ship.m[4]) / 2;
        shot.at.z += (ship.m[6] + ship.m[7]) / 2;
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[0];
        shot.at.y -= ship.m[3];
        shot.at.z -= ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x -= ship.m[1];
        shot.at.y -= ship.m[4];
        shot.at.z -= ship.m[7];
        newLaser(&shot, power, speed, playerNumber, kind);
        shot.at.x += ship.m[0];
        shot.at.y += ship.m[3];
        shot.at.z += ship.m[6];
        newLaser(&shot, power, speed, playerNumber, kind);
        addWeaponEnergy(-512);
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

/* The Dispersion Cannon: some shots forward and always two back */
void fireSpreads(int kind, int speed, int power)
{
    int guns, pitch, heading, i, back, turned;

    guns = gunCount();
    switch (guns) {
    case 1:
        pitch = ship.pitch + spreadPitch[spreadPlace];
        heading = ship.heading + spreadHeading[spreadPlace];
        fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
        back = -pitch;
        turned = heading + 0x8000 & 0xffff;
        fireSpread(ship.at.x, ship.at.y, ship.at.z, back, ship.bank, turned, kind, speed, power, playerNumber);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            pitch = ship.pitch + spreadPitch[spreadPlace];
            heading = ship.heading + spreadHeading[spreadPlace];
            fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(ship.pitch + spreadPitch[spreadPlace]);
            heading = ship.heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        addWeaponEnergy(-256);
        break;
    case 4:
        for (i = 0; i < 9; i++) {
            pitch = ship.pitch + (rand() & 0xfff) - 0x800;
            heading = ship.heading + (rand() & 0xfff) - 0x800;
            fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(ship.pitch + spreadPitch[spreadPlace]);
            heading = ship.heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        addWeaponEnergy(-512);
        break;
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

void netFireSpreads(BODY *body, int power, int speed, int owner, int kind, int guns, int wing)
{
    int i, pitch, heading;

    switch (guns) {
    case 1:
        pitch = body->pitch + spreadPitch[spreadPlace];
        heading = body->heading + spreadHeading[spreadPlace];
        fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
        pitch = -pitch;
        heading = heading + 0x8000 & 0xffff;
        fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            pitch = body->pitch + spreadPitch[spreadPlace];
            heading = body->heading + spreadHeading[spreadPlace];
            fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(body->pitch + spreadPitch[spreadPlace]);
            heading = body->heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        break;
    case 4:
        for (i = 0; i < 9; i++) {
            pitch = body->pitch + (rand() & 0xfff) - 0x800;
            heading = body->heading + (rand() & 0xfff) - 0x800;
            fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(body->pitch + spreadPitch[spreadPlace]);
            heading = body->heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(body->at.x, body->at.y, body->at.z, pitch, body->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        break;
    }
}

/* One shot of a spread, from the next of five places */
void fireSpread(int x, int y, int z, int pitch, int bank, int heading, int kind, int speed, int power, int owner)
{
    BODY shot;
    int sinA, cosA, sinB, cosB, sinC, cosC;

    shot.at.x = x;
    shot.at.y = y;
    shot.at.z = z;
    shot.pitch = pitch;
    shot.bank = bank;
    shot.heading = heading;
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
    shot.at.x -= ship.m[1] / 2;
    shot.at.y -= ship.m[4] / 2;
    shot.at.z -= ship.m[7] / 2;
    shot.at.x += fixMul(spreadSide[spreadPlace], ship.m[0] / 2);
    shot.at.y += fixMul(spreadSide[spreadPlace], ship.m[3] / 2);
    shot.at.z += fixMul(spreadSide[spreadPlace], ship.m[6] / 2);
    newLaser(&shot, power, speed, owner, kind);
}

int isMissileTarget(int model)
{
    int found, i;
    MISSILE *missile;

    found = 0;

    missile = missiles;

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

/* The key for the missile lock takes the next target; whoever is the target gets a mark */
void trackTarget(void)
{
    char s[48];

    if (keys[keyMissileLock]) {
        keys[keyMissileLock] = 0;
        nextTarget(currentWeapon);
        if (trackedEnemy >= 0 && netGame) {
            sprintf(s, "Tracking %s", players[trackedEnemy].name);
            displayMessage(s, 0x20000);
        }
    }
    if (trackedEnemy == -1) {
        if (!netGame)
            nextTarget(currentWeapon);
        else
            nearestPlayer();
    }
    if (trackedEnemy >= 0) {
        if (!canTarget(currentWeapon))
            trackedEnemy = -1;
        else if (!netGame) {
            ENEMY *enemy = &enemies[trackedEnemy];
            ENEMYTYPE *type = &enemyTypes[enemy->type];

            markEnemy(enemy, type, 0x97, 0, 17);
        } else
            markPlayer(trackedEnemy, 0x97, 0, 17, 0, 0);
    }
    markGoal();
}

/* The next one after trackedEnemy that the weapon can follow, or -1 */
int nextTarget(int weapon)
{
    int i;

    if (!netGame) {
        for (i = 0; i < enemyCount; i++) {
            trackedEnemy++;
            if (trackedEnemy == enemyCount)
                trackedEnemy = 0;
            if (canTarget(weapon))
                break;
        }
        trackedEnemy = i == enemyCount ? -1 : trackedEnemy;
    } else {
        for (i = 0; i < playerCount; i++) {
            trackedEnemy++;
            if (trackedEnemy == playerCount)
                trackedEnemy = 0;
            if (canTarget(weapon))
                break;
        }
        trackedEnemy = i == playerCount ? -1 : trackedEnemy;
    }
    return trackedEnemy;
}

void nearestPlayer(void)
{
    int i, found = -1;
    float away, nearest = 1 << 26;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            trackedEnemy = i;
            if (canTarget(currentWeapon)) {
                away = distance(ship.at.x, ship.at.y, ship.at.z, remotes[i].at[0], remotes[i].at[1], remotes[i].at[2]);
                if (away < nearest) {
                    nearest = away;
                    found = i;
                }
            }
        }
    trackedEnemy = found;
}

/* Does this weapon follow trackedEnemy? Vipers only what flies, cruise missiles only what is on the ground */
int canTarget(int weapon)
{
    ENEMY *enemy;
    ENEMYTYPE *type;

    if (trackedEnemy == -1)
        return 1;
    if (weapon == AFTERBURNER)
        weapon = weaponBefore;
    switch (weapon) {
    case VIPER:
    case CRUISE_MISSILE:
    case CLUSTER_MISSILE:
    case SUPER_WEAPON:
        if (!netGame) {
            enemy = &enemies[trackedEnemy];
            type = &enemyTypes[enemy->type];
            if (enemy->active && !enemy->cloaked && !type->friendly && enemy->state != 301 && enemy->state != 600 && type->logic != 33
                && isObjectVisible(enemy->at.x, enemy->at.y, enemy->at.z, 0) == 1)
                switch (weapon) {
                case VIPER:
                    if (isFlyingLogic(type->logic))
                        return 1;
                    break;
                case CRUISE_MISSILE:
                    if (isGroundLogic(type->logic))
                        return 1;
                    break;
                case CLUSTER_MISSILE:
                case SUPER_WEAPON:
                    return 1;
                }
            else
                return 0;
        } else if (trackedEnemy != playerNumber && remotes[trackedEnemy].shield > 0
                   && !(players[trackedEnemy].flags & 2) && trackedEnemy >= 0 && trackedEnemy < playerCount)
            return 1;
        break;
    default:
        return 0;
    }
    return 0;
}

/* A mark round the middle of another player's ship: a box or a diamond */
void markPlayer(int player, int color, int bar, int size, int box, int withName)
{
    int sinA, cosA, sinB, cosB, sinC, cosC, m0, m1, m2, m3, m4, m5, m6, m7, m8, middleX, middleY, middleZ, x, y, z;

    if (player != playerNumber && player >= 0) {
        middleX = remotes[player].box.middle.x;
        middleY = remotes[player].box.middle.y;
        middleZ = remotes[player].box.middle.z;
        sinA = sine(remotes[player].at[3]);
        cosA = cosine(remotes[player].at[3]);
        sinB = sine(remotes[player].at[4]);
        cosB = cosine(remotes[player].at[4]);
        sinC = sine(remotes[player].at[5]);
        cosC = cosine(remotes[player].at[5]);
        m0 = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        m1 = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        m2 = fixMul(sinC, cosA);
        m3 = fixMul(sinB, cosA);
        m4 = fixMul(cosB, cosA);
        m5 = -sinA;
        m6 = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        m7 = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        m8 = fixMul(cosC, cosA);
        x = remotes[player].at[0] + fixMul(m0, middleX) + fixMul(m1, middleY) + fixMul(m2, middleZ);
        y = remotes[player].at[1] + fixMul(m3, middleX) + fixMul(m4, middleY) + fixMul(m5, middleZ);
        z = remotes[player].at[2] + fixMul(m6, middleX) + fixMul(m7, middleY) + fixMul(m8, middleZ);
        if (box)
            drawTargetingBox3d(x, y, z, color, bar, remotes[player].shield, 65536, size, withName);
        else
            drawTargetingDiamond3d(x, y, z, color, bar, remotes[player].shield, 65536, size, withName);
    }
}

/* The same for an enemy: a box on the ground, a diamond in the air */
void markEnemy(ENEMY *enemy, ENEMYTYPE *type, int color, int bar, int size)
{
    int atX, atY, atZ;
    VEC middle;

    if (enemy->active && !enemy->cloaked) {
        middle.x = type->middle.x;
        middle.y = type->middle.y;
        middle.z = type->middle.z;
        atX = enemy->at.x + fixMul(enemy->m[0], middle.x) + fixMul(enemy->m[1], middle.y) + fixMul(enemy->m[2], middle.z);
        atY = enemy->at.y + fixMul(enemy->m[3], middle.x) + fixMul(enemy->m[4], middle.y) + fixMul(enemy->m[5], middle.z);
        atZ = enemy->at.z + fixMul(enemy->m[6], middle.x) + fixMul(enemy->m[7], middle.y) + fixMul(enemy->m[8], middle.z);
        if (isGroundLogic(type->logic))
            drawTargetingBox3d(atX, atY, atZ, color, bar, enemy->health, enemy->startHealth, size, 0);
        else
            drawTargetingDiamond3d(atX, atY, atZ, color, bar, enemy->health, enemy->startHealth, size, 0);
    }
}

void drawTargetingBox3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName)
{
    CAMERA camera;
    VEC p;
    int atX, atY, width, height;

    camera.at.x = x;
    camera.at.y = y;
    camera.at.z = z;
    setPlace(&camera);
    p.x = 0;
    p.y = 0;
    p.z = 0;
    p = viewPoint(&p);
    if (p.z > 0 && p.x <= p.z && p.x >= -p.z && p.y <= p.z && p.y >= -p.z) {
        atX = centerX + mulDiv(p.x, scaleX, p.z) >> 16;
        atY = centerY + mulDiv(p.y, scaleY, p.z) >> 16;
        switch (screenHeight) {
        case 200:
            width = size / 2;
            height = size / 2;
            break;
        case 400:
            width = size / 2;
            height = size;
            break;
        case 480:
            width = size;
            height = size;
            break;
        default:
            error("drawTargetingBox3d: illegal graphics mode");
        }
        penColor = 0;
        drawClippedLine(atX - width, atY - height, atX + width, atY - height);
        drawClippedLine(atX - width, atY + height, atX + width, atY + height);
        drawClippedLine(atX - width, atY - height, atX - width, atY + height);
        drawClippedLine(atX + width, atY - height, atX + width, atY + height);
        penColor = color;
        drawClippedLine(atX - width + 1, atY - height + 1, atX + width - 1, atY - height + 1);
        drawClippedLine(atX - width + 1, atY + height - 1, atX + width - 1, atY + height - 1);
        drawClippedLine(atX - width + 1, atY - height + 1, atX - width + 1, atY + height - 1);
        drawClippedLine(atX + width - 1, atY - height + 1, atX + width - 1, atY + height - 1);
        penColor = 0;
        drawClippedLine(atX - width + 2, atY - height + 2, atX + width - 2, atY - height + 2);
        drawClippedLine(atX - width + 2, atY + height - 2, atX + width - 2, atY + height - 2);
        drawClippedLine(atX - width + 2, atY - height + 2, atX - width + 2, atY + height - 2);
        drawClippedLine(atX + width - 2, atY - height + 2, atX + width - 2, atY + height - 2);
        if (withName && netGame && currentGoal >= 0 && currentGoal < playerCount) {
            x = atX - textWidth(players[currentGoal].name) / 2;
            y = atY - height - 10;
            if (x > viewLeft + 3 && x < viewRight - 3 && y > viewTop + 3 && y < viewBottom - 10)
                drawBrightText(players[currentGoal].name, x, y);
        }
        if (bar)
            drawHealthBar(atX - width, atY + height + 2, width * 2, health, full);
    }
}

/* Three lines high: black, and on it as much as is left */
void drawHealthBar(int x, int y, int width, int health, int full)
{
    int i, n, half;

    penColor = 0;
    for (i = 0; i < 3; i++)
        drawClippedLine(x, y + i, x + width, y + i);
    n = mulDiv(health, width, full);
    half = fixMul(0x8000, full);        /* a variable of its own by guess: with it the compiler doesn't inline this */
    if (health >= half)
        penColor = shadeColor(2, 0x6000) & 0xff;
    else if (health >= fixMul(0x4000, full))
        penColor = 0x8f;
    else
        penColor = 0x97;
    for (i = 0; i < 3; i++)
        drawClippedLine(x, y + i, x + n, y + i);
}

void drawTargetingDiamond3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName)
{
    CAMERA camera;
    VEC p;
    int atX, atY, width, height;

    camera.at.x = x;
    camera.at.y = y;
    camera.at.z = z;
    setPlace(&camera);
    p.x = 0;
    p.y = 0;
    p.z = 0;
    p = viewPoint(&p);
    if (p.z > 0 && p.x <= p.z && p.x >= -p.z && p.y <= p.z && p.y >= -p.z) {
        atX = centerX + mulDiv(p.x, scaleX, p.z) >> 16;
        atY = centerY + mulDiv(p.y, scaleY, p.z) >> 16;
        switch (screenHeight) {
        case 200:
            width = size / 2;
            height = size / 2;
            break;
        case 400:
            width = size / 2;
            height = size;
            break;
        case 480:
            width = size;
            height = size;
            break;
        default:
            error("drawTargetingDiamond3d: illegal graphics mode");
        }
        penColor = 0;
        drawClippedLine(atX, atY - height, atX + width, atY);
        drawClippedLine(atX, atY - height, atX - width, atY);
        drawClippedLine(atX, atY + height, atX + width, atY);
        drawClippedLine(atX, atY + height, atX - width, atY);
        penColor = color;
        drawClippedLine(atX, atY - height + 1, atX + width - 1, atY);
        drawClippedLine(atX, atY - height + 1, atX - width + 1, atY);
        drawClippedLine(atX, atY + height - 1, atX + width - 1, atY);
        drawClippedLine(atX, atY + height - 1, atX - width + 1, atY);
        penColor = color;
        drawClippedLine(atX, atY - height + 2, atX + width - 2, atY);
        drawClippedLine(atX, atY - height + 2, atX - width + 2, atY);
        drawClippedLine(atX, atY + height - 2, atX + width - 2, atY);
        drawClippedLine(atX, atY + height - 2, atX - width + 2, atY);
        if (withName && netGame && currentGoal >= 0 && currentGoal < playerCount) {
            x = atX - textWidth(players[currentGoal].name) / 2;
            y = atY - height - 10;
            if (x > viewLeft + 3 && x < viewRight - 3 && y > viewTop + 3 && y < viewBottom - 10)
                drawBrightText(players[currentGoal].name, x, y);
        }
        if (bar)
            drawHealthBar(atX - width, atY + height + 2, width * 2, health, full);
    }
}

void drawTargetBox(int x, int y, int width, int height, int color)
{
    penColor = color;
    drawClippedLine(x - width, y - height, x + width, y - height);
    drawClippedLine(x - width, y + height, x + width, y + height);
    drawClippedLine(x - width, y - height, x - width, y + height);
    drawClippedLine(x + width, y - height, x + width, y + height);
}

void drawTargetDiamond(int x, int y, int width, int height, int color)
{
    penColor = color;
    drawClippedLine(x, y - height, x + width, y);
    drawClippedLine(x, y - height, x - width, y);
    drawClippedLine(x, y + height, x + width, y);
    drawClippedLine(x, y + height, x - width, y);
}

/* A shot from under a wing, the left one and the right one in turn */
void fireMissile(int target, int power, int speed, int weapon, int turnRate)
{
    BODY body;
    int step;

    body = ship;
    step = fixMul(0x200000, frameTime);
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
    newMissile(&body, target, power, weaponTypes[weapon].speed, playerNumber, speed + 1, weapon, turnRate);
}

/* Four missiles, from four corners and each a little to another side */
void fireCluster(int speed)
{
    BODY body;
    int target, power, topSpeed, turnRate, pitch, heading;

    target = trackedEnemy;
    power = weaponTypes[CLUSTER_MISSILE].power;
    topSpeed = fixMul(rand() % 0x2000 + 0xc000, weaponTypes[CLUSTER_MISSILE].speed);
    turnRate = fixMul(rand() % 0x8000 + 0x10000, 0x40000);
    body = ship;
    body.at.x += ship.m[2] / 2;
    body.at.y += ship.m[5] / 2;
    body.at.z += ship.m[8] / 2;
    pitch = body.pitch;
    heading = body.heading;
    SHORT_WAY(body.bank);
    body.at.x += (ship.m[0] + ship.m[1]) / 2;
    body.at.y += (ship.m[3] + ship.m[4]) / 2;
    body.at.z += (ship.m[6] + ship.m[7]) / 2;
    if (abs(body.bank) < 0x4000) {
        body.heading += 0x1000;
        body.pitch -= 0x1000;
    } else {
        body.heading = heading - 0x1000;
        body.pitch = pitch + 0x1000;
    }
    wrapTurn(&body.pitch, &body.heading);
    newMissile(&body, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    body.at.x -= ship.m[0];
    body.at.y -= ship.m[3];
    body.at.z -= ship.m[6];
    if (abs(body.bank) < 0x4000) {
        body.heading = heading - 0x1000;
        body.pitch = pitch - 0x1000;
    } else {
        body.heading = heading + 0x1000;
        body.pitch = pitch + 0x1000;
    }
    wrapTurn(&body.pitch, &body.heading);
    newMissile(&body, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    body.at.x -= ship.m[1];
    body.at.y -= ship.m[4];
    body.at.z -= ship.m[7];
    if (abs(body.bank) < 0x4000) {
        body.heading = heading - 0x1000;
        body.pitch = pitch + 0x1000;
    } else {
        body.heading = heading + 0x1000;
        body.pitch = pitch - 0x1000;
    }
    wrapTurn(&body.pitch, &body.heading);
    newMissile(&body, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    body.at.x += ship.m[0];
    body.at.y += ship.m[3];
    body.at.z += ship.m[6];
    if (abs(body.bank) < 0x4000) {
        body.heading = heading + 0x1000;
        body.pitch = pitch + 0x1000;
    } else {
        body.heading = heading - 0x1000;
        body.pitch = pitch - 0x1000;
    }
    wrapTurn(&body.pitch, &body.heading);
    newMissile(&body, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
}

/* Beyond straight up or down it is the pitch on the other side */
void wrapTurn(int *pitch, int *heading)
{
    if (*pitch > 0x4000) {
        *pitch = 0x8000 - *pitch;
        *heading += 0x8000;
    }
    if (*pitch < -0x4000) {
        *pitch += 0x8000;
        *heading += 0x8000;
    }
}

/* All enemies in a cube are hit */
void hitAround(VEC *at, int distance, int power, int weapon)
{
    ENEMY *enemy;
    int i, x, y, z;
    ENEMYTYPE *type;
    VEC place;

    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (enemy->active && DISTANCE(at->x, enemy->at.x) <= distance && DISTANCE(at->y, enemy->at.y) <= distance
            && DISTANCE(at->z, enemy->at.z) <= distance) {
            type = &enemyTypes[enemy->type];
            x = enemy->at.x;
            y = enemy->at.y;
            z = enemy->at.z;
            place.x = x;
            place.y = y;
            place.z = z;
            damageEnemy(enemy, type, power, weapon, place);
        }
    }
}

/* Everybody is hit */
void fireSmartBomb(void)
{
    VEC at;
    int i;
    ENEMY *enemy;

    for (i = 0; i < enemyCount; i++) {
        enemy = &enemies[i];
        if (enemy->active) {
            at = enemyPlayer(enemy);
            hitEnemies(&at, 65536, 1000);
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
        findPlayerWeapon();
    x = velocity.x;
    y = velocity.y;
    z = velocity.z;
    speed = sqrt(x * x + y * y + z * z);
    from.x = -1;                /* at the ship itself */
    from.y = -1;
    from.z = -1;
    switch (currentWeapon) {
    case SERVO_LASER:
        newPlayerLaser(currentWeapon, speed + weaponTypes[currentWeapon].speed, weaponTypes[currentWeapon].power);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case DISPERSION_CANNON:
        fireSpreads(currentWeapon, speed + weaponTypes[currentWeapon].speed, weaponTypes[currentWeapon].power);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case RAPID_LASER:
        newPlayerLaser(currentWeapon, speed + weaponTypes[currentWeapon].speed, weaponTypes[currentWeapon].power);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case DEAD_ON:
    case MIRV:
        fireMissile(-1, weaponTypes[currentWeapon].power, speed, currentWeapon, 0x40000);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case VIPER:
        fireMissile(trackedEnemy, weaponTypes[currentWeapon].power, speed, currentWeapon, 0x40000);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case AFTERBURNER:
        if (!afterburnerOn) {
            VEC at;

            at.x = -1;
            at.y = -1;
            at.z = -1;
            playSFXPan("blast7.wav", 4, &at);
            afterburnerVoice = playSFXPan("engine4.wav", 5, &at);
            if (afterburnerVoice != -1) {
                afterburnerOn = 1;
                sfxVoices[afterburnerVoice].loopStart = 1;
            }
        }
        if (afterburnerOn) {
            afterburnerVoice = findVoice(0, 5);
            if (afterburnerVoice >= 0) {
                sfxVoices[afterburnerVoice].rate += 200;
                if (sfxVoices[afterburnerVoice].rate > 22050)
                    sfxVoices[afterburnerVoice].rate = 22050;
            }
        }
        break;
    case VALKYRIE:
        fireStraight(currentWeapon, speed + weaponTypes[currentWeapon].speed, weaponTypes[currentWeapon].power);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case CRUISE_MISSILE:
        fireMissile(trackedEnemy, weaponTypes[currentWeapon].power, speed, CRUISE_MISSILE, 0x40000);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case CLUSTER_MISSILE:
        fireCluster(speed);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    case GUIDED_MIRV:                       /* the ship is safe while its pilot flies the missile */
        fireMissile(-1, weaponTypes[currentWeapon].power, speed, currentWeapon, 0x40000);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        shield = 65536;
        addShipEnergy(65536);
        break;
    case FLOATING_MINE: {
        VEC at;
        MINE *mine;

        at.x = ship.at.x;
        at.y = ship.at.y;
        at.z = ship.at.z;
        mine = layMine(playerNumber, 0x100000, weaponTypes[FLOATING_MINE].power, 0x200000);
        if (!mine) {
            playSFXPan("buzz.wav", 4, &at);
            weapons[FLOATING_MINE].ammo++;
        } else {
            playSFXPan(weaponTypes[FLOATING_MINE].sound, 4, &at);
            if (netGame)
                sendMine(mine);
        }
        break;
    }
    case SUPER_WEAPON:
        fireMissile(trackedEnemy, weaponTypes[currentWeapon].power, speed, currentWeapon, 0x40000);
        playSFXPan(weaponTypes[currentWeapon].sound, 1, &from);
        break;
    }
    if (weapon->ammo != -1) {
        if (currentWeapon == AFTERBURNER) {
            weapon->ammo += -4096 / weaponTypes[currentWeapon].rate;
            if (weapon->ammo < 0) {
                currentWeapon = weaponBefore;
                weapon->ammo = 0;
                weapon = &weapons[currentWeapon];
            }
        } else
            weapon->ammo--;
        if (!weapon->ammo) {
            if (weapon->guns > 1) {
                weapon->ammo = -1;
                weapon->guns = 1;
            } else
                findPlayerWeapon();
        }
    }
}

/* A key for a weapon: chooses it, or says that there is nothing left to shoot */
#define WEAPON_KEY(key, weapon, phrase) \
    if (keys[key]) { \
        used = 1; \
        keys[key] = 0; \
        if (weapons[weapon].ammo) \
            currentWeapon = weapon; \
        else \
            sayPhrase(phrase, 0); \
    }

/* The keys that choose weapons and shoot */
void checkWeaponKeys(void)
{
    int used = 0, before;

    if (shield > 0 && frameTime && !typingMessage) {
        before = currentWeapon;
        if (keys[weaponKey] || weaponButton == 1) {
            if (currentWeapon != AFTERBURNER && weapons[AFTERBURNER].ammo > 0) {
                weaponBefore = currentWeapon;
                currentWeapon = AFTERBURNER;
            }
        } else if (currentWeapon == AFTERBURNER)
            currentWeapon = weaponBefore;
        if (currentWeapon == AFTERBURNER && weapons[currentWeapon].ammo <= 0)
            currentWeapon = weaponBefore;
        if (!keys[fireKey] && !fireButton && currentWeapon != AFTERBURNER)
            fireClock = 65536;
        if (keys[fireKey] || fireButton == 1 || currentWeapon == AFTERBURNER) {
            if (demoRecording && fireButton == 1)
                recordDemoKey(fireKey);
            fireClock += frameTime * weaponTypes[currentWeapon].rate;
            if (fireClock > 65536) {
                fireWeapon();
                fireClock -= 65536;
            }
        }
        if (currentWeapon != AFTERBURNER && afterburnerOn) {
            VEC at;

            stopAfterburner();
            at.x = -1;
            at.y = -1;
            at.z = -1;
            playSFXPan("shut-dn7.wav", 4, &at);
        }
        if (!typingMessage && !keys[42] && !keys[54] && !keys[29]) {
            if (keys[keyVulcanCannon]) {
                used = 1;
                keys[keyVulcanCannon] = 0;
                if (weapons[VALKYRIE].ammo)
                    currentWeapon = VALKYRIE;
            }
            WEAPON_KEY(keyDispersionCannon, DISPERSION_CANNON, 30)
            if (keys[keySKL]) {
                used = 1;
                keys[keySKL] = 0;
                if (weapons[SERVO_LASER].ammo)
                    currentWeapon = SERVO_LASER;
            }
            WEAPON_KEY(keyRFL20, RAPID_LASER, 31)
            WEAPON_KEY(keyDOM, DEAD_ON, 32)
            WEAPON_KEY(keyCruiseMissile, CRUISE_MISSILE, 33)
            WEAPON_KEY(keyViperMissile, VIPER, 34)
            WEAPON_KEY(keyClusterMissile, CLUSTER_MISSILE, 35)
            WEAPON_KEY(keyMIRVMissile, MIRV, 36)
            WEAPON_KEY(keyGuidedMIRV, GUIDED_MIRV, 37)
            if (keys[keyCloak] && !invisibleTime && shipEnergy > -(cloakEnergy * 4))
                toggleCloak(1);
            WEAPON_KEY(keyMine, FLOATING_MINE, 38)
            if (keys[keySelectNextWeapon]) {
                used = 1;
                keys[keySelectNextWeapon] = 0;
                selectNextWeapon();
            }
            if (keys[keySelectPrevWeapon]) {
                used = 1;
                keys[keySelectPrevWeapon] = 0;
                selectPrevWeapon();
            }
        }
        if (used && currentWeapon != AFTERBURNER && before != AFTERBURNER)
            showWeaponDisplay();
    }
}

/* The order of the weapons in the cockpit */
void selectNextWeapon(void)
{
    int none = 0;

    do {
        switch (currentWeapon) {
        case SERVO_LASER:
            currentWeapon = RAPID_LASER;
            break;
        case DISPERSION_CANNON:
            currentWeapon = SERVO_LASER;
            break;
        case RAPID_LASER:
            currentWeapon = DEAD_ON;
            break;
        case DEAD_ON:
            currentWeapon = CRUISE_MISSILE;
            break;
        case VIPER:
            currentWeapon = CLUSTER_MISSILE;
            break;
        case VALKYRIE:
            currentWeapon = DISPERSION_CANNON;
            break;
        case CRUISE_MISSILE:
            currentWeapon = VIPER;
            break;
        case CLUSTER_MISSILE:
            currentWeapon = MIRV;
            break;
        case MIRV:
            currentWeapon = GUIDED_MIRV;
            break;
        case GUIDED_MIRV:
            currentWeapon = FLOATING_MINE;
            break;
        case FLOATING_MINE:
            currentWeapon = SUPER_WEAPON;
            break;
        case SUPER_WEAPON:
            currentWeapon = VALKYRIE;
            break;
        default:
            none = 1;
            break;
        }
    } while (!none && (!weapons[currentWeapon].ammo || currentWeapon == AFTERBURNER));
}

void selectPrevWeapon(void)
{
    int none = 0;

    do {
        switch (currentWeapon) {
        case SERVO_LASER:
            currentWeapon = DISPERSION_CANNON;
            break;
        case DISPERSION_CANNON:
            currentWeapon = VALKYRIE;
            break;
        case RAPID_LASER:
            currentWeapon = SERVO_LASER;
            break;
        case DEAD_ON:
            currentWeapon = RAPID_LASER;
            break;
        case VIPER:
            currentWeapon = CRUISE_MISSILE;
            break;
        case VALKYRIE:
            currentWeapon = SUPER_WEAPON;
            break;
        case CRUISE_MISSILE:
            currentWeapon = DEAD_ON;
            break;
        case CLUSTER_MISSILE:
            currentWeapon = VIPER;
            break;
        case MIRV:
            currentWeapon = CLUSTER_MISSILE;
            break;
        case GUIDED_MIRV:
            currentWeapon = MIRV;
            break;
        case FLOATING_MINE:
            currentWeapon = GUIDED_MIRV;
            break;
        case SUPER_WEAPON:
            currentWeapon = FLOATING_MINE;
            break;
        default:
            none = 1;
            break;
        }
    } while (!none && (!weapons[currentWeapon].ammo || currentWeapon == AFTERBURNER));
}

/* Throws something so that it comes down at a place */
BOMB *newFireBall(VEC *from, VEC *to, int hit, int owner, int speed)
{
    float speedY, level;
    int i;
    BOMB *bomb;
    int sinH;
    float x, z, flat, time, y;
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
    flat = sqrt(x * x + z * z);
    level = speed * (1 / 256.0);
    time = flat / level;
    bomb->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    speedY = (y2 - -4096.0f * time * time * 0.5 - y) / time;
    bomb->gravity = -0x100000;
    bomb->vx = level * 256.0;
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
    VEC at;
    int time;
    BODY place;
    int i;

    time = frameTime;
    for (i = 0; i < 64; i++) {
        BOMB *bomb;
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
    int y, i, cosA, angle, b;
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
    int dot2, hit, dot;
    VEC normal, reflected;
    int y;
    VEC at, speed;

    if (levelKind != 1) {
        if (ceilingHeight(part->at.z, part->at.x, part->at.y) < eyeY && ceilingHeight(part->at.z, part->at.x,
            part->at.y) > part->at.y) {
            part->time = 0;
            return;
        }
        y = heightBelow(part->at.z, part->at.x, part->at.y);
        if (y > part->at.y) {
            part->at.y = y;
            normal = groundNormal(part->at.z, part->at.x);
            speed.x = part->speed.x;
            speed.x = -speed.x;
            speed.y = part->speed.y;
            speed.y = -speed.y;
            speed.z = part->speed.z;
            speed.z = -speed.z;
            dot = fixMul(normal.x, speed.x) + fixMul(normal.y, speed.y) + fixMul(normal.z, speed.z);
            dot *= 2;
            reflected.x = fixMul(dot, normal.x) - speed.x;
            reflected.y = fixMul(dot, normal.y) - speed.y;
            reflected.z = fixMul(dot, normal.z) - speed.z;
            part->speed.x = reflected.x;
            part->speed.y = reflected.y;
            part->speed.z = reflected.z;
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
            dot2 = fixMul(normal.x, speed.x) + fixMul(normal.y, speed.y) + fixMul(normal.z, speed.z);
            dot2 *= 2;
            reflected.x = fixMul(dot2, normal.x) - speed.x;
            reflected.y = fixMul(dot2, normal.y) - speed.y;
            reflected.z = fixMul(dot2, normal.z) - speed.z;
            part->speed.x = reflected.x;
            part->speed.y = reflected.y;
            part->speed.z = reflected.z;
        }
    }
}

/* The parts */
void processFlyingPart(void)
{
    int i, *model;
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
            model = partModels[part->model];
            addObjectToWorld(&place, model, 65536);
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
    setTextureDetail(0xffff);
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
    VEC at;
    int i;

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
    setTextureDetail(0xffff);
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

void explodeMissile(VEC *at, int size, int count)
{
    BODY body;
    int i;

    for (i = 0; i < count; i++) {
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
        afterburnerVoice = findVoice(0, 5);
        if (afterburnerVoice >= 0) {
            sfxVoices[afterburnerVoice].used = 0;
            sfxVoices[afterburnerVoice].channel = 0;
            sfxVoices[afterburnerVoice].playing = 0;
        }
        afterburnerOn = 0;
    }
}

/* With the last of the energy only two guns shoot, without any only one */
int gunCount(void)
{
    if (weaponEnergy > 0 && weaponEnergy <= 0x8000)
        return 2;
    if (weaponEnergy > 0 && weaponEnergy > 0x8000)
        return 4;
    return 1;
}

/* For the programmer */
void describeLasers(void)
{
    char s[80];
    int i;
    SHOT *shot;

    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        if (shot->speed && !shot->owner) {
            sprintf(s, "Laser %d : X=%x,  Y=%x,  Z=%x", i, shot->at.x, shot->at.y, shot->at.z);
            drawText(s, 0, debugTextY);
            debugTextY += 7;
        }
    }
}

/* Is a missile of somebody else after this player? */
int findMissileAt(int player, int *number)
{
    int i, found = 0;
    MISSILE *missile;

    for (i = 0; i < 16; i++) {
        missile = &missiles[i];
        if (missile->speed && missile->target == player && missile->owner != player) {
            *number = i;
            found = 1;
            break;
        }
    }
    return found;
}

void toggleCloak(int on)
{
    VEC at;

    if (playerCount > 1) {
        at.x = ship.at.x;
        at.y = ship.at.y;
        at.z = ship.at.z;
    } else {
        at.x = -1;
        at.y = -1;
        at.z = -1;
    }
    if (!on) {
        invisibleTime = 0;
        playSFXPan("uncloak2.wav", 4, &at);
        displayMessage("Uncloaking", 65536);
        if (netGame) {
            infoClock += 0x50000;
            sendCloak(invisibleTime, &at);
        }
    } else {
        invisibleTime = 1;
        playSFXPan(weaponTypes[CLOAK].sound, 4, &at);
        displayMessage("Cloaking", 65536);
        if (netGame) {
            infoClock += 0x50000;
            sendCloak(invisibleTime, &at);
        }
    }
}

/* The cloak takes energy; it ends without any, or with its key */
void runCloak(void)
{
    int over;

    if (invisibleTime) {
        cloakEnergy = -fixMul(2048, frameTime);
        addShipEnergy(cloakEnergy);
        over = shipEnergy <= 0 || !keys[keyCloak];
        if (over)
            toggleCloak(0);
    }
}

/* Loads all pictures again, after another graphics mode was chosen */
void reloadWeaponPictures(void)
{
    int i;
    GROUNDTEXTURE texture;

    for (i = 0; i < 32; i++)
        if (shotModels[i])
            loadModelTextures(shotModels[i]);
    loadModelTextures(muzzleModels[0]);
    loadModelTextures(muzzleModels[1]);
    loadModelTextures(muzzleModels[2]);
    loadModelTextures(fireballModel);
    for (i = 0; i < 4; i++)
        loadModelTextures(partModels[i]);
    loadModelTextures(mineModel);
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
}
