/* What several files use: types, the settings and variables by the file that has them, the functions by file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "matrix.h"

/* The ground repeats: only the low 26 bits of a distance count */
#define DISTANCE(a, b) abs(((a) << 6) - ((b) << 6) >> 6)
#define DELTA(a, b) (((a) << 6) - ((b) << 6) >> 6)

#define PI 3.1415926535

/* the sounds being played */
typedef struct {
    void *used;                         /* the samples */
    int at, step, instrument, rate, volume, size, loop, control[4], volumes[4];     /* at, step: 24.8 */
} VOICE;

/* a sound of the game: from where, how far, on which channel */
typedef struct {
    void *used;
    int at, step, instrument, rate, volume, size, loopStart, loopEnd, control[3], volumes[4];
    VEC from;
    int distance, lastDistance, playing, channel;
    void (*atEnd)();                    /* called when it is over */
} SFXVOICE;

/* A sound that is heard again and again: where, how loud and which part */
typedef struct { VEC at; int volume, loopStart, loopEnd; char name[24]; } AMBIENTSOUND;

/* Something that has a place and a direction, as an enemy begins with */
typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;

/* The commands of a model: where it is seen from, a texture, how big it is, another model, a face */
typedef struct { int command; VEC at; } CAMERA;
typedef struct { int command, id; char name[16]; } TEXTURENAME;
typedef struct { int command, scale; } SCALE;
typedef struct { int command, model, pitch, bank, heading; VEC at; } NODE;
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[3]; } TRIANGLE;

/* What a model fills, from its middle; size: the distance of its farthest corner */
typedef struct { VEC low, high, middle; int size; VEC half; } BOX;

typedef struct TEXTMODEL TEXTMODEL;     /* a model as text: textmodel.c */

typedef struct {
    int *simpleModel, *complexModel;
    int hitRadius, logic;
    int groundX, groundY, groundZ, unused1c, unused20;
    char simpleName[32], complexName[32];
    int thrustSpeed;                          /* or speed */
    int rotationSpeed, fireSpeed, fireStrength;
    VEC low, high;
    VEC middle;
    int modelRadius;
    VEC hitBox;
    int simpleBox[10];
    VEC ruinHitBox;
    int weaponType, showOnBriefing, randomGenerate, powerUpChance, powerUpType;
    char description[160];
    int gunCount, gunCorners, moreGunCorners[7], hitCount, hitCorners[8], hitRadii[8], attackDistance, retreatDistance, isBoss, unused204[2], fireSpread, secondWeapon, secondWeaponDistance, fireVelocity;
    char fireSound[20], yellSound[20];
    int path;                                 /* or -1 */
    int cannonDamage, laserDamage, missileDamage, friendly;
    char escapeSound[32], destroySound[32];
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int type, health;
    int showComplex, startHealth;
    VEC spin, target, aim;
    VEC gunAt;
    VEC gunTurn;
    int state, clock, turn, time, extraSpeed, extraTurn, distance, hash, active;
    int m[9];
    int spread, shotClock;
    VEC flyTo;
    int partHealth[32];                       /* of a model with parts that can be shot off */
    int pathPoint, pathStep; float curveTime; int cloaked, cloakTime, last, speed; VEC velocity, spinRate; int preyDistance; VEC push, twist; int preySeen;
} ENEMY;

typedef struct { float x, y, z; } FVEC;

/* Something to draw, sorted with the others from far to near. */
typedef struct {
    VEC at, turn;
    int model;
    int size;
    unsigned kind;                  /* 0 a model, 1 a function */
    void (*draw)();
    int argument;
    int distance;
    VEC low, high;
} OBJECT;

typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40];
    int skyHeight;
    char courseFile[40], groundLightFile[40];
    int secondFogColor;                     /* a guess: nothing reads it; the fog's color if the file does not have it */
    int cdTrack;
    char startScene[40], deathScene[40];
    int weather, cloudSpeedX, cloudSpeedZ, lightningLast, lightningLeast;       /* the last two: how long until the next one, by chance */
} LEVEL;

/* Kinds of goals, as the .NAV files have them. The codes on the cockpit: TGT, TUN, CHK, JMP, EXT, GRD, STR, none,
   RES, none, none, BCN, EST, MSG, TGT, PLY. A sync point holds back what comes after it; the end is the end of the list */
#define GOAL_TARGET 0
#define GOAL_TUNNEL 1
#define GOAL_CHECKPOINT 2
#define GOAL_JUMP_ZONE 3
#define GOAL_EXIT 4
#define GOAL_BOSS 5
#define GOAL_START 6
#define GOAL_SYNC_POINT 7
#define GOAL_DROP_BEACON 8
#define GOAL_END 9
#define GOAL_WARP 10
#define GOAL_BEACON 11
#define GOAL_ESCORT 12
#define GOAL_MESSAGE_POD 13
#define GOAL_DUEL 14
#define GOAL_PLAYER 15
/* The list of a kind 0 begins where the name of the goal's music is. The guards protect a boss: while one
   of them lives, the boss gets its health back */
typedef struct { int count, list[4], guardCount, guards[11]; } GOAL;
typedef struct {
    VEC at;
    int kind;
    char name[80];
    int priority, time, done;
    char doneSound[20], doneText[40], nearSound[20];
    GOAL goal;
} PLACETOGO;

typedef struct {
    int x, y, x2, y2, sideCount, wedge, startAngle1, endAngle1, startAngle2, endAngle2, rotationSpeed, radiusX1, radiusY1, radiusX2, radiusY2, obstacle, obstacleHealth, obstacleTexture;
    int lightSide, textures[8];
    VEC corners[8], outer[8];
    VEC normal[8];
    int distance[8];
    VEC normal2[8];
    int distance2[8], phase, open, flicker, clock, intensity, ambient;
} SECTION;

typedef struct {
    char name[16], sectionFile[16], textureFile[16];
    VEC from, to;
    char startClosedTexture[16], startOpenTexture[16], finishClosedTexture[16], finishOpenTexture[16];
    SECTION start[5], finish[5];
    int startLogic, finishLogic, toChamber;
} TUNNEL;

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

/* The ground: 128 x 128 squares, their heights in 256ths. Below it, caverns with a floor and a ceiling. On both there
   can be boxes: none where the top is as high as the bottom. A cavern's textures: 0 the floor's, 1 the ceiling's */
typedef struct { short height; unsigned short texture; unsigned char shades[2]; } GROUNDSQUARE;
typedef struct { short floor, ceiling; unsigned short textures[2]; unsigned char shades[4]; } CAVERNSQUARE;
typedef struct { short bottom, top; unsigned short textures[6]; unsigned char shade, unused; } BOXSQUARE;

/* What a saved game starts with */
typedef struct { char pilot[20], callSign[20], text[20], mission[40]; int level, planet, stage; } SAVE;
typedef struct { char name[20], call[20]; int air, ground, green, score; } SCORE;

typedef struct { int ammo, guns; } GUNS;
typedef struct { VEC at; int kind, size, time; } POWERUP;
typedef struct { int power, lifeTime, speed, owner, model; VEC at; int turn[3], m[9], lastDistance, heard, mustDraw; VEC last; } SHOT;
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
typedef struct { int power, lifeTime, speed, owner, target, weapon; VEC at; int turn[3], turnRate, topSpeed, clock, smokeClock; VEC smokeAt, last; } MISSILE;
typedef struct { VEC at; int pitch, bank, heading, speed, owner, power, gravity, vx, vy, vz, time; } BOMB;
typedef struct { int time; VEC at; int model; } PUFF;
/* A part of something that exploded */
typedef struct { int time; VEC at, speed; int gravity; VEC turn, spin; int unused38, model; } PART;

/* window */
extern int windowsVersion, splashClosed, directScreen, manyColors, windowChanged;
extern char commandFile[], programDirectory[], helpFile[], programName[];

/* enemy */
extern int enemyCount, enemyTypeCount;
extern ENEMYTYPE *enemyTypes;
extern BODY prey; /* the player the enemies are after */
extern ENEMY *enemies;

/* joyapi */
extern int hatUp, hatLeft, hatRight, hatDown;

/* view */
extern int lastCameraPitch, lastCameraBank, lastCameraHeading;
extern VEC lastEye;
extern char *weaponNames[];

extern int fullScreen;                      /* window */

/* weapon */
extern BOMB bombs[64];
extern PUFF puffs[8];
extern int skyHeight;               /* sky */
extern MISSILE missiles[16];
extern GUNS weapons[32];
extern BLAST explosions[16];
extern SHOT shots[256];
extern PART parts[32];
extern int currentWeapon;

/* render3d */
extern int ambientLight, modelFog, useZFlag;

/* shadow */
extern VEC modelAt;
extern int flatShadeFlag, firstVertex, polygonCount, depthBias, cornerMode, polygonKind3D;

/* game */
extern char callSign[], wordsOfWisdom[30], pilotName[];
extern int levelNumber, levelPlanets[], levelCount, levelStages[];
extern SCORE highScores[5];

/* globals */
extern int joystickRudder, rudderDead, hasRudder, joystickButtonCount, *buttonKeys[], shipEnergy, superWeaponPieces, gameX1, gameX2, gameY1, gameY2, shieldTime, penColor, yStickMax, yStickMin, joystickThrottle, totalGreen,
    joystickX, joystickY, netGame, *shipModel, xcenter, frameTime, groundKills, ycenter, scaleX, scaleY, airKills,
    fireButton, throttleUpButton, weaponButton, throttleDownButton, totalGround, m00, m01, m02, m10, m11, m12, m20,
    m21, m22, textureU, centerX, centerY, xStickMax, viewA, viewB, viewC, textureV, viewWidth, throttleMax, xStickMin, cameraBank,
    cameraHeading, throttleMin, cameraPitch, eyeX, eyeY, eyeZ, totalAir, viewLeft, viewRight, viewTop,
    viewBottom, viewHeight, tunnelVisits, goalBearing, shield, lowestThrottle, joystickButtons,
    greenKills, lightX, lightY, lightZ, squareDistance, zoom, shipFlies, viewDistance, viewPitch, viewBank,
    viewHeading, chaseView, developerFlag, joystickActive, joystickDead, crossHairFlag, throttle, longRangeRadar,
    musicFlag, soundFlag, stereoFlag, musicVolume, soundVolume, levelFinished, lookPitch, lookHeading, skyTextureFlag, cockpitMode, briefing,
    levelKind, perspectiveFlag, tunnelLength, gamePIXX, gamePIXY, localBusVideo, aspectRatio,
    textureResolution, deadTime, invisibleTime, invincibleTime, difficulty, ceilingFlag, attractMode, quitFlag,
    notebookStickFlag, screenWidth, screenHeight, flipVideo, briefingFlag, cinemaFlag, showDemoFlag, finishing,
    drawingShadow, airShadowFlag, weaponKey, rightKey, upKey, downKey, rollLeftKey, rollRightKey,
    throttleUpKey, throttleDownKey, buttonFire, buttonWeapon, buttonThrottleUp, gameTime, buttonThrottleDown, boomZoom,
    invincibleCheat, hoverCheat, fireKey, leftKey, levelRunning, showSoundFlag, burnCheat, showFrameRate, videoStarted, autoLevel,
    mouseControl, partsFlag, mouseFlip, mouseLeftButton, mouseRightButton, mouseMotion, mouseSenseX, mouseSenseY,
    flatModels, showQuickHelpFlag, bigMemory, showColorWarningFlag, physicalMemory;
/* more of the settings in the ini file */
extern int muteFlag, redbookFlag, advancedSoundOptions, autoFullScreen, preferredDisplay, pixelDoubleBlit,
    autoQuality, autoMinFrameRate, useDirect3D, filterFlag, ditherFlag, useMMXFlag, maxD3DTextures, detailLevel,
    preferredSoundDevice, rudderActive, rudderMin, rudderMax, rcenter, buttonFunction0, buttonFunction1,
    buttonFunction2, buttonFunction3, buttonFunction4, buttonFunction5, buttonFunction6, buttonFunction7,
    useJoystickDeadZone, joystickDeadZonePercent, commentaryFlag, cockpitHandFlag, keyCloak, keyMissileLock,
    keyBeacon, keyNaviComp, keyHeadlight, keyNavChoose, keyMap, keyMapZoomIn, keyMapZoomOut, keyTransferWeapon,
    keyTransferShields, keyCrosshair, keyVulcanCannon, keyDispersionCannon, keySKL, keyRFL20, keyDOM,
    keyCruiseMissile, keyViperMissile, keyClusterMissile, keyMIRVMissile, keyGuidedMIRV, keyMine, keySelectPrevWeapon,
    keySelectNextWeapon, keyChangeViews, keyInstrument, keyMultiTalk, keyMultiTaunt1, keyMultiTaunt2, keyMultiTaunt3,
    keyMultiTaunt4, keyMultiTaunt5, keyMultiTaunt6, keyMultiTaunt7, keyEndGame, keyViewRight, keyViewLeft,
    keyViewForward, keyViewBack, keyCockpitLabel;
extern char callsign[], webPageLocation[], helpFileName[], macros[10][40];
extern unsigned char currentPalette[256][3], *frameBuffer, *texturePage;
extern char keys[256], cdRomPath[], missionFile[], gamePodName[], startupPodName[];
extern BODY ship;
extern VEC velocity;

/* mod */
extern VOICE voices[8];
extern SFXVOICE sfxVoices[32];
extern int lastCameraPitch, lastCameraBank, lastCameraHeading, musicStarted;
extern VEC lastEye;
void holdSound(void);
void releaseSound(void);
void placeSounds(void);
void stopGameSounds(void);
void stopSong(void);
void stopCd(void);
int startCdTrack(int);
int findFreeVoice(void);
extern int songAt, songRow, mixSpeed;

/* texture */
extern int nextSmall, nextLarge, textureSize, textureSizes[], flatColor;
extern char lastTextureText[];

/* cockmdl */
extern int *simpleCockpitModel;

/* ship */
extern int shipFalling, shipBlink;

/* tunnel */
extern GROUNDTEXTURE tunnelTextureList[];
extern int tunnelsFound[10], tunnelTextureCount, tunnelCount;
extern TUNNEL tunnelFiles[10];
extern SECTION tunnelSections[];

/* collide */
/* What a line hits first: which way it looks, where, how far along the line in 65536ths; layer: 0 the ground, 1 a box on
   it, 2 the floor of a cavern, 3 its ceiling, 4 a box in it or its edge, 64 an enemy */
typedef struct { int hit; VEC normal, at; int distance, layer, side, half, x, z, unused; } HIT;

/* clip */
extern int clippedCornerCount;
extern VERTEX clippedFace[];

/* kind: 0 a shot with a model, 1 a missile with a model, 2 without a model; rate: how fast it shoots */
typedef struct { int kind; char model[20], code[8]; int speed, power, usable, rate; char sound[20]; } WEAPONTYPE;
extern WEAPONTYPE weaponTypes[32];

/* ground */
extern GROUNDTEXTURE groundTextures[], tunnelTextures[10];
extern GROUNDSQUARE groundSquares[128][128];
extern CAVERNSQUARE cavernSquares[128][128];
extern BOXSQUARE groundBoxes[128][128], cavernBoxes[128][128];
extern int groundHoles, groundHolesSeen, cavernHoles, cavernHolesSeen, tunnelSquareCount, groundTextureCount, fogRange, fogStart;
extern VEC tunnelSquares[10];
extern unsigned char groundColors[1024];
typedef struct { short unused; unsigned short kind; char name[16]; } GROUNDTYPE;
extern GROUNDTYPE groundTypes[];
extern int groundTypeCount, textureTypes[], worldTop;

/* state */
extern int courseCount;
enum { BURSTS = 50, SPARKS = 400 };

typedef struct { int used; VEC at, speed; int time, life, color; } SPARK;
/* hitsGround: the sparks go out where they touch the ground or a ceiling. bright: it lights its surroundings */
typedef struct {
    int unused;
    VEC at;
    int size, time, life, count, hitsGround, bright;
    SPARK sparks[SPARKS];
} BURST;
extern BURST bursts[];
extern char enemyList[];
extern unsigned char cavernMap[128][128];
extern int lampCount, weaponEnergy, shieldEnergy, spareEnergy, trackedEnemy, friendlyKills, countdown, secondsClock, tenSecondsClock, headlightOn, messagesShown, displayTime, keptAmbient, lineTime, newGameStarted, missileLockSoundOn, missileLockChannel, cdAudioPlaying;

/* demo */
extern char demoLevel[40];
extern int demoRecording, demoPlaying;

/* nav */
extern char goalText[], previousMusic[20], weaponText[];
extern int goalCount, currentGoal, goalDistance;
extern PLACETOGO goals[];
extern int allGoalsDone;
typedef struct { int at[6], speed[6], known; BOX box; int shield, shieldTime; } REMOTE;
typedef struct { int kind; char pilot[20], name[20]; int number, unknown30, unknown34, kills, deaths, version, team, ship, game; char level[20]; int flags, unused68, dead; } PLAYER;
extern REMOTE remotes[9];
extern PLAYER players[8];
void startGoalQuakes(int goal);
void sayFile(char *name);
void stepToNextGoal(void);
void stepToLastGoal(void);
int playerIsAlive(void);
int countBeacons(void);
void markGoal(void);
void markEnemy(ENEMY *e, ENEMYTYPE *t, int color, int bar, int size);
void markPlayer(int player, int color, int bar, int size, int box, int withName);
int playCdTrack(int track);

/* level */
extern LEVEL currentLevel;

/* font */
extern int *depthLines[], *depthBuffer, plainPalette;
extern unsigned char colorTable[32][32][32], *rows[], lightTable[18 * 256], fogLightTable[18][256], paletteMap[256], colorMap[256];

extern unsigned int reciprocals[1024];
extern int radarSpace;
int startGameColors(void);
int startMenuColors(void);
void setFogColor(int color);
void renewBitmap(void);
void setGameDisplay(void);
void setMenuDisplay(void);
void drawTextWrapped(char *text, int left, int y, int right, int bottom);
void drawClippedLine(int x1, int y1, int x2, int y2);

/* powerup */
extern POWERUP powerUps[300];
extern int powerUpCount;

/* object */
extern int objectCount;
extern OBJECT objects[];

/* sound */
extern char soundBoardName[];
extern int stereoBoard, soundBufferSize, stereoBufferSize, waveBlocks, noSoundBoard, waveOutOpened;
extern unsigned char *soundBuffer;

/* video */
extern int freeMemory, svgaFlag, typingMessage;

/* dialogs */
extern char resumeFileName[], saveFileName[];

/* movie */
extern int pictureShown, winGFlag, directDrawFlag;
void lockFrame(void);
void unlockFrame(void);
void playEndingFilms(void);
void loadDataPicture(void);
extern int moviePlaying, movieOpen;

/* clip */
__inline int clipDiv(int a, int b);
__inline int clipMul(int a, int b);
void rightClip(VERTEX *a, VERTEX *b, VERTEX *to);
void leftClip(VERTEX *a, VERTEX *b, VERTEX *to);
void topClip(VERTEX *a, VERTEX *b, VERTEX *to);
void botClip(VERTEX *a, VERTEX *b, VERTEX *to);
void rightClipEdge(void);
void leftClipEdge(void);
void topClipEdge(void);
void botClipEdge(void);
void clampCorners(void);
void clipPoly(int count, int *list);
void displayClippedPoly(void);

/* powerup */
void initPowerUp(void);
void killPowerUp(void);
void loadPowerUp(char *name);
void savePowerUp(char *name);
void drawPowerUp(int *powerUp);
void checkSuperWeapon(int pieces);
int takePowerUp(POWERUP *powerUp);
void processPowerUp(void);
void resetWeapons(int all);
void createPowerUp(VEC *at, int kind);
void giveWeapon(int kind);
void loadPowerUpTextures(void);

/* sky */
void initStars(void);
void freeStars(void);
void loadSky(char *name, char *palette, int height);
void drawSkyTexture(void);
void fillSky(void);
void drawColorSky(void);
void drawSkyStars(void);
void drawSomeStars(void);
void drawAllStars(void);
void drawCloudsBelow(void);
void drawSkyObjects(void);
void drawSky(void);
void drawSkyAt(void);
void drawFrame(void);

/* title */
void showPicture(char *name);
void showTitle(char *name, int time);
void showEpilogue(void);
void showGameOverPicture(void);
void showWinner(void);
int askRetryMission(void);
void showLevelComplete(void);
void waitSeconds(int seconds);
void waitSecondsOrKey(int seconds);
void fadeMusic(int from, int to, int time);
void showIntro(void);
void benchmark(void);
void playIntroMovie(void);
void endOfLogoFilms(void);
void screenShot(void);
void showHelpPage(char *name);
void showHelp(char *name, int pages, int page);
void showOrderInfo(void);
void showInstructions(void);
void fadeInScreen(char *raw, char *act, int time);

/* speech */
void sayPhrase(int phrase, int value);

/* model */
void initModel(void);
void killModel(void);
int *loadModel(char *name);
void freeModel(int *model);
BOX computeModelSize(int *model);
unsigned modelStructSize(int *model);
void loadModelTextures(int *model);
void loadKeyframes();
int *loadPartialModel(char *name, int size);

/* mouse */
void initMouse(void);
void killMouse(void);
void readMouse(void);
void displayMouse(void);
void clearMouseButtons(void);
void setMousePosition(int x, int y);
VEC mouseMickeys(void);

/* cockpit */
void drawBar(int x, int y, int length, int color, int to);
void drawBarUpright(int x, int y, int length, int color, int to);
void solidBox();         /* without its arguments: the maps hand over one too many */
void drawBox(int x1, int y1, int x2, int y2, int color, int border);
void loadCockpit(void);
void freeCockpit(void);
void copyCockpit(void);
void copyCockpitDouble(void);
void copyCockpitScaled(void);
void centerTextBox(char *s, int x, int y, int width);
void drawNavCode(void);
void showStatus(void);

/* window */
int musicThread(void);
void waitCursor(void);
void endBusy(void);
void handleMessages(void);
void waitIdle(void);
void createWindowsPalette(void);
void createBitmap(void);
void openSoundOrFilm(void);
void toggleFullScreenMode(void);
int hasFocus(void);
void AppExit(void);
void textMode(char *text);
void setVideoMode(void);
void quitWindow(void);
void closeSplash(void);
void setPalette(void);
void flipFrame(void);
void showFrame(void);
void showOutOfDate(void);

/* enemy */
void initEnemy(void);
void killEnemy(void);
void freeEnemyModels(void);
int *loadEnemyModel(char *name);
void loadEnemyModels(void);
void computeEnemySizes(void);
void resetEnemy(ENEMY *e, int number);
int cavernHeight(unsigned z, unsigned x);
int fillPartHealth(int *health, TEXTMODEL *model);
void setPartHealth(int *health, TEXTMODEL *model);
void drawEnemyParts(ENEMY *e);
void loadEnemy(char *name);
void saveEnemy(char *name);
void saveEnemyState(void);
void loadEnemyState(void);
void countTarget(ENEMY *e);
void resetSpawner(void);
void respawnEnemy(void);
void moveEnemies(void);
void moveEnemyTo(ENEMY *e, int speed, int turn);
VEC modelCorner(ENEMY *e, ENEMYTYPE *t, int corner);
VEC enemyCorner(ENEMY *e, ENEMYTYPE *t, int corner);
void enemyShoots(ENEMY *e, ENEMYTYPE *t);
void enemyShootsMissile(ENEMY *e, ENEMYTYPE *t);
VEC partCorner(TEXTMODEL *model, int number);
void resetSeekTry(void);
void enemyShootsInTime(ENEMY *e, ENEMYTYPE *t, int distance);
void attackRetreat(ENEMY *e, ENEMYTYPE *t);
void logicTargeting(ENEMY *e, ENEMYTYPE *t);
void flyEnemy(ENEMY *e, ENEMYTYPE *t, int turn, int speed, int side);
void enemyExplosion(ENEMY *e, ENEMYTYPE *t);
void fallEnemy(ENEMY *e, ENEMYTYPE *t);
void logicFlyingDumb(ENEMY *e, ENEMYTYPE *t);
void logicFlying(ENEMY *e, ENEMYTYPE *t);
void aimSecondGun(ENEMY *e, ENEMYTYPE *t);
void fireSecondaryWeapon(ENEMY *e, ENEMYTYPE *t);
void logicAttackRetreat(ENEMY *e, ENEMYTYPE *t);
void logicGroundDumb(ENEMY *e, ENEMYTYPE *t);
void logicSpinForDrill(ENEMY *e, ENEMYTYPE *t);
void checkEnemyNear(ENEMY *e, ENEMYTYPE *t);
void checkEnemyFlyBy(ENEMY *e, ENEMYTYPE *t);
void sphereBoss(ENEMY *e, ENEMYTYPE *t);
void logicRuin(ENEMY *e, ENEMYTYPE *t);
void logicTargetHeading(ENEMY *e, ENEMYTYPE *t);
void logicTargetPitch(ENEMY *e, ENEMYTYPE *t);
void turnGunTo(ENEMY *e, int speed, int turn);
void enemyGunShoots(ENEMY *e, ENEMYTYPE *t);
void coreBoss(ENEMY *e, ENEMYTYPE *t);
void cityBoss(ENEMY *e, ENEMYTYPE *t);
void logicStaticFiring(ENEMY *e, ENEMYTYPE *t);
void tunnelAttack(ENEMY *e, ENEMYTYPE *t);
void logicTakeoff();
void logicAsteroid(ENEMY *e, ENEMYTYPE *t);
void logicCNome(ENEMY *e, ENEMYTYPE *t);
void logicFactoryNome(ENEMY *e, ENEMYTYPE *t);
void volcanoBossLogic(ENEMY *e, ENEMYTYPE *t);
void volcanoLogic(ENEMY *e, ENEMYTYPE *t);
void logicMissile(ENEMY *e, ENEMYTYPE *t);
void logicBob(ENEMY *e, ENEMYTYPE *t);
void logicAlienBoss(ENEMY *e, ENEMYTYPE *t);
void logicLavaMan(ENEMY *e, ENEMYTYPE *t);
void canyonBoss(ENEMY *e, ENEMYTYPE *t);
void logicArcticBoss(ENEMY *e, ENEMYTYPE *t);
void logicHelicopter(ENEMY *e, ENEMYTYPE *t);
void setEnemyMatrix(ENEMY *e);
void logicTree(ENEMY *e, ENEMYTYPE *t);
void logicCeilingStatic(ENEMY *e, ENEMYTYPE *t);
void logicBobAttack(ENEMY *e, ENEMYTYPE *t);
void logicForwardDrive(ENEMY *e, ENEMYTYPE *t);
void logicStalagmite(ENEMY *e, ENEMYTYPE *t);
void stayBelowSky(ENEMY *e, ENEMYTYPE *t);
void stayAboveSky(ENEMY *e, ENEMYTYPE *t);
void bobAboveSky(ENEMY *e, ENEMYTYPE *t);
void logicFactory(ENEMY *e, ENEMYTYPE *t);
void logicAnubis(ENEMY *e, ENEMYTYPE *t);
void updateEnemy(ENEMY *e);
void splitEnemy(ENEMY *e);
void dropToLegs(ENEMY *e);
void leavePowerUp(ENEMY *e);
void blowUpEnemy(ENEMY *e, ENEMYTYPE *t);
void throwEnemyPart(VEC *at, ENEMY *e, ENEMYTYPE *t);
VEC enemyPlayer(ENEMY *e);
extern ENEMYTYPE *lastHitType;
extern ENEMY *lastHitEnemy;
extern int missionLost, friendlyKills;
int touchesParts(ENEMY *e, ENEMYTYPE *t, VEC *at, int power);
int hitParts(VEC *at, ENEMY *e, int *m, TEXTMODEL *model, int power);
int touchesEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at, int power);
void damageEnemy(ENEMY *e, ENEMYTYPE *t, int power, int weapon, VEC at);
int hitEnemiesWithShip(VEC *at, int power, int damage);
int hitEscortedShip(VEC *at, int power, int weapon);
int isGroundKill(int logic);
int isFlyingLogic(int logic);
void flyEnemyTo(ENEMY *e, ENEMYTYPE *t, VEC *to);
void seekAndDestroy(), logicChamberGuard2(), explodeMissile(), killTunnelGuard(), aimAhead(), logicTunnelGuard(), logicChamberGuard();
void steerEnemy(ENEMY *e, ENEMYTYPE *t, float speed, float turn, float strength, VEC *to, int mode);
int isGoalEnemy(), findEscortedShip();
void cloakEnemy(), logicFollowGroundPath(), logicFollowPath(), logicFollowPathAttitude(), logicPathDogfight(), logicTransportDisappear(), logicTransportTakeoffLand(), logicTransportTakeoffLandLeave(), logicAttackAndEscape(), logicMiner(), logicBoomAndZoom(), logicSurfaceGuard(), logicBackAndRam(), logicKamikaze(), logicSeekAndDestroy(), logicSurfaceSeekAndDestroy(), logicPathFollow();
int hitEnemies(VEC *at, int power, int weapon);
int addEnemy(ENEMY *e);

/* joyapi */
void initStick(void);
void killStick(void);
void readJoystick(void);
void readJoystickBits(void);

/* view */
int addShipEnergy(int amount);
void setCockpitView(void);
void setOutsideView(void);
void setChaseView(void);
void setCamera(void);

/* weapon */
void initWeapons(void);
void freeWeapons(void);
void loadWeaponPictures(void);
SHOT *newLaser();
void drawLaser(SHOT *shot);
void processLaser(void);
void playExplosionSound(VEC *at);
BLAST *newExplosion(VEC *point, int size, int kind, int flags);
void drawAirExplosion(BLAST *blast);
void drawBillowExplosion(BLAST *blast);
void drawGroundExplosion(BLAST *blast);
void drawExplosion(BLAST *blast);
void processExplosion(void);
MISSILE *newMissile();
void processMissile(void);
int tunnelShotLight(int section);
int allShotLight(VEC *at);
void fireStraight(int kind, int speed, int power);
void newPlayerLaser(int kind, int speed, int power);
void fireSpreads(int kind, int speed, int power);
int isMissileTarget(int model);
int findMissileTarget(void);
void fireMissile(int target, int power, int speed, int weapon, int turnRate);
void fireSmartBomb(void);
void fireWeapon(void);
void findPlayerWeapon(void);
void checkWeaponKeys(void);
BOMB *newFireBall(VEC *from, VEC *to, int hit, int owner, int speed);
void processFireBall(void);
void updateWeaponStuff(void);
void newFlyingPart(VEC *at, unsigned kind);
void bounceFlyingPart(PART *part);
void processFlyingPart(void);
void newSmoke(VEC *at, int model);
void drawSmokePuff(PUFF *puff);
void processSmoke(void);
void explodeSmall(VEC *at, int size);
void drawSpark();
void processSpark(void);
void bigExplosion(VEC *at, int size);
void stopAfterburner(void);

/* main */
int freeMemorySize(void);
void error(char *format, ...);
FILE *openFile(char *directory, char *name, char *mode);
void gameMain(void);
void loadShipModels(void);
void initCockpit(void);
void resetFog(void);
void makeMixTable(char *name);
void initLight(void);
void freeLight(void);
void placeRain(void);
void startSnow(void);
void initLightning(void);
void shutdownGame(void);

/* ini */
void readIniInt(char *section, char *key, int *value);
void readIni(void);
void writeIniInt(char *section, char *key, int *value);
void writeIni(void);

/* level */
void initLevels(void);
void readLevel(char *name, LEVEL *level);
void loadLevel(char *name);
void startLoadingBar(void);
void showLoadingBar(void);
void finishLoadingBar(void);
void loadLevelFiles(void);
void writeLevel(char *name, LEVEL *level);
void saveLevel(char *name);

/* textanim */
void findAnimatedTextures(void);
void readTextureAnim(char *name);
void writeTextureAnim(char *name);
void loadAnimatedTextures(void);
void restoreTextures(void);
void animateTextures(void);

/* render3d */
void init3d(void);
void freeTextures(void);
int *badType(int *command);
int *setPlace(int *command);
int *turnAll(int *command);
int facesCamera(int *command);
int faceSeen(int *command);
void setFaceLight(int *command);
void setLightVector(int x, int y, int z);
int groundLightAt(VEC *at);
void setAmbientLight(int light);
int getAmbientLight(void);
int lightAt(int x, int y, int z);
int shadeColor(int shade, int light);
int *lightUp(int *command);
int *setUV(int *command);
int *flatFace(int *command);
int *shadeFace(int *command);
int *litFace(int *command);
int *drawTextureShadedFace(int *command);
int *drawWaitingFace(int *command);
void forgetFaces(void);
void addFace(int *command, int *texture, int *color);
void drawAddedFaces(void);
void drawWaitingFaces(int *command);
int *drawDepthPerspectiveFaceUV(int *command);
int *drawFogTextureShadedFace(int *command);
int *drawFogShadedFace(int *command);
int *drawPerspectiveShadedFace(int *command);
int *drawDepthOnlyFace(int *command);
int *drawSmoothModel(TEXTMODEL *model);
int *subModel(int *command);
int *color(int *command);
int *doModel(int *command);
int *byPlane(int *command);
int *litUV(int *command);
int *maskFace(int *command);
int *oldCommand(int *command);
int *maskUV(int *command);
int *jump(int *command);
int *resize(int *command);
int *persp(int *command);
int *lines(int *command);
int *wipe(int *command);
int *drawDepthFaceUV(int *command);
int *drawDepthPerspectiveFace(int *command);
int *drawDepthFlatFace(int *command);
int *displayZbufferFace(int *command);
int *oldFace(int *command);
int *oldPairs(int *command);
int *drawSkyFace(int *command);
int *displayCloudPolygon(int *command);
int *drawFogFace(int *command);
int *drawFlatFogFace(int *command);
int *setAnimatedTexture(int *command);
int *drawLitFaceUV2(int *command);
int *setVertexColors(int *command);
int *drawMixedFace(int *command);
int *drawLitFaceAny(int *command);
int *drawPerspectiveFaceAny(int *command);
int *drawFogMaskedFace(int *command);
int *drawMaskedPerspectiveFace(int *command);
void drawModel(int *command);
void drawLine3D(VERTEX a, VERTEX b);

/* joyconf */
void centerText(char *text, int y);
void showJoystickValues(void);
void joystickCalibrate(void);
void readJoystickButtons(void);
int waitButtonPress(void);

/* tunnelnav */
VEC turnToTunnelAxes(VEC *from, VEC *to);
void moveShipIntoTunnel(void);
void enterTunnel(int n);
int facesTunnel(int n);
void checkTunnelMouths(void);
void moveShipOutOfTunnel(void);
void leaveTunnel(void);
void checkTunnelEnd(void);
void checkTunnelStuff(void);
void drawTunnelExit(void);

/* shadow */
void addEdge(VERTEX *a, VERTEX *b);
void fillPolygon(VERTEX *vertex, int count);
void computeZbuffer(VERTEX *vertex, int count);
void divideByNearest(VERTEX *vertex, int count);
void divideByDepth(VERTEX *vertex, int count);
void invertLights(VERTEX *vertex, int count);

/* direct3d */
extern int direct3DActive;
void drawPolygon3D(VERTEX *corners, int count, int flags);

/* game */
void drawScope(void);
void emptySoundWave(int time);
void showFloat(int value);
void debugInfo(int time);
void displayMessage(char *text, int time);
void drawMessage(char *text);
void drawFrameOfLevel(void);
void drawTimedMessage(void);
void initViewMode(void);
int playLevel(char *name);
void setMissionLevels(void);
void loadMission(char *name);
char *loadMenuPicture(void);
int selectSaveGameSlot(char *title, int canDelete, int first);
int selectMission(void);
void playMission(void);
void newGame(void);
int writeSave(char *name, SAVE s);
void readGroundHeights(FILE *f);
void placeBoxQuakes(void);
void playSavedGame(char *name);
void restoreGame(void);
void editDescription(char *text, int width, int x, int y, char *prefix);
void saveGame(int quick);
void restoreSave(int quick);
void resumeGame(void);
void addColorFlash(int tint);
void processScreenFlash(void);
void loadHighScoreList(void);
void saveHighScoreList(void);
void updateHighScoreList(void);
void editLineTimed(char *text, int max, int x, int y, char *question);
void redrawCockpit(void);

/* navtarg */
extern int *compassModel, *mapShipModel, mapOn, bigRadar, colorBits, goalHeading, skyKind;

extern int radarX, radarY, radarWidth, radarHeight, mapRange, cavernOpen;
extern unsigned short wideColors[256];
void drawNetRadar(void);
int isGroundLogic(int logic);
void drawTextInside(char *text, int left, int y, int right, int bottom, int color);
void drawOutline(int x1, int y1, int x2, int y2, int color);
void setEye(int x, int y, int z);
void setCameraTurn(int pitch, int bank, int heading);
void drawMapBlip(int x, int y, int hollow);
void drawBlip3D(int x, int y, int z, int hollow);
void initMap(void);
void killMap(void);
void setRadarPlace(void);
void setBigRadarPlace(void);
void drawInstruments(void);
void drawBigBlip(int x, int y, int z, int sinTurn, int cosTurn);
void drawMapDot(int x, int y, int z, int sinTurn, int cosTurn);
void displayMap(void);
void drawCompassArrow(int heading);
void drawCompassOnly(int heading);
void setMapPlace(void);
void drawGroundMap(void);
void drawMapGoals(void);
void drawGoalBlip(int x, int y, int z, int color, int hollow);
int cavernSquareKind(int x, int z);
void exploreCavern(int column, int row, int x, int z);
void lookIntoCaverns(void);
int cavernSquareSeen(int x, int z);
void drawCavernsSeen(void);
void drawCavernMap(void);
void markCavern(int x, int z, int depth);
void markCaverns(void);
void loadCompassTextures(void);

/* initpow */
void loadEarthQuake(char *file);
void processEarthQuake(void);
int isInside(int x1, int z1, int x2, int z2, int x, int z);
int squareToX(int square);
void moveCornerOut(VEC *from, VEC *to, int dx, int dy, int dz, HIT *hit);
void moveOut(VEC *from, VEC *to, HIT *hit);
void traceLine(VEC *from, VEC *to, int layers, HIT *hit);
void lineHitsEnemies(VEC *from, VEC *to, HIT *hit);
void lineHitsEnemy(VEC *from, VEC *to, ENEMY *e, ENEMYTYPE *t, HIT *hit);
int rectanglesMeet(int ax1, int az1, int ax2, int az2, int bx1, int bz1, int bx2, int bz2);
void hitSquare(VEC *from, VEC *to, int x, int z, int layers, HIT *hit);
VEC groundTriangleMidpoint(int squareX, int squareZ, int half, int layer);
void groundTriangleInt(VEC *from, VEC *to, int x, int z, int layer, int half, HIT *hit);
int isInTriangle(int x, int z, int half, VEC *point);
int lineHitsPlane(VEC *from, VEC *to, VEC *middle, VEC *normal, VEC *at);
void hitCavernEdge(VEC *from, VEC *to, int x, int z, HIT *hit);
void intersectingBoxSurface(VEC *from, VEC *to, int x, int z, int layer, HIT *hit);
int lineHitsBox(VEC *from, VEC *to, VEC *low, VEC *high, HIT *hit);
int wallBetween(VEC *to, VEC *from, int step);
int isInWall(int x, int y, int z);
int squareToZ(int square);
void initEarthQuake(void);

/* pod */
void mountPod(char *name);
void unmountPod(char *name);
void initPod(void);
void mountPodList(void);
int listPodFiles(char *ending, char *list, int most, int size);
void noPodFile(void);
void killPod(void);
FILE *openPodFile(char *name, char *mode);
int podFileLength(char *name);

/* keyframe */
void setFaceNormal();
void setFaceNormalUV();
int *keyFrame();

/* mod */
void noteName(char *text, int period);
void killMod(void);
void readModSample();
void loadMod(char *name);
void startMusic(void);
int tunePeriod(int key, int row);
int playModRow(void);
int mixMono(unsigned char *to);
int mixStereo(unsigned char *to);
int mixProLogic(unsigned char *to);
int mixSound(unsigned char *to);
void stopVoices(void);

/* texture */
void initTexture(void);
void killTexture(void);
void recolorTexture();
int loadTexture(char *name);
void useTexture(void);
void forgetTextures(void);
void setSmoothTextures(int smooth);
int setTexture3D();
int textureChanged3D();
int *setTex(int *command);
int *loadTextModel(char *name);
void freeTextModel(TEXTMODEL *model);
BOX measureTextModel(TEXTMODEL *model);
void loadTextModelTextures(TEXTMODEL *model);
void loadTexturesOfModel();
void scaleTextureCorners(void);
void setTextureDetail(int detail);
void textureChanged();

/* cockmdl */
void loadCockpitModels(void);
void closeModelsCockpit(void);
void showCockpitText(int x, int y);
void lookAround(void);
void closeCockpit(void);

/* ship */
void initShip(void);
void freeShipModel(void);
void resetControls(void);
VEC matrixToAngle();
void setObjectMatrix();
void steerShip(void);
void setShipMatrix(void);
void blowUpShip(void);
void crashShip(void);
void flyShip(void);
void drawShipShield(void);
void drawShip(void);
void hitShip(int damage);
int shipHitBy(VEC *at, int hit);
void rotateShip(int pitch, int bank, int heading);
void setShipTurn();
void drawShipShadow(void);

/* matrix */
void initMatrix(void);
void killMatrix(void);
int sine(int angle);
int cosine(int angle);
void setCameraMatrix(int pitch, int bank, int heading);
VEC viewPoint(VEC *point);
void worldToView(int number, VEC *point);
void projectVertex(int number);
void pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ);
void pushMatrix(void);
void popMatrix(void);
int distance(int x1, int y1, int z1, int x2, int y2, int z2);
int fixSqrt(int number);
VEC normalizeVector(VEC *point);
VEC unitVectorFloat(VEC *point);
void pushMatrixToward(int dirX, int dirY, int dirZ);

/* path */
int fileSize(char *directory, char *name);

/* sfx */
int findSample(char *name);
int loadSample(char *name);
void initSFX(void);
void killSFX(void);
void playSFX(char *name);
void freeSample(void *data);
int playSFXPan(char *name, int channel, VEC *at);
int playSFXRepeat(char *name, int x, int y, int z, int volume, int from, int to);
void emptySfx(int n, int volume, int pan);
int playSoundThen(char *name, int channel, VEC *at, void (*atEnd)());
int findVoice(int from, int channel);
int findFreeVoice(void);
void startAmbientSounds(void);

/* tunnel */
VEC wallNormal(VEC *a, VEC *b, VEC *c);
void computeTunnelSectionPoints(SECTION *section);
void initTunnel(void);
void killTunnel(void);
void randomTunnel(void);
void readTunnel(char *name, char *textures, int unused);
void saveTunnel(char *name, char *textures);
VEC sectionMiddle(SECTION *section);
void moveShipToTunnelStart(void);
void drawDoorway(SECTION *section);
void drawRim(SECTION *sections, int section);
void drawClosedDoor(SECTION *section, int clear);
void drawBeamTop(SECTION *section);
void drawBeamBot(SECTION *section);
void drawBeamRight(SECTION *section);
void drawBeamLeft(SECTION *section);
void drawHalfBeamTop(SECTION *section);
void drawHalfBeamBot(SECTION *section);
void drawHalfBeamRight(SECTION *section);
void drawHalfBeamLeft(SECTION *section);
void drawRotatingHalfBeam(SECTION *section);
void drawRotatingQuarterBeam(SECTION *section);
void drawSlideDoor(SECTION *section);
void slideDoorRight(SECTION *section);
void slideDoorLeft(SECTION *section);
void slideDoorTop(SECTION *section);
void slideDoorBottom(SECTION *section);
void drawFan(SECTION *section);
void drawJawsTopBot(SECTION *section);
void drawJawsLeftRight(SECTION *section);
void drawTwistedBeamTop(SECTION *section);
void drawTwistedBeamBot(SECTION *section);
void drawTwistedBeamLeft(SECTION *section);
void drawTwistedBeamRight(SECTION *section);
void drawElectricField(SECTION *section);
void drawCrystalTop(SECTION *section);
void drawCrystalBot(SECTION *section);
void drawCrystalLeft(SECTION *section);
void drawCrystalRight(SECTION *section);
void drawIris(SECTION *section);
void drawObstruction(SECTION *section);
void drawSectionWalls(SECTION *section, int number, GROUNDTEXTURE *textures);
void drawTunnelObjects(int section);
void drawTunnelSection(int number);
VEC outsideWalls(VEC *point);
void drawFarEnd(int number);
void drawTunnel(void);
int length2d(float x, float y);
VEC hitObstacle(VEC *point, int damage);
VEC tunnelCollision(VEC *point, int damage);
int keepShipInTunnel(void);
int touchesTunnel(VEC *point, int damage);
void drawMouthEnd(SECTION *sections, int section, GROUNDTEXTURE *textures);
void drawMouthSection(SECTION *sections, int section, GROUNDTEXTURE *textures);
void drawTunnelMouth(VEC *point, SECTION *sections, GROUNDTEXTURE *textures);
int findTunnelTexture(int texture);
void swapNumbers(int *a, int *b);
void loadTunnelList(char *name);
void writeTunnelList(char *name);
void drawMouthBarrier(VEC *point, SECTION *section);
void addTunnel(int x, int z);

/* control */
void moveFreely(void);
void processCheatCodes(int cheat);
void readCheatKeys(void);
void processPlayerShip(void);

/* ground */
void initGround(int x, int z, int unused);
void killGround(void);
void loadCityTextures(void);
void lowerGround(void);
void loadGround(char *heights, char *squares, char *name);
void saveGround(char *heights, char *squares, char *name);
void setSquareDetail(int x, int z, int a, int b, int c, int d, int e, int f);
void setSquareTexture(int texture);
void placeObjects(int x, int z);
void placeObjectsAbove(int x, int z);
void drawSquareObjects(int x, int z, int cameraX, int cameraZ);
void hitQuakes(int z, int x, int y, int weapon);
void drawGround(void);
int heightBelow(unsigned z, unsigned x, int y);
int ceilingHeight();
int groundHeight(unsigned z, unsigned x);
int fogOfVertex(int number);
void drawFloorSquare(int x, int z, int cameraX, int cameraZ);
void drawCeilingSquare(int x, int z, int cameraX, int cameraZ);
void drawFloorAndObjects(int x, int z, int a, int b);
void drawCeilingAndObjects(int x, int z, int a, int b);
void drawGroundWithCeiling(void);
VEC groundNormal(unsigned z, unsigned x);
VEC cavernFloorNormal(unsigned z, unsigned x);
VEC cavernCeilingNormal(unsigned z, unsigned x);
int layerAbove(unsigned z, unsigned x, int y);
int layerAt(unsigned z, unsigned x, int y);
int layerBelow(unsigned z, unsigned x, int y);
int cavernTop(unsigned z, unsigned x);
int heightBelowPoint(VEC *point);
int heightAbovePoint(VEC *point);
VEC lastFreePoint(VEC *from, VEC *to);
VEC getGridSquare(int x, int z);
int computeGridX(unsigned x);
int computeGridZ(unsigned z);

/* demo */
void loadDemo(char *name);
void saveDemo(char *name);
void startDemo(void);
void finishDemo(void);
void recordDemo(void);
void recordDemoKey(int key);
void playDemoKeys(int from, int to);
void playDemo(void);
void processDemo(void);

/* nav */
void initNav(void);
int isNyxDuel(void);
void freeNav(void);
void loadNav(char *name);
void saveNav(char *name);
void nextGoal(void);
void processNav(void);
void leaveTunnelGoal(void);
void enterTunnelGoal(char *name);
void createJumpPointModel(void);

/* font */
void initShadeRamps(void);
void translateMixTable(void);
void translateLightTable(void);
void translateFogTable(void);
int allocDepthBuffer(int width, int height);
void initGraphics(void);
void freeFont(void);
void drawText(char *text, int x, int y);
void drawLetterEdge(int letter, int x, int y);
int drawBigLetter(int letter, int x, int y, int shift);
void drawBigText(char *text, int x, int y, int shift);
int bigTextWidth(char *text);
void drawLine(int x1, int y1, int x2, int y2);
int nearestColor(int red, int green, int blue, int from, int to);
void loadMixTable(char *name);
void loadLevelMixTable(char *name);
void loadPalette(char *name);
int drawLetter(int letter, int x, int y);
void drawPixel(int x, int y);
void drawPoint3D(int x, int y, int z);
void relockFrame(void);
void initBrightSky(void);
void brighten(int *red, int *green, int *blue, int amount);
void drawClippedPoint3D(int x, int y, int z);
void clearRow(int y);
void setWindowSize(int left, int top, int right, int bottom);
int textWidth(char *text);
int drawBrightLetter(int letter, int x, int y);
int drawColoredLetter(int letter, int x, int y);
int drawClearLetter(int letter, int x, int y);
void drawBrightText(char *text, int x, int y);
void drawColoredText(char *text, int x, int y, int color);
void drawClearText(char *text, int x, int y);
void createFogTable(int color);
void loadFogTable(char *name);
void saveFogTable(char *name);
void createLightTable(int color);
void loadLightTable(char *name);
void saveLightTable(char *name);
int setScreenSize(int width, int height);
void createQuickColorMap(void);
void loadQuickColorMap(char *name);
void setGameMode(void);
void setMenuMode(void);
void resizeWindow(void);

/* object */
void initObjects(void);
void freeObjects(void);
void resetObject(void);
void drawObject(OBJECT *object);
void clearObjects(void);
int isObjectVisible(int x, int y, int z, int size);
int addObjectToWorld(VEC *at, int model, int size);
int addObjectWithBox(VEC *at, int model, int size, VEC *box);
int addDrawing(void (*draw)(), int argument, VEC *at, int size);
int addDrawingWithBox(void (*draw)(), int argument, VEC *at, int size, VEC *box);
void sortObjects(void);
void clearDepthCube(int size);
void raiseDepth(void);
void renderShadow();
int crossProduct(int a, int b, int c, int d);
int dotProduct(int a, int b, int c, int d);
void drawObjectShadow();
void addShadow(VEC *at, int size, int model);

/* input */
void waitNoKey(void);
void showTextFile(char *name);
void getString(char *text, int max, int x, int y, char *question);
void emptyTool(void);

/* timer */
void startTimer(void);
void stopTimer(void);
int getTime(void);
int initKeyBuffer(void);
int keyPressed(void);
unsigned char getKeyScan(void);
void bufferKey(int key);
void bufferScan(int code);
int readJoystickNow(void);

/* briefing */
void recolorPicture(void);
int briefEnemy(ENEMY *e);
void levelBriefing(void);
void finishMission(void);
void sinkToPlayer(void);
void levelDebriefing(void);
void rollBriefingText(void);
void insertCallSign(char *text);
int missionBriefing(void);
int editLineAnimated(char *text, int max, int x, int y, char *question, void (*draw)());
void drawLoginShip(void);
void matchPalette(unsigned char *to);
void typeText(char *name, char *picture, int noFade);
void playLevelMovie(void);
void playEndFilm(void);
void typeMissionStory(void);
void typeEndStory(void);

/* sound */
void openSoundBuffers(void);
void closeSoundBuffers(void);
int cleanDeviceName(char *name);
void showSoundMessage(char *text);
void readSoundSettings(int defaults);
void writeSoundSettings(int defaults);
void getSoundDeviceInfo(void);
void openSoundDevice(void);
void closeSoundDevice(void);
void initSound(void);
void freeSoundDriver(void);
void fillBuffer(char *to);
void startWaveOut(void);
void feedWaveOut(void);
void setMixSpeed(int speed);
void stopMusic(void);
void restartSound(void);
void endOfStartMusic(void);
void setSoundBuffers(int mono, int stereo, int blocks);
void songMenu(char *name, int x, int y);
void endOfSongMenu(char *name);
void soundTick(void);

/* video */
void clearWindow(int color);
void clearFrame(void);
void clearZbuffer(void);
void clearDepthRectangle(int x1, int x2, int y1, int y2);

/* net */
extern int playerNumber, playerCount;
void initNetGame(void);
void killNetGame(void);
void processPacket(void);
void addPlayers(void);
void sendLaserFire(int *p);
void sendPowerUpTaken(int number);
void placeNetPlayer(void);
void sendExplosion(void);
void sendEnemyHealth(int number, int health, int power);
int checkPlayerHit(void);
void drawPlayerBlips(int a, int b);
void countSuicide(void);

/* state */
void registerState(void *data, int size);
void initSaveGame(void);
void killSaveGame(void);
int saveGameState(FILE *f);
void restoreGameState(FILE *f);

/* pcx */
void writePcxLine(int row, FILE *f);
void writePcx(char *name);

/* menu */
void readProductId(void);
void clearControlKeys(void);
void stopDisplayDib(void);
void describeKey(void);
void describeButton(void);
void askOpenLevel(void);
int askSaveFile(void);
int saveGameAs(void);
void updateMenu(void);
void showDialogQuickHelp(void);
void showDialogColorWarning(void);
int mission(int count, char *missions[]);
int askDifficulty(void);
int askEndGame(void);
void getWordsOfWisdom(void);
int askRetry(void);
void showHighScores(void);
void pauseGame(void);
void checkColorWarning(void);
void loadMenuBackground(void);
void freeMenuBackground(void);
void loadMenuMusic(void);
void playNextDemo(void);
void playMenu(void);

/* movie */
extern int pictureShown, winGFlag, directDrawFlag;
void lockFrame(void);
void unlockFrame(void);
void playEndingFilms(void);
void loadDataPicture(void);
int initAVI(void);
void killAVI(void);
int playVideo(char *folder, char *name);
void filmMenu(void);
