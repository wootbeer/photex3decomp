/* quake.c: ground and boxes that rise and sink: "ground quakes" are areas of the ground or of a cavern, "box quakes"
   single boxes, such as doors and lifts. Something starts them: a shot, a goal, a box that was hit, another quake */

#include "game.h"

enum { AT_REST, RISING, HIGH, SINKING, LOW, STARTED };
enum { BY_ITSELF, BY_SHOT, BY_GOAL, BY_BOX, BY_QUAKE };

/* sounds: when it begins to rise, begins to sink, is high, is low; the fifth is not played */
typedef struct {
    unsigned char used;
    short high, low;
    unsigned char state;
    int id;
    int x1, z1, x2, z2;
    int level;                          /* 1: the ground, 2: the floor of the cavern, 3: its ceiling */
    int triggerValue, triggerX;          /* the weapon, the goal, the quake or the square that starts it */
    unsigned char triggerLevel;
    int delay;
    unsigned char down;                 /* sinks first */
    int riseTime, highTime, sinkTime, lowTime;
    int clock;
    unsigned char phase;
    char repeat;
    char sounds[5][13];
    unsigned starts:1, bothWays:1, trigger:4;
} GROUNDQUAKE;

typedef struct {
    unsigned char used;
    short high, low;
    unsigned char state;
    int id;
    int x, z;
    unsigned char level;                /* 1: the ground, 2: a cavern */
    int triggerValue, triggerX;
    unsigned char triggerLevel;
    int delay;
    unsigned char down;
    int riseTime, highTime, sinkTime, lowTime;
    int clock;
    unsigned char phase;
    char repeat;
    int top, bottom;
    char sounds[5][13];
    char isSwitch, lit;                 /* a switch shows by its texture whether another box is open */
    char litTexture[13], darkTexture[13];
    short litNumber, darkNumber;
    int watchBox;
    unsigned starts:1, needsHit:1, bothWays:1, trigger:4;
} BOXQUAKE;

extern GROUNDQUAKE groundQuakes[250];
extern BOXQUAKE boxQuakes[250];
extern int groundQuakeCount, boxQuakeCount;
extern unsigned char groundColors[];

#define BOX_OF(q) ((q)->level == 1 ? &groundBoxes[(q)->z][(q)->x] : &cavernBoxes[(q)->z][(q)->x])
#define PLAY(n) \
    if (quake->sounds[n][0]) \
        playSFXPan(quake->sounds[n], 4, &at);

void sendQuake(int number, int box, int x, int y, int z);
void findSwitchTextures(BOXQUAKE *quake);
void setSwitch(BOXQUAKE *quake, int lit);
void updateSwitch(BOXQUAKE *quake);
void startBoxQuake(int number, int x, int y, int z);
void startGroundQuake(int number);

GROUNDQUAKE groundQuakes[250];
BOXQUAKE boxQuakes[250];
int boxQuakeCount, groundQuakeCount;

void initEarthQuake(void)
{
    int i;

    groundQuakeCount = 0;
    boxQuakeCount = 0;
    for (i = 0; i < 250; i++) {
        groundQuakes[i].used = 0;
        boxQuakes[i].watchBox = -1;
        boxQuakes[i].used = 0;
    }
}

/* As initEarthQuake, but the counts stay. Nothing calls it; it stands where Fury3 has killEarthQuake */
void killEarthQuake(void)
{
    int i;

    for (i = 0; i < 250; i++) {
        groundQuakes[i].used = 0;
        boxQuakes[i].watchBox = -1;
        boxQuakes[i].used = 0;
    }
}

#define READ_NAME(to) \
    fgets(name, 15, f); \
    *strchr(name, '\n') = 0; \
    if (!strcmp(name, "NULL")) \
        name[0] = 0; \
    strcpy(to, name);

void loadEarthQuake(char *file)
{
    FILE *f;
    char name[16];
    int i, repeat, starts, bothWays, trigger, needsHit, length;
    char s[80];
    char c;

    groundQuakeCount = 0;
    boxQuakeCount = 0;
    f = openFile("data", file, "rt");
    if (f) {
        fgets(s, 80, f);
        fscanf(f, "%d\n", &groundQuakeCount);
        for (i = 0; i < groundQuakeCount; i++) {
            GROUNDQUAKE *quake = &groundQuakes[i];

            fgets(s, 80, f);
            fscanf(f, "%d\n", &quake->used);
            fscanf(f, "%d,%d\n", &quake->high, &quake->low);
            fscanf(f, "%d,%d,%d,%d,%d\n", &quake->x1, &quake->z1, &quake->x2, &quake->z2, &quake->level);
            fscanf(f, "%d,%d,%d,%d\n", &quake->triggerValue, &quake->triggerX, &quake->triggerLevel, &quake->delay);
            fscanf(f, "%d,%d,%d,%d,%d\n", &quake->down, &quake->riseTime, &quake->highTime, &quake->sinkTime, &quake->lowTime);
            fscanf(f, "%d,%d,%d,%d\n", &repeat, &starts, &bothWays, &trigger);
            READ_NAME(quake->sounds[0])
            READ_NAME(quake->sounds[1])
            READ_NAME(quake->sounds[2])
            READ_NAME(quake->sounds[3])
            READ_NAME(quake->sounds[4])
            quake->state = AT_REST;
            quake->clock = 0;
            quake->phase = 0;
            quake->repeat = repeat;
            quake->starts = starts ? 1 : 0;
            quake->bothWays = bothWays ? 1 : 0;
            quake->trigger = trigger;
            c = getc(f);
            if (c == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &quake->id);
            } else
                ungetc(c, f);
        }
        fgets(s, 80, f);
        length = strlen(s);
        if (!length)
            boxQuakeCount = 0;
        fscanf(f, "%d\n", &boxQuakeCount);
        if (boxQuakeCount < 0)
            boxQuakeCount = 0;
        for (i = 0; i < boxQuakeCount; i++) {
            BOXQUAKE *quake = &boxQuakes[i];

            fgets(s, 80, f);
            fscanf(f, "%d\n", &quake->used);
            fscanf(f, "%d,%d\n", &quake->high, &quake->low);
            fscanf(f, "%d,%d,%d\n", &quake->z, &quake->x, &quake->level);
            fscanf(f, "%d,%d,%d,%d\n", &quake->triggerValue, &quake->triggerX, &quake->triggerLevel, &quake->delay);
            fscanf(f, "%d,%d,%d,%d,%d\n", &quake->down, &quake->riseTime, &quake->highTime, &quake->sinkTime, &quake->lowTime);
            fscanf(f, "%d,%d,%d,%d,%d\n", &repeat, &starts, &needsHit, &bothWays, &trigger);
            READ_NAME(quake->sounds[0])
            READ_NAME(quake->sounds[1])
            READ_NAME(quake->sounds[2])
            READ_NAME(quake->sounds[3])
            READ_NAME(quake->sounds[4])
            quake->state = AT_REST;
            quake->clock = 0;
            quake->phase = 0;
            quake->repeat = repeat;
            quake->starts = starts ? 1 : 0;
            quake->needsHit = needsHit ? 1 : 0;
            quake->bothWays = bothWays ? 1 : 0;
            quake->trigger = trigger;
            quake->id = 0;
            if (quake->trigger != BY_BOX) {
                quake->triggerX = 0;
                quake->triggerLevel = 0;
            }
            c = getc(f);
            if (c == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &quake->id);
            } else
                ungetc(c, f);
            c = getc(f);
            if (c == '@') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &quake->isSwitch);
                READ_NAME(quake->litTexture)
                READ_NAME(quake->darkTexture)
            } else {
                ungetc(c, f);
                quake->isSwitch = 0;
                quake->litTexture[0] = 0;
                quake->darkTexture[0] = 0;
            }
            quake->litNumber = -1;
            quake->watchBox = -1;
            quake->lit = -1;
            quake->darkNumber = -1;
        }
        fclose(f);
    }
}

#define WRITE_NAME(s) \
    if (strlen(s)) \
        fprintf(f, "%s\n", s); \
    else \
        fprintf(f, "NULL\n");

void saveEarthQuake(char *file)
{
    int i;
    FILE *f;

    f = openFile("data", file, "wt");
    if (f) {
        fprintf(f, "-------- Ground Quake Count -------\n");
        fprintf(f, "%d\n", groundQuakeCount);
        for (i = 0; i < groundQuakeCount; i++) {
            GROUNDQUAKE *quake = &groundQuakes[i];

            fprintf(f, "------- Ground Quake Entry %d-------\n", i + 1);
            fprintf(f, "%d\n", quake->used);
            fprintf(f, "%d,%d\n", quake->high, quake->low);
            fprintf(f, "%d,%d,%d,%d,%d\n", quake->x1, quake->z1, quake->x2, quake->z2, quake->level);
            fprintf(f, "%d,%d,%d,%d\n", quake->triggerValue, quake->triggerX, quake->triggerLevel, quake->delay);
            fprintf(f, "%d,%d,%d,%d,%d\n", quake->down, quake->riseTime, quake->highTime, quake->sinkTime, quake->lowTime);
            fprintf(f, "%d,%d,%d,%d\n", quake->repeat, quake->starts, quake->bothWays, quake->trigger);
            WRITE_NAME(quake->sounds[0])
            WRITE_NAME(quake->sounds[1])
            WRITE_NAME(quake->sounds[2])
            WRITE_NAME(quake->sounds[3])
            WRITE_NAME(quake->sounds[4])
            fprintf(f, "!--Additional quake info--\n");
            fprintf(f, "%d\n", quake->id);
        }
        fprintf(f, "-------- Box Quake Count --------\n");
        fprintf(f, "%d\n", boxQuakeCount);
        for (i = 0; i < boxQuakeCount; i++) {
            BOXQUAKE *quake = &boxQuakes[i];

            fprintf(f, "-------- Box Quake Entry %d --------\n", i + 1);
            fprintf(f, "%d\n", quake->used);
            fprintf(f, "%d,%d\n", quake->high, quake->low);
            fprintf(f, "%d,%d,%d\n", quake->z, quake->x, quake->level);
            fprintf(f, "%d,%d,%d,%d\n", quake->triggerValue, quake->triggerX, quake->triggerLevel, quake->delay);
            fprintf(f, "%d,%d,%d,%d,%d\n", quake->down, quake->riseTime, quake->highTime, quake->sinkTime, quake->lowTime);
            fprintf(f, "%d,%d,%d,%d,%d\n", quake->repeat, quake->starts, quake->needsHit, quake->bothWays, quake->trigger);
            WRITE_NAME(quake->sounds[0])
            WRITE_NAME(quake->sounds[1])
            WRITE_NAME(quake->sounds[2])
            WRITE_NAME(quake->sounds[3])
            WRITE_NAME(quake->sounds[4])
            fprintf(f, "!--Additional quake info--\n");
            fprintf(f, "%d\n", quake->id);
            fprintf(f, "@--Box quake switch info--\n");
            fprintf(f, "%d\n", quake->isSwitch);
            WRITE_NAME(quake->litTexture)
            WRITE_NAME(quake->darkTexture)
        }
        fclose(f);
    }
}

/* A shot has hit something there: a box that waits for this weapon starts */
void hitBoxQuake(int z, int x, int y, int weapon)
{
    int i, squareX, squareZ, height, level;

    squareX = computeGridX(x);
    squareZ = computeGridZ(z);
    height = y / 256;
    for (i = 0; i < boxQuakeCount; i++) {
        BOXQUAKE *quake = &boxQuakes[i];

        if (height < 0)
            level = 2;
        else
            level = 1;
        if (quake->x == squareX && quake->z == squareZ && quake->level == level && quake->top >= height && quake->bottom <= height
            && quake->used && (quake->trigger == BY_SHOT && !quake->state || quake->needsHit) && (quake->triggerValue < 0
                || quake->triggerValue == weapon)) {
            startBoxQuake(i, x, y, z);
            if (netGame)
                sendQuake(i, 1, x, y, z);
            return;
        }
    }
}

/* The same for the ground */
void hitGroundQuake(int z, int x, int y, int weapon)
{
    int inside, level, inX, squareX, squareZ, height, shipX, shipZ, i, inZ;

    squareX = computeGridX(x);
    squareZ = computeGridZ(z);
    height = y / 256;
    shipX = computeGridX(ship.at.x);
    shipZ = computeGridZ(ship.at.z);
    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *quake = &groundQuakes[i];

        if (height < 0) {
            heightBelow(z, x, y);
            level = (cavernSquares[squareZ][squareX].ceiling <= height) + 2;
        } else
            level = 1;
        inside = 0;
        if (quake->x2 >= quake->x1 && quake->z1 <= quake->z2) {
            if (squareX >= quake->x1 && squareX <= quake->x2 && squareZ >= quake->z1 && squareZ <= quake->z2
                && quake->level == level)
                inside = 1;
        } else {
            inX = 0;
            inZ = 0;
            if (quake->x2 < quake->x1) {
                if (squareX >= quake->x1 || quake->x2 >= squareX)
                    inX = 1;
            } else if (squareX >= quake->x1 && squareX <= quake->x2)
                inX = 1;
            if (quake->z2 < quake->z1) {
                if (squareZ >= quake->z1 || squareZ <= quake->z2)
                    inZ = 1;
            } else if (squareZ >= quake->z1 && squareZ <= quake->z2)
                inZ = 1;
            if (inX == 1 && inZ == 1 && quake->level == level)
                inside = 1;
        }
        if (inside == 1 && quake->level == level && quake->used && quake->trigger == BY_SHOT && !quake->state
            && (quake->triggerValue < 0 || quake->triggerValue == weapon)) {
            startGroundQuake(i);
            if (netGame)
                sendQuake(i, 0, x, y, z);
            return;
        }
    }
}

void startGroundQuake(int number)
{
    GROUNDQUAKE *quake = &groundQuakes[number];

    quake->clock = 0;
    quake->phase = 0;
    quake->state = STARTED;
}

/* A box that needs a hit explodes and is gone */
void startBoxQuake(int number, int x, int y, int z)
{
    BODY body;
    BOXSQUARE *box;
    BOXQUAKE *quake = &boxQuakes[number];

    if (quake->needsHit) {
        box = BOX_OF(quake);
        body.at.x = x;
        body.at.y = y;
        body.at.z = z;
        newExplosion(&body.at, 65536, 0, 1);
        box->bottom = 0;
        box->top = 0;
        quake->used = 0;
        quake->state = AT_REST;
        quake->bottom = 0;
        quake->top = 0;
    } else {
        quake->clock = 0;
        quake->phase = 0;
        quake->state = STARTED;
    }
}

void hitQuakes(int z, int x, int y, int weapon)
{
    hitBoxQuake(z, x, y, weapon);
    hitGroundQuake(z, x, y, weapon);
}

void startGoalBoxQuakes(int goal)
{
    int i;

    for (i = 0; i < boxQuakeCount; i++) {
        BOXQUAKE *quake = &boxQuakes[i];

        if (!quake->state && quake->trigger == BY_GOAL && quake->triggerValue == goal) {
            quake->clock = 0;
            quake->phase = 0;
            quake->state = STARTED;
        }
    }
}

void startGoalGroundQuakes(int goal)
{
    int i;

    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *quake = &groundQuakes[i];

        if (!quake->state && quake->trigger == BY_GOAL && quake->triggerValue == goal) {
            quake->clock = 0;
            quake->phase = 0;
            quake->state = STARTED;
        }
    }
}

/* What a goal that is reached sets in motion */
void startGoalQuakes(int goal)
{
    startGoalBoxQuakes(goal);
    startGoalGroundQuakes(goal);
}

/* The boxes that wait for another one, or for the quake with this number; the last of them */
BOXQUAKE *startNextBoxQuakes(int z, int x, int level, int id)
{
    BOXQUAKE *last;
    int i;

    last = 0;

    for (i = 0; boxQuakeCount > i; i++) {
        BOXQUAKE *quake = &boxQuakes[i];

        if (!quake->state && quake->trigger == BY_BOX) {
            if (quake->triggerValue == z && quake->triggerX == x && quake->triggerLevel == level) {
                quake->state = STARTED;
                quake->clock = 0;
                quake->phase = 0;
                last = quake;
            }
        } else if (!quake->state && quake->trigger == BY_QUAKE && quake->triggerValue == id && id) {
            quake->state = STARTED;
            quake->clock = 0;
            quake->phase = 0;
            last = quake;
        }
    }
    return last;
}

void startNextGroundQuakes(int z, int x, int level, int id)
{
    GROUNDQUAKE *last;
    int i;

    last = 0;

    for (i = 0; groundQuakeCount > i; i++) {
        GROUNDQUAKE *quake = &groundQuakes[i];

        if (!quake->state && quake->trigger == BY_BOX) {
            if (quake->triggerValue == z && quake->triggerX == x && quake->triggerLevel == level) {
                quake->state = STARTED;
                quake->clock = 0;
                quake->phase = 0;
                last = quake;
            }
        } else if (!quake->state && quake->trigger == BY_QUAKE && quake->triggerValue == id && id) {
            quake->state = STARTED;
            quake->clock = 0;
            quake->phase = 0;
            last = quake;
        }
    }
}

int boxQuakeStep(BOXQUAKE *quake, BOXSQUARE *box)
{
    int n = 0, size, way, time, frames, high, low;

    if (quake->state == RISING || quake->state == SINKING)
        switch (quake->used) {
        case 1:
            high = box->top;
            low = box->bottom;
            size = abs(high - low);
            high = quake->high;
            low = quake->low;
            way = high - size - low;
            if (frameTime > 0) {
                if (quake->state == RISING)
                    time = quake->riseTime;
                else
                    time = quake->sinkTime;
                frames = time / frameTime;
                if (frames == 0)
                    frames = 1;
                n = way / frames;
            } else
                n = 0;
            break;
        }
    return n;
}

/* How often it has moved: is this enough? */
#define IS_DONE (quake->repeat != 1 && (quake->bothWays && quake->phase >= 3 || !quake->bothWays))
#define BOX_DONE \
    if (quake->repeat != 2) { \
        quake->state = AT_REST; \
        quake->phase = 0; \
    } else { \
        setSwitch(quake, 1); \
        quake->used = 0; \
        quake->state = AT_REST; \
    }

void processBoxQuake(BOXQUAKE *quake)
{
    BOXSQUARE *box;
    VEC at;
    BOXQUAKE *next;
    int bottom, top, step, i;

    box = BOX_OF(quake);
    at.x = quake->x << 19;
    at.z = quake->z << 19;
    at.y = box->top;
    switch (quake->state) {
    case AT_REST:
        if (quake->repeat == 1 && quake->starts) {
            quake->state = STARTED;
            quake->clock = 0;
            quake->phase = 0;
        }
        quake->bottom = box->bottom;
        quake->top = box->top;
        updateSwitch(quake);
        break;
    case RISING:
        bottom = box->bottom;
        top = box->top;
        step = boxQuakeStep(quake, box);
        if (!quake->low && !quake->high || top + step >= quake->high) {
            PLAY(2)
            step = quake->low || quake->high ? quake->high - top : 0;
            if (quake->highTime > 0) {
                quake->state = HIGH;
                quake->clock = 0;
            } else {
                quake->phase++;
                if (IS_DONE) {
                    BOX_DONE
                } else
                    quake->state = SINKING;
                if (quake->state == SINKING)
                    PLAY(1)
            }
        }
        top += step;
        bottom += step;
        box->top = top;
        box->bottom = bottom;
        quake->bottom = bottom;
        quake->top = top;
        break;
    case HIGH:
        quake->clock += frameTime;
        if (quake->clock > quake->highTime) {
            quake->phase++;
            if (IS_DONE) {
                BOX_DONE
            } else
                quake->state = SINKING;
            if (quake->state == SINKING && quake->sounds[0][0])
                playSFXPan(quake->sounds[1], 4, &at);
        }
        break;
    case SINKING:
        bottom = box->bottom;
        top = box->top;
        step = boxQuakeStep(quake, box);
        if (!quake->low && !quake->high || bottom - step <= quake->low) {
            PLAY(3)
            step = quake->low || quake->high ? bottom - quake->low : 0;
            if (quake->lowTime > 0) {
                quake->state = LOW;
                quake->clock = 0;
            } else {
                quake->phase += 2;
                if (IS_DONE) {
                    BOX_DONE
                } else
                    quake->state = RISING;
                if (quake->state == RISING)
                    PLAY(0)
            }
        }
        top -= step;
        bottom -= step;
        box->bottom = bottom;
        box->top = top;
        quake->bottom = bottom;
        quake->top = top;
        break;
    case LOW:
        quake->clock += frameTime;
        if (quake->clock > quake->lowTime) {
            quake->phase += 2;
            if (IS_DONE) {
                BOX_DONE
            } else
                quake->state = RISING;
            if (quake->state == RISING)
                PLAY(0)
        }
        break;
    case STARTED:
        quake->clock += frameTime;
        if (quake->clock > quake->delay || quake->trigger == BY_ITSELF) {
            if (!quake->low && !quake->high) {
                quake->state = RISING;
                PLAY(0)
            } else
                switch (quake->down) {
                case 0:
                    quake->state = RISING;
                    if (quake->high <= box->top) {
                        quake->state = SINKING;
                        PLAY(1)
                    } else
                        PLAY(0)
                    break;
                case 1:
                    quake->state = SINKING;
                    if (quake->low >= box->bottom) {
                        quake->state = RISING;
                        PLAY(0)
                    } else
                        PLAY(1)
                    break;
                }
            next = startNextBoxQuakes(quake->z, quake->x, quake->level, quake->id);
            startNextGroundQuakes(-1, -1, -1, quake->id);
            if (quake->isSwitch && quake->watchBox == -1 && next) {
                for (i = 0; i < boxQuakeCount; i++)
                    if (&boxQuakes[i] == next) {
                        quake->watchBox = i;
                        break;
                    }
                if (i == boxQuakeCount)
                    error("processBoxQuake: no match for watchBox found");
            }
        }
        break;
    }
}

int groundQuakeStep(GROUNDQUAKE *quake)
{
    int n = 0, way, frames;

    if (quake->state == RISING || quake->state == SINKING) {
        way = quake->high - quake->low;
        if (frameTime > 0) {
            frames = quake->state == RISING ? quake->riseTime : quake->sinkTime;
            frames /= frameTime;
            if (!frames)
                frames = 1;
            n = way / frames;
        } else
            n = 0;
    }
    return n;
}

int groundQuakeFrames(GROUNDQUAKE *quake)
{
    int n = 0, frames;

    if (quake->state == RISING || quake->state == SINKING) {
        if (frameTime > 0) {
            if (quake->state == RISING)
                frames = quake->riseTime / frameTime;
            else
                frames = quake->sinkTime / frameTime;
            if (!frames)
                frames = 1;
            n = 0;
        } else
            n = 0;
    }
    return n;
}

#define GROUND_DONE \
    if (quake->repeat != 2) { \
        quake->state = AT_REST; \
        quake->phase = 0; \
    } else { \
        quake->used = 0; \
        quake->state = AT_REST; \
    }
#define MOVE_GROUND(op) \
    switch (quake->level) { \
    case 1: \
        groundSquares[z][x].height op step; \
        break; \
    case 2: \
        cavernSquares[z][x].floor op step; \
        break; \
    case 3: \
        cavernSquares[z][x].ceiling op step; \
        break; \
    }

/* A square of a quake of the third kind: it starts where the ship is, and each square moves alone */
void moveSquareAlone(GROUNDQUAKE *quake, int z, int x)
{
    int shipLevel, shipZ, step, height, shipX, level;
    VEC at;

    at.x = x << 19;
    at.z = z << 19;
    at.y = 0;
    shipX = computeGridX(ship.at.x);
    shipZ = computeGridZ(ship.at.z);
    shipLevel = (ship.at.y <= 0) + 1;
    switch (quake->level) {
    case 1:
        height = groundSquares[z][x].height;
        level = 1;
        break;
    case 2:
        height = cavernSquares[z][x].floor;
        level = 2;
        break;
    case 3:
        height = cavernSquares[z][x].ceiling;
        level = 2;
        break;
    }
    switch (quake->state) {
    case AT_REST:
        if (shipX && z == shipZ && level == shipLevel) {
            switch (quake->down) {
            case 0:
                quake->state = RISING;
                if (quake->high <= height) {
                    quake->state = SINKING;
                    PLAY(1)
                } else
                    PLAY(0)
                break;
            case 1:
                quake->state = SINKING;
                if (quake->low >= height) {
                    quake->state = RISING;
                    PLAY(0)
                } else if (quake->sounds[1][0])
                    playSFXPan(quake->sounds[0], 4, &at);
                break;
            }
            startNextGroundQuakes(z, shipX, quake->level, quake->id);
            startNextBoxQuakes(-1, -1, -1, quake->id);
        }
        break;
    case RISING:
        step = groundQuakeStep(quake);
        if (height + step > quake->high) {
            PLAY(2)
            step = quake->high - height;
            if (quake->highTime > 0) {
                quake->state = HIGH;
                quake->clock = 0;
            } else {
                quake->phase++;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    quake->state = SINKING;
                if (quake->state == SINKING)
                    PLAY(1)
            }
        }
        MOVE_GROUND(+=)
        break;
    case HIGH:
        quake->clock += frameTime;
        if (quake->clock > quake->highTime) {
            quake->phase++;
            if (IS_DONE) {
                GROUND_DONE
            } else
                quake->state = SINKING;
            if (quake->state == SINKING)
                PLAY(1)
        }
        break;
    case SINKING:
        step = groundQuakeStep(quake);
        if (height - step < quake->low) {
            PLAY(3)
            step = height - quake->low;
            if (quake->lowTime > 0) {
                quake->state = LOW;
                quake->clock = 0;
            } else {
                quake->phase += 2;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    quake->state = RISING;
                if (quake->state == RISING)
                    PLAY(0)
            }
        }
        MOVE_GROUND(-=)
        break;
    case LOW:
        quake->clock += frameTime;
        if (quake->clock > quake->lowTime) {
            quake->phase += 2;
            if (IS_DONE) {
                GROUND_DONE
            } else
                quake->state = RISING;
            if (quake->state == RISING)
                PLAY(0)
        }
        break;
    case STARTED:
        quake->clock += frameTime;
        if (quake->clock > quake->delay) {
            switch (quake->down) {
            case 0:
                quake->state = RISING;
                if (quake->high <= height) {
                    quake->state = SINKING;
                    PLAY(1)
                } else
                    PLAY(0)
                break;
            case 1:
                quake->state = SINKING;
                if (quake->low >= height) {
                    quake->state = RISING;
                    PLAY(0)
                } else
                    PLAY(1)
                break;
            }
            startNextGroundQuakes(z, x, quake->level, quake->id);
            startNextBoxQuakes(-1, -1, -1, quake->id);
        }
        break;
    }
}

void emptyQuake(int x, int y, int z)
{
}

/* A square of the first kind: all move together, and only the last one changes the state */
void moveSquare(GROUNDQUAKE *quake, int z, int x, int isLast)
{
    VEC at;
    int height, step;

    at.x = x << 19;
    at.z = z << 19;
    at.y = 0;
    switch (quake->level) {
    case 1:
        height = groundSquares[z][x].height;
        break;
    case 2:
        height = cavernSquares[z][x].floor;
        break;
    case 3:
        height = cavernSquares[z][x].ceiling;
        break;
    }
    switch (quake->state) {
    case AT_REST:
        if (quake->repeat == 1 && quake->starts && isLast) {
            quake->state = STARTED;
            quake->clock = 0;
            quake->phase = 0;
        }
        break;
    case RISING:
        step = groundQuakeStep(quake);
        if (!quake->low && !quake->high || height + step > quake->high) {
            PLAY(2)
            step = quake->low || quake->high ? quake->high - height : 0;
            if (quake->highTime > 0) {
                if (isLast) {
                    quake->state = HIGH;
                    quake->clock = 0;
                }
            } else {
                quake->phase++;
                if (quake->repeat != 1) {
                    if (quake->bothWays && quake->phase >= 3 || !quake->bothWays) {
                        if (isLast) {
                            GROUND_DONE
                        }
                    } else if (isLast)
                        quake->state = SINKING;
                } else if (isLast)
                    quake->state = SINKING;
                if (quake->state == SINKING)
                    PLAY(1)
            }
        }
        MOVE_GROUND(+=)
        break;
    case HIGH:
        if (isLast) {
            quake->clock += frameTime;
            if (quake->clock > quake->highTime) {
                quake->phase++;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    quake->state = SINKING;
                if (quake->state == SINKING && quake->sounds[0][0])
                    playSFXPan(quake->sounds[1], 4, &at);
            }
        }
        break;
    case SINKING:
        step = groundQuakeStep(quake);
        if (!quake->low && !quake->high || height - step < quake->low) {
            PLAY(3)
            step = quake->low || quake->high ? height - quake->low : 0;
            if (quake->lowTime > 0) {
                if (isLast) {
                    quake->state = LOW;
                    quake->clock = 0;
                }
            } else {
                quake->phase += 2;
                if (quake->repeat != 1) {
                    if (quake->bothWays && quake->phase >= 3 || !quake->bothWays) {
                        if (isLast) {
                            GROUND_DONE
                        }
                    } else if (isLast)
                        quake->state = RISING;
                } else if (isLast)
                    quake->state = RISING;
                if (quake->state == RISING)
                    PLAY(0)
            }
        }
        MOVE_GROUND(-=)
        break;
    case LOW:
        if (isLast) {
            quake->clock += frameTime;
            if (quake->clock > quake->lowTime) {
                quake->phase += 2;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    quake->state = RISING;
                if (quake->state == RISING)
                    PLAY(0)
            }
        }
        break;
    case STARTED:
        if (isLast) {
            quake->clock += frameTime;
            if (quake->clock > quake->delay || quake->trigger == BY_ITSELF) {
                if (!quake->low && !quake->high) {
                    quake->state = RISING;
                    PLAY(0)
                } else
                    switch (quake->down) {
                    case 0:
                        quake->state = RISING;
                        if (quake->high <= height) {
                            quake->state = SINKING;
                            PLAY(1)
                        } else
                            PLAY(0)
                        break;
                    case 1:
                        quake->state = SINKING;
                        if (quake->low >= height) {
                            quake->state = RISING;
                            PLAY(0)
                        } else
                            PLAY(1)
                        break;
                    }
                startNextGroundQuakes(z, x, quake->level, quake->id);
                startNextBoxQuakes(-1, -1, -1, quake->id);
            }
        }
        break;
    }
}

void processGroundQuake(GROUNDQUAKE *quake)
{
    int x, z, width, depth, squareX, squareZ;

    width = quake->x2 - quake->x1 & 127;
    depth = quake->z2 - quake->z1 & 127;
    for (z = quake->z1; z <= quake->z1 + depth; z++) {
        squareZ = z & 127;
        for (x = quake->x1; x <= quake->x1 + width; x++) {
            squareX = x & 127;
            switch (quake->used) {
            case 1:
                if (quake->z2 == squareZ && quake->x2 == squareX)
                    moveSquare(quake, squareZ, squareX, 1);
                else
                    moveSquare(quake, squareZ, squareX, 0);
                break;
            case 3:
                moveSquareAlone(quake, squareZ, squareX);
                break;
            }
        }
    }
}

void processEarthQuake(void)
{
    int i;
    GROUNDQUAKE *g;
    BOXQUAKE *quake;

    for (i = 0; i < groundQuakeCount; i++) {
        g = &groundQuakes[i];
        if (g->used)
            processGroundQuake(g);
    }
    for (i = 0; i < boxQuakeCount; i++) {
        quake = &boxQuakes[i];
        if (quake->used)
            processBoxQuake(quake);
    }
}

/* Is this place in a quake that moves? */
int findGroundQuake(int x, int y, int z, int *number)
{
    int i, found = 0;

    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *quake = &groundQuakes[i];

        if (quake->used && quake->state && quake->high << 8 >= y && quake->low << 8 <= y
            && isInside(squareToX(quake->x1 - 1 & 127), squareToZ(quake->z1 - 1 & 127),
                squareToX(quake->x2 + 1 & 127), squareToZ(quake->z2 + 1 & 127), x, z)) {
            found = 1;
            *number = i;
            break;
        }
    }
    return found;
}

int findBoxQuake(int x, int y, int z, int *number)
{
    int i, found = 0, squareX, squareZ;

    for (i = 0; i < boxQuakeCount; i++)
        if (boxQuakes[i].used && boxQuakes[i].state && boxQuakes[i].high << 8 >= y && boxQuakes[i].low << 8 <= y) {
            squareX = computeGridX(x);
            squareZ = computeGridZ(z);
            if (boxQuakes[i].x == squareX && boxQuakes[i].z == squareZ) {
                found = 1;
                *number = i;
                break;
            }
        }
    return found;
}

void loadSwitchTextures(void)
{
    struct { int kind, animated; char name[16]; } texture;
    int i;
    BOXQUAKE *quake;

    for (i = 0; i < boxQuakeCount; i++) {
        quake = &boxQuakes[i];
        if (quake->litTexture[0]) {
            texture.animated = 0;
            strcpy(texture.name, quake->litTexture);
            setTex((int *)&texture);
        }
        if (quake->darkTexture[0]) {
            texture.animated = 0;
            strcpy(texture.name, quake->darkTexture);
            setTex((int *)&texture);
        }
    }
}

/* Has the box left the place where it began? */
int boxHasMoved(BOXQUAKE *quake)
{
    BOXSQUARE *box = BOX_OF(quake);

    if (quake->down == 1)
        return box->top < quake->high;
    if (quake->down == 0)
        return quake->low < box->bottom;
    return -1;
}

/* After a saved game is loaded */
void placeBoxQuakes(void)
{
    int i, j;

    for (i = 0; i < boxQuakeCount; i++) {
        BOXQUAKE *quake = &boxQuakes[i];

        switch (quake->level) {
        case 1:
            groundBoxes[quake->z][quake->x].bottom = quake->bottom;
            groundBoxes[quake->z][quake->x].top = quake->top;
            break;
        case 2:
            cavernBoxes[quake->z][quake->x].bottom = quake->bottom;
            cavernBoxes[quake->z][quake->x].top = quake->top;
            break;
        }
        quake->litNumber = -1;
        quake->darkNumber = -1;
        findSwitchTextures(quake);
        if (quake->isSwitch && quake->litNumber >= 0)
            for (j = 0; j < 4; j++)
                switch (quake->level) {
                case 1:
                    if (quake->lit == 1)
                        groundBoxes[quake->z][quake->x].textures[j] = quake->litNumber;
                    else
                        groundBoxes[quake->z][quake->x].textures[j] = quake->darkNumber;
                    break;
                case 2:
                    if (quake->lit == 1)
                        cavernBoxes[quake->z][quake->x].textures[j] = quake->litNumber;
                    else
                        cavernBoxes[quake->z][quake->x].textures[j] = quake->darkNumber;
                    break;
                }
    }
}

#define FIND_TEXTURE(number, texture) \
        for (i = 0; i < strlen(texture); i++) \
            texture[i] = toupper(texture[i]); \
        for (i = 0; i < groundTextureCount; i++) \
            if (!strcmp(texture, groundTextures[i].name)) { \
                number = i; \
                break; \
            } \
        if (number < 0) { \
            number = groundTextureCount; \
            strcpy(groundTextures[groundTextureCount].name, texture); \
            groundTextures[groundTextureCount].changed = 0; \
            groundTextureCount++; \
            if (groundTextureCount >= 1024) \
                error("Too many flippin textures 1"); \
        }

/* The numbers of a switch's textures among those of the ground */
void findSwitchTextures(BOXQUAKE *quake)
{
    int i;

    if (quake->litNumber < 0 && strlen(quake->litTexture)) {
        FIND_TEXTURE(quake->litNumber, quake->litTexture)
    }
    if (quake->darkNumber < 0) {
        FIND_TEXTURE(quake->darkNumber, quake->darkTexture)
    }
}

void updateSwitch(BOXQUAKE *quake)
{
    BOXQUAKE *watched;
    int moved;

    if (quake->isSwitch && quake->watchBox >= 0) {
        watched = &boxQuakes[quake->watchBox];
        moved = boxHasMoved(watched);
        setSwitch(quake, moved);
    }
}

void setSwitch(BOXQUAKE *quake, int lit)
{
    int i;

    if (lit == 1 && quake->lit != 1) {
        quake->lit = 1;
        findSwitchTextures(quake);
        if (quake->litNumber >= 0)
            for (i = 0; i < 4; i++)
                switch (quake->level) {
                case 1:
                    groundBoxes[quake->z][quake->x].textures[i] = quake->litNumber;
                    break;
                case 2:
                    cavernBoxes[quake->z][quake->x].textures[i] = quake->litNumber;
                    break;
                }
    } else if (lit == 0 && quake->lit) {
        quake->lit = 0;
        findSwitchTextures(quake);
        if (quake->darkNumber >= 0)
            for (i = 0; i < 4; i++)
                switch (quake->level) {
                case 1:
                    groundBoxes[quake->z][quake->x].textures[i] = quake->darkNumber;
                    break;
                case 2:
                    cavernBoxes[quake->z][quake->x].textures[i] = quake->darkNumber;
                    break;
                }
    }
}
