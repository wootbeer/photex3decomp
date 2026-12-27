#include "game.h"

/* A trail of light between two places; it is seen from the time begins until the time end */
typedef struct { VEC from, to; int pitch, heading, size, time, begins, end; } BEACON;
/* A floating mine: once something came near it is awake, and explodes at whoever is near then */
typedef struct { int used; VEC at; int pitch, heading, distance, owner, power, lifeTime, time, awake; } MINE;
typedef struct { int time; VEC at; int model; } FLASH;

/* The weapons the program names */
enum { SERVO_LASER = 1, DISPERSION_CANNON, RAPID_LASER, ENEMY_MISSILE = 17, DEAD_ON, VIPER, AFTERBURNER = 22, VALKYRIE,
       CRUISE_MISSILE, CLUSTER_MISSILE, MIRV, GUIDED_MIRV, FLOATING_MINE, CLOAK, SUPER_WEAPON };

extern int debugTextY, speedForward, infoClock, liveEnemyCount;
extern ENEMY *liveEnemies[];
VEC playerPlace(int player);
MINE *layMine(int owner, int distance, int power, int lifeTime), *addMine(int x, int y, int z, int owner, int distance, int power, int lifeTime);
void burstMirv(TRAIL *p), burstGuidedMirv(TRAIL *p), superWeaponHits(TRAIL *p), burstMissile(TRAIL *p), drawMissiles(void);
void aimMissile(TRAIL *p, int *heading, int *pitch), steerMissile(TRAIL *p, int heading, int pitch);
void moveCruiseMissile(TRAIL *p, int heading, int pitch, int n);
void addBeacon(VEC *from, VEC *to, int end, int begins, int size), wrapTurn(int *pitch, int *heading);
void hitAround(VEC *at, int distance, int power, int weapon), fireCluster(int speed), nearestPlayer(void);
int nextTarget(int weapon);
void fireSpread(int x, int y, int z, int pitch, int bank, int heading, int kind, int speed, int power, int owner);
void drawTargetingBox3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName);
void drawTargetingDiamond3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName);
void drawHealthBar(int x, int y, int width, int health, int full), toggleCloak(int on);
void selectNextWeapon(void), selectPrevWeapon(void), showWeaponDisplay(void);

BEACON beacons[100];
int afterburnerVoice;
TRAIL missiles[16];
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
int *partModels[4];
BLAST explosions[16];
int currentWeapon;

int nextBeacon = 0, trackedEnemy = -1;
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
        beacons[i].end = 0;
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
            loadTexturesOfModel(partModels[i]);
    for (i = 0; i < 100; i++)
        beacons[i].end = 0;
    for (i = 0; i < 100; i++)
        mines[i].used = 0;
}

/* Fires: the player's shots are in the first half of the list, all others in the second */
SHOT *newLaser(BODY *from, int power, int speed, int owner, int model)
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
    p->turn[0] = from->pitch;
    p->turn[1] = from->bank;
    p->turn[2] = from->heading;
    p->m[0] = from->m[0];
    p->m[1] = from->m[1];
    p->m[2] = from->m[2];
    p->m[3] = from->m[3];
    p->m[4] = from->m[4];
    p->m[5] = from->m[5];
    p->m[6] = from->m[6];
    p->m[7] = from->m[7];
    p->m[8] = from->m[8];
    p->power = power;
    p->lifeTime = 0x20000;
    p->speed = speed;
    p->owner = owner;
    if (!owner && !netGame)
        p->mustDraw = 1;
    else
        p->mustDraw = 0;
    if (owner == playerNumber && netGame)
        p->mustDraw = 1;
    p->model = model;
    p->heard = 0;
    p->lastDistance = 0x7fffffff;
    return p;
}

/* Draws something that was shot, and lets it be heard when it passes by */
void drawLaser(SHOT *s)
{
    BODY p;
    int n, model;

    if ((s->owner != 2 || playerCount != 1) && s->owner != playerNumber && !s->heard) {
        n = distance(eyeX, eyeY, eyeZ, s->at.x, s->at.y, s->at.z) / 65536.0;
        if (n < s->lastDistance && n < 16) {
            VEC at;

            at.x = s->at.x;
            at.y = s->at.y;
            at.z = s->at.z;
            if (s->model == ENEMY_MISSILE)
                playSFXPan("missile.wav", 4, &at);
            else if (!strcmp(weaponTypes[s->model].sound, ""))
                playSFXPan("whiz3.wav", 2, &at);
            else
                playSFXPan(weaponTypes[s->model].sound, 2, &at);
            s->heard = 1;
        }
        s->lastDistance = n;
    }
    p.at.x = s->at.x;
    p.at.y = s->at.y;
    p.at.z = s->at.z;
    p.pitch = s->turn[0];
    p.bank = s->turn[1];
    p.heading = s->turn[2];
    model = s->model;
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
        p.pitch = cameraPitch;
        p.bank = 0;
        p.heading = cameraHeading;
        addObjectToWorld(&p, shotModels[model], 65536);
        break;
    case VALKYRIE:
        cannonModel++;
        if (cannonModel >= 3)
            cannonModel = 0;
        addObjectToWorld(&p, muzzleModels[cannonModel], 65536);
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
                    if (s->owner == playerNumber) {
                        if (checkPlayerHit(&at, s->power, s->owner)) {
                            s->speed = 0;
                            continue;
                        }
                        if (hitEnemies(&at, s->power, s->model)) {
                            s->speed = 0;
                            continue;
                        }
                    }
                } else if (!s->owner) {
                    if (hitCarriedEnemy(&at, s->power, s->model)) {
                        s->speed = 0;
                        shotHitsEnemy(s, lastHitEnemy, lastHitType);
                        continue;
                    }
                    if (hitEnemies(&at, s->power, s->model)) {
                        s->speed = 0;
                        shotHitsEnemy(s, lastHitEnemy, lastHitType);
                        continue;
                    }
                } else {
                    if (hitCarriedEnemy(&at, s->power, s->model)) {
                        s->speed = 0;
                        shotHitsEnemy(s, lastHitEnemy, lastHitType);
                        continue;
                    }
                    if (shipHitBy(&at, s->power)) {
                        s->speed = 0;
                        continue;
                    }
                }
                s->last.x = s->at.x;
                s->last.y = s->at.y;
                s->last.z = s->at.z;
                x = s->at.x += fixMul(speed, fixMul(s->m[2], frameTime / 8));
                y = s->at.y += fixMul(speed, fixMul(s->m[5], frameTime / 8));
                z = s->at.z += fixMul(speed, fixMul(s->m[8], frameTime / 8));
                if (!s->mustDraw && (heightBelow(z, x, y) > y || ceilingHeight(z, x, y) < y)) {
                    s->speed = 0;
                    if (!s->power)
                        break;
                    if (s->model == ENEMY_MISSILE) {
                        BODY p;

                        p.at.x = at.x;
                        p.at.y = at.y;
                        p.at.z = at.z;
                        shotHitsLamp(z, x, y, s->last.z, s->last.x, s->last.y);
                        newExplosion(&p.at, 65536, 0, 1);
                    } else if (shotHitsLamp(z, x, y, s->last.z, s->last.x, s->last.y)) {
                        BODY p;

                        p.at.x = at.x;
                        p.at.y = at.y;
                        p.at.z = at.z;
                        newExplosion(&p.at, 65536, 1, 1);
                    } else if (s->model == VALKYRIE)
                        addHitSparks(s, 20);
                    else
                        explodeSmall(&at, 65536);
                    if (s->owner == playerNumber)
                        hitQuakes(z, x, y, s->model);
                }
            }
    }
    for (i = 0; i < 256; i++) {
        s = &shots[i];
        if (s->speed || s->mustDraw) {
            drawLaser(s);
            if (!(shotLightCount++ & 3)) {
                at.x = s->at.x;
                at.y = s->at.y;
                at.z = s->at.z;
                addLight(&at, 0x169f6, 0x3fff);
            }
            s->lifeTime -= frameTime;
            if (s->lifeTime < 0)
                s->speed = 0;
            s->mustDraw = 0;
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
        explosions[slot].at.y = heightBelow(p->z, p->x, p->y);
        explosions[slot].size = size * 2;
        n = rand() * 8 / RAND_MAX + 2;
        if (partsFlag == 2)
            n += n;
        if (flags)
            for (i = 0; i < n; i++)
                newFlyingPart(p, 0);
    } else {
        explosions[slot].at.y = p->y;
        explosions[slot].size = size;
        n = rand() * 8 / RAND_MAX + 2;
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
    TEXTURENAME texture;
    CAMERA camera;
    VEC v;
    SCALE light;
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
    setTextureDetail(0xffff);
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
    TEXTURENAME texture;
    CAMERA camera;
    VEC v;
    SCALE light;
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
    setTextureDetail(0xffff);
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
    TEXTURENAME texture;
    CAMERA camera;
    VEC v;
    SCALE light;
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
    setTextureDetail(0xffff);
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
    switch (p->kind) {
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

/* The explosions go on, and throw less and less light */
void processExplosion(void)
{
    int tmp;
    BLAST *p;
    VEC at;
    int i, light;

    for (i = 0; i < 16; i++) {
        tmp = &explosions[i];
        p = tmp;
        if (p->end > 0) {
            at.x = p->at.x;
            at.y = p->at.y;
            at.z = p->at.z;
            p->time += fixMul(frameTime, p->speed);
            if (p->time > p->end)
                p->end = 0;
            else {
                light = mulDiv(p->end - p->time, 65536, p->end);
                addDrawing(drawExplosion, p, &at, p->size);
                addLight(&at, 0x169f6, light);
            }
        }
    }
}

/* A missile leaves */
TRAIL *newMissile(BODY *from, int target, int power, int topSpeed, int owner, int speed, int weapon, int turnRate)
{
    VEC at;
    TRAIL *p;
    int i, found;

    found = 0;
    for (i = 0; i < 16; i++)
        if (!missiles[i].speed) {
            found = i;
            break;
        }
    p = &missiles[found];
    p->weapon = weapon;
    p->at.x = from->at.x;
    p->at.y = from->at.y;
    p->at.z = from->at.z;
    p->turn[0] = from->pitch;
    p->turn[1] = from->bank;
    p->turn[2] = from->heading;
    p->power = power;
    p->lifeTime = 0x60000;
    if (weapon == CRUISE_MISSILE)
        p->lifeTime = 0xa0000;
    p->clock = 0;
    p->turnRate = turnRate;
    p->speed = speed;
    p->topSpeed = topSpeed;
    p->owner = owner;
    p->target = target;
    p->smokeClock = 0x3000;
    p->smokeAt.x = p->at.x;
    p->smokeAt.y = p->at.y;
    p->smokeAt.z = p->at.z;
    if (owner != playerNumber) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        playSFXPan(weaponTypes[weapon].sound, 2, &at);
    }
    if (netGame && owner == playerNumber)
        sendMissile(p);
    return p;
}

/* The guided missiles fly, in four small steps */
void processMissile(void)
{
    TRAIL *p;
    int i, j, heading, pitch;

    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        if (p->speed)
            for (j = 0; j < 4; j++) {
                if (!p->speed)
                    break;
                if (p->weapon == MIRV) {
                    burstMirv(p);
                    if (!p->speed)
                        break;
                } else if (p->weapon == GUIDED_MIRV) {
                    burstGuidedMirv(p);
                    if (!p->speed)
                        break;
                } else if (p->weapon == SUPER_WEAPON) {
                    superWeaponHits(p);
                    if (!p->speed)
                        break;
                }
                /* It loses whoever can't be seen any more */
                if (p->target >= 0) {
                    if (!netGame) {
                        if (!p->owner) {
                            if (enemies[p->target].cloaked)
                                p->target = -1;
                        } else if (invisibleTime)
                            p->target = -1;
                    } else if (players[p->target].flags & 2)
                        p->target = -1;
                }
                aimMissile(p, &heading, &pitch);
                if (p->weapon == CRUISE_MISSILE)
                    moveCruiseMissile(p, heading, pitch, i);
                else
                    steerMissile(p, heading, pitch);
                if (missileHits(p) && netGame)
                    sendMissileGone(i);
                else if (missileHitsGround(p) && netGame)
                    sendMissileGone(i);
            }
    }
    drawMissiles();
}

/* A MIRV after its first second: ten Dead Ons in all directions */
void burstMirv(TRAIL *p)
{
    BODY from;
    VEC at;
    int i;

    if (p->clock > 65536 && frameTime > 0) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        addBall(&at);
        for (i = 0; i < 10; i++) {
            from.at.x = p->at.x;
            from.at.y = p->at.y;
            from.at.z = p->at.z;
            from.pitch = rand() % 0x8000 - 0x4000;
            from.heading = rand() & 0xffff;
            from.bank = 0;
            newMissile(&from, -1, p->power, p->topSpeed, p->owner, p->speed / 2, DEAD_ON, 0);
        }
        p->speed = 0;
        hitAround(&at, 0x200000, 0x8000, MIRV);
        if (netGame)
            damagePlayers(&at, 0x200000, p->owner, 0x8000);
    }
}

/* It damages everything it passes */
void superWeaponHits(TRAIL *p)
{
    VEC at;
    int power;

    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    power = p->power / 4;
    hitAround(&at, 0x100000, power, SUPER_WEAPON);
    if (netGame)
        damagePlayers(&at, 0x100000, playerNumber, power);
}

/* A Viper for everybody there is, and Dead Ons so that it is eight */
void burstGuidedMirv(TRAIL *p)
{
    BODY from;
    VEC at;
    int count, j, n, i;

    if (p->clock > 65536 && frameTime > 0) {
        at.x = p->at.x;
        at.y = p->at.y;
        at.z = p->at.z;
        addBall(&at);
        from.at.x = p->at.x;
        from.at.y = p->at.y;
        from.at.z = p->at.z;
        if (netGame)
            count = playerCount;
        else
            count = liveEnemyCount;
        for (i = 0; i < count; i++) {
            if (!netGame) {
                n = nextMirvTarget;
                for (j = 0; enemyCount > j; j++) {
                    if (enemies[n].alive && enemies[n].state != 301)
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
            newMissile(&from, n, p->power, p->topSpeed, p->owner, p->speed / 2, VIPER, 0x30000);
        }
        for (i = 0; i < 8 - count; i++) {
            from.at.x = p->at.x;
            from.at.y = p->at.y;
            from.at.z = p->at.z;
            from.pitch = rand() % 0x8000 - 0x4000;
            from.heading = rand() & 0xffff;
            from.bank = 0;
            newMissile(&from, -1, p->power, p->topSpeed, p->owner, p->speed / 2, DEAD_ON, 0);
        }
        p->speed = 0;
    }
}

/* Where the missile has to look to see its target */
void aimMissile(TRAIL *p, int *heading, int *pitch)
{
    VEC to;
    ENEMY *e;
    double dx, dy, dz;

    if (p->target == -1) {
        *heading = p->turn[2];
        *pitch = p->turn[0];
        return;
    }
    if (!netGame) {
        if (!p->owner) {
            e = &enemies[p->target];
            if (e->health <= 0) {
                p->target = -1;
                *heading = p->turn[2];
                *pitch = p->turn[0];
                return;
            }
            to = enemyPlayer(e);
        } else {
            to.x = prey.at.x;
            to.y = prey.at.y;
            to.z = prey.at.z;
        }
    } else
        to = playerPlace(p->target);
    dx = DELTA(to.x, p->at.x);
    dz = DELTA(to.z, p->at.z);
    *heading = atan2(dx, dz) / PI * 32768.0;
    dy = DELTA(to.y, p->at.y);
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
void moveCruiseMissile(TRAIL *p, int heading, int pitch, int n)
{
    int x;
    int hitGround, hitCeiling;
    ENEMY *e;
    ENEMYTYPE *t;
    int speed, rate, dPitch, dHeading, sinH, cosH, sinP, cosP, half, ground, ceiling, fx, fy, fz;

    hitGround = 0;
    hitCeiling = 0;

    e = &enemies[p->target];
    t = &enemyTypes[e->type];
    speed = p->speed + fixMul(0x100000, frameTime);
    if (p->clock < 65536)
        rate = fixMul(mulDiv(p->clock, 65536, 65536), p->turnRate);
    else if (p->clock > 0x30000) {
        p->turn[0] = pitch;
        p->turn[2] = heading;
        rate = 0;
    } else
        rate = p->turnRate;
    p->topSpeed = weaponTypes[p->weapon].speed;
    if (speed > p->topSpeed)
        speed = p->topSpeed;
    p->speed = speed;
    dPitch = pitch - p->turn[0];
    dHeading = heading - p->turn[2] << 16 >> 16;
    SHORT_WAY(dHeading);
    p->turn[0] += fixMul(dPitch, fixMul(rate, frameTime / 4));
    p->turn[2] += fixMul(dHeading, fixMul(rate, frameTime / 4));
    sinH = sine(p->turn[2]);
    cosH = cosine(p->turn[2]);
    sinP = sine(p->turn[0]);
    cosP = cosine(p->turn[0]);
    fx = fixMul(sinH, cosP);
    fy = -sinP;
    fz = fixMul(cosH, cosP);
    p->last.x = p->at.x;
    p->last.y = p->at.y;
    p->last.z = p->at.z;
    p->at.x += fixMul(speed, fixMul(fx, frameTime / 4));
    p->at.y += fixMul(speed, fixMul(fy, frameTime / 4));
    p->at.z += fixMul(speed, fixMul(fz, frameTime / 4));
    ground = heightBelow(p->at.z, p->at.x, p->at.y);
    half = t->modelRadius / 2;
    if (p->at.y < ground + half) {
        hitGround = 1;
        p->at.y = ground + half;
    }
    ceiling = ceilingHeight(p->at.z, p->at.x, p->at.y) - half;
    if (p->at.y > ceiling) {
        hitCeiling = 1;
        p->at.y = ceiling;
    }
    if (abs(fy) > 64000 && (hitGround || hitCeiling)) {
        BODY o;
        VEC from;
        HIT hit;

        o.at.x = p->at.x;
        if (hitGround)
            o.at.y = heightBelow(p->at.z, p->at.x, p->at.y);
        else
            o.at.y = ceilingHeight(p->at.z, p->at.x, p->at.y);
        o.at.z = p->at.z;
        x = o.at.x;
        from.x = x;
        from.y = o.at.y;
        from.z = o.at.z;
        p->speed = 0;
        newExplosion(&o.at, 65536, 1, 1);
        explodeMissile(&o.at, 65536, 3);
        if (!lineHits(p->at.x, p->at.y, p->at.z, e->at.x, e->at.y, e->at.z, 251, &hit))
            hitAround(&from, 0x100000, p->power, CRUISE_MISSILE);
        if (netGame)
            sendMissileGone(n);
    }
}

/* Turns to the target, slowly in the first second, and flies on */
void steerMissile(TRAIL *p, int heading, int pitch)
{
    int rate, dHeading, dPitch, sinH, cosH, sinP, cosP;
    VEC dir;

    p->speed += fixMul(0x100000, frameTime);
    if (p->speed > p->topSpeed)
        p->speed = p->topSpeed;
    dPitch = pitch - p->turn[0];
    dHeading = heading - p->turn[2] << 16 >> 16;
    SHORT_WAY(dHeading);
    if (p->clock < 65536)
        rate = fixMul(mulDiv(p->clock, 65536, 65536), p->turnRate);
    else if (p->clock > 0x18000) {
        p->turn[0] = pitch;
        p->turn[2] = heading;
        rate = 0;
    } else
        rate = p->turnRate;
    p->turn[0] += fixMul(dPitch, fixMul(rate, frameTime / 4));
    p->turn[2] += fixMul(dHeading, fixMul(rate, frameTime / 4));
    sinH = sine(p->turn[2]);
    cosH = cosine(p->turn[2]);
    sinP = sine(p->turn[0]);
    cosP = cosine(p->turn[0]);
    dir.x = fixMul(sinH, cosP);
    dir.y = -sinP;
    dir.z = fixMul(cosH, cosP);
    p->last.x = p->at.x;
    p->last.y = p->at.y;
    p->last.z = p->at.z;
    p->at.x += fixMul(p->speed, fixMul(dir.x, frameTime / 4));
    p->at.y += fixMul(p->speed, fixMul(dir.y, frameTime / 4));
    p->at.z += fixMul(p->speed, fixMul(dir.z, frameTime / 4));
}

/* Is it in the ground, or above the ceiling? */
int missileHitsGround(TRAIL *p)
{
    BODY o;

    if (heightBelow(p->at.z, p->at.x, p->at.y) <= p->at.y && ceilingHeight(p->at.z, p->at.x, p->at.y) >= p->at.y)
        return 0;
    burstMissile(p);
    o.at.x = p->at.x;
    o.at.y = p->at.y;
    o.at.z = p->at.z;
    p->speed = 0;
    if (shotHitsLamp(p->at.z, p->at.x, p->at.y, p->last.z, p->last.x, p->last.y))
        newExplosion(&o.at, 65536, 1, 1);
    else {
        newExplosion(&o.at, 65536, 1, 1);
        explodeMissile(&o.at, 65536, 3);
    }
    if (p->owner == playerNumber)
        hitQuakes(p->at.z, p->at.x, p->at.y, p->weapon);
    if (p->target == playerNumber) {
        p->target = -1;
        warnMissileLock();
    }
    return 1;
}

/* A MIRV that hits something bursts at once, a little before the place */
void burstMissile(TRAIL *p)
{
    HIT hit;

    if (p->weapon >= MIRV && p->weapon <= GUIDED_MIRV) {
        if (lineHits(p->last.x, p->last.y, p->last.z, p->at.x, p->at.y, p->at.z, 251, &hit)) {
            p->at.x = hit.normal.x + hit.at.x;
            p->at.y = hit.normal.y + hit.at.y;
            p->at.z = hit.normal.z + hit.at.z;
        }
        p->clock = 0x1fffff;
        if (p->weapon == MIRV)
            burstMirv(p);
        else
            burstGuidedMirv(p);
    }
}

int missileHits(TRAIL *p)
{
    VEC at;
    int hit = 0;

    at.x = p->at.x;
    at.y = p->at.y;
    at.z = p->at.z;
    if (netGame) {
        if (checkPlayerHit(&at, p->power, p->owner)) {
            p->speed = 0;
            hit = 1;
        }
        if (hitEnemies(&at, p->power, p->weapon)) {
            p->speed = 0;
            hit = 1;
        }
    } else if (!p->owner) {
        if (hitCarriedEnemy(&at, p->power, p->weapon) || hitEnemies(&at, p->power, p->weapon)) {
            p->speed = 0;
            hit = 1;
        }
    } else if (hitCarriedEnemy(&at, p->power, p->weapon) || shipHitBy(&at, p->power)) {
        p->speed = 0;
        hit = 1;
    }
    if (hit) {
        burstMissile(p);
        if (p->target == playerNumber) {
            p->target = -1;
            warnMissileLock();
        }
    }
    return hit;
}

void drawMissiles(void)
{
    TRAIL *p;
    int i;
    BODY shape;

    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        if (p->speed) {
            shape.at.x = p->at.x;
            shape.at.y = p->at.y;
            shape.at.z = p->at.z;
            shape.pitch = p->turn[0];
            shape.bank = p->turn[1];
            shape.heading = p->turn[2];
            addObjectToWorld(&shape, shotModels[p->weapon], 65536);
            if (p->lifeTime < p->clock)
                p->speed = 0;
            else
                p->clock += frameTime;
            p->smokeClock -= frameTime;
            if (p->smokeClock < 0)
                switch (p->weapon) {
                case DEAD_ON:
                case MIRV:
                case GUIDED_MIRV:
                    p->smokeClock += 0x1000;
                    addMissileFlame(p, 25);
                    break;
                case VIPER:
                case CRUISE_MISSILE:
                case CLUSTER_MISSILE: {
                    VEC from, to;

                    from.x = p->smokeAt.x;
                    from.y = p->smokeAt.y;
                    from.z = p->smokeAt.z;
                    to.x = p->at.x;
                    to.y = p->at.y;
                    to.z = p->at.z;
                    addBeacon(&from, &to, 0x20000, 0x2000, 25000);
                    p->smokeAt.x = p->at.x;
                    p->smokeAt.y = p->at.y;
                    p->smokeAt.z = p->at.z;
                    break;
                }
                case SUPER_WEAPON:
                    p->smokeClock += 0x1000;
                    addMissileBall(p);
                    break;
                }
        }
    }
}

void addBeacon(VEC *from, VEC *to, int end, int begins, int size)
{
    BEACON *p;
    double dx, dy, dz;
    int n;

    n = nextBeacon++;
    if (nextBeacon >= 100)
        nextBeacon = 0;
    p = &beacons[n];
    p->end = end;
    p->begins = begins;
    p->size = size;
    p->from = *from;
    p->to = *to;
    p->time = 0;
    dx = DELTA(to->x, from->x);
    dz = DELTA(to->z, from->z);
    p->heading = atan2(dx, dz) / PI * 32768.0;
    dy = DELTA(to->y, from->y);
    p->pitch = -atan2(dy, sqrt(dx * dx + dz * dz)) / PI * 32768.0;
    wrapTurn(&p->pitch, &p->heading);
}

/* Three long faces between the two places, thinner and thinner */
void drawBeacon(BEACON *p)
{
    int tmp;
    FACE face;
    TEXTURENAME texture;
    CAMERA camera;
    VEC v;
    int n, length, width, height;

    if (p->end > 0) {
        n = mulDiv(p->end - p->time, 65536, p->end);
        tmp = distance(p->from.x, p->from.y, p->from.z, p->to.x, p->to.y, p->to.z);
        length = fixMul(tmp, 66191);
        camera.at.x = p->from.x;
        camera.at.y = p->from.y;
        camera.at.z = p->from.z;
        setPlace(&camera);
        pushTurnedMatrix(p->pitch, 0, p->heading, 0, 0, 0);
        width = fixMul(p->size, n);
        height = fixMul(width, 56755);
        texture.id = 0;
        sprintf(texture.name, "puff4.raw");
        setTex(&texture);
        setTextureDetail(0xffff);
        v.x = 0;
        v.y = height;
        v.z = 0;
        worldToView(0, &v);
        v.x = width;
        v.y = -height;
        v.z = 0;
        worldToView(1, &v);
        v.x = -width;
        v.y = -height;
        v.z = 0;
        worldToView(2, &v);
        v.x = 0;
        v.y = height;
        v.z = length;
        worldToView(3, &v);
        v.x = width;
        v.y = -height;
        v.z = length;
        worldToView(4, &v);
        v.x = -width;
        v.y = -height;
        v.z = length;
        worldToView(5, &v);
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

void moveBeacons(void)
{
    BEACON *p;
    int i;
    VEC at;

    for (i = 0; i < 100; i++) {
        p = &beacons[i];
        if (p->end > 0) {
            p->time += frameTime;
            if (p->time > p->end)
                p->end = 0;
            else {
                at.x = p->to.x;
                at.y = p->to.y;
                at.z = p->to.z;
                if (p->time > p->begins)
                    addDrawing(drawBeacon, p, &at, 65536);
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
    MINE *p;

    for (i = 0; i < 100; i++)
        if (!mines[i].used)
            break;
    if (i == 100)
        return 0;
    p = &mines[i];
    p->used = 1;
    p->at.x = x;
    p->at.y = y;
    p->at.z = z;
    p->pitch = 0;
    p->heading = 0;
    p->owner = owner;
    p->distance = distance;
    p->power = power;
    p->lifeTime = lifeTime;
    p->time = 0;
    p->awake = 0;
    return p;
}

/* Mines wait until the ship has left them, then turn and wait for it to come back */
void moveMines(void)
{
    int z;
    int i, j, d, n;
    MINE *p;
    BODY shape;

    for (i = 0; i < 100; i++) {
        p = &mines[i];
        if (p->used) {
            shape.at.x = p->at.x;
            shape.at.y = p->at.y;
            z = p->at.z;
            shape.at.z = z;
            shape.pitch = p->pitch;
            shape.bank = 0;
            shape.heading = p->heading;
            addObjectToWorld(&shape, mineModel, mineBox.size);
            if (p->awake) {
                p->pitch += fixMul(0x4000, frameTime);
                p->heading += fixMul(0x2000, frameTime);
            } else if (!isNear(p, ship.at.x, ship.at.y, ship.at.z, &d))
                p->awake = 1;
            if (p->awake && isNear(p, ship.at.x, ship.at.y, ship.at.z, &d)) {
                VEC at;

                n = mulDiv(abs(p->distance - d), 65536, p->distance);
                if (n < 0x4000)
                    n = 0x4000;
                n = fixMul(n, p->power);
                at.x = p->at.x;
                at.y = p->at.y;
                at.z = p->at.z;
                hitAround(&at, 0x200000, p->power, MIRV);
                if (netGame) {
                    struct { int kind, damage, player; } packet;

                    packet.kind = 6;
                    packet.damage = n;
                    packet.player = p->owner;
                    receiveHit(&packet);
                    damagePlayers(&at, 0x200000, p->owner, p->power);
                    sendMineGone(i);
                } else
                    hitShip(n);
                p->used = 0;
            }
            for (j = 0; j < liveEnemyCount; j++) {
                ENEMY *e = liveEnemies[j];
                ENEMYTYPE *t = &enemyTypes[e->type];

                if (isNear(p, e->at.x, e->at.y, e->at.z, &d)) {
                    VEC at;

                    n = mulDiv(abs(p->distance - d), 65536, p->distance);
                    if (n < 0x4000)
                        n = 0x4000;
                    at.x = e->at.x;
                    at.y = e->at.y;
                    at.z = e->at.z;
                    damageEnemy(e, t, fixMul(n, p->power), 1000, at);
                    p->used = 0;
                }
            }
            if (!p->used)
                newExplosion(&shape.at, 100000, 1, 1);
            p->time += frameTime;
            if (p->time > p->lifeTime) {
                BODY smoke;

                smoke.at.x = p->at.x;
                smoke.at.y = p->at.y;
                smoke.at.z = p->at.z;
                newSmoke(&smoke.at, 65536);
                p->lifeTime = 0;
                p->used = 0;
            }
        }
    }
}

int isNear(MINE *p, int x, int y, int z, int *d)
{
    if (DISTANCE(p->at.x, x) < p->distance && DISTANCE(p->at.y, y) < p->distance
        && DISTANCE(p->at.z, z) < p->distance) {
        *d = distance(p->at.x, p->at.y, p->at.z, x, y, z);
        return 1;
    }
    return 0;
}

/* How much light a piece of the tunnel gets from shots and explosions */
int tunnelShotLight(int n)
{
    SHOT *shot;
    SHOT *p;
    BLAST *q;
    int from = n << 20, i, light = 0, to = (n + 1) << 20;

    for (i = 0; i < 256; i++) {
        shot = &shots[i];
        p = shot;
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

int allShotLight(VEC *at)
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
    int d, guns;

    COPY_BODY(shot, ship);
    d = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(d, ship.m[2]);
        shot.at.y -= fixMul(d, ship.m[5]);
        shot.at.z -= fixMul(d, ship.m[8]);
    } else {
        shot.at.x -= fixMul(d / 2, ship.m[2]);
        shot.at.y -= fixMul(d / 2, ship.m[5]);
        shot.at.z -= fixMul(d / 2, ship.m[8]);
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
        addFuel(-256);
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
        addFuel(-512);
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

/* Another player's guns do the same */
void netFireStraight(BODY *p, int power, int speed, int owner, int kind, int guns, int wing)
{
    int d;

    d = fixMul(speed, frameTime);       /* the program computes it too, and doesn't use it */
    if (kind != VALKYRIE) {
        p->at.x += p->m[2] / 2;
        p->at.y += p->m[5] / 2;
        p->at.z += p->m[8] / 2;
    }
    if (guns == 1) {
        if (wing) {
            p->at.x += p->m[0] * 3 / 4 - p->m[1] / 2;
            p->at.y += p->m[3] * 3 / 4 - p->m[4] / 2;
            p->at.z += p->m[6] * 3 / 4 - p->m[7] / 2;
        } else {
            p->at.x -= p->m[0] * 3 / 4 + p->m[1] / 2;
            p->at.y -= p->m[3] * 3 / 4 + p->m[4] / 2;
            p->at.z -= p->m[6] * 3 / 4 + p->m[7] / 2;
        }
        newLaser(p, power, speed, owner, kind);
    } else if (guns == 2) {
        p->at.x -= p->m[1] / 2;
        p->at.y -= p->m[4] / 2;
        p->at.z -= p->m[7] / 2;
        p->at.x += p->m[0] / 2;
        p->at.y += p->m[3] / 2;
        p->at.z += p->m[6] / 2;
        newLaser(p, power, speed, owner, kind);
        p->at.x -= p->m[0];
        p->at.y -= p->m[3];
        p->at.z -= p->m[6];
        newLaser(p, power, speed, owner, kind);
    } else if (guns == 4) {
        p->at.x += (p->m[0] + p->m[1]) / 2;
        p->at.y += (p->m[3] + p->m[4]) / 2;
        p->at.z += (p->m[6] + p->m[7]) / 2;
        newLaser(p, power, speed, owner, kind);
        p->at.x -= p->m[0];
        p->at.y -= p->m[3];
        p->at.z -= p->m[6];
        newLaser(p, power, speed, owner, kind);
        p->at.x -= p->m[1];
        p->at.y -= p->m[4];
        p->at.z -= p->m[7];
        newLaser(p, power, speed, owner, kind);
        p->at.x += p->m[0];
        p->at.y += p->m[3];
        p->at.z += p->m[6];
        newLaser(p, power, speed, owner, kind);
    }
}

void newPlayerLaser(int kind, int speed, int power)
{
    BODY shot;
    int d, guns;

    COPY_BODY(shot, ship);
    d = fixMul(speed, frameTime);
    if (!chaseView) {
        shot.at.x -= fixMul(d, ship.m[2]);
        shot.at.y -= fixMul(d, ship.m[5]);
        shot.at.z -= fixMul(d, ship.m[8]);
    } else {
        shot.at.x -= fixMul(d / 2, ship.m[2]);
        shot.at.y -= fixMul(d / 2, ship.m[5]);
        shot.at.z -= fixMul(d / 2, ship.m[8]);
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
        addFuel(-256);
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
        addFuel(-512);
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

/* The Dispersion Cannon: some shots forward and always two back */
void fireSpreads(int kind, int speed, int power)
{
    int i, guns, pitch, heading;

    guns = gunCount();
    switch (guns) {
    case 1:
        pitch = ship.pitch + spreadPitch[spreadPlace];
        heading = ship.heading + spreadHeading[spreadPlace];
        fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
        pitch = -pitch;
        heading = heading + 0x8000 & 0xffff;
        fireSpread(ship.at.x, ship.at.y, ship.at.z, pitch, ship.bank, heading, kind, speed, power, playerNumber);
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
        addFuel(-256);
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
        addFuel(-512);
        break;
    }
    if (netGame)
        sendShots(playerNumber, kind, power, guns, otherWing, speed);
}

void netFireSpreads(BODY *p, int power, int speed, int owner, int kind, int guns, int wing)
{
    int i, pitch, heading;

    switch (guns) {
    case 1:
        pitch = p->pitch + spreadPitch[spreadPlace];
        heading = p->heading + spreadHeading[spreadPlace];
        fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
        pitch = -pitch;
        heading = heading + 0x8000 & 0xffff;
        fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
        spreadPlace++;
        if (spreadPlace >= 5)
            spreadPlace = 0;
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            pitch = p->pitch + spreadPitch[spreadPlace];
            heading = p->heading + spreadHeading[spreadPlace];
            fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(p->pitch + spreadPitch[spreadPlace]);
            heading = p->heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        break;
    case 4:
        for (i = 0; i < 9; i++) {
            pitch = p->pitch + (rand() & 0xfff) - 0x800;
            heading = p->heading + (rand() & 0xfff) - 0x800;
            fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
            spreadPlace++;
            if (spreadPlace >= 5)
                spreadPlace = 0;
        }
        for (i = 0; i < 2; i++) {
            pitch = -(p->pitch + spreadPitch[spreadPlace]);
            heading = p->heading + spreadHeading[spreadPlace] + 0x8000 & 0xffff;
            fireSpread(p->at.x, p->at.y, p->at.z, pitch, p->bank, heading, kind, speed, power, owner);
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
    TRAIL *p;

    found = 0;

    p = missiles;

    for (i = 0; i < 16; i++) {
        if (p->speed && p->target == model) {
            found = 1;
            break;
        }
        p++;
    }
    return found;
}

/* The next enemy to aim at, or -1 */
int findMissileTarget(void)
{
    ENEMY *p;
    int n, i, found;

    found = -1;
    n = lastMissileTarget;

    for (i = 0; i < enemyCount; i++) {
        p = enemies + n;
        if (p->alive && p->state != 301 && isObjectVisible(p->at.x, p->at.y, p->at.z, 0)) {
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
            ENEMY *e = &enemies[trackedEnemy];
            ENEMYTYPE *t = &enemyTypes[e->type];

            markEnemy(e, t, 0x97, 0, 17);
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
    float d, nearest = 1 << 26;

    for (i = 0; i < playerCount; i++)
        if (i != playerNumber) {
            trackedEnemy = i;
            if (canTarget(currentWeapon)) {
                d = distance(ship.at.x, ship.at.y, ship.at.z, remotes[i].at[0], remotes[i].at[1], remotes[i].at[2]);
                if (d < nearest) {
                    nearest = d;
                    found = i;
                }
            }
        }
    trackedEnemy = found;
}

/* Does this weapon follow trackedEnemy? Vipers only what flies, cruise missiles only what is on the ground */
int canTarget(int weapon)
{
    ENEMY *e;
    ENEMYTYPE *t;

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
            e = &enemies[trackedEnemy];
            t = &enemyTypes[e->type];
            if (e->alive && !e->cloaked && !t->friendly && e->state != 301 && e->state != 600 && t->logic != 33
                && isObjectVisible(e->at.x, e->at.y, e->at.z, 0) == 1)
                switch (weapon) {
                case VIPER:
                    if (isFlyingLogic(t->logic))
                        return 1;
                    break;
                case CRUISE_MISSILE:
                    if (isGroundLogic(t->logic))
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
void markPlayer(int n, int color, int bar, int size, int box, int withName)
{
    int sinA, cosA, sinB, cosB, sinC, cosC, m0, m1, m2, m3, m4, m5, m6, m7, m8, middleX, middleY, middleZ, x, y, z;

    if (n != playerNumber && n >= 0) {
        middleX = remotes[n].box.middle.x;
        middleY = remotes[n].box.middle.y;
        middleZ = remotes[n].box.middle.z;
        sinA = sine(remotes[n].at[3]);
        cosA = cosine(remotes[n].at[3]);
        sinB = sine(remotes[n].at[4]);
        cosB = cosine(remotes[n].at[4]);
        sinC = sine(remotes[n].at[5]);
        cosC = cosine(remotes[n].at[5]);
        m0 = fixMul(cosC, cosB) + fixMul(sinC, fixMul(sinA, sinB));
        m1 = fixMul(-cosC, sinB) + fixMul(sinC, fixMul(sinA, cosB));
        m2 = fixMul(sinC, cosA);
        m3 = fixMul(sinB, cosA);
        m4 = fixMul(cosB, cosA);
        m5 = -sinA;
        m6 = fixMul(-sinC, cosB) + fixMul(cosC, fixMul(sinA, sinB));
        m7 = fixMul(sinB, sinC) + fixMul(cosC, fixMul(sinA, cosB));
        m8 = fixMul(cosC, cosA);
        x = remotes[n].at[0] + fixMul(m0, middleX) + fixMul(m1, middleY) + fixMul(m2, middleZ);
        y = remotes[n].at[1] + fixMul(m3, middleX) + fixMul(m4, middleY) + fixMul(m5, middleZ);
        z = remotes[n].at[2] + fixMul(m6, middleX) + fixMul(m7, middleY) + fixMul(m8, middleZ);
        if (box)
            drawTargetingBox3d(x, y, z, color, bar, remotes[n].shield, 65536, size, withName);
        else
            drawTargetingDiamond3d(x, y, z, color, bar, remotes[n].shield, 65536, size, withName);
    }
}

/* The same for an enemy: a box on the ground, a diamond in the air */
void markEnemy(ENEMY *e, ENEMYTYPE *t, int color, int bar, int size)
{
    int atX, atY, atZ;
    VEC middle;

    if (e->alive && !e->cloaked) {
        middle.x = t->middle.x;
        middle.y = t->middle.y;
        middle.z = t->middle.z;
        atX = e->at.x + fixMul(e->m[0], middle.x) + fixMul(e->m[1], middle.y) + fixMul(e->m[2], middle.z);
        atY = e->at.y + fixMul(e->m[3], middle.x) + fixMul(e->m[4], middle.y) + fixMul(e->m[5], middle.z);
        atZ = e->at.z + fixMul(e->m[6], middle.x) + fixMul(e->m[7], middle.y) + fixMul(e->m[8], middle.z);
        if (isGroundLogic(t->logic))
            drawTargetingBox3d(atX, atY, atZ, color, bar, e->health, e->startHealth, size, 0);
        else
            drawTargetingDiamond3d(atX, atY, atZ, color, bar, e->health, e->startHealth, size, 0);
    }
}

void drawTargetingBox3d(int x, int y, int z, int color, int bar, int health, int full, int size, int withName)
{
    CAMERA camera;
    VEC p;
    int atX, atY, w, h;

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
            w = size / 2;
            h = size / 2;
            break;
        case 400:
            w = size / 2;
            h = size;
            break;
        case 480:
            w = size;
            h = size;
            break;
        default:
            error("drawTargetingBox3d: illegal graphics mode");
        }
        penColor = 0;
        drawClippedLine(atX - w, atY - h, atX + w, atY - h);
        drawClippedLine(atX - w, atY + h, atX + w, atY + h);
        drawClippedLine(atX - w, atY - h, atX - w, atY + h);
        drawClippedLine(atX + w, atY - h, atX + w, atY + h);
        penColor = color;
        drawClippedLine(atX - w + 1, atY - h + 1, atX + w - 1, atY - h + 1);
        drawClippedLine(atX - w + 1, atY + h - 1, atX + w - 1, atY + h - 1);
        drawClippedLine(atX - w + 1, atY - h + 1, atX - w + 1, atY + h - 1);
        drawClippedLine(atX + w - 1, atY - h + 1, atX + w - 1, atY + h - 1);
        penColor = 0;
        drawClippedLine(atX - w + 2, atY - h + 2, atX + w - 2, atY - h + 2);
        drawClippedLine(atX - w + 2, atY + h - 2, atX + w - 2, atY + h - 2);
        drawClippedLine(atX - w + 2, atY - h + 2, atX - w + 2, atY + h - 2);
        drawClippedLine(atX + w - 2, atY - h + 2, atX + w - 2, atY + h - 2);
        if (withName && netGame && currentGoal >= 0 && currentGoal < playerCount) {
            x = atX - textWidth(players[currentGoal].name) / 2;
            y = atY - h - 10;
            if (x > viewLeft + 3 && x < viewRight - 3 && y > viewTop + 3 && y < viewBottom - 10)
                drawBrightText(players[currentGoal].name, x, y);
        }
        if (bar)
            drawHealthBar(atX - w, atY + h + 2, w * 2, health, full);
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
    int atX, atY, w, h;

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
            w = size / 2;
            h = size / 2;
            break;
        case 400:
            w = size / 2;
            h = size;
            break;
        case 480:
            w = size;
            h = size;
            break;
        default:
            error("drawTargetingDiamond3d: illegal graphics mode");
        }
        penColor = 0;
        drawClippedLine(atX, atY - h, atX + w, atY);
        drawClippedLine(atX, atY - h, atX - w, atY);
        drawClippedLine(atX, atY + h, atX + w, atY);
        drawClippedLine(atX, atY + h, atX - w, atY);
        penColor = color;
        drawClippedLine(atX, atY - h + 1, atX + w - 1, atY);
        drawClippedLine(atX, atY - h + 1, atX - w + 1, atY);
        drawClippedLine(atX, atY + h - 1, atX + w - 1, atY);
        drawClippedLine(atX, atY + h - 1, atX - w + 1, atY);
        penColor = color;
        drawClippedLine(atX, atY - h + 2, atX + w - 2, atY);
        drawClippedLine(atX, atY - h + 2, atX - w + 2, atY);
        drawClippedLine(atX, atY + h - 2, atX + w - 2, atY);
        drawClippedLine(atX, atY + h - 2, atX - w + 2, atY);
        if (withName && netGame && currentGoal >= 0 && currentGoal < playerCount) {
            x = atX - textWidth(players[currentGoal].name) / 2;
            y = atY - h - 10;
            if (x > viewLeft + 3 && x < viewRight - 3 && y > viewTop + 3 && y < viewBottom - 10)
                drawBrightText(players[currentGoal].name, x, y);
        }
        if (bar)
            drawHealthBar(atX - w, atY + h + 2, w * 2, health, full);
    }
}

void drawTargetBox(int x, int y, int w, int h, int color)
{
    penColor = color;
    drawClippedLine(x - w, y - h, x + w, y - h);
    drawClippedLine(x - w, y + h, x + w, y + h);
    drawClippedLine(x - w, y - h, x - w, y + h);
    drawClippedLine(x + w, y - h, x + w, y + h);
}

void drawTargetDiamond(int x, int y, int w, int h, int color)
{
    penColor = color;
    drawClippedLine(x, y - h, x + w, y);
    drawClippedLine(x, y - h, x - w, y);
    drawClippedLine(x, y + h, x + w, y);
    drawClippedLine(x, y + h, x - w, y);
}

/* A shot from under a wing, the left one and the right one in turn */
void fireMissile(int target, int power, int speed, int weapon, int turnRate)
{
    BODY p;
    int d;

    p = ship;
    d = fixMul(0x200000, frameTime);
    p.at.x += ship.m[2] / 2;
    p.at.y += ship.m[5] / 2;
    p.at.z += ship.m[8] / 2;
    missileWing = 1 - missileWing;
    if (missileWing) {
        p.at.x += ship.m[0];
        p.at.y += ship.m[3];
        p.at.z += ship.m[6];
    } else {
        p.at.x -= ship.m[0];
        p.at.y -= ship.m[3];
        p.at.z -= ship.m[6];
    }
    p.at.x -= ship.m[1];
    p.at.y -= ship.m[4];
    p.at.z -= ship.m[7];
    newMissile(&p, target, power, weaponTypes[weapon].speed, playerNumber, speed + 1, weapon, turnRate);
}

/* Four missiles, from four corners and each a little to another side */
void fireCluster(int speed)
{
    BODY p;
    int target, power, topSpeed, turnRate, pitch, heading;

    target = trackedEnemy;
    power = weaponTypes[CLUSTER_MISSILE].power;
    topSpeed = fixMul(rand() % 0x2000 + 0xc000, weaponTypes[CLUSTER_MISSILE].speed);
    turnRate = fixMul(rand() % 0x8000 + 0x10000, 0x40000);
    p = ship;
    p.at.x += ship.m[2] / 2;
    p.at.y += ship.m[5] / 2;
    p.at.z += ship.m[8] / 2;
    pitch = p.pitch;
    heading = p.heading;
    SHORT_WAY(p.bank);
    p.at.x += (ship.m[0] + ship.m[1]) / 2;
    p.at.y += (ship.m[3] + ship.m[4]) / 2;
    p.at.z += (ship.m[6] + ship.m[7]) / 2;
    if (abs(p.bank) < 0x4000) {
        p.heading += 0x1000;
        p.pitch -= 0x1000;
    } else {
        p.heading = heading - 0x1000;
        p.pitch = pitch + 0x1000;
    }
    wrapTurn(&p.pitch, &p.heading);
    newMissile(&p, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    p.at.x -= ship.m[0];
    p.at.y -= ship.m[3];
    p.at.z -= ship.m[6];
    if (abs(p.bank) < 0x4000) {
        p.heading = heading - 0x1000;
        p.pitch = pitch - 0x1000;
    } else {
        p.heading = heading + 0x1000;
        p.pitch = pitch + 0x1000;
    }
    wrapTurn(&p.pitch, &p.heading);
    newMissile(&p, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    p.at.x -= ship.m[1];
    p.at.y -= ship.m[4];
    p.at.z -= ship.m[7];
    if (abs(p.bank) < 0x4000) {
        p.heading = heading - 0x1000;
        p.pitch = pitch + 0x1000;
    } else {
        p.heading = heading + 0x1000;
        p.pitch = pitch - 0x1000;
    }
    wrapTurn(&p.pitch, &p.heading);
    newMissile(&p, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
    p.at.x += ship.m[0];
    p.at.y += ship.m[3];
    p.at.z += ship.m[6];
    if (abs(p.bank) < 0x4000) {
        p.heading = heading + 0x1000;
        p.pitch = pitch + 0x1000;
    } else {
        p.heading = heading - 0x1000;
        p.pitch = pitch - 0x1000;
    }
    wrapTurn(&p.pitch, &p.heading);
    newMissile(&p, target, power, topSpeed, playerNumber, speed + 1, CLUSTER_MISSILE, turnRate);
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
    ENEMY *e;
    int i;
    ENEMYTYPE *t;
    VEC place;

    for (i = 0; i < enemyCount; i++) {
        e = &enemies[i];
        if (e->alive && DISTANCE(at->x, e->at.x) <= distance && DISTANCE(at->y, e->at.y) <= distance
            && DISTANCE(at->z, e->at.z) <= distance) {
            t = &enemyTypes[e->type];
            place.x = e->at.x;
            place.y = e->at.y;
            place.z = e->at.z;
            damageEnemy(e, t, power, weapon, place);
        }
    }
}

/* Everybody is hit */
void fireSmartBomb(void)
{
    VEC at;
    int i;
    ENEMY *p;

    for (i = 0; i < enemyCount; i++) {
        p = &enemies[i];
        if (p->alive) {
            at = enemyPlayer(p);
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
    GUNS *p;

    if (typingMessage)
        return;
    p = &weapons[currentWeapon];
    if (!p->ammo)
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
        addEnergy(65536);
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
    if (p->ammo != -1) {
        if (currentWeapon == AFTERBURNER) {
            p->ammo += -4096 / weaponTypes[currentWeapon].rate;
            if (p->ammo < 0) {
                currentWeapon = weaponBefore;
                p->ammo = 0;
                p = &weapons[currentWeapon];
            }
        } else
            p->ammo--;
        if (!p->ammo) {
            if (p->guns > 1) {
                p->ammo = -1;
                p->guns = 1;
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
            if (keys[keyCloak] && !invisibleTime && energy > -(cloakEnergy * 4))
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
    d = sqrt(x * x + z * z);
    v = speed * (1 / 256.0);
    t = d / v;
    p->heading = atan2(x, z) / 3.1415926535 * 32768.0;
    y = from->y * (1 / 256.0);
    y2 = to->y * (1 / 256.0);
    vy = (y2 - -4096.0f * t * t * 0.5 - y) / t;
    p->gravity = -0x100000;
    p->vx = v * 256.0;
    p->vz = p->vx;
    s = sine(p->heading);
    c = cosine(p->heading);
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
void processFireBall(void)
{
    BOMB *p;
    VEC at;
    int time;
    BODY place;
    int i;

    time = frameTime;
    for (i = 0; i < 64; i++) {
        p = &bombs[i];
        if (p->speed) {
            int j;

            for (j = 0; j < 1; j++) {
                p->vy += fixMul(p->gravity, time);
                p->at.x += fixMul(p->vx, time);
                p->at.y += fixMul(p->vy, time);
                p->at.z += fixMul(p->vz, time);
                at.x = p->at.x;
                at.y = p->at.y;
                at.z = p->at.z;
                if (shipHitBy(&at, p->power))
                    p->speed = 0;
            }
            p->pitch = -atan2(p->vy, p->speed) / 3.1415926535 * 32768.0;
            place.at.x = p->at.x;
            place.at.y = p->at.y;
            place.at.z = p->at.z;
            place.pitch = cameraPitch;
            place.bank = 0;
            place.heading = cameraHeading;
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

/* A part flies away */
void newFlyingPart(VEC *at, unsigned kind)
{
    int y, i, b, c, a;
    PART *p;

    if (partsFlag) {
        i = nextPart;
        nextPart++;
        if (nextPart >= 32)
            nextPart = 0;
        p = &parts[i];
        p->gravity = -0x100000;
        p->at.x = at->x;
        y = at->y;
        p->at.y = y;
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
        p->model = rand() * 4 / RAND_MAX;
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

    if (inTunnel != 1) {
        if (ceilingHeight(p->at.z, p->at.x, p->at.y) < eyeY && ceilingHeight(p->at.z, p->at.x, p->at.y) > p->at.y) {
            p->time = 0;
            return;
        }
        y = heightBelow(p->at.z, p->at.x, p->at.y);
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
    BODY place;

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
            place.pitch = p->turn.x;
            place.bank = p->turn.y;
            place.heading = p->turn.z;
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
        p->model = model;
        p->time = 0x8000;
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
    setTextureDetail(0xffff);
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
    VEC at;
    int i;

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

void explodeSmall(VEC *at, int size)
{
    BODY p;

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
    setTextureDetail(0xffff);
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

void bigExplosion(VEC *at, int size)
{
    BODY p;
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

void explodeMissile(VEC *at, int size, int count)
{
    BODY p;
    int i;

    for (i = 0; i < count; i++) {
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
        afterburnerVoice = findVoice(0, 5);
        if (afterburnerVoice >= 0) {
            sfxVoices[afterburnerVoice].used = 0;
            sfxVoices[afterburnerVoice].channel = 0;
            sfxVoices[afterburnerVoice].playing = 0;
        }
        afterburnerOn = 0;
    }
}

/* With the last of the fuel only two guns shoot, without any only one */
int gunCount(void)
{
    if (fuel > 0 && fuel <= 0x8000)
        return 2;
    if (fuel > 0 && fuel > 0x8000)
        return 4;
    return 1;
}

/* For the programmer */
void describeLasers(void)
{
    char s[80];
    int i;
    SHOT *p;

    for (i = 0; i < 256; i++) {
        p = &shots[i];
        if (p->speed && !p->owner) {
            sprintf(s, "Laser %d : X=%x,  Y=%x,  Z=%x", i, p->at.x, p->at.y, p->at.z);
            drawText(s, 0, debugTextY);
            debugTextY += 7;
        }
    }
}

/* Is a missile of somebody else after this player? */
int findMissileAt(int player, int *n)
{
    int i, found = 0;
    TRAIL *p;

    for (i = 0; i < 16; i++) {
        p = &missiles[i];
        if (p->speed && p->target == player && p->owner != player) {
            *n = i;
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
        addEnergy(cloakEnergy);
        over = energy <= 0 || !keys[keyCloak];
        if (over)
            toggleCloak(0);
    }
}

/* Loads all pictures again, after another graphics mode was chosen */
void reloadWeaponPictures(void)
{
    int i;
    GROUNDTEXTURE t;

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
}
