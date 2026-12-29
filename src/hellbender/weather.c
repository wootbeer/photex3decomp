#include "game.h"
#include <string.h>

/* The weather: snow, rain and lightning. The level's weather has a bit for each */

typedef struct { VEC at, speed; } FLAKE;
typedef struct { VEC at, speed, way; } DROP;
/* wait: until it strikes; thunder: until that is heard; flash: how long it is still seen; the next one comes after least
   and up to chance more */
typedef struct { int on; VEC at; int size, wait, thunder, flash, chance, least; } LIGHTNING;

int distance(), playSFXPan(), drawSizedDot();
void setAmbientLight(int light), showBrightSky(void), showNormalSky(void);
void placeSnow(void), placeRain(void), drawRainDrop(DROP *drop), drawLightning(LIGHTNING *bolt), drawBolt(int x, int y,
    int z), clearLightning(void);
extern int shipStepX, shipStepY, shipStepZ;

/* The world repeats: only the low 26 bits of a place count */
#define WRAP(a) ((a) << 6 >> 6)

LIGHTNING lightnings[5];
DROP drops[200];
FLAKE flakes[300];
int keptAmbient;

void startSnow(void)
{
    placeSnow();
}

/* All around the ship */
void placeSnow(void)
{
    int i;

    for (i = 0; i < 300; i++) {
        flakes[i].at.x = WRAP(ship.at.x + (rand() << 8) % 0x100000 - 0x80000);
        flakes[i].at.y = WRAP(ship.at.y + (rand() << 8) % 0x100000 - 0x80000);
        flakes[i].at.z = WRAP(ship.at.z + (rand() << 8) % 0x100000 - 0x80000);
        flakes[i].speed.x = rand() % 2048 - 1024;
        flakes[i].speed.z = rand() % 2048 - 1024;
        flakes[i].speed.y = -320000;
    }
}

/* What gets too far from the ship comes in at the other side. No snow in caverns and under roofs */
void drawSnow(void)
{
    int awayX, awayY, awayZ, x, y, z, dx, dy, dz, i;

    if (!(currentLevel.weather & 1) || ship.at.y < 0 || skyHeight < ship.at.y)
        return;
    penColor = shadeColor(1, 65535);
    relockFrame();
    for (i = 0; i < 300; i++) {
        FLAKE *flake = &flakes[i];

        flake->at.x += fixMul(flake->speed.x, frameTime);
        flake->at.y += fixMul(flake->speed.y, frameTime);
        flake->at.z += fixMul(flake->speed.z, frameTime);
        dx = DELTA(flake->at.x, ship.at.x);
        if (dx > 0x80000)
            flake->at.x = WRAP(flake->at.x - 0x100000);
        if (dx < -0x80000)
            flake->at.x = WRAP(flake->at.x + 0x100000);
        dy = DELTA(flake->at.y, ship.at.y);
        if (dy > 0x80000)
            flake->at.y -= 0x100000;
        if (dy < -0x80000)
            flake->at.y += 0x100000;
        dz = DELTA(flake->at.z, ship.at.z);
        if (dz > 0x80000)
            flake->at.z = WRAP(flake->at.z - 0x100000);
        if (dz < -0x80000)
            flake->at.z = WRAP(flake->at.z + 0x100000);
        if (ceilingHeight(ship.at.z, ship.at.x, ship.at.y) == worldTop && abs(dx) < 0x80000 && abs(dy) < 0x80000 && abs(dz) < 0x80000) {
            awayX = DELTA(flake->at.x, eyeX);
            awayY = DELTA(flake->at.y, eyeY);
            awayZ = DELTA(flake->at.z, eyeZ);
            z = fixMul(awayX, m02) + fixMul(awayY, m12) + fixMul(awayZ, m22);
            if (z > 0) {
                y = fixMul(awayX, m01) + fixMul(awayY, m11) + fixMul(awayZ, m21);
                if (y > -z && y < z) {
                    x = fixMul(awayX, m00) + fixMul(awayY, m10) + fixMul(awayZ, m20);
                    if (x > -z && x < z)
                        drawSizedDot(x, y, z);
                }
            }
        }
    }
}

void placeRain(void)
{
    int i;
    VEC v, w;

    for (i = 0; i < 200; i++) {
        DROP *drop = &drops[i];

        drop->at.x = WRAP(ship.at.x + (rand() << 8) % 0x100000 - 0x80000);
        drop->at.y = WRAP(ship.at.y + (rand() << 8) % 0x100000 - 0x80000);
        drop->at.z = WRAP(ship.at.z + (rand() << 8) % 0x100000 - 0x80000);
        drop->speed.x = rand() % 2048 - 1024;
        drop->speed.z = rand() % 2048 - 1024;
        drop->speed.y = -640000;
        v.x = drop->speed.x;
        v.y = drop->speed.y;
        v.z = drop->speed.z;
        w = unitVectorFloat(&v);
        drop->way.x = -w.x;
        drop->way.y = -w.y;
        drop->way.z = -w.z;
    }
}

void startRain(void)
{
    placeRain();
}

void drawRain(void)
{
    int i, dx, dy, dz;

    if (!(currentLevel.weather & 2) || ship.at.y < 0 || skyHeight < ship.at.y)
        return;
    penColor = shadeColor(1, 0x6000);
    relockFrame();
    for (i = 0; i < 200; i++) {
        DROP *drop = &drops[i];

        drop->at.x += fixMul(drop->speed.x, frameTime);
        drop->at.y += fixMul(drop->speed.y, frameTime);
        drop->at.z += fixMul(drop->speed.z, frameTime);
        dx = DELTA(drop->at.x, ship.at.x);
        if (dx > 0x80000)
            drop->at.x = WRAP(drop->at.x - 0x100000);
        if (dx < -0x80000)
            drop->at.x = WRAP(drop->at.x + 0x100000);
        dy = DELTA(drop->at.y, ship.at.y);
        if (dy > 0x80000)
            drop->at.y -= 0x100000;
        if (dy < -0x80000)
            drop->at.y += 0x100000;
        dz = DELTA(drop->at.z, ship.at.z);
        if (dz > 0x80000)
            drop->at.z = WRAP(drop->at.z - 0x100000);
        if (dz < -0x80000)
            drop->at.z = WRAP(drop->at.z + 0x100000);
        if (ceilingHeight(ship.at.z, ship.at.x, ship.at.y) == worldTop && abs(dx) < 0x80000 && abs(dy) < 0x80000 && abs(dz) < 0x80000)
            drawRainDrop(drop);
    }
}

/* A line towards where the drop comes from; the faster the ship flies, the more it leans */
void drawRainDrop(DROP *drop)
{
    CAMERA camera;
    VEC zero, v;

    zero.x = zero.y = zero.z = 0;
    camera.at.x = drop->at.x;
    camera.at.y = drop->at.y;
    camera.at.z = drop->at.z;
    setPlace((int *)&camera);
    worldToView(0, &zero);
    v.x = shipStepX + drop->way.x;
    v.y = shipStepY + drop->way.y;
    v.z = drop->way.z + shipStepZ;
    v = unitVectorFloat(&v);
    camera.at.x = drop->at.x + fixMul(20000, v.x);
    camera.at.y = drop->at.y + fixMul(20000, v.y);
    camera.at.z = drop->at.z + fixMul(20000, v.z);
    setPlace((int *)&camera);
    worldToView(1, &zero);
    drawLine3D(vertices[0], vertices[1]);
}

void initLightning(void)
{
    clearLightning();
}

void clearLightning(void)
{
    int i;

    for (i = 0; i < 5; i++)
        lightnings[i].on = 0;
}

void startLightning(int chance, int least)
{
    int low;
    int i;

    low = least;
    if (currentLevel.weather & 4) {
        for (i = 0; i < 5; i++)
            if (!lightnings[i].on)
                break;
        if (i != 5) {
            LIGHTNING *bolt = &lightnings[i];

            bolt->on = 1;
            bolt->wait = rand() % chance + least + 1;
            bolt->size = 65536;
            bolt->thunder = 0;
            bolt->flash = 0;
            bolt->chance = chance;
            bolt->least = low;
        }
    }
}

/* It strikes somewhere around the ship. The thunder needs a second for about 20 squares */
void runLightning(void)
{
    int i;
    VEC v;

    if (!(currentLevel.weather & 4) || ship.at.y < 0)
        return;
    for (i = 0; i < 5; i++) {
        LIGHTNING *bolt = &lightnings[i];

        if (bolt->on) {
            bolt->wait -= frameTime;
            if (bolt->wait <= 0) {
                bolt->wait = rand() % bolt->chance + bolt->least;
                bolt->at.x = WRAP(ship.at.x + (rand() << 8) % 0x500000 - 0x280000);
                bolt->at.y = skyHeight;
                bolt->at.z = WRAP(ship.at.z + (rand() << 8) % 0x500000 - 0x280000);
                bolt->thunder = (int)(distance(ship.at.x, ship.at.y, ship.at.z, bolt->at.x, ship.at.y, bolt->at.z)
                    * (1.0f / 1351680.0f)) << 16;
                bolt->flash = 0x8000;
                setAmbientLight(65535);
                keptAmbient = currentLevel.ambientLight;
                currentLevel.ambientLight = 65535;
                v.x = bolt->at.x;
                v.y = ship.at.y;
                v.z = bolt->at.z;
                playSFXPan("lghtng.wav", 4, &v);
                showBrightSky();
            }
            if (bolt->thunder) {
                bolt->thunder -= frameTime;
                if (bolt->thunder <= 0) {
                    bolt->thunder = 0;
                    v.x = bolt->at.x;
                    v.y = bolt->at.y;
                    v.z = bolt->at.z;
                    playSFXPan("thun-c.wav", 4, &v);
                }
            }
            if (bolt->flash) {
                bolt->flash -= frameTime;
                if (bolt->flash <= 0) {
                    currentLevel.ambientLight = keptAmbient;
                    setAmbientLight(keptAmbient);
                    bolt->flash = 0;
                    showNormalSky();
                } else {
                    v.x = bolt->at.x;
                    v.y = ship.at.y;
                    v.z = bolt->at.z;
                    addDrawing(drawLightning, (int)bolt, &v, bolt->size);
                }
            }
        }
    }
}

void drawLightning(LIGHTNING *bolt)
{
    if (skyHeight >= ship.at.y)
        drawBolt(bolt->at.x, bolt->at.y, bolt->at.z);
}

/* A lightning with branches: a line, and others from its end, two and as many more as hit the ground. Nothing calls it */
int drawBranch(int x, int y, int z, int fromX, int fromY, int fromZ)
{
    int hit = 0, i, dx, dy, dz;
    CAMERA camera;
    VEC zero;

    if (groundHeight(z, x) > y)
        return 1;
    penColor = 110 + (rand() & 1);
    zero.x = zero.y = zero.z = 0;
    camera.at.x = x;
    camera.at.y = y;
    camera.at.z = z;
    setPlace((int *)&camera);
    worldToView(0, &zero);
    camera.at.x = fromX;
    camera.at.y = fromY;
    camera.at.z = fromZ;
    setPlace((int *)&camera);
    worldToView(1, &zero);
    drawLine3D(vertices[0], vertices[1]);
    for (i = 0; i < 2 || hit; i++)
        if (!(rand() & 1)) {
            dx = (rand() << 16) % 0x80000 - 0x40000;
            dy = -((rand() << 16) % 0x180000);
            dz = (rand() << 16) % 0x80000 - 0x40000;
            hit = drawBranch(x + dx, y + dy, z + dz, x, y, z);
        }
    return hit;
}

/* From the sky down to the ground, each piece in a new direction */
void drawBolt(int x, int y, int z)
{
    CAMERA camera;
    VEC zero;

    while (heightBelow(z, x, y) < y) {
        penColor = 110 + (rand() & 1);
        zero.x = zero.y = zero.z = 0;
        camera.at.x = x;
        camera.at.y = y;
        camera.at.z = z;
        setPlace((int *)&camera);
        worldToView(0, &zero);
        x += (rand() << 16) % 0x20000 - 0x10000;
        y -= (rand() << 16) % 0x40000;
        z += (rand() << 16) % 0x20000 - 0x10000;
        camera.at.x = x;
        camera.at.y = y;
        camera.at.z = z;
        setPlace((int *)&camera);
        worldToView(1, &zero);
        drawLine3D(vertices[0], vertices[1]);
    }
}
