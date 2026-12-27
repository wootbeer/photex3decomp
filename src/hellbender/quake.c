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
    int what, whatX;                    /* the weapon, the goal, the quake or the square that starts it */
    unsigned char whatLevel;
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
    int what, whatX;
    unsigned char whatLevel;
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
    if (q->sounds[n][0]) \
        playSFXPan(q->sounds[n], 4, &at);

void sendQuake(int n, int box, int x, int y, int z);
void findGroundTexture(BOXQUAKE *q);
void setSwitch(BOXQUAKE *q, int lit);
void updateSwitch(BOXQUAKE *q);
void startBoxQuake(int n, int x, int y, int z);
void startGroundQuake(int n);

GROUNDQUAKE groundQuakes[250];
BOXQUAKE boxQuakes[250];
int boxQuakeCount, groundQuakeCount;

void initQuakes(void)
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

/* As initQuakes, but the counts stay. Nothing calls it; the name is ours */
void clearQuakes(void)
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

void readQuakes(char *file)
{
    FILE *f;
    char name[16];
    int i, repeat, starts, bothWays, trigger, needsHit;
    char s[80];
    char c;

    groundQuakeCount = 0;
    boxQuakeCount = 0;
    f = openFile("data", file, "rt");
    if (f) {
        fgets(s, 80, f);
        fscanf(f, "%d\n", &groundQuakeCount);
        for (i = 0; i < groundQuakeCount; i++) {
            GROUNDQUAKE *q = &groundQuakes[i];

            fgets(s, 80, f);
            fscanf(f, "%d\n", &q->used);
            fscanf(f, "%d,%d\n", &q->high, &q->low);
            fscanf(f, "%d,%d,%d,%d,%d\n", &q->x1, &q->z1, &q->x2, &q->z2, &q->level);
            fscanf(f, "%d,%d,%d,%d\n", &q->what, &q->whatX, &q->whatLevel, &q->delay);
            fscanf(f, "%d,%d,%d,%d,%d\n", &q->down, &q->riseTime, &q->highTime, &q->sinkTime, &q->lowTime);
            fscanf(f, "%d,%d,%d,%d\n", &repeat, &starts, &bothWays, &trigger);
            READ_NAME(q->sounds[0])
            READ_NAME(q->sounds[1])
            READ_NAME(q->sounds[2])
            READ_NAME(q->sounds[3])
            READ_NAME(q->sounds[4])
            q->state = AT_REST;
            q->clock = 0;
            q->phase = 0;
            q->repeat = repeat;
            q->starts = starts ? 1 : 0;
            q->bothWays = bothWays ? 1 : 0;
            q->trigger = trigger;
            c = getc(f);
            if (c == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &q->id);
            } else
                ungetc(c, f);
        }
        fgets(s, 80, f);
        if (!strlen(s))
            boxQuakeCount = 0;
        fscanf(f, "%d\n", &boxQuakeCount);
        if (boxQuakeCount < 0)
            boxQuakeCount = 0;
        for (i = 0; i < boxQuakeCount; i++) {
            BOXQUAKE *q = &boxQuakes[i];

            fgets(s, 80, f);
            fscanf(f, "%d\n", &q->used);
            fscanf(f, "%d,%d\n", &q->high, &q->low);
            fscanf(f, "%d,%d,%d\n", &q->z, &q->x, &q->level);
            fscanf(f, "%d,%d,%d,%d\n", &q->what, &q->whatX, &q->whatLevel, &q->delay);
            fscanf(f, "%d,%d,%d,%d,%d\n", &q->down, &q->riseTime, &q->highTime, &q->sinkTime, &q->lowTime);
            fscanf(f, "%d,%d,%d,%d,%d\n", &repeat, &starts, &needsHit, &bothWays, &trigger);
            READ_NAME(q->sounds[0])
            READ_NAME(q->sounds[1])
            READ_NAME(q->sounds[2])
            READ_NAME(q->sounds[3])
            READ_NAME(q->sounds[4])
            q->state = AT_REST;
            q->clock = 0;
            q->phase = 0;
            q->repeat = repeat;
            q->starts = starts ? 1 : 0;
            q->needsHit = needsHit ? 1 : 0;
            q->bothWays = bothWays ? 1 : 0;
            q->trigger = trigger;
            q->id = 0;
            if (q->trigger != BY_BOX) {
                q->whatX = 0;
                q->whatLevel = 0;
            }
            c = getc(f);
            if (c == '!') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &q->id);
            } else
                ungetc(c, f);
            c = getc(f);
            if (c == '@') {
                fgets(s, 80, f);
                fscanf(f, "%d\n", &q->isSwitch);
                READ_NAME(q->litTexture)
                READ_NAME(q->darkTexture)
            } else {
                ungetc(c, f);
                q->isSwitch = 0;
                q->litTexture[0] = 0;
                q->darkTexture[0] = 0;
            }
            q->litNumber = -1;
            q->watchBox = -1;
            q->lit = -1;
            q->darkNumber = -1;
        }
        fclose(f);
    }
}

#define WRITE_NAME(s) \
    if (strlen(s)) \
        fprintf(f, "%s\n", s); \
    else \
        fprintf(f, "NULL\n");

void writeQuakes(char *file)
{
    int i;
    FILE *f;

    f = openFile("data", file, "wt");
    if (f) {
        fprintf(f, "-------- Ground Quake Count -------\n");
        fprintf(f, "%d\n", groundQuakeCount);
        for (i = 0; i < groundQuakeCount; i++) {
            GROUNDQUAKE *q = &groundQuakes[i];

            fprintf(f, "------- Ground Quake Entry %d-------\n", i + 1);
            fprintf(f, "%d\n", q->used);
            fprintf(f, "%d,%d\n", q->high, q->low);
            fprintf(f, "%d,%d,%d,%d,%d\n", q->x1, q->z1, q->x2, q->z2, q->level);
            fprintf(f, "%d,%d,%d,%d\n", q->what, q->whatX, q->whatLevel, q->delay);
            fprintf(f, "%d,%d,%d,%d,%d\n", q->down, q->riseTime, q->highTime, q->sinkTime, q->lowTime);
            fprintf(f, "%d,%d,%d,%d\n", q->repeat, q->starts, q->bothWays, q->trigger);
            WRITE_NAME(q->sounds[0])
            WRITE_NAME(q->sounds[1])
            WRITE_NAME(q->sounds[2])
            WRITE_NAME(q->sounds[3])
            WRITE_NAME(q->sounds[4])
            fprintf(f, "!--Additional quake info--\n");
            fprintf(f, "%d\n", q->id);
        }
        fprintf(f, "-------- Box Quake Count --------\n");
        fprintf(f, "%d\n", boxQuakeCount);
        for (i = 0; i < boxQuakeCount; i++) {
            BOXQUAKE *q = &boxQuakes[i];

            fprintf(f, "-------- Box Quake Entry %d --------\n", i + 1);
            fprintf(f, "%d\n", q->used);
            fprintf(f, "%d,%d\n", q->high, q->low);
            fprintf(f, "%d,%d,%d\n", q->z, q->x, q->level);
            fprintf(f, "%d,%d,%d,%d\n", q->what, q->whatX, q->whatLevel, q->delay);
            fprintf(f, "%d,%d,%d,%d,%d\n", q->down, q->riseTime, q->highTime, q->sinkTime, q->lowTime);
            fprintf(f, "%d,%d,%d,%d,%d\n", q->repeat, q->starts, q->needsHit, q->bothWays, q->trigger);
            WRITE_NAME(q->sounds[0])
            WRITE_NAME(q->sounds[1])
            WRITE_NAME(q->sounds[2])
            WRITE_NAME(q->sounds[3])
            WRITE_NAME(q->sounds[4])
            fprintf(f, "!--Additional quake info--\n");
            fprintf(f, "%d\n", q->id);
            fprintf(f, "@--Box quake switch info--\n");
            fprintf(f, "%d\n", q->isSwitch);
            WRITE_NAME(q->litTexture)
            WRITE_NAME(q->darkTexture)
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
        BOXQUAKE *q = &boxQuakes[i];

        if (height < 0)
            level = 2;
        else
            level = 1;
        if (q->x == squareX && q->z == squareZ && q->level == level && q->top >= height && q->bottom <= height
            && q->used && (q->trigger == BY_SHOT && !q->state || q->needsHit) && (q->what < 0 || q->what == weapon)) {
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
    int inside, level, inX, squareX, squareZ, i, inZ, height;

    squareX = computeGridX(x);
    squareZ = computeGridZ(z);
    height = y / 256;
    computeGridX(ship.at.x);
    computeGridZ(ship.at.z);
    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *q = &groundQuakes[i];

        if (height < 0) {
            heightBelow(z, x, y);
            level = (cavernSquares[squareZ][squareX].ceiling <= height) + 2;
        } else
            level = 1;
        inside = 0;
        if (q->x2 >= q->x1 && q->z1 <= q->z2) {
            if (squareX >= q->x1 && squareX <= q->x2 && squareZ >= q->z1 && squareZ <= q->z2 && q->level == level)
                inside = 1;
        } else {
            inX = 0;
            inZ = 0;
            if (q->x2 < q->x1) {
                if (squareX >= q->x1 || q->x2 >= squareX)
                    inX = 1;
            } else if (squareX >= q->x1 && squareX <= q->x2)
                inX = 1;
            if (q->z2 < q->z1) {
                if (squareZ >= q->z1 || squareZ <= q->z2)
                    inZ = 1;
            } else if (squareZ >= q->z1 && squareZ <= q->z2)
                inZ = 1;
            if (inX == 1 && inZ == 1 && q->level == level)
                inside = 1;
        }
        if (inside == 1 && q->level == level && q->used && q->trigger == BY_SHOT && !q->state
            && (q->what < 0 || q->what == weapon)) {
            startGroundQuake(i);
            if (netGame)
                sendQuake(i, 0, x, y, z);
            return;
        }
    }
}

void startGroundQuake(int n)
{
    GROUNDQUAKE *q = &groundQuakes[n];

    q->clock = 0;
    q->phase = 0;
    q->state = STARTED;
}

/* A box that needs a hit explodes and is gone */
void startBoxQuake(int n, int x, int y, int z)
{
    BODY at;
    BOXSQUARE *box;
    BOXQUAKE *q = &boxQuakes[n];

    if (q->needsHit) {
        box = BOX_OF(q);
        at.at.x = x;
        at.at.y = y;
        at.at.z = z;
        newExplosion(&at.at, 65536, 0, 1);
        box->bottom = 0;
        box->top = 0;
        q->used = 0;
        q->state = AT_REST;
        q->bottom = 0;
        q->top = 0;
    } else {
        q->clock = 0;
        q->phase = 0;
        q->state = STARTED;
    }
}

void hitQuakes(int z, int x, int y, int weapon)
{
    hitBoxQuake(z, x, y, weapon);
    hitGroundQuake(z, x, y, weapon);
}

void startGoalBoxes(int goal)
{
    int i;

    for (i = 0; i < boxQuakeCount; i++) {
        BOXQUAKE *q = &boxQuakes[i];

        if (!q->state && q->trigger == BY_GOAL && q->what == goal) {
            q->clock = 0;
            q->phase = 0;
            q->state = STARTED;
        }
    }
}

void startGoalGround(int goal)
{
    int i;

    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *q = &groundQuakes[i];

        if (!q->state && q->trigger == BY_GOAL && q->what == goal) {
            q->clock = 0;
            q->phase = 0;
            q->state = STARTED;
        }
    }
}

/* What a goal that is reached sets in motion */
void startGoalQuakes(int goal)
{
    startGoalBoxes(goal);
    startGoalGround(goal);
}

/* The boxes that wait for another one, or for the quake with this number; the last of them */
BOXQUAKE *startNextBoxes(int z, int x, int level, int id)
{
    BOXQUAKE *last;
    int i;

    last = 0;

    for (i = 0; boxQuakeCount > i; i++) {
        BOXQUAKE *q = &boxQuakes[i];

        if (!q->state && q->trigger == BY_BOX) {
            if (q->what == z && q->whatX == x && q->whatLevel == level) {
                q->state = STARTED;
                q->clock = 0;
                q->phase = 0;
                last = q;
            }
        } else if (!q->state && q->trigger == BY_QUAKE && q->what == id && id) {
            q->state = STARTED;
            q->clock = 0;
            q->phase = 0;
            last = q;
        }
    }
    return last;
}

void startNextGround(int z, int x, int level, int id)
{
    GROUNDQUAKE *last;
    int i;

    last = 0;

    for (i = 0; groundQuakeCount > i; i++) {
        GROUNDQUAKE *q = &groundQuakes[i];

        if (!q->state && q->trigger == BY_BOX) {
            if (q->what == z && q->whatX == x && q->whatLevel == level) {
                q->state = STARTED;
                q->clock = 0;
                q->phase = 0;
                last = q;
            }
        } else if (!q->state && q->trigger == BY_QUAKE && q->what == id && id) {
            q->state = STARTED;
            q->clock = 0;
            q->phase = 0;
            last = q;
        }
    }
}

int boxStep(BOXQUAKE *q, BOXSQUARE *box)
{
    int n = 0, size, way, time, frames, high, low;

    if (q->state == RISING || q->state == SINKING)
        switch (q->used) {
        case 1:
            high = box->top;
            low = box->bottom;
            size = abs(high - low);
            high = q->high;
            low = q->low;
            way = high - size - low;
            if (frameTime > 0) {
                if (q->state == RISING)
                    time = q->riseTime;
                else
                    time = q->sinkTime;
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
#define IS_DONE (q->repeat != 1 && (q->bothWays && q->phase >= 3 || !q->bothWays))
#define BOX_DONE \
    if (q->repeat != 2) { \
        q->state = AT_REST; \
        q->phase = 0; \
    } else { \
        setSwitch(q, 1); \
        q->used = 0; \
        q->state = AT_REST; \
    }

void processBoxQuake(BOXQUAKE *q)
{
    BOXSQUARE *box;
    VEC at;
    BOXQUAKE *next;
    int bottom, top, n, i;

    box = BOX_OF(q);
    at.x = q->x << 19;
    at.z = q->z << 19;
    at.y = box->top;
    switch (q->state) {
    case AT_REST:
        if (q->repeat == 1 && q->starts) {
            q->state = STARTED;
            q->clock = 0;
            q->phase = 0;
        }
        q->bottom = box->bottom;
        q->top = box->top;
        updateSwitch(q);
        break;
    case RISING:
        bottom = box->bottom;
        top = box->top;
        n = boxStep(q, box);
        if (!q->low && !q->high || top + n >= q->high) {
            PLAY(2)
            n = q->low || q->high ? q->high - top : 0;
            if (q->highTime > 0) {
                q->state = HIGH;
                q->clock = 0;
            } else {
                q->phase++;
                if (IS_DONE) {
                    BOX_DONE
                } else
                    q->state = SINKING;
                if (q->state == SINKING)
                    PLAY(1)
            }
        }
        top += n;
        bottom += n;
        box->top = top;
        box->bottom = bottom;
        q->bottom = bottom;
        q->top = top;
        break;
    case HIGH:
        q->clock += frameTime;
        if (q->clock > q->highTime) {
            q->phase++;
            if (IS_DONE) {
                BOX_DONE
            } else
                q->state = SINKING;
            if (q->state == SINKING && q->sounds[0][0])
                playSFXPan(q->sounds[1], 4, &at);
        }
        break;
    case SINKING:
        bottom = box->bottom;
        top = box->top;
        n = boxStep(q, box);
        if (!q->low && !q->high || bottom - n <= q->low) {
            PLAY(3)
            n = q->low || q->high ? bottom - q->low : 0;
            if (q->lowTime > 0) {
                q->state = LOW;
                q->clock = 0;
            } else {
                q->phase += 2;
                if (IS_DONE) {
                    BOX_DONE
                } else
                    q->state = RISING;
                if (q->state == RISING)
                    PLAY(0)
            }
        }
        bottom -= n;
        top = top - n;
        box->bottom = bottom;
        q->bottom = bottom;
        box->top = top;
        q->bottom = bottom;
        q->top = top;
        break;
    case LOW:
        q->clock += frameTime;
        if (q->clock > q->lowTime) {
            q->phase += 2;
            if (IS_DONE) {
                BOX_DONE
            } else
                q->state = RISING;
            if (q->state == RISING)
                PLAY(0)
        }
        break;
    case STARTED:
        q->clock += frameTime;
        if (q->clock > q->delay || q->trigger == BY_ITSELF) {
            if (!q->low && !q->high) {
                q->state = RISING;
                PLAY(0)
            } else
                switch (q->down) {
                case 0:
                    q->state = RISING;
                    if (q->high <= box->top) {
                        q->state = SINKING;
                        PLAY(1)
                    } else
                        PLAY(0)
                    break;
                case 1:
                    q->state = SINKING;
                    if (q->low >= box->bottom) {
                        q->state = RISING;
                        PLAY(0)
                    } else
                        PLAY(1)
                    break;
                }
            next = startNextBoxes(q->z, q->x, q->level, q->id);
            startNextGround(-1, -1, -1, q->id);
            if (q->isSwitch && q->watchBox == -1 && next) {
                for (i = 0; i < boxQuakeCount; i++)
                    if (&boxQuakes[i] == next) {
                        q->watchBox = i;
                        break;
                    }
                if (i == boxQuakeCount)
                    fatalError("processBoxQuake: no match for watchBox found");
            }
        }
        break;
    }
}

int groundStep(GROUNDQUAKE *q)
{
    int n = 0, way, frames;

    if (q->state == RISING || q->state == SINKING) {
        way = q->high - q->low;
        if (frameTime > 0) {
            frames = q->state == RISING ? q->riseTime : q->sinkTime;
            frames /= frameTime;
            if (!frames)
                frames = 1;
            n = way / frames;
        } else
            n = 0;
    }
    return n;
}

int groundTilt(GROUNDQUAKE *q)
{
    int n = 0, frames;

    if (q->state == RISING || q->state == SINKING) {
        if (frameTime > 0) {
            if (q->state == RISING)
                frames = q->riseTime / frameTime;
            else
                frames = q->sinkTime / frameTime;
            if (!frames)
                frames = 1;
            n = 0;
        } else
            n = 0;
    }
    return n;
}

#define GROUND_DONE \
    if (q->repeat != 2) { \
        q->state = AT_REST; \
        q->phase = 0; \
    } else { \
        q->used = 0; \
        q->state = AT_REST; \
    }
#define MOVE_GROUND(op) \
    switch (q->level) { \
    case 1: \
        groundSquares[z][x].height op n; \
        break; \
    case 2: \
        cavernSquares[z][x].floor op n; \
        break; \
    case 3: \
        cavernSquares[z][x].ceiling op n; \
        break; \
    }

/* A square of a quake of the third kind: it starts where the ship is, and each square moves alone */
void moveSquareAlone(GROUNDQUAKE *q, int z, int x)
{
    int shipLevel, shipZ, n, height, shipX, level;
    VEC at;

    at.x = x << 19;
    at.y = 0;
    at.z = z << 19;
    at.y = 0;
    shipX = computeGridX(ship.at.x);
    shipZ = computeGridZ(ship.at.z);
    shipLevel = (ship.at.y <= 0) + 1;
    switch (q->level) {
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
    switch (q->state) {
    case AT_REST:
        if (shipX && z == shipZ && level == shipLevel) {
            switch (q->down) {
            case 0:
                q->state = RISING;
                if (q->high <= height) {
                    q->state = SINKING;
                    PLAY(1)
                } else
                    PLAY(0)
                break;
            case 1:
                q->state = SINKING;
                if (q->low >= height) {
                    q->state = RISING;
                    PLAY(0)
                } else if (q->sounds[1][0])
                    playSFXPan(q->sounds[0], 4, &at);
                break;
            }
            startNextGround(z, shipX, q->level, q->id);
            startNextBoxes(-1, -1, -1, q->id);
        }
        break;
    case RISING:
        n = groundStep(q);
        if (height + n > q->high) {
            PLAY(2)
            n = q->high - height;
            if (q->highTime > 0) {
                q->state = HIGH;
                q->clock = 0;
            } else {
                q->phase++;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    q->state = SINKING;
                if (q->state == SINKING)
                    PLAY(1)
            }
        }
        MOVE_GROUND(+=)
        break;
    case HIGH:
        q->clock += frameTime;
        if (q->clock > q->highTime) {
            q->phase++;
            if (IS_DONE) {
                GROUND_DONE
            } else
                q->state = SINKING;
            if (q->state == SINKING)
                PLAY(1)
        }
        break;
    case SINKING:
        n = groundStep(q);
        if (height - n < q->low) {
            PLAY(3)
            n = height - q->low;
            if (q->lowTime > 0) {
                q->state = LOW;
                q->clock = 0;
            } else {
                q->phase += 2;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    q->state = RISING;
                if (q->state == RISING)
                    PLAY(0)
            }
        }
        MOVE_GROUND(-=)
        break;
    case LOW:
        q->clock += frameTime;
        if (q->clock > q->lowTime) {
            q->phase += 2;
            if (IS_DONE) {
                GROUND_DONE
            } else
                q->state = RISING;
            if (q->state == RISING)
                PLAY(0)
        }
        break;
    case STARTED:
        q->clock += frameTime;
        if (q->clock > q->delay) {
            switch (q->down) {
            case 0:
                q->state = RISING;
                if (q->high <= height) {
                    q->state = SINKING;
                    PLAY(1)
                } else
                    PLAY(0)
                break;
            case 1:
                q->state = SINKING;
                if (q->low >= height) {
                    q->state = RISING;
                    PLAY(0)
                } else
                    PLAY(1)
                break;
            }
            startNextGround(z, x, q->level, q->id);
            startNextBoxes(-1, -1, -1, q->id);
        }
        break;
    }
}

void emptyQuake(int x, int y, int z)
{
}

/* A square of the first kind: all move together, and only the last one changes the state */
void moveSquare(GROUNDQUAKE *q, int z, int x, int isLast)
{
    VEC at;
    int height, n;

    at.x = x << 19;
    at.z = z << 19;
    at.y = 0;
    switch (q->level) {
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
    switch (q->state) {
    case AT_REST:
        if (q->repeat == 1 && q->starts && isLast) {
            q->state = STARTED;
            q->clock = 0;
            q->phase = 0;
        }
        break;
    case RISING:
        n = groundStep(q);
        if (!q->low && !q->high || height + n > q->high) {
            PLAY(2)
            n = q->low || q->high ? q->high - height : 0;
            if (q->highTime > 0) {
                if (isLast) {
                    q->state = HIGH;
                    q->clock = 0;
                }
            } else {
                q->phase++;
                if (q->repeat != 1) {
                    if (q->bothWays && q->phase >= 3 || !q->bothWays) {
                        if (isLast) {
                            GROUND_DONE
                        }
                    } else if (isLast)
                        q->state = SINKING;
                } else if (isLast)
                    q->state = SINKING;
                if (q->state == SINKING)
                    PLAY(1)
            }
        }
        MOVE_GROUND(+=)
        break;
    case HIGH:
        if (isLast) {
            q->clock += frameTime;
            if (q->clock > q->highTime) {
                q->phase++;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    q->state = SINKING;
                if (q->state == SINKING && q->sounds[0][0])
                    playSFXPan(q->sounds[1], 4, &at);
            }
        }
        break;
    case SINKING:
        n = groundStep(q);
        if (!q->low && !q->high || height - n < q->low) {
            PLAY(3)
            n = q->low || q->high ? height - q->low : 0;
            if (q->lowTime > 0) {
                if (isLast) {
                    q->state = LOW;
                    q->clock = 0;
                }
            } else {
                q->phase += 2;
                if (q->repeat != 1) {
                    if (q->bothWays && q->phase >= 3 || !q->bothWays) {
                        if (isLast) {
                            GROUND_DONE
                        }
                    } else if (isLast)
                        q->state = RISING;
                } else if (isLast)
                    q->state = RISING;
                if (q->state == RISING)
                    PLAY(0)
            }
        }
        MOVE_GROUND(-=)
        break;
    case LOW:
        if (isLast) {
            q->clock += frameTime;
            if (q->clock > q->lowTime) {
                q->phase += 2;
                if (IS_DONE) {
                    GROUND_DONE
                } else
                    q->state = RISING;
                if (q->state == RISING)
                    PLAY(0)
            }
        }
        break;
    case STARTED:
        if (isLast) {
            q->clock += frameTime;
            if (q->clock > q->delay || q->trigger == BY_ITSELF) {
                if (!q->low && !q->high) {
                    q->state = RISING;
                    PLAY(0)
                } else
                    switch (q->down) {
                    case 0:
                        q->state = RISING;
                        if (q->high <= height) {
                            q->state = SINKING;
                            PLAY(1)
                        } else
                            PLAY(0)
                        break;
                    case 1:
                        q->state = SINKING;
                        if (q->low >= height) {
                            q->state = RISING;
                            PLAY(0)
                        } else
                            PLAY(1)
                        break;
                    }
                startNextGround(z, x, q->level, q->id);
                startNextBoxes(-1, -1, -1, q->id);
            }
        }
        break;
    }
}

void processGroundQuake(GROUNDQUAKE *q)
{
    int x, z, width, depth, squareX, squareZ;

    width = q->x2 - q->x1 & 127;
    depth = q->z2 - q->z1 & 127;
    for (z = q->z1; z <= q->z1 + depth; z++) {
        squareZ = z & 127;
        for (x = q->x1; x <= q->x1 + width; x++) {
            squareX = x & 127;
            switch (q->used) {
            case 1:
                if (q->z2 == squareZ && q->x2 == squareX)
                    moveSquare(q, squareZ, squareX, 1);
                else
                    moveSquare(q, squareZ, squareX, 0);
                break;
            case 3:
                moveSquareAlone(q, squareZ, squareX);
                break;
            }
        }
    }
}

void processQuakes(void)
{
    int i;
    GROUNDQUAKE *g;
    BOXQUAKE *q;

    for (i = 0; i < groundQuakeCount; i++) {
        g = &groundQuakes[i];
        if (g->used)
            processGroundQuake(g);
    }
    for (i = 0; i < boxQuakeCount; i++) {
        q = &boxQuakes[i];
        if (q->used)
            processBoxQuake(q);
    }
}

/* Is this place in a quake that moves? */
int findGroundQuake(int x, int y, int z, int *n)
{
    int i, found = 0;

    for (i = 0; i < groundQuakeCount; i++) {
        GROUNDQUAKE *q = &groundQuakes[i];

        if (q->used && q->state && q->high << 8 >= y && q->low << 8 <= y
            && isInside(squareToX(q->x1 - 1 & 127), squareToZ(q->z1 - 1 & 127),
                squareToX(q->x2 + 1 & 127), squareToZ(q->z2 + 1 & 127), x, z)) {
            found = 1;
            *n = i;
            break;
        }
    }
    return found;
}

int findBoxQuake(int x, int y, int z, int *n)
{
    int i, found = 0, squareX, squareZ;

    for (i = 0; i < boxQuakeCount; i++)
        if (boxQuakes[i].used && boxQuakes[i].state && boxQuakes[i].high << 8 >= y && boxQuakes[i].low << 8 <= y) {
            squareX = computeGridX(x);
            squareZ = computeGridZ(z);
            if (boxQuakes[i].x == squareX && boxQuakes[i].z == squareZ) {
                found = 1;
                *n = i;
                break;
            }
        }
    return found;
}

void loadSwitchTextures(void)
{
    struct { int kind, animated; char name[16]; } texture;
    int i;
    BOXQUAKE *q;

    for (i = 0; i < boxQuakeCount; i++) {
        q = &boxQuakes[i];
        if (q->litTexture[0]) {
            texture.animated = 0;
            strcpy(texture.name, q->litTexture);
            setTex((int *)&texture);
        }
        if (q->darkTexture[0]) {
            texture.animated = 0;
            strcpy(texture.name, q->darkTexture);
            setTex((int *)&texture);
        }
    }
}

/* Has the box left the place where it began? */
int boxHasMoved(BOXQUAKE *q)
{
    BOXSQUARE *box = BOX_OF(q);

    if (q->down == 1)
        return box->top < q->high;
    if (q->down == 0)
        return q->low < box->bottom;
    return -1;
}

/* After a saved game is loaded */
void placeBoxQuakes(void)
{
    int i, j;

    for (i = 0; i < boxQuakeCount; i++) {
        BOXQUAKE *q = &boxQuakes[i];

        switch (q->level) {
        case 1:
            groundBoxes[q->z][q->x].bottom = q->bottom;
            groundBoxes[q->z][q->x].top = q->top;
            break;
        case 2:
            cavernBoxes[q->z][q->x].bottom = q->bottom;
            cavernBoxes[q->z][q->x].top = q->top;
            break;
        }
        q->litNumber = -1;
        q->darkNumber = -1;
        findGroundTexture(q);
        if (q->isSwitch && q->litNumber >= 0)
            for (j = 0; j < 4; j++)
                switch (q->level) {
                case 1:
                    if (q->lit == 1)
                        groundBoxes[q->z][q->x].textures[j] = q->litNumber;
                    else
                        groundBoxes[q->z][q->x].textures[j] = q->darkNumber;
                    break;
                case 2:
                    if (q->lit == 1)
                        cavernBoxes[q->z][q->x].textures[j] = q->litNumber;
                    else
                        cavernBoxes[q->z][q->x].textures[j] = q->darkNumber;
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
                fatalError("Too many flippin textures 1"); \
        }

/* The numbers of a switch's textures among those of the ground */
void findGroundTexture(BOXQUAKE *q)
{
    int i;

    if (q->litNumber < 0 && strlen(q->litTexture)) {
        FIND_TEXTURE(q->litNumber, q->litTexture)
    }
    if (q->darkNumber < 0) {
        FIND_TEXTURE(q->darkNumber, q->darkTexture)
    }
}

void updateSwitch(BOXQUAKE *q)
{
    BOXQUAKE *watched;

    if (q->isSwitch && q->watchBox >= 0) {
        watched = &boxQuakes[q->watchBox];
        setSwitch(q, boxHasMoved(watched));
    }
}

void setSwitch(BOXQUAKE *q, int lit)
{
    int i;

    if (lit == 1 && q->lit != 1) {
        q->lit = 1;
        findGroundTexture(q);
        if (q->litNumber >= 0)
            for (i = 0; i < 4; i++)
                switch (q->level) {
                case 1:
                    groundBoxes[q->z][q->x].textures[i] = q->litNumber;
                    break;
                case 2:
                    cavernBoxes[q->z][q->x].textures[i] = q->litNumber;
                    break;
                }
    } else if (lit == 0 && q->lit) {
        q->lit = 0;
        findGroundTexture(q);
        if (q->darkNumber >= 0)
            for (i = 0; i < 4; i++)
                switch (q->level) {
                case 1:
                    groundBoxes[q->z][q->x].textures[i] = q->darkNumber;
                    break;
                case 2:
                    cavernBoxes[q->z][q->x].textures[i] = q->darkNumber;
                    break;
                }
    }
}
