#include "game.h"
#include <string.h>

/* The weather: snow, rain and lightning. The level's weather has a bit for each */

typedef struct { VEC at, speed; } FLAKE;
typedef struct { VEC at, speed, way; } DROP;
/* wait: until it strikes; thunder: until that is heard; flash: how long it is still seen; the next one comes after least
   and up to chance more */
typedef struct { int on; VEC at; int size, wait, thunder, flash, chance, least; } LIGHTNING;

int distance(), playSFXPan(), drawSizedDot();
void setAmbientLight(int n), showBrightSky(void), showNormalSky(void);
void placeSnow(void), placeRain(void), drawRainDrop(DROP *p), drawLightning(LIGHTNING *l), drawBolt(int x, int y, int z), clearLightning(void);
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
    int i, dx, dy, dz, x, y, z;

    if (!(currentLevel.weather & 1) || ship.at.y < 0 || skyHeight < ship.at.y)
        return;
    penColor = shadeColor(1, 65535);
    relockFrame();
    for (i = 0; i < 300; i++) {
        FLAKE *p = &flakes[i];

        p->at.x += fixMul(p->speed.x, frameTime);
        p->at.y += fixMul(p->speed.y, frameTime);
        p->at.z += fixMul(p->speed.z, frameTime);
        dx = DELTA(p->at.x, ship.at.x);
        if (dx > 0x80000)
            p->at.x = WRAP(p->at.x - 0x100000);
        if (dx < -0x80000)
            p->at.x = WRAP(p->at.x + 0x100000);
        dy = DELTA(p->at.y, ship.at.y);
        if (dy > 0x80000)
            p->at.y -= 0x100000;
        if (dy < -0x80000)
            p->at.y += 0x100000;
        dz = DELTA(p->at.z, ship.at.z);
        if (dz > 0x80000)
            p->at.z = WRAP(p->at.z - 0x100000);
        if (dz < -0x80000)
            p->at.z = WRAP(p->at.z + 0x100000);
        if (ceilingHeight(ship.at.z, ship.at.x, ship.at.y) == worldTop && abs(dx) < 0x80000 && abs(dy) < 0x80000 && abs(dz) < 0x80000) {
            dx = DELTA(p->at.x, eyeX);
            dy = DELTA(p->at.y, eyeY);
            dz = DELTA(p->at.z, eyeZ);
            z = fixMul(dx, m02) + fixMul(dy, m12) + fixMul(dz, m22);
            if (z > 0) {
                y = fixMul(dx, m01) + fixMul(dy, m11) + fixMul(dz, m21);
                if (y > -z && y < z) {
                    x = fixMul(dx, m00) + fixMul(dy, m10) + fixMul(dz, m20);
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
        DROP *p = &drops[i];

        p->at.x = WRAP(ship.at.x + (rand() << 8) % 0x100000 - 0x80000);
        p->at.y = WRAP(ship.at.y + (rand() << 8) % 0x100000 - 0x80000);
        p->at.z = WRAP(ship.at.z + (rand() << 8) % 0x100000 - 0x80000);
        p->speed.x = rand() % 2048 - 1024;
        p->speed.z = rand() % 2048 - 1024;
        p->speed.y = -640000;
        v.x = p->speed.x;
        v.y = p->speed.y;
        v.z = p->speed.z;
        w = unitVectorFloat(&v);
        p->way.x = -w.x;
        p->way.y = -w.y;
        p->way.z = -w.z;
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
        DROP *p = &drops[i];

        p->at.x += fixMul(p->speed.x, frameTime);
        p->at.y += fixMul(p->speed.y, frameTime);
        p->at.z += fixMul(p->speed.z, frameTime);
        dx = DELTA(p->at.x, ship.at.x);
        if (dx > 0x80000)
            p->at.x = WRAP(p->at.x - 0x100000);
        if (dx < -0x80000)
            p->at.x = WRAP(p->at.x + 0x100000);
        dy = DELTA(p->at.y, ship.at.y);
        if (dy > 0x80000)
            p->at.y -= 0x100000;
        if (dy < -0x80000)
            p->at.y += 0x100000;
        dz = DELTA(p->at.z, ship.at.z);
        if (dz > 0x80000)
            p->at.z = WRAP(p->at.z - 0x100000);
        if (dz < -0x80000)
            p->at.z = WRAP(p->at.z + 0x100000);
        if (ceilingHeight(ship.at.z, ship.at.x, ship.at.y) == worldTop && abs(dx) < 0x80000 && abs(dy) < 0x80000 && abs(dz) < 0x80000)
            drawRainDrop(p);
    }
}

/* A line towards where the drop comes from; the faster the ship flies, the more it leans */
void drawRainDrop(DROP *p)
{
    CAMERA at;
    VEC zero, v;

    zero.x = zero.y = zero.z = 0;
    at.at.x = p->at.x;
    at.at.y = p->at.y;
    at.at.z = p->at.z;
    setPlace((int *)&at);
    worldToView(0, &zero);
    v.x = shipStepX + p->way.x;
    v.y = shipStepY + p->way.y;
    v.z = p->way.z + shipStepZ;
    v = unitVectorFloat(&v);
    at.at.x = p->at.x + fixMul(20000, v.x);
    at.at.y = p->at.y + fixMul(20000, v.y);
    at.at.z = p->at.z + fixMul(20000, v.z);
    setPlace((int *)&at);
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
            LIGHTNING *l = &lightnings[i];

            l->on = 1;
            l->wait = rand() % chance + least + 1;
            l->size = 65536;
            l->thunder = 0;
            l->flash = 0;
            l->chance = chance;
            l->least = low;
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
        LIGHTNING *l = &lightnings[i];

        if (l->on) {
            l->wait -= frameTime;
            if (l->wait <= 0) {
                l->wait = rand() % l->chance + l->least;
                l->at.x = WRAP(ship.at.x + (rand() << 8) % 0x500000 - 0x280000);
                l->at.y = skyHeight;
                l->at.z = WRAP(ship.at.z + (rand() << 8) % 0x500000 - 0x280000);
                l->thunder = (int)(distance(ship.at.x, ship.at.y, ship.at.z, l->at.x, ship.at.y, l->at.z) * (1.0f / 1351680.0f)) << 16;
                l->flash = 0x8000;
                setAmbientLight(65535);
                keptAmbient = currentLevel.ambientLight;
                currentLevel.ambientLight = 65535;
                v.x = l->at.x;
                v.y = ship.at.y;
                v.z = l->at.z;
                playSFXPan("lghtng.wav", 4, &v);
                showBrightSky();
            }
            if (l->thunder) {
                l->thunder -= frameTime;
                if (l->thunder <= 0) {
                    l->thunder = 0;
                    v.x = l->at.x;
                    v.y = l->at.y;
                    v.z = l->at.z;
                    playSFXPan("thun-c.wav", 4, &v);
                }
            }
            if (l->flash) {
                l->flash -= frameTime;
                if (l->flash <= 0) {
                    currentLevel.ambientLight = keptAmbient;
                    setAmbientLight(keptAmbient);
                    l->flash = 0;
                    showNormalSky();
                } else {
                    v.x = l->at.x;
                    v.y = ship.at.y;
                    v.z = l->at.z;
                    addDrawing(drawLightning, (int)l, &v, l->size);
                }
            }
        }
    }
}

void drawLightning(LIGHTNING *l)
{
    if (skyHeight >= ship.at.y)
        drawBolt(l->at.x, l->at.y, l->at.z);
}

/* A lightning with branches: a line, and others from its end, two and as many more as hit the ground. Nothing calls it */
int drawBranch(int x, int y, int z, int fromX, int fromY, int fromZ)
{
    int hit = 0, i, dx, dy, dz;
    CAMERA at;
    VEC zero;

    if (groundHeight(z, x) > y)
        return 1;
    penColor = 110 + (rand() & 1);
    zero.x = zero.y = zero.z = 0;
    at.at.x = x;
    at.at.y = y;
    at.at.z = z;
    setPlace((int *)&at);
    worldToView(0, &zero);
    at.at.x = fromX;
    at.at.y = fromY;
    at.at.z = fromZ;
    setPlace((int *)&at);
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
    CAMERA at;
    VEC zero;

    while (heightBelow(z, x, y) < y) {
        penColor = 110 + (rand() & 1);
        zero.x = zero.y = zero.z = 0;
        at.at.x = x;
        at.at.y = y;
        at.at.z = z;
        setPlace((int *)&at);
        worldToView(0, &zero);
        x += (rand() << 16) % 0x20000 - 0x10000;
        y -= (rand() << 16) % 0x40000;
        z += (rand() << 16) % 0x20000 - 0x10000;
        at.at.x = x;
        at.at.y = y;
        at.at.z = z;
        setPlace((int *)&at);
        worldToView(1, &zero);
        drawLine3D(vertices[0], vertices[1]);
    }
}
