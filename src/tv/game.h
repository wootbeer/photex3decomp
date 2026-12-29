/* What several files use. eyeY and isObjectVisible have no name yet: they are called by their address. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <dos.h>
#include "matrix.h"

/* The settings; their names are from the program itself, which writes them to VOX.INI */
extern int airShadowFlag, aspectRatio, autoLevel, briefingFlag, buttonFire, buttonThrottleDown, buttonThrottleUp,
    buttonWeapon, downKey, fireKey, flipVideo, gameX1, gameX2, gameY1, gameY2, joystickActive, leftKey, localBusVideo,
    mouseFlip, mouseLeftButton, mouseMotion, mouseRightButton, musicVolume, notebookStickFlag, partsFlag,
    perspectiveFlag, rightKey, rollLeftKey, rollRightKey, showDemoFlag, soundVolume, textureResolution, throttleDownKey,
    throttleUpKey, throttleMax, throttleMin, upKey, weaponKey, xStickMax, xStickMin, xcenter, yStickMax, yStickMin, ycenter;

/* As the C library's own, but for the casts: the game's compiler compares whole ints here, ours only bytes */
#ifdef __WATCOMC__
#undef getc
#define getc(f) \
    ((f)->_cnt <= 0 || (f)->_flag & _UNGET || (int)*(f)->_ptr == 13 || (int)*(f)->_ptr == 26 \
        ? fgetc(f) : ((f)->_cnt--, *(f)->_ptr++))
#endif

/* settings, with the names VOX.INI gives them */
extern int stereoFlag, mixSpeed, difficulty, mouseSenseX, mouseSenseY, skyTextureFlag, musicFlag, soundFlag, cinemaFlag, mouseControl;
extern int gamePIXX, gamePIXY, boomZoom;

/* Kinds of goals, as the .NAV files have them. The codes on the cockpit: TGT, TUN, CHK, DUN, XIT, BOS, STR */
#define GOAL_TARGET 0
#define GOAL_TUNNEL 1
#define GOAL_CHECKPOINT 2
#define GOAL_JUMP_ZONE 3
#define GOAL_EXIT 4
#define GOAL_BOSS 5
#define GOAL_START 6

extern int frameTime;
extern int screenWidth, screenHeight;            /* its size */
extern int eyeX, eyeY, eyeZ;   /* where the camera is */
extern VEC ship;                     /* where the player is */

/* the sounds being played */
typedef struct {
    void *used;                         /* the samples */
    int at, step, instrument, rate, volume, size, loop, control[4], volumes[4];     /* at, step: 24.8 */
} VOICE;

FILE *openFile(char *directory, char *name, char *mode);
int *loadModel(char *name);

/* The ground repeats: only the low 28 bits of a distance count */
#define DISTANCE(a, b) abs(((a) << 4) - ((b) << 4) >> 4)
#define DELTA(a, b) (((a) << 4) - ((b) << 4) >> 4)

#define PI 3.1415926535
