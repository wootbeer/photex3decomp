/* What several files use: types, the settings and variables by the file that has them, the functions by file. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "matrix.h"

/* The ground repeats: only the low 28 bits of a distance count */
#define DISTANCE(a, b) abs(((a) << 4) - ((b) << 4) >> 4)
#define DELTA(a, b) (((a) << 4) - ((b) << 4) >> 4)

#define PI 3.1415926535

/* the sounds being played */
typedef struct {
    void *used;                         /* the samples */
    int at, step, instrument, rate, volume, size, loop, control[4], volumes[4];     /* at, step: 24.8 */
} VOICE;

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
} ENEMYTYPE;

typedef struct {
    VEC at;
    int pitch, bank, heading;
    int type, health;
    int showComplex, startHealth;
    VEC spin, target, aim;
    VEC gunAt;
    VEC gunTurn;
    int state, clock, turn, time, extraSpeed, extraTurn, distance, hash, alive;
    int m[9];
    int spread, shotClock;
} ENEMY;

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

typedef struct { int kind; char briefingFile[40], files[15][40]; VEC lightVector; int ambientLight; VEC bossLightVector; int bossAmbientLight, fogColor; char missionFilm[40], endFilm[40], storyFilm[40], storyText[40], endStoryText[40]; } LEVEL;

/* The list of a kind 0 begins where the name of the goal's music is */
typedef struct { int count, list[4], count2, list2[11]; } GOAL;
typedef struct { VEC at; int kind; char name[80]; GOAL goal; } PLACETOGO;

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
    char startLevelFile[16], startTexture[16], finishLevelFile[16], finishTexture[16];
    SECTION start[5], finish[5];
    int hasStart, hasFinish, ceiling;
} TUNNEL;

typedef struct { void *data; int changed; char name[16]; } GROUNDTEXTURE;

/* What a saved game starts with */
typedef struct { char pilot[20], name[20], text[20], mission[40]; int level, kind, next; } SAVE;
typedef struct { char name[20], call[20]; int air, ground, green, score; } SCORE;

typedef struct { int ammo, guns; } GUNS;
typedef struct { VEC at; int kind, size, time; } POWERUP;
typedef struct { int power, lifeTime, speed, owner, model; VEC at; int turn[3], m[9], lastDistance, heard, mustDraw; } SHOT;
/* An explosion */
typedef struct { int kind; VEC at; int size, time, end, speed; } BLAST;
typedef struct { int power, clock, used, owner, target; VEC at; int turn[3], speed, smokeClock; } TRAIL;
typedef struct { VEC at; int pitch, bank, heading, speed, owner, power, gravity, vx, vy, vz, time; } BOMB;
typedef struct { int time; VEC at; int model; } PUFF;
/* A part of something that exploded */
typedef struct { int time; VEC at, speed; int gravity; VEC turn, spin; int unused38, model; } PART;

/* window */
extern int fullScreen, windowsVersion, splashClosed, directScreen, manyColors, windowChanged;
extern char commandFile[], programDirectory[], helpFile[], programName[];

/* enemy */
extern int enemyCount, enemyTypeCount;
extern ENEMYTYPE *enemyTypes;
extern ENEMY *enemies;

/* joyapi */
extern int hatUp, hatLeft, hatRight, hatDown;

/* view */
extern char *weaponNames[];

/* weapon */
extern BOMB bombs[64];
extern PUFF puffs[8];
extern TRAIL missiles[16];
extern GUNS weapons[23];
extern BLAST explosions[16];
extern SHOT shots[256];
extern PART parts[32];
extern int currentWeapon;

/* sky */
extern int skyHeight;

/* render3d */
extern int ambientLight, shadesLight[16];

/* shadow */
extern int polygonCount, lineCount;

/* game */
extern char callSign[], wordsOfWisdom[30], pilotName[];
extern int levelNumber, levelPlanets[], levelCount, levelStages[];
extern SCORE highScores[5];

/* globals */
extern int gameX1, gameX2, gameY1, gameY2, shieldTime, penColor, yStickMax, yStickMin, joystickThrottle, totalGreen,
    joystickX, joystickY, *shipModel, xcenter, frameTime, groundKills, ycenter, scaleX, scaleY, airKills, netGame,
    fireButton, throttleUpButton, weaponButton, throttleDownButton, totalGround, m00, m01, m02, m10, m11, m12, m20,
    m21, m22, textureU, centerX, centerY, xStickMax, viewA, viewB, viewC, throttleMax, xStickMin, cameraBank,
    cameraHeading, throttleMin, cameraPitch, eyeX, eyeY, eyeZ, hasSky, totalAir, viewLeft, viewRight, viewTop,
    viewBottom, textureV, viewWidth, viewHeight, tunnelVisits, goalBearing, shield, lowestThrottle, joystickButtons,
    faceColor, greenKills, lightX, lightY, lightZ, squareDistance, zoom, shipFlies, viewDistance, viewPitch, viewBank,
    viewHeading, chaseView, developerFlag, joystickActive, joystickDead, crossHairFlag, throttle, longRangeRadar,
    musicFlag, soundFlag, stereoFlag, musicVolume, soundVolume, levelFinished, skyTextureFlag, cockpitMode, briefing,
    inTunnel, perspectiveFlag, lookPitch, lookHeading, tunnelLength, gamePIXX, gamePIXY, localBusVideo, aspectRatio,
    textureResolution, deadTime, invisibleTime, invincibleTime, difficulty, ceilingFlag, attractMode, quitFlag,
    notebookStickFlag, screenWidth, screenHeight, flipVideo, briefingFlag, cinemaFlag, showDemoFlag, finishing,
    drawingShadow, airShadowFlag, weaponKey, fireKey, leftKey, rightKey, upKey, downKey, rollLeftKey, rollRightKey,
    throttleUpKey, throttleDownKey, buttonFire, buttonWeapon, buttonThrottleUp, buttonThrottleDown, gameTime, boomZoom,
    invincibleCheat, hoverCheat, levelRunning, showSoundFlag, burnCheat, showFrameRate, videoStarted, autoLevel,
    mouseControl, partsFlag, mouseFlip, mouseLeftButton, mouseRightButton, mouseMotion, mouseSenseX, mouseSenseY,
    flatModels, showQuickHelpFlag, bigMemory, showColorWarningFlag, physicalMemory;
extern unsigned char currentPalette[256][3], *frameBuffer, *texturePage;
extern char keys[128], cdRomPath[], missionFile[], gamePodName[], startupPodName[];
extern BODY ship;
extern VEC velocity;

/* mod */
extern VOICE voices[12];
extern int songAt, songRow, mixSpeed;

/* texture */
extern int smallTexture, nextSmall, nextLarge;

/* cockmdl */
extern int *simpleCockpitModel;

/* ship */
extern int shipFalling, shipBlink;

/* tunnel */
extern GROUNDTEXTURE tunnelTextureList[];
extern int tunnelsFound[10], tunnelTextureCount, tunnelCount;
extern TUNNEL tunnelFiles[10];
extern SECTION tunnelSections[];

/* clip */
extern int clippedCornerCount;
extern VERTEX clippedFace[];

/* ground */
extern GROUNDTEXTURE groundTextureTable[], tunnelTextures[10];
extern int tunnelSquareCount, groundTextureCount;
extern VEC tunnelSquares[10];
extern unsigned char groundColors[256], *groundTextures, *groundHeights;

/* demo */
extern char demoLevel[40];
extern int demoRecording, demoPlaying;

/* nav */
extern char goalText[], previousMusic[20], weaponText[];
extern int goalCount, currentGoal, goalDistance;
extern PLACETOGO goals[];

/* level */
extern LEVEL currentLevel;

/* font */
extern int *depthLines[], *depthBuffer, plainPalette;
extern unsigned char colorTable[32][32][32], *rows[], lightTable[4096], paletteMap[256], colorMap[256];

/* powerup */
extern POWERUP powerUps[100];
extern int powerUpCount;

/* object */
extern int objectCount;
extern OBJECT objects[];

/* sound */
extern char soundBoardName[];
extern int stereoBoard, soundBufferSize, stereoBufferSize, waveBlocks, noSoundBoard, waveOutOpened;
extern unsigned char *soundBuffer;

/* video */
extern int typingMessage, playerNumber, playerCount;

/* dialogs */
extern char openFileName[], saveFileName[];

/* movie */
extern int moviePlaying, movieOpen;

/* textanim: animated textures; the names the ground or the tunnel uses are changed in time */
typedef struct { char name[16]; int count, time, clock; char frames[8][16]; int texture; } TEXTUREANIM;
extern TEXTUREANIM textureAnims[64];
extern int textureAnimCount;

/* powerup */
extern char *powerUpNames[12];

/* mouse: the clicks that wait */
typedef struct { int x, y, button, x2, y2; } MOUSEEVENT;
extern MOUSEEVENT mouseQueue[32];
extern int mouseX, mouseY, mouseQueueStart, mouseQueueEnd;

/* menu */
extern int menuChoice, closeLevel;

/* filemgr */
extern FILE *podList;
extern char listedLevel[];

/* editor */
extern int currentTexture, toolCommand, toolMenu, editView;
extern int editX, editY, editZ;
extern char routeMap[256][256], *logicNames[], textureList[][16], missionTitle[40], fury3Directory[];

/* input */
void askUser(char *s, int max, int x, int y, char *question);

/* main */
int fileExists(char *directory, char *name);

/* pod */
int podHasFile(char *name);
int nextPodFile(char *name, char *directory, char *extension, unsigned *place);

/* menu */
int askSaveChanges(void);
int askNewLevel(void);
int selectPods(void);
void playSpecialLevels(void);
void playCustomLevels(void);
void playOriginalLevels(void);
void playFury3(void);

/* editor */
int selectModel(void);
void drawMapSquare(int x, int y, int size);
void drawNavLegend(void);
void drawTextureMap(int x0, int z0, int size, int marks);
VEC pickOnMap(char *message, int atShip, int legend);
void copyTerrain(char *from, char *to);
void buildCustomPod(void);
void createLevelFiles(char *name, int kind);
void buildTextureList(void);
void drawCurrentTexture(void);
int addTexture(void);
void findListTexture(char *name);
void removeUnusedTunnelTextures(void);
void removeUnusedGroundTextures(void);
void markRoutePoint(int x, int z);
void markRouteLine(int x1, int z1, int x2, int z2);
void markRoute(void);
void saveFlightPath(void);
int askAddEnemy(void);
int addEnemyDefinition(int before);
void enemyEditor(void);
void drawEnemyPreview(void);
int askJumpToNav(void);
void setEditView(void);
void placeEnemies(void);
void editLevel();                    /* takes the name from openFileName; one caller gives it all the same */
void drawTextureTile(int x, int z);
void textureGround(void);
void moveCursor(int half);
void texturePlacementEditor(void);
void drawAltitudeCorner(int x, int z);
void groundAltitudeEditor(void);
void moveTunnelRest(int n, int x, int y);
int pickObstacle(void);
void createTunnelShape(int from);
void tunnelSegmentEditor(void);
void viewEnemy(int n);
void moveEnemyToView(int n);
int editEnemies(int canDelete);
int editNavPoint(void);
void deleteNavPoint(void);
void moveNavPoint(void);
void insertNavPoint(void);
void switchCheckpointToTarget(void);
void tuneNavPoint(void);
void navEditor(void);
void placePowerUps(void);
void editPowerUps(void);
void textureAnimEditor(void);
VEC viewTunnelMap(char *message);
void createTunnel(void);
void deleteTunnel(void);
void moveTunnel(void);
void editTunnelAttributes(void);
void tunnelEditor(void);
void emptyTunnelTool(void);
void makeCityBlock(int x, int z);
void makeRandomCity(void);

/* fractal */
float fractalNoise(float size, float value, float low, float high);
void fractalize(int x1, int z1, int x2, int z2, float low, float high);
void smoothGround(int width, int depth, int x0, int z0, int times);
void makeFractalGround(int width, int depth, int x0, int z0);

/* filemgr */
void listTexture(char *name);
void listModel(int *p);
void listLevel(void);
void addToPodList(char *name);
int writeIntoPod(char *name, FILE *to);
void buildPod(char *name, char *title, int smallTextures);
void askPodName(void);
void moveLevelIntoPod(void);
void moveMissionIntoPod(void);
void extractPod(void);
void moveStartupIntoPod(void);
void catalogPod(void);
void describeLevel(char *name, FILE *f);
void describeMission(void);
void fileManager(void);

/* clip */
__inline int clipDiv(int a, int b);
__inline int clipMul(int a, int b);
void clipRight(VERTEX *a, VERTEX *b, VERTEX *to);
void clipLeft(VERTEX *a, VERTEX *b, VERTEX *to);
void clipBottom(VERTEX *a, VERTEX *b, VERTEX *to);
void clipTop(VERTEX *a, VERTEX *b, VERTEX *to);
void clipFaceRight(void);
void clipFaceLeft(void);
void clipFaceBottom(void);
void clipFaceTop(void);
void clampCorners(void);
void clipFace(int n, int *list);
void divideByDepth(VERTEX *p);
void divideCorners(void);
void invertDepths(void);
void drawClippedFace(void);

/* powerup */
__inline void showTaken(char *text);
void initPowerUps(void);
void freePowerUps(void);
void readPowerUps(char *name);
void writePowerUps(char *name);
void drawPowerUp(int *p);
void upgradeWeapon(int n);
int takePowerUp(POWERUP *p);
void processPowerup(void);
void resetWeapons(int all);
void dropPowerUp(VEC *at, int kind);
void giveWeapon(int kind);

/* sky */
void initStars(void);
void freeStars(void);
void loadSky(char *name, char *palette);
void drawCloudsAbove(void);
void fillSky(void);
void drawPlainSky(void);
void drawStars(void);
void drawSomeStars(void);
void drawAllStars(void);
void drawCloudsBelow(void);
void drawObjectsAbove(void);
void drawSky(void);
void drawSkyAt(void);
void drawFrame(void);

/* title */
void showPicture(char *name);
void showTitle(char *name, int time);
void showEpilogue(void);
void showGameOver(void);
void showWinner(void);
int askRetryMission(void);
void showLevelComplete(void);
void showVictory(void);
void waitSeconds(int seconds);
void showLoadingLevel(void);
void waitSecondsOrKey(int seconds);
void fadeMusic(int from, int to, int time);
void showIntro(void);
void benchmark(void);
void emptyBenchmark(void);
void showLogos(void);
void playLogoFilms(void);
void endOfLogoFilms(void);
void screenShot(void);
void showHelpPage(char *name);
void showPages(char *name, int pages, int page);
void showOrderInfo(void);
void showInstructions(void);
void fadePicture(char *raw, char *act, int time);
void showPublisher(void);
void hiJohn(void);
void lowMemoryNoMusic(void);

/* model */
void openModelResponse(void);
void closeModelResponse(void);
int *loadModel(char *name);
void freeModel(int *p);
BOX measureModel(int *model);
unsigned modelStructSize(int *p);
void drawModelAlone(int *model);
int *loadPartialModel(char *name, int size);

/* mouse */
void initMouse(void);
void freeMouse(void);
void readMouse(void);
void drawMouseCross(void);
void clearMouseButtons(void);
void moveMouse(int x, int y);
VEC mouseMickeys(void);

/* cockpit */
void drawBar(int x, int y, int n, int color, int to);
void drawBarUpright(int x, int y, int n, int color, int to);
void fillRectangle(int x1, int y1, int x2, int y2, int color);
void drawBox(int x1, int y1, int x2, int y2, int color, int border);
void loadCockpit(void);
void freeCockpit(void);
void copyCockpit(void);
void copyCockpitDouble(void);
void copyCockpitScaled(void);
void drawTextCentered(char *s, int x, int y, int width);
void drawNavCode(void);
void showStatus(void);

/* window */
int soundThread(void);
void beginBusy(void);
void endBusy(void);
void handleMessages(void);
void waitIdle(void);
void createPalette(void);
void createFrameBitmap(void);
void openSoundOrFilm(void);
void toggleFullScreen(void);
int hasFocus(void);
void showSplash(void);
void freeDisplay(void);
void textMode(char *s);
void openDisplayDib(void);
void initVideo(void);
void quitWindow(void);
void closeSplash(void);
void setPalette(void);
void flipFrame(void);
void showFrame(void);
void showOutOfDate(void);

/* enemy */
void initEnemies(void);
void callFreeEnemyModels(void);
void freeEnemyModels(void);
int *modelIndex(char *name);
void loadEnemyModels(void);
void measureEnemies(void);
void resetEnemy(ENEMY *e, int n);
void loadEnemies(char *name);
void saveEnemies(char *name);
void saveEnemyState(void);
void loadEnemyState(void);
void countTarget(ENEMY *e);
void resetSpawner(void);
void spawnEnemies(void);
void moveEnemies(void);
void moveEnemyTo(ENEMY *e, int speed, int turn);
VEC modelCorner(ENEMY *e, ENEMYTYPE *t, int n);
VEC enemyCorner(ENEMY *e, ENEMYTYPE *t, int n);
void enemyShoots(ENEMY *e, ENEMYTYPE *t);
void logicTargeting(ENEMY *e, ENEMYTYPE *t);
void flyEnemy(ENEMY *e, ENEMYTYPE *t, int turn, int speed, int side);
void explodeEnemy(ENEMY *e, ENEMYTYPE *t);
void fallEnemy(ENEMY *e, ENEMYTYPE *t);
void logicFlyingDumb(ENEMY *e, ENEMYTYPE *t);
void logicFlying(ENEMY *e, ENEMYTYPE *t);
void aimSecondGun(ENEMY *e, ENEMYTYPE *t);
void shootSecondGun(ENEMY *e, ENEMYTYPE *t);
void logicAttackRetreat(ENEMY *e, ENEMYTYPE *t);
void logicGroundDumb(ENEMY *e, ENEMYTYPE *t);
void logicSpinForDrill(ENEMY *e, ENEMYTYPE *t);
void checkEnemyNear(ENEMY *e, ENEMYTYPE *t);
void checkEnemyFlyBy(ENEMY *e, ENEMYTYPE *t);
void pulseSphereBoss(ENEMY *e, ENEMYTYPE *t);
void logicRuin(ENEMY *e, ENEMYTYPE *t);
void logicTargetHeading(ENEMY *e, ENEMYTYPE *t);
void logicTargetPitch(ENEMY *e, ENEMYTYPE *t);
void turnGunTo(ENEMY *e, int speed, int turn);
void enemyGunShoots(ENEMY *e, ENEMYTYPE *t);
void logicCoreBoss(ENEMY *e, ENEMYTYPE *t);
void logicCityBoss(ENEMY *e, ENEMYTYPE *t);
void logicStaticFiring(ENEMY *e, ENEMYTYPE *t);
void logicTunnelAttack(ENEMY *e, ENEMYTYPE *t);
void logicTakeoff(ENEMY *e);
void logicAsteroid(ENEMY *e, ENEMYTYPE *t);
void logicCNome(ENEMY *e, ENEMYTYPE *t);
void logicCNomeFactory(ENEMY *e, ENEMYTYPE *t);
void logicVolcanoBoss(ENEMY *e, ENEMYTYPE *t);
void logicVolcano(ENEMY *e, ENEMYTYPE *t);
void logicMissile(ENEMY *e, ENEMYTYPE *t);
void logicBob(ENEMY *e, ENEMYTYPE *t);
void logicAlienBoss(ENEMY *e, ENEMYTYPE *t);
void logicLavaMan(ENEMY *e, ENEMYTYPE *t);
void logicCanyonBoss(ENEMY *e, ENEMYTYPE *t);
void logicArcticBoss(ENEMY *e, ENEMYTYPE *t);
void logicHelicopter(ENEMY *e, ENEMYTYPE *t);
void setEnemyMatrix(ENEMY *e);
void logicTree(ENEMY *e, ENEMYTYPE *t);
void logicCeilingStatic(ENEMY *e, ENEMYTYPE *t);
void logicBobAndAttack(ENEMY *e, ENEMYTYPE *t);
void logicForwardDrive(ENEMY *e, ENEMYTYPE *t);
void logicStalagmite(ENEMY *e, ENEMYTYPE *t);
void keepBelowSky(ENEMY *e, ENEMYTYPE *t);
void keepAboveSky(ENEMY *e, ENEMYTYPE *t);
void bobAboveSky(ENEMY *e, ENEMYTYPE *t);
void logicFactory(ENEMY *e, ENEMYTYPE *t);
void logicAnubis(ENEMY *e, ENEMYTYPE *t);
void runEnemyLogic(ENEMY *e);
void splitEnemy(ENEMY *e);
void dropToLegs(ENEMY *e);
void leavePowerUp(ENEMY *e);
void killEnemy(ENEMY *e, ENEMYTYPE *t);
void throwEnemyPart(VEC *at, ENEMY *e, ENEMYTYPE *t);
VEC enemyTarget(ENEMY *e);
int touchesEnemy(ENEMY *e, ENEMYTYPE *t, VEC *at);
int hitEnemies(VEC *at, int power);
int addEnemy(ENEMY *e);

/* joyapi */
void findJoystickCalls(void);
void freeNotebookStick(void);
void readJoystick(void);
void readJoystickBits(void);

/* view */
void setCockpitView(void);
void setOutsideView(void);
void setChaseView(void);
void setCamera(void);

/* weapon */
void initWeapons(void);
void freeWeapons(void);
void loadExplosionTextures(void);
SHOT *addShot();
void drawLaser(SHOT *s);
void moveShots(void);
void playExplosionSound(VEC *at);
BLAST *startExplosion(VEC *p, int size, int kind, int flags);
void drawAirExplosion(BLAST *p);
void drawBillow(BLAST *p);
void drawGroundExplosion(BLAST *p);
void drawExplosion(BLAST *p);
void moveExplosions(void);
TRAIL *fireMissile();
void moveMissiles(void);
int tunnelShotLight(int n);
int allShotLight(void);
void fireStraight(int kind, int speed, int model);
void fireBelow(int kind, int speed, int model);
void fireSpread(int kind, int speed, int model);
int isMissileTarget(int model);
int nextMissileTarget(void);
void fireWingMissile(int a, int b, int c);
void fireAnnihilation(void);
void fireWeapon(void);
void nextWeapon(void);
void checkWeaponKeys(void);
BOMB *throwBomb(VEC *from, VEC *to, int hit, int owner, int speed);
void moveBombs(void);
void moveWeapons(void);
void addPart(VEC *at, unsigned kind);
void bouncePart(PART *p);
void moveParts(void);
void addPuff(VEC *at, int model);
void drawPuff(PUFF *p);
void addPuffs(void);
void explodeSmall(VEC *at, int size);
void drawFlash();
void addFlashes(void);
void explodeBig(VEC *at, int size);
void stopAfterburner(void);

/* main */
int freeMemorySize(void);
void fatalError(char *format, ...);
FILE *openFile(char *directory, char *name, char *mode);
void gameMain(void);
void endProgram(void);

/* ini */
void readIniInt(char *section, char *key, int *value);
void readIni(void);
void writeIniInt(char *section, char *key, int *value);
void writeIni(void);

/* level */
void initLevels(void);
void readLevel(char *name, LEVEL *l);
void loadLevel(char *name);
void startLoadingBar(void);
void showLoadingBar(void);
void finishLoadingBar(void);
void loadLevelFiles(void);
void writeLevel(char *name, LEVEL *l);
void saveLevel(char *name);

/* textanim */
void findAnimatedTextures(void);
void readTextureAnim(char *name);
void writeTextureAnim(char *name);
void restoreTextures(void);
void animateTextures(void);

/* render3d */
void init3D(void);
void freeTextures(void);
int *badOp(int *p);
int *setPlace(int *p);
int *turnAll(int *p);
int facesCamera(int *p);
void setAmbientLight(int n);
int getAmbientLight(void);
int lightAt(int x, int y, int z);
int shadeColor(int a, int b);
int *lightUp(int *p);
int *setUV(int *p);
int *flatFace(int *p);
int *shadeFace(int *p);
int *litFace(int *p);
int *noFace(int *p);
int *subModel(int *p);
int *setColor(int *p);
int *doModel(int *p);
int *byPlane(int *p);
int *litUV(int *p);
int *maskFace(int *p);
int *move(int *p);
int *maskUV(int *p);
int *skip(int *p);
int *resize(int *p);
int *persp(int *p);
int *lines(int *p);
int *wipe(int *p);
int *drawDepthFaceUV(int *p);
int *drawDepthPerspectiveFace(int *p);
int *drawDepthFlatFace(int *p);
int *drawDepthFace(int *p);
int *skipFace(int *p);
int *skipPairs(int *p);
int *drawSkyFace(int *p);
int *drawCloudFace(int *p);
int *drawFogFace(int *p);
int *drawFlatFogFace(int *p);
int *animateTexture(int *p);
int *drawLitFaceUV2(int *p);
int *setVertexColors(int *p);
int *drawMixedFace(int *p);
int *drawLitFaceAny(int *p);
int *drawPerspectiveFaceAny(int *p);
int *drawFogMaskedFace(int *p);
int *drawMaskedPerspectiveFace(int *p);
void drawModel(int *p);
void drawLine3D(VERTEX a, VERTEX b);

/* joyconf */
void drawCentered(char *s, int y);
void showJoystickValues(void);
void calibrateJoystick(void);
void readJoystickButtons(void);
int waitJoystickButton(void);

/* tunnelnav */
VEC turnToTunnelAxes(VEC *from, VEC *to);
void moveShipIntoTunnel(void);
void enterTunnel(int n);
int facesTunnel(int n);
void checkTunnelMouths(void);
void moveShipOutOfTunnel(void);
void leaveTunnel(void);
void checkTunnelEnd(void);
void checkTunnels(void);
void drawTunnelExit(void);

/* shadow */
void addEdge(VERTEX *a, VERTEX *b);
void drawPolygon(VERTEX *v, int n);

/* game */
void drawSoundWave(void);
void emptySoundWave(void);
void showFloat(int n);
void drawDebugInfo(int n);
void showMessage(char *s, int time);
void drawMessage(char *s);
void drawTimedMessage(void);
void finishScore(void);
void resetView(void);
int playLevel(char *name);
void setMissionLevels(void);
void loadMission(char *name);
char *loadMenuPicture(void);
int selectSaveSlot(char *title, int canDelete, int first);
int selectMission(void);
void playMission(void);
void newGame(void);
void newLevel(void);
void playSavedGame(char *name);
void askRestoreGame(void);
int writeSave(char *name, SAVE s);
void editDescription(char *s, int width, int x, int y, char *prefix);
void saveGame(int quick);
void restoreGame(int quick);
void resumeGame(void);
void startTint(int n);
void drawTint(void);
void loadScores(void);
void saveScores(void);
void checkHighScore(void);
void editLineTimed(char *s, int max, int x, int y, char *question);
void askClear(void);

/* navtarg */
void drawBlip(int x, int y, int hollow);
void drawBlip3D(int x, int y, int z, int hollow);
void loadShellModel(void);
void freeShellModel(void);
void drawPlanetMap(void);
void drawPlanet(void);
void drawMapGround(void);
void drawMapModels(int color);
void drawSatelliteMap(void);
void initCompass(void);
void freeCompass(void);
void placeRadar(void);
void drawRadar(void);
void drawRadarBlip(int x, int y, int z, int s, int c);
void drawRadarBlips(void);
void clearRadar(int color);
void drawCompassArrow(int angle);
void drawCompassOnly(int n);
void drawNavTarget(void);
void endOfRadar(void);

/* initpow */
void readQuakes(void);
void initQuakes(void);

/* pod */
void mountPod(char *name);
void mountPods(void);
void unmountPods(void);
FILE *openPodFile(char *name, char *mode);
int podFileSize(char *name);

/* keyframe */
void setFaceNormal();
void setFaceNormalUV();
int *drawKeyframes();

/* mod */
void noteName(char *s, int period);
void freeMod(void);
void readModSample();
void loadMod(char *name);
void startMusic(void);
int tunePeriod(int key, int row);
int playModRow(void);
int mixMono(unsigned char *to);
int mixStereo(unsigned char *to);
int mixSurround(unsigned char *to);
int mixSound(unsigned char *to);
void stopVoices(void);

/* texture */
void allocTextureCache(void);
void freeTextureCache(void);
void recolorTexture();
int loadTexture(char *name);
void resetLargeTextures(void);
int *setTex(int *p);
void scaleTextureCorners(void);

/* cockmdl */
void loadCockpitModels(void);
void freeCockpitModels(void);
void showCockpitText(int x, int y);
void lookAround(void);
void freeSfx(void);

/* ship */
void initShip(void);
void freeShipModel(void);
void resetControls(void);
VEC matrixToAngles();
void setObjectMatrix();
void steerShip(void);
void setShipMatrix(void);
void explodeShip(void);
void crashShip(void);
void flyShip(void);
void drawShieldHit(void);
void drawShip(void);
void hitShip(int damage);
int shipHitBy(VEC *at, int hit);
void turnShip(int a, int b, int c);
void setShipTurn();
void addShipShadow(void);

/* matrix */
void initMatrix(void);
void freeMatrix(void);
int fixSin(int angle);
int fixCos(int angle);
void setCameraMatrix(int pitch, int bank, int heading);
VEC viewPoint(VEC *p);
void worldToView(int n, VEC *p);
void projectVertex(int i);
void pushTurnedMatrix(int pitch, int bank, int heading, int atX, int atY, int atZ);
void pushMatrix(void);
void popMatrix(void);
int distance(int x1, int y1, int z1, int x2, int y2, int z2);
int fixSqrt(int n);
VEC unitVector(VEC *p);
VEC unitVectorFloat(VEC *p);
void pushMatrixToward(int dirX, int dirY, int dirZ);

/* path */
int fileSize(char *directory, char *name);

/* sfx */
int findSound(char *name);
int loadSound(char *name);
void resetSfx(void);
void freeSounds(void);
void playSound(char *name);
void freeSound(void *data);
int playSoundAt(char *name, int channel, VEC *at);
void loopSound(void *data, int size, int rate);

/* tunnel */
VEC wallNormal(VEC *a, VEC *b, VEC *c);
void shapeSection(SECTION *s);
void initTunnels(void);
void freeTunnels(void);
void loadTunnelTextures(void);
void readTunnel(char *name, char *textures, int unused);
void writeTunnel(char *name, char *textures);
VEC sectionMiddle(SECTION *p);
void moveShipToTunnelStart(void);
void drawDoorway(SECTION *s);
void drawRim(SECTION *s, int n);
void drawClosedDoor(SECTION *s, int clear);
void drawTopBeam(SECTION *s);
void drawBottomBeam(SECTION *s);
void drawRightBeam(SECTION *s);
void drawLeftBeam(SECTION *s);
void drawTopHalfBeam(SECTION *s);
void drawBottomHalfBeam(SECTION *s);
void drawRightHalfBeam(SECTION *s);
void drawLeftHalfBeam(SECTION *s);
void drawRotatingHalfBeam(SECTION *s);
void drawRotatingQuarterBeam(SECTION *s);
void drawSlidingDoor(SECTION *s);
void slideDoorRight(SECTION *p);
void slideDoorLeft(SECTION *p);
void slideDoorTop(SECTION *p);
void slideDoorBottom(SECTION *p);
void drawFan(SECTION *p);
void drawTopBottomJaws(SECTION *s);
void drawLeftRightJaws(SECTION *p);
void drawTopTwistedBeam(SECTION *p);
void drawBottomTwistedBeam(SECTION *s);
void drawLeftTwistedBeam(SECTION *s);
void drawRightTwistedBeam(SECTION *s);
void drawElectric(SECTION *s);
void drawTopCrystal(SECTION *p);
void drawBottomCrystal(SECTION *p);
void drawLeftCrystal(SECTION *p);
void drawRightCrystal(SECTION *p);
void drawIris(SECTION *s);
void drawObstacle(SECTION *s);
void drawSectionWalls(SECTION *s, int n, GROUNDTEXTURE *textures);
void drawSectionObjects(int n);
void drawSection(int n);
VEC outsideWalls(VEC *p);
void drawFarEnd(int n);
void drawTunnel(void);
int length2d(float x, float y);
VEC hitObstacle(VEC *p, int damage);
VEC tunnelPush(VEC *p, int damage);
int keepShipInTunnel(void);
int touchesTunnel(VEC *p, int damage);
void drawMouthEnd(SECTION *sections, int n, GROUNDTEXTURE *textures);
void drawMouthSection(SECTION *p, int n, GROUNDTEXTURE *textures);
void drawTunnelMouth(VEC *p, SECTION *sections, GROUNDTEXTURE *textures);
int findTunnelTexture(int n);
void swapNumbers(int *a, int *b);
void readTunnelList(char *name);
void writeTunnelList(char *name);
void drawMouthBarrier(VEC *p, SECTION *s);
void addTunnel(int x, int z);

/* control */
void moveFreely(void);
void checkCheats(int n);
void readCheatKeys(void);
void moveShip(void);

/* ground */
void allocGround(void);
void freeGround(void);
void loadCityTextures(void);
void lowerGround(void);
void readGround(char *heights, char *squares, char *name);
void writeGround(char *heights, char *squares, char *name);
void setSquareDetail(int x, int z, int a, int b, int c, int d, int e, int f);
void setSquareTexture(int x, int z);
void drawGroundSquare(int x, int z, int cameraX, int cameraZ);
void placeObjects(int x, int z);
void placeObjectsAbove(int x, int z);
void drawSquareObjects(int x, int z);
void drawGroundAndObjects(int x, int z, int a, int b);
void drawGround(void);
int groundHeight(unsigned z, unsigned x);
int ceilingHeight(int z, int x);
void drawFloorSquare(int x, int z, int cameraX, int cameraZ);
void drawCeilingSquare(int x, int z, int cameraX, int cameraZ);
void drawFloorAndObjects(int x, int z, int a, int b);
void drawCeilingAndObjects(int x, int z, int a, int b);
void drawGroundWithCeiling(void);
VEC groundNormal(unsigned z, unsigned x);
VEC squareAt(int x, int z);
int sectorX(int x);
int sectorZ(int z);
void drawMapSquares(void);

/* demo */
void loadDemo(char *name);
void saveDemo(char *name);
void startDemo(void);
void stopDemo(void);
void recordDemo(void);
void recordKey(int key);
void playDemoKeys(int from, int to);
void playDemo(void);
void recordOrPlayDemo(void);

/* nav */
void initNav(void);
void freeNav(void);
void loadNav(char *name);
void writeNav(char *name);
void nextGoal(void);
void checkGoal(void);
void leaveTunnelGoal(void);
void enterTunnelGoal(char *name);
void addJumpPoint(void);

/* font */
void initShadeRamps(void);
void translateMixTable(void);
void translateLightTable(void);
void translateFogTable(void);
int allocDepthBuffer(int width, int height);
void initGraphics(void);
void freeFont(void);
void drawText(char *s, int left, int y);
void drawLetterEdge(int c, int x, int y);
int drawBigLetter(int c, int x, int y, int shift);
void drawBigText(char *s, int x, int y, int c);
int bigTextWidth(char *s);
void drawLine(int x1, int y1, int x2, int y2);
int nearestColor(int r, int g, int b, int from, int to);
void loadMixTable(char *name);
void loadLevelMixTable(char *name);
void loadPalette(char *name);
int drawLetter(int c, int x, int y);
void drawPixel(int x, int y);
void drawPoint3D(int x, int y, int z);
void drawClippedPoint3D(int x, int y, int z);
void clearRow(int y);
void setWindow(int left, int top, int right, int bottom);
int textWidth(char *s);
int drawBrightLetter(int c, int x, int y);
int drawColoredLetter(int c, int x, int y);
int drawClearLetter(int c, int x, int y);
void drawBrightText(char *s, int x, int y);
void drawColoredText(char *s, int x, int y, int color);
void drawClearText(char *s, int x, int y);
void buildFogTable(int color);
void loadFogTable(char *name);
void saveFogTable(char *name);
void buildFadeTable(int color);
void loadLightTable(char *name);
void saveLightTable(char *name);
int setScreenSize(int w, int h);
void buildColorMap(void);
void loadColorMap(char *name);
void setGameScreen(void);
void setMenuScreen(void);
void resizeWindow(void);

/* object */
void initObjects(void);
void freeObjects(void);
void resetObjects(void);
void drawObject(OBJECT *o);
void clearObjects(void);
int inSight(int x, int y, int z, int size);
void addObject(VEC *at, int model, int size);
void addDrawing(void (*draw)(), int argument, VEC *at, int size);
void sortObjects(void);
void renderShadow();
void drawShadow();
void addShadow(VEC *at, int size, int model);

/* input */
void waitNoKey(void);
void showTextFile(char *name);
void editLine(char *s, int max, int x, int y, char *question);
void emptyTool(void);

/* timer */
void startTimer(void);
void stopTimer(void);
int readTimer(void);
int clearKeyBuffer(void);
int readKey(void);
int keyWaiting(void);
unsigned char readScanCode(void);
void setPressedKey(int key);
void setScanCode(int code);
int readJoystickNow(void);

/* briefing */
void recolorPicture(void);
int briefEnemy(ENEMY *e);
void showMissionBriefing(void);
void finishMission(void);
void sinkToPlayer(void);
void debriefing(void);
void rollBriefingText(void);
void insertCallSign(char *s);
int missionBriefing(void);
int editLineAnimated(char *s, int max, int x, int y, char *question, void (*draw)());
void drawLoginShip(void);
void matchPalette(unsigned char *to);
void typeText(char *name, char *picture, int noFade);
void playMissionFilms(void);
void playEndFilm(void);
void typeMissionStory(void);
void typeEndStory(void);

/* sound */
void allocSoundBuffers(void);
void freeSoundBuffers(void);
int cleanDeviceName(char *name);
void showSoundMessage(char *s);
void readSoundSettings(int defaults);
void writeSoundSettings(int defaults);
void getSoundBoardName(void);
void openWaveOut(void);
void closeWaveOut(void);
void initSound(void);
void freeSoundDriver(void);
void fillMixBuffer(char *to);
void startWaveOut(void);
void feedWaveOut(void);
void setMixSpeed(int speed);
void stopMusic(void);
void restartSound(void);
void endOfStartMusic(void);
void setSoundBuffers(int mono, int stereo, int blocks);
void songMenu(void);
void endOfSongMenu(void);
void soundTick(void);

/* video */
void fillWindow(int color);
void clearFrame(void);
void clearDepthBuffer(void);
void clearDepthRectangle(int x1, int x2, int y1, int y2);

/* net */
void initNet(void);
void freeNet(void);
void processNet(void);
void addPlayers(void);
void sendShot(int *p);
void sendPowerUpTaken(int n);
void placeNetPlayer(void);
void sendExplosion(void);
void sendEnemyHealth(int a, int b, int c);
int shotHitsPlayer(void);
void drawPlayerBlips(int a, int b);
void countSuicide(void);

/* state */
void registerState(void *data, int size);
void initStates(void);
void freeStates(void);
int writeStates(FILE *f);
void readStates(FILE *f);

/* pcx */
void writePcxLine(int row, FILE *f);
void writePcx(char *name);

/* menu */
void readProductId(void);
void clearControlKeys(void);
void leaveFullScreen(void);
void describeKey(void);
void describeButton(void);
void askOpenLevel(void);
int askSaveFile(void);
int saveGameAs(void);
void updateMenu(void);
void showQuickHelp(void);
void showColorWarning(void);
int askMission(int count, char *missions[]);
int askPilot(void);
int askEndGame(void);
void askWordsOfWisdom(void);
int askRetry(void);
void showHighScores(void);
void pauseGame(void);
void checkColorWarning(void);
void drawTitle(void);
void freeTitle(void);
void playMenuMusic(void);
void playNextDemo(void);
void playMenu(void);

/* movie */
int openVideo(void);
void closeVideo(void);
int playFilm(char *folder, char *name);
void filmMenu(void);
