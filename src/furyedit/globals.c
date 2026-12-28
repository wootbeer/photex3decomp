/* Fury3's globals.c. Changed in the editor: one variable more, and svgaFlag and the finer textures are on */
/* Most of the variables that several files share. Nothing calls the function */
#include "game.h"

int zoom = 0x10000, shipFlies = 0, viewDistance = 0x20000, viewPitch = 0, viewBank = 0, viewHeading = 0, chaseView = 0,
    unusedView = 0, developerFlag = 0, joystickActive = 0, joystickDead = 100, crossHairFlag = 1, throttle = 0,
    unreadShip = 0, longRangeRadar = 0, mouseFound = 0, mouseX = 0, mouseY = 0, mouseButtons = 0, musicFlag = 1,
    soundFlag = 1, stereoFlag = 0, musicVolume = 0x10000, soundVolume = 0x10000, unreadEnd = 0, levelFinished = 0,
    skyTextureFlag = 1, cockpitMode = 0, briefing = 0, showModFlag = 0, levelKind = 0, viewShift = 4, unusedEditor = 64, perspectiveFlag = 0,
    lookPitch = 0, lookBank = 0, lookHeading = 0, tunnelLength = 128, clearColor = 0, gamePIXX = 320, gamePIXY = 200,
    localBusVideo = 1, aspectRatio = 0, textureResolution = 1, deadTime = 0, invisibleTime = 0, invincibleTime = 0,
    difficulty = 1, ceilingFlag = 0, attractMode = 0, quitFlag = 0, notebookStickFlag = 0, windowsFlag = 0,
    screenWidth = 320, screenHeight = 200, flipVideo = 1, briefingFlag = 1, cinemaFlag = 1, showDemoFlag = 1,
    finishing = 0, drawingShadow = 0, airShadowFlag = 0, weaponKey = 33, fireKey = 57, leftKey = 75, rightKey = 77,
    upKey = 72, downKey = 80, rollLeftKey = 71, rollRightKey = 73, throttleUpKey = 30, throttleDownKey = 44, buttonFire = 1,
    buttonWeapon = 2, buttonThrottleUp = 8, buttonThrottleDown = 4, fdivA = 4195835, fdivScale = 256, fdivB = 3145727,
    gameTime = 0, netFlag = 0, resumeFlag = 0, gameRunning = 0, boomZoom = 0x10000, musicStarted = 0,
    invincibleCheat = 0, hoverCheat = 0, unusedCheat = 0, levelRunning = 0, showSoundFlag = 0, burnCheat = 0,
    showFrameRate = 0, videoStarted = 0, autoLevel = 1, mouseControl = 0, partsFlag = 1, mouseFlip = 1,
    mouseLeftButton = 0, mouseRightButton = 1, mouseMotion = 1, mouseSenseX = 8, mouseSenseY = 16, flatModels = 0,
    showQuickHelpFlag = 0, svgaFlag = 1, bigMemory = 1, showColorWarningFlag = 0, physicalMemory = 8000000,
    virtualMemory = 6000000;

int gameX1, gameX2, gameY1, gameY2, shieldTime, penColor, yStickMax, yStickMin, joystickThrottle, totalGreen,
    joystickX, joystickY, *shipModel, xcenter, freeMemory, turnSpeedPitch, turnSpeedBank, turnSpeedHeading, frameTime,
    groundKills, ycenter, scaleX, scaleY, airKills, netGame, fireButton, throttleUpButton, weaponButton,
    throttleDownButton, totalGround, m00, m01, m02, m10, m11, m12, m20, m21, m22, textureU, centerX, centerY,
    xStickMax, viewA, viewB, viewC, throttleMax, xStickMin, cameraBank, cameraHeading, throttleMin, cameraPitch, eyeX,
    eyeY, eyeZ, hasSky, *targetModel, totalAir, viewLeft, viewRight, viewTop, viewBottom, textureV, viewWidth,
    viewHeight, tunnelVisits, goalBearing, shield, lowestThrottle, joystickButtons, faceColor, greenKills, faceLight,
    lightX, lightY, lightZ, squareDistance, unusedGlobal1, unusedGlobal2, unusedGlobal3;
unsigned char currentPalette[256][3], *frameBuffer, *texturePage;
char keys[128], cdRomPath[256], missionTitle[40], missionFile[40], gamePodName[80], startupPodName[80];
int viewX, viewY, viewZ;
BODY ship;
VEC velocity;
VERTEX vertices[2500];
void (*lineFunction)();

int unusedZero(void)
{
    return 0;
}
