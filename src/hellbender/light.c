#include "game.h"
#include <ctype.h>
#include <string.h>

/* The lights: of the level, of shots and explosions, and the lamps on the ground and in the caverns, that are textures */

/* kind: 1 less with the distance, 2 a cone, 4 the same everywhere */
typedef struct { int kind; VEC at; int size, brightness; VEC way; int angle, cosAngle; } LIGHT;
/* state: 0 off, 1 on, 2 blinks, 3 broken; layer: 0 ground, 1 box, 2 floor and 3 ceiling of the caverns, 4 box in them */
typedef struct { LIGHT light; int state, isOn, time, type, z, x, layer, side, strength; } LAMP;
/* A kind of lamp: its textures when it is on, off and broken. flags: 1, 2 and 4 for the kinds of LIGHT; it blinks when no
   more than blinkStrength of its strength is left */
typedef struct {
    char onName[16], offName[16], brokenName[16];
    int size, brightness, onTexture, offTexture, brokenTexture, onTime, offTime, flags, startsOn, strength, blinkStrength;
} GROUNDLIGHT;

LIGHT lights[500];
LAMP lamps[500];
int lampCount;
GROUNDLIGHT groundLights[100];
int groundLightCount;
static char lampOfTexture[1024], isLampTexture[1024];
static int lightGridX, lightGridZ;
static LIGHT *lightGrid[21][21][10];

int lightCount = 0;
int ambient = 0x8000;

void initLight(void)
{
}

void freeLight(void)
{
}

void setAmbientLight(int light)
{
    if (light < 0)
        light = 0;
    if (light > 65535)
        light = 65535;
    ambient = light;
}

int getAmbientLight(void)
{
    return ambient;
}

void setLightVector(int x, int y, int z)
{
    lightX = x;
    viewA = x;
    lightY = y;
    viewB = y;
    lightZ = z;
    viewC = z;
}

int lightAt(int x, int y, int z)
{
    int n;

    n = -(fixMul(viewA, x) + fixMul(viewB, y) + fixMul(viewC, z));
    if (n < 0)
        n = 0;
    if (n > 65535)
        n = 65535;
    n = fixMul(65535 - ambient, n) + ambient;
    if (n < 0)
        n = 0;
    if (n > 65535)
        n = 65535;
    return n & 0xffff;
}

void clearDynamicLights(void)
{
    lightCount = 0;
}

void countLight(void)
{
    lightCount++;
    if (lightCount >= 500)
        error("Too many lights1!");
}

void setRoundLight(LIGHT *light, VEC *at, int size, int brightness)
{
    light->at.x = at->x;
    light->at.y = at->y;
    light->at.z = at->z;
    light->size = fixMul(size, 0x80000);
    light->brightness = brightness;
    light->kind = 1;
}

/* Until the picture is drawn */
void addLight(VEC *at, int size, int brightness)
{
    setRoundLight(&lights[lightCount], at, size, brightness);
    countLight();
}

void setEvenLight(LIGHT *light, VEC *at, int size, int brightness)
{
    light->at.x = at->x;
    light->at.y = at->y;
    light->at.z = at->z;
    light->size = fixMul(size, 0x80000);
    light->brightness = brightness;
    light->kind = 4;
}

void addEvenLight(VEC *at, int size, int brightness)
{
    setEvenLight(&lights[lightCount], at, size, brightness);
    countLight();
}

void setSpotLight(LIGHT *light, VEC *at, int size, int brightness, VEC *way)
{
    light->at.x = at->x;
    light->at.y = at->y;
    light->at.z = at->z;
    light->size = fixMul(size, 0x80000);
    light->brightness = brightness;
    light->kind = 2;
    light->angle = 0x2000;
    light->cosAngle = cosine(0x2000);
    light->way = *way;
}

void addSpotLight(VEC *at, int size, int brightness, VEC *way)
{
    setSpotLight(&lights[lightCount], at, size, brightness, way);
    countLight();
    addEvenLight(at, 0x10000, brightness);
}

/* Lights from all sides of a box. Nothing calls it */
void addBoxLights(BOXSQUARE *box, int x, int z)
{
    int type, i;
    VEC at, way;

    for (i = 0; i < 6; i++)
        if (isLampTexture[box->textures[i]]) {
            way.z = 0;
            way.y = 0;
            way.x = 0;
            switch (i) {
            case 0:
                at.x = (x << 19) + 0x40000;
                at.z = z << 19;
                way.z = -65535;
                at.y = box->bottom + (box->top - box->bottom) / 2 << 8;
                break;
            case 1:
                at.x = (x << 19) + 0x40000;
                at.z = (z + 1 & 127) << 19;
                way.z = 65535;
                at.y = box->bottom + (box->top - box->bottom) / 2 << 8;
                break;
            case 2:
                at.x = (x + 1 & 127) << 19;
                at.z = (z << 19) + 0x40000;
                way.x = 65535;
                at.y = box->bottom + (box->top - box->bottom) / 2 << 8;
                break;
            case 3:
                at.x = x << 19;
                at.z = (z << 19) + 0x40000;
                way.x = -65535;
                at.y = box->bottom + (box->top - box->bottom) / 2 << 8;
                break;
            case 4:
                at.x = (x << 19) + 0x40000;
                at.z = (z << 19) + 0x40000;
                way.y = 65535;
                at.y = box->top << 8;
                break;
            case 5:
                at.x = (x << 19) + 0x40000;
                at.z = (z << 19) + 0x40000;
                at.y = box->bottom << 8;
                way.y = -65535;
                break;
            }
            type = lampOfTexture[box->textures[i]];
            addSpotLight(&at, groundLights[type].size, groundLights[type].brightness, &way);
        }
}

/* The lamps near the camera; those that blink change their texture */
void addDynamicLights(void)
{
    int i, eyeSquareX, eyeSquareZ, dx, dz, texture, x, z;
    unsigned short *p;
    LAMP *lamp;

    eyeSquareX = computeGridX(eyeX);
    eyeSquareZ = computeGridZ(eyeZ);
    for (i = 0; i < lampCount; i++) {
        lamp = &lamps[i];
        x = lamp->x;
        z = lamp->z;
        dx = eyeSquareX - x & 127;
        dz = eyeSquareZ - z & 127;
        if ((dx <= 10 || dx >= 118) && (dz <= 10 || dz >= 118))
            switch (lamp->state) {
            case 1:
                lights[lightCount] = lamp->light;
                countLight();
                break;
            case 2:
                lamp->time += frameTime;
                switch (lamp->isOn) {
                case 0:
                    if (groundLights[lamp->type].offTime < lamp->time) {
                        lamp->time = 0;
                        lamp->isOn = 1;
                        texture = groundLights[lamp->type].onTexture & 0xfff;
                        switch (lamp->layer) {
                        case 0:
                            p = &groundSquares[z][x].texture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 1:
                            p = &groundBoxes[z][x].textures[lamp->side];
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 2:
                            p = &cavernSquares[z][x].floorTexture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 3:
                            p = &cavernSquares[z][x].ceilingTexture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 4:
                            p = &cavernBoxes[z][x].textures[lamp->side];
                            *p = (*p & 0xf000) + texture;
                            break;
                        }
                    }
                    break;
                case 1:
                    if (groundLights[lamp->type].onTime < lamp->time) {
                        lamp->time = 0;
                        lamp->isOn = 0;
                        texture = groundLights[lamp->type].offTexture;
                        if (texture < 0)
                            texture = groundLights[lamp->type].onTexture;
                        texture &= 0xfff;
                        switch (lamp->layer) {
                        case 0:
                            p = &groundSquares[z][x].texture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 1:
                            p = &groundBoxes[z][x].textures[lamp->side];
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 2:
                            p = &cavernSquares[z][x].floorTexture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 3:
                            p = &cavernSquares[z][x].ceilingTexture;
                            *p = (*p & 0xf000) + texture;
                            break;
                        case 4:
                            p = &cavernBoxes[z][x].textures[lamp->side];
                            *p = (*p & 0xf000) + texture;
                            break;
                        }
                    }
                    break;
                }
                if (lamp->isOn == 1) {
                    lights[lightCount] = lamp->light;
                    countLight();
                }
                break;
            }
    }
}

/* Is something between a light and a place? A sixteenth at both ends does not count. Nothing calls it */
int lightIsHidden(VEC *from, VEC *to)
{
    int dx, dy, dz;
    VEC start, end;

    dx = DELTA(to->x, from->x);
    dy = DELTA(to->y, from->y);
    dz = DELTA(to->z, from->z);
    start = *from;
    end = *to;
    start.x += dx / 16;
    start.y += dy / 16;
    start.z += dz / 16;
    end.x -= dx / 16;
    end.y -= dy / 16;
    end.z -= dz / 16;
    return groundBetween(&start, &end);
}

/* How much a light gives at a place, "way" from it */
int lightFrom(VEC *at, VEC *way, LIGHT *light)
{
    int z, r, n, dot, x, edge;

    x = computeGridX(at->x);
    z = computeGridZ(at->z);
    r = lengthOfVector(way);
    switch (light->kind) {
    case 1:
        n = mulDiv(light->brightness, light->size - r, light->size);
        break;
    case 2:
        dot = fixMul(light->way.x, way->x) + fixMul(light->way.y, way->y) + fixMul(light->way.z, way->z);
        edge = fixMul(r, light->cosAngle);
        if (edge < dot)
            n = light->brightness;
        else
            n = 0;
        break;
    case 4:
        n = light->brightness;
        break;
    }
    return n;
}

/* Puts a light into the squares that it reaches, ten in each */
void putLight(LIGHT *light, int x, int z, int radius)
{
    int i, j, k;

    for (i = x - radius; i <= x + radius; i++)
        for (j = z - radius; j <= z + radius; j++)
            if (i >= 0 && j >= 0 && i <= 20 && j <= 20)
                for (k = 0; k < 10; k++)
                    if (!lightGrid[j][i][k]) {
                        lightGrid[j][i][k] = light;
                        break;
                    }
}

void sortLights(void)
{
    int z, x, i;
    LIGHT *light;

    x = computeGridX(eyeX);
    z = computeGridZ(eyeZ);
    lightGridX = x - 10 & 127;
    lightGridZ = z - 10 & 127;
    memset(lightGrid, 0, sizeof(lightGrid));
    for (i = 0; i < lightCount; i++) {
        light = &lights[i];
        x = computeGridX(light->at.x) - lightGridX & 127;
        z = computeGridZ(light->at.z) - lightGridZ & 127;
        putLight(light, x, z, light->size / 0x80000);
    }
}

/* What all the lights near a place give together */
int groundLightAt(VEC *at)
{
    int x, z, i, light;
    VEC way;
    LIGHT **p;

    x = computeGridX(at->x) - lightGridX & 127;
    z = computeGridZ(at->z) - lightGridZ & 127;
    if (x < 0)
        return 0;
    if (z < 0)
        return 0;
    if (x > 20)
        return 0;
    if (z > 20)
        return 0;
    p = lightGrid[z][x];
    if (!*p)
        return 0;
    light = 0;
    for (i = 0; i < 10; i++) {
        LIGHT *source = p[i];

        if (!source)
            break;
        way.x = DELTA(at->x, source->at.x);
        if (abs(way.x) < source->size) {
            way.y = DELTA(at->y, source->at.y);
            if (abs(way.y) < source->size) {
                way.z = DELTA(at->z, source->at.z);
                if (abs(way.z) < source->size)
                    light += lightFrom(at, &way, source);
            }
        }
    }
    if (light > 65535)
        light = 65535;
    if (light < 0)
        light = 0;
    return light;
}

void countLamp(void)
{
    lampCount++;
    if (lampCount > 500)
        error("Too many light sources!!");
}

/* A lamp of the level, with up to three lights */
void addGroundLight(int z, int x, int layer, int side, VEC *at, VEC *way, int texture)
{
    int type;
    LIGHT light;
    LAMP *lamp;

    texture &= 0xfff;
    type = lampOfTexture[texture];
    if ((char)groundLights[type].flags & 2) {
        lamp = &lamps[lampCount];
        setSpotLight(&light, at, groundLights[type].size, groundLights[type].brightness, way);
        lamp->light = light;
        if ((groundLights[type].onTime || groundLights[type].offTime) && groundLights[type].blinkStrength >= groundLights[type].strength) {
            lamp->state = 2;
            lamp->isOn = groundLights[type].startsOn;
        } else {
            if (lampTexture(texture) != 2)
                lamp->state = 1;
            else
                lamp->state = 0;
            lamp->isOn = 0;
        }
        lamp->z = z;
        lamp->x = x;
        lamp->layer = layer;
        lamp->side = side;
        lamp->type = type;
        lamp->time = 0;
        lamp->strength = groundLights[type].strength;
        countLamp();
    }
    if ((char)groundLights[type].flags & 4) {
        lamp = &lamps[lampCount];
        setEvenLight(&light, at, 0x10000, groundLights[type].brightness);
        lamp->light = light;
        if ((groundLights[type].onTime || groundLights[type].offTime) && groundLights[type].blinkStrength >= groundLights[type].strength) {
            lamp->state = 2;
            lamp->isOn = groundLights[type].startsOn;
        } else {
            if (lampTexture(texture) != 2)
                lamp->state = 1;
            else
                lamp->state = 0;
            lamp->isOn = 0;
        }
        lamp->z = z;
        lamp->x = x;
        lamp->layer = layer;
        lamp->side = side;
        lamp->type = type;
        lamp->time = 0;
        lamp->strength = groundLights[type].strength;
        countLamp();
    }
    if ((char)groundLights[type].flags & 1) {
        lamp = &lamps[lampCount];
        setRoundLight(&light, at, groundLights[type].size, groundLights[type].brightness);
        lamp->light = light;
        if ((groundLights[type].onTime || groundLights[type].offTime) && groundLights[type].blinkStrength >= groundLights[type].strength) {
            lamp->state = 2;
            lamp->isOn = groundLights[type].startsOn;
        } else {
            if (lampTexture(texture) != 2)
                lamp->state = 1;
            else
                lamp->state = 0;
            lamp->isOn = 0;
        }
        lamp->z = z;
        lamp->x = x;
        lamp->layer = layer;
        lamp->side = side;
        lamp->type = type;
        lamp->time = 0;
        lamp->strength = groundLights[type].strength;
        countLamp();
    }
}

/* The middle of a side of a box, and where it looks */
void boxSide(BOXSQUARE *box, int z, int x, int side, VEC *at, VEC *way)
{
    way->x = 0;
    way->z = 0;
    way->y = 0;
    switch (side) {
    case 0:
        at->x = (x << 19) + 0x40000;
        at->z = z << 19;
        at->y = (box->top - box->bottom) / 2 + box->bottom << 8;
        way->z = -65535;
        break;
    case 1:
        at->x = (x << 19) + 0x40000;
        at->z = (z + 1 & 127) << 19;
        at->y = (box->top - box->bottom) / 2 + box->bottom << 8;
        way->z = 65535;
        break;
    case 2:
        at->x = (x + 1 & 127) << 19;
        at->z = (z << 19) + 0x40000;
        at->y = (box->top - box->bottom) / 2 + box->bottom << 8;
        way->x = 65535;
        break;
    case 3:
        at->x = x << 19;
        at->z = (z << 19) + 0x40000;
        at->y = (box->top - box->bottom) / 2 + box->bottom << 8;
        way->x = -65535;
        break;
    case 4:
        at->x = (x << 19) + 0x40000;
        at->z = (z << 19) + 0x40000;
        at->y = box->top << 8;
        way->y = 65535;
        break;
    case 5:
        at->x = (x << 19) + 0x40000;
        at->z = (z << 19) + 0x40000;
        at->y = box->bottom << 8;
        way->y = -65535;
        break;
    }
}

/* Is a texture that of a lamp? 1 if it is on, 2 if it is off */
int lampTexture(int texture)
{
    int i;

    texture &= 0xfff;
    for (i = 0; i < groundLightCount; i++) {
        if (groundLights[i].onTexture == texture)
            return 1;
        if (groundLights[i].offTexture == texture)
            return 2;
    }
    return 0;
}

/* Finds all lamps of the level by their textures */
void placeGroundLights(void)
{
    VEC way, at;
    int z, side, x;
    BOXSQUARE *box;

    lampCount = 0;
    for (z = 0; z < 128; z++)
        for (x = 0; x < 128; x++) {
            if (lampTexture(groundSquares[z][x].texture)) {
                at.x = (x << 19) + 0x40000;
                at.z = (z << 19) + 0x40000;
                at.y = groundHeight(at.z, at.x);
                way = groundNormal(at.z, at.x);
                addGroundLight(z, x, 0, 0, &at, &way, groundSquares[z][x].texture);
            }
            if (lampTexture(cavernSquares[z][x].floorTexture)) {
                at.x = (x << 19) + 0x40000;
                at.z = (z << 19) + 0x40000;
                at.y = cavernHeight(at.z, at.x);
                way = cavernFloorNormal(at.z, at.x);
                addGroundLight(z, x, 2, 0, &at, &way, cavernSquares[z][x].floorTexture);
            }
            if (lampTexture(cavernSquares[z][x].ceilingTexture)) {
                at.x = (x << 19) + 0x40000;
                at.z = (z << 19) + 0x40000;
                at.y = cavernTop(at.z, at.x);
                way = cavernCeilingNormal(at.z, at.x);
                addGroundLight(z, x, 3, 0, &at, &way, cavernSquares[z][x].ceilingTexture);
            }

            for (side = 0; side < 6; side++) {
                box = &groundBoxes[z][x];
                if (lampTexture(box->textures[side])) {
                    boxSide(box, z, x, side, &at, &way);
                    addGroundLight(z, x, 1, side, &at, &way, box->textures[side]);
                }
                box = &cavernBoxes[z][x];
                if (lampTexture(box->textures[side])) {
                    boxSide(box, z, x, side, &at, &way);
                    addGroundLight(z, x, 4, side, &at, &way, box->textures[side]);
                }
            }
        }
}

/* The numbers of the lamps' textures; those that the level does not have are added */
void addLightTextures(void)
{
    int i;

    for (i = 0; i < groundLightCount; i++) {
        int j, hasOn, hasOff, hasBroken;
        for (j = 0; j < strlen(groundLights[i].onName); j++)
            groundLights[i].onName[j] = toupper(groundLights[i].onName[j]);
        hasBroken = 0;
        hasOff = 0;
        hasOn = 0;
        for (j = 0; j < groundTextureCount; j++) {
            if (!strcmp(groundLights[i].onName, groundTextures[j].name)) {
                hasOn = 1;
                groundLights[i].onTexture = j;
            }
            if (!strcmp(groundLights[i].offName, groundTextures[j].name)) {
                hasOff = 1;
                groundLights[i].offTexture = j;
            }
            if (!strcmp(groundLights[i].brokenName, groundTextures[j].name)) {
                hasBroken = 1;
                groundLights[i].brokenTexture = j;
            }
        }
        if (!hasOn) {
            groundLights[i].onTexture = groundTextureCount;
            strcpy(groundTextures[groundTextureCount].name, groundLights[i].onName);
            groundTextures[groundTextureCount].changed = 0;
            groundTextureCount++;
            if (groundTextureCount >= 1024)
                error("Too many flippin textures 1");
        }
        if (!hasOff) {
            groundLights[i].offTexture = groundTextureCount;
            strcpy(groundTextures[groundTextureCount].name, groundLights[i].offName);
            groundTextures[groundTextureCount].changed = 0;
            groundTextureCount++;
            if (groundTextureCount >= 1024)
                error("Too many flippin textures 2");
        }
        if (!hasBroken) {
            groundLights[i].brokenTexture = groundTextureCount;
            strcpy(groundTextures[groundTextureCount].name, groundLights[i].brokenName);
            groundTextures[groundTextureCount].changed = 0;
            groundTextureCount++;
            if (groundTextureCount >= 1024)
                error("Too many flippin textures 3");
        }
    }
    for (i = 0; i < groundTextureCount; i++)
        isLampTexture[i] = 0;
    for (i = 0; i < groundLightCount; i++) {
        isLampTexture[groundLights[i].onTexture] = 1;
        lampOfTexture[groundLights[i].onTexture] = i;
    }
}

/* The kinds of lamps of a level: its name with .glt. Old files have only the size and the brightness */
void readGroundLight(char *name)
{
    int i, n;
    char s[256], *extension;
    FILE *f;

    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("Bad ext ground light");
    sprintf(extension, ".glt");
    if (!fileSize("data", s)) {
        groundLightCount = 0;
        return;
    }
    f = openFile("data", s, "rt");
    if (!f) {
        groundLightCount = 0;
        return;
    }
    fscanf(f, "%d\n", &groundLightCount);
    i = 0;
    while (i < groundLightCount) {
        fscanf(f, "%s\n", groundLights[i].onName);
        fscanf(f, "%s\n", groundLights[i].offName);
        fscanf(f, "%s\n", groundLights[i].brokenName);
        fscanf(f, "%s\n", s);
        n = 0;
        for (extension = strchr(s, ','); extension; extension = strchr(extension + 1, ','))
            n++;
        if (n < 2) {
            sscanf(s, "%d,%d\n", &groundLights[i].size, &groundLights[i].brightness);
            groundLights[i].onTime = 0;
            groundLights[i].offTime = 0;
            groundLights[i].strength = 1;
            groundLights[i].blinkStrength = 0;
            groundLights[i].flags = 6;
            groundLights[i].startsOn = 1;
        } else {
            sscanf(s, "%d,%d,%d,%d,%d\n", &groundLights[i].size, &groundLights[i].brightness, &groundLights[i].onTime, &groundLights[i].flags, &groundLights[i].startsOn);
            fscanf(f, "%d,%d,%d\n", &groundLights[i].offTime, &groundLights[i].strength, &groundLights[i].blinkStrength);
        }
        i++;
    }
    fclose(f);
}

/* Of the level editor. Nothing calls it */
void writeGroundLight(char *name)
{
    char s[80], *extension;
    int i;
    FILE *f;

    strcpy(s, name);
    extension = strchr(s, '.');
    if (!extension)
        error("Bad ext ground light");
    sprintf(extension, ".glt");
    f = openFile("data", s, "wt");
    if (!f)
        error("Unable to write ground light");
    fprintf(f, "%d\n", groundLightCount);
    for (i = 0; i < groundLightCount; i++) {
        fprintf(f, "%s\n", groundLights[i].onName);
        fprintf(f, "%s\n", groundLights[i].offName);
        fprintf(f, "%s\n", groundLights[i].brokenName);
        fprintf(f, "%d,%d,%d,%d,%d\n", groundLights[i].size, groundLights[i].brightness, groundLights[i].onTime, groundLights[i].flags, groundLights[i].startsOn);
        fprintf(f, "%d,%d,%d\n", groundLights[i].offTime, groundLights[i].strength, groundLights[i].blinkStrength);
    }
    fclose(f);
}

/* A shot can break a lamp: 1 if it did. The lamp gets the texture of a broken one */
int shotHitsLamp(int z, int x, int y, int lastZ, int lastX, int lastY)
{
    VEC last, at;
    HIT hit;
    int layer, squareX, squareZ, broke, high, texture, j, to, i;

    broke = 0;

    if (lastY < y)
        layer = layerAt(z, x, y);
    else
        layer = layerAbove(z, x, y);
    squareZ = computeGridZ(z);
    squareX = computeGridX(x);
    last.x = lastX;
    last.z = lastZ;
    last.y = lastY;
    at.x = x;
    at.y = y;
    at.z = z;
    hit.distance = 65536;
    hit.hit = 0;
    texture = -1;
    switch (layer) {
    case 0:
        texture = groundSquares[squareZ][squareX].texture;
        break;
    case 1:
        intersectingBoxSurface(&last, &at, squareX, squareZ, layer, &hit);
        if (hit.hit)
            texture = groundBoxes[squareZ][squareX].textures[hit.side];
        break;
    case 2:
        texture = cavernSquares[squareZ][squareX].floorTexture;
        break;
    case 3:
        texture = cavernSquares[squareZ][squareX].ceilingTexture;
        break;
    case 4:
        intersectingBoxSurface(&last, &at, squareX, squareZ, layer, &hit);
        if (hit.hit)
            texture = cavernBoxes[squareZ][squareX].textures[hit.side];
        break;
    }
    if (texture < 0)
        return 0;
    to = -1;
    high = texture & 0xf000;
    texture &= 0xfff;
    to = -1;
    for (i = 0; groundLightCount > i; i++)
        if (groundLights[i].onTexture == texture || texture == groundLights[i].offTexture) {
            if (strlen(groundLights[i].brokenName))
                for (j = 0; j < lampCount; j++) {
                    LAMP *lamp = &lamps[j];

                    if (lamp->z == squareZ && lamp->x == squareX && lamp->layer == layer && lamp->state != 3) {
                        lamp->strength--;
                        if (lamp->strength <= 0) {
                            lamp->state = 3;
                            broke = 1;
                            to = groundLights[i].brokenTexture;
                            if (to < 0)
                                to = groundLights[i].onTexture;
                        } else if (groundLights[lamp->type].blinkStrength >= lamp->strength) {
                            lamp->state = 2;
                            lamp->time = 0;
                        }
                    }
                }
            break;
        }
    if (to >= 0) {
        to &= 0xfff;
        to += high;
        switch (layer) {
        case 0:
            groundSquares[squareZ][squareX].texture = to;
            break;
        case 1:
            groundBoxes[squareZ][squareX].textures[hit.side] = to;
            break;
        case 2:
            cavernSquares[squareZ][squareX].floorTexture = to;
            break;
        case 3:
            cavernSquares[squareZ][squareX].ceilingTexture = to;
            break;
        case 4:
            cavernBoxes[squareZ][squareX].textures[hit.side] = to;
            break;
        }
    }
    return broke;
}

void emptyLightTextures(void)
{
}
