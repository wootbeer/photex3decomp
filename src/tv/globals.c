/* The first object file: most of the variables that several files share. In which order those without a value lie in the
   program is said in decomp/tv/data.txt */
#include "matrix.h"

int zoom = 0x10000, shipFlies = 0, viewDistance = 0x20000, viewPitch = 0, viewBank = 0, viewHeading = 0, chaseView = 0,
    unusedView = 0, developerFlag = 0, joystickActive = 0, joystickDead = 100, crossHairFlag = 1, throttle = 0,
    unreadShip = 0, longRangeRadar = 0, mouseFound = 0, mouseX = 0, mouseY = 0, mouseButtons = 0, musicFlag = 1,
    soundFlag = 1, stereoFlag = 0, musicVolume = 0x10000, soundVolume = 0x10000, unreadEnd = 0, levelFinished = 0,
    skyTextureFlag = 1, cockpitMode = 0, briefing = 0, showModFlag = 0, levelKind = 0, viewShift = 4, perspectiveFlag = 0,
    lookPitch = 0, lookBank = 0, lookHeading = 0, tunnelLength = 128, clearColor = 0, gamePIXX = 320, gamePIXY = 200,
    localBusVideo = 1, aspectRatio = 0, textureResolution = 0, deadTime = 0, invisibleTime = 0, invincibleTime = 0,
    difficulty = 1, ceilingFlag = 0, attractMode = 0, quitFlag = 0, notebookStickFlag = 0, windowsFlag = 0,
    screenWidth = 320, screenHeight = 200, flipVideo = 0, briefingFlag = 1, cinemaFlag = 1, showDemoFlag = 1,
    finishing = 0, drawingShadow = 0, airShadowFlag = 0, weaponKey = 56, fireKey = 57, leftKey = 75, rightKey = 77,
    upKey = 72, downKey = 80, rollLeftKey = 71, rollRightKey = 73, throttleUpKey = 30, throttleDownKey = 44, buttonFire = 1,
    buttonWeapon = 2, buttonThrottleUp = 8, buttonThrottleDown = 4, fdivA = 4195835, fdivScale = 256, fdivB = 3145727,
    gameTime = 0, netFlag = 0, resumeFlag = 0, gameRunning = 0, boomZoom = 0x10000, musicStarted = 0, invincibleCheat = 0,
    hoverCheat = 0, unusedCheat = 0, levelRunning = 0, showSoundFlag = 0, burnCheat = 0, showFrameRate = 0,
    videoStarted = 0, autoLevel = 1, mouseControl = 0, partsFlag = 1, mouseFlip = 1, mouseLeftButton = 0,
    mouseRightButton = 1, mouseMotion = 1, mouseSenseX = 8, mouseSenseY = 16, flatModels = 0, showQuickHelpFlag = 0,
    svgaFlag = 0;

char cdRomPath[80], missionTitle[40], missionFile[40];
VERTEX vertices[2500];

VEC ship, velocity;
int shipPitch, shipBank, shipHeading, shipRightX, shipRightY, shipRightZ, shipUpX, shipUpY, shipUpZ, shipForwardX, shipForwardY,
    shipForwardZ, lowestThrottle, shield, shieldTime, turnSpeedPitch, turnSpeedBank, turnSpeedHeading;
int *shipModel, *targetModel;

int m00, m01, m02, m10, m11, m12, m20, m21, m22, viewX, viewY, viewZ, viewA, viewB, viewC;
int cameraPitch, cameraBank, cameraHeading, eyeX, eyeY, eyeZ, scaleX, scaleY, centerX, centerY, xcenter, ycenter;
int viewLeft, viewRight, viewTop, viewBottom, viewWidth, viewHeight, gameX1, gameX2, gameY1, gameY2;

unsigned char currentPalette[768], *frameBuffer, *texturePage;
void (*lineFunction)();
int textureU, textureV, penColor, faceColor, faceLight, lightX, lightY, lightZ, hasSky, squareDistance;

char keys[128];
int joystickX, joystickY, joystickThrottle, joystickButtons, xStickMin, xStickMax, yStickMin, yStickMax, throttleMin,
    throttleMax, fireButton, weaponButton, throttleUpButton, throttleDownButton;

int netGame, frameTime, goalBearing, tunnelVisits, airKills, groundKills, greenKills, totalAir, totalGround, totalGreen;
int maxMonoSpeed, maxStereoSpeed, freeMemory;

/* Nothing calls it */
int unusedZero(void)
{
    return 0;
}
