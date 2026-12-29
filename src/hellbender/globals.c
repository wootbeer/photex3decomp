/* The variables that several files share. Nothing here is a function */
#include "game.h"

int
    zoom = 0x10000, shipFlies = 0, viewDistance = 0x20000, viewPitch = 0, viewBank = 0, viewHeading = 0,
    chaseView = 0, unusedView = 0, developerFlag = 0, longRangeRadar = 0, joystickActive = 0, joystickDead = 100,
    hasRudder = 1, crossHairFlag = 1, throttle = 0, unreadShip = 0, mapOn = 0, mouseFound = 0, mouseX = 0,
    mouseY = 0, mouseButtons = 0, musicFlag = 1, soundFlag = 1, muteFlag = 0, stereoFlag = 0, redbookFlag = 1,
    advancedSoundOptions = 0, musicVolume = 0x10000, soundVolume = 0x10000, unreadEnd = 0, levelFinished = 0,
    allGoalsDone = 0, skyTextureFlag = 1, cockpitMode = 2, chosenCockpitMode = 2, briefing = 0, showModFlag = 0,
    levelKind = 0, viewShift = 4, perspectiveFlag = 0, lookPitch = 0, lookBank = 0, lookHeading = 0,
    tunnelLength = 128, clearColor = 0, gamePIXX = 320, gamePIXY = 200, localBusVideo = 1, aspectRatio = 0,
    textureResolution = 0, deadTime = 0, invisibleTime = 0, invincibleTime = 0, headlightOn = 0, difficulty = 1,
    ceilingFlag = 0, attractMode = 0, quitFlag = 0, notebookStickFlag = 0, windowsFlag = 0, screenWidth = 320,
    screenHeight = 200, flipVideo = 1, briefingFlag = 1, cinemaFlag = 1, showDemoFlag = 1, commentaryFlag = 1,
    cockpitHandFlag = 1, finishing = 0, drawingShadow = 0, airShadowFlag = 0, buttonFire = 1, buttonWeapon = 2,
    buttonThrottleUp = 8, buttonThrottleDown = 4, fdivA = 4195835, fdivScale = 256, fdivB = 3145727, gameTime = 0,
    netFlag = 0, resumeFlag = 0, gameRunning = 0, boomZoom = 0x10000, musicStarted = 0, invincibleCheat = 0,
    hoverCheat = 0, unusedCheat = 0, levelRunning = 0, showSoundFlag = 0, burnCheat = 0, showFrameRate = 0,
    videoStarted = 0, autoLevel = 1, mouseControl = 0, partsFlag = 1, mouseFlip = 1, mouseLeftButton = 0,
    mouseRightButton = 1, mouseMotion = 1, mouseSenseX = 8, mouseSenseY = 16, flatShadeFlag = 0,
    showQuickHelpFlag = 0, svgaFlag = 0, bigMemory = 1, showColorWarningFlag = 0, physicalMemory = 8000000,
    freePageFile = 6000000, clearBits = 64, noGround = 0, detailLevel = 0, autoQuality = 0, autoMinFrameRate = 8,
    unusedSetting3 = 0, useZFlag = 1, colorBits = 8, missionLost = 0, friendlyKills = 0, hatUp = 0, hatDown = 0,
    hatLeft = 0, hatRight = 0, fromTitle = 0, escapeAsked = 0, saveAfterGame = 0, bigRadar = 0,
    useJoystickDeadZone = 0, joystickDeadZonePercent = 0x4000, useMMXFlag = 0, cockpitLabels = 0, weaponKey = 33,
    fireKey = 57, leftKey = 75, rightKey = 77, upKey = 72, downKey = 80, rollLeftKey = 71, rollRightKey = 73,
    throttleUpKey = 45, throttleDownKey = 44, keyCloak = 46, keyMissileLock = 47, keyBeacon = 48, keyHeadlight = 38,
    keyNaviComp = 49, keyNavChoose = 15, keyMap = 50, keyMapZoomIn = 26, keyMapZoomOut = 27, keyTransferWeapon = 51,
    keyTransferShields = 52, keyCrosshair = 20, keyVulcanCannon = 41, keyDispersionCannon = 2, keySKL = 3,
    keyRFL20 = 4, keyDOM = 5, keyCruiseMissile = 6, keyViperMissile = 7, keyClusterMissile = 8, keyMIRVMissile = 9,
    keyGuidedMIRV = 10, keyMine = 11, keySelectPrevWeapon = 12, keySelectNextWeapon = 13, keyChangeViews = 24,
    keyInstrument = 23, keyMultiTalk = 63, keyMultiTaunt1 = 64, keyMultiTaunt2 = 65, keyMultiTaunt3 = 66,
    keyMultiTaunt4 = 67, keyMultiTaunt5 = 87, keyMultiTaunt6 = 88, keyMultiTaunt7 = 68, keyEndGame = 1,
    keyViewLeft = 82, keyViewRight = 83, keyViewForward = 74, keyViewBack = 78, keyCockpitLabel = 53;

/* As many as follow; not used */
int keyCount = 51;
/* The keys' names in the .ini file, not used */
char *keySettings[] = {
    "weaponKey", "fireKey", "leftKey", "rightKey", "upKey", "downKey", "rollLeftKey", "rollRightKey",
    "throttleUpKey", "throttleDownKey", "keyCloak", "keyMissileLock", "keyBeacon", "keyHeadlight", "keyNaviComp",
    "keyNavChoose", "keyMap", "keyMapZoomIn", "keyMapZoomOut", "keyTransferWeapon", "keyTransferShields",
    "keyCrosshair", "keyVulcanCannon", "keyDispersionCannon", "keySKL", "keyRFL20", "keyDOM", "keyCruiseMissile",
    "keyViperMissile", "keyClusterMissile", "keyMIRVMissile", "keyGuidedMIRV", "keyMine", "keySelectPrevWeapon",
    "keySelectNextWeapon", "keyChangeViews", "keyInstrument", "keyMultiTalk", "keyMultiTaunt1", "keyMultiTaunt2",
    "keyMultiTaunt3", "keyMultiTaunt4", "keyMultiTaunt5", "keyMultiTaunt6", "keyMultiTaunt7", "keyEndGame",
    "keyViewLeft", "keyViewRight", "keyViewForward", "keyViewBack", "keyCockpitLabel"
};
int *buttonKeys[] = {
    &weaponKey, &fireKey, &leftKey, &rightKey, &upKey, &downKey, &rollLeftKey, &rollRightKey, &throttleUpKey,
    &throttleDownKey, &keyCloak, &keyMissileLock, &keyBeacon, &keyHeadlight, &keyNaviComp, &keyNavChoose, &keyMap,
    &keyMapZoomIn, &keyMapZoomOut, &keyTransferWeapon, &keyTransferShields, &keyCrosshair, &keyVulcanCannon,
    &keyDispersionCannon, &keySKL, &keyRFL20, &keyDOM, &keyCruiseMissile, &keyViperMissile, &keyClusterMissile,
    &keyMIRVMissile, &keyGuidedMIRV, &keyMine, &keySelectPrevWeapon, &keySelectNextWeapon, &keyChangeViews,
    &keyInstrument, &keyMultiTalk, &keyMultiTaunt1, &keyMultiTaunt2, &keyMultiTaunt3, &keyMultiTaunt4,
    &keyMultiTaunt5, &keyMultiTaunt6, &keyMultiTaunt7, &keyEndGame, &keyViewLeft, &keyViewRight, &keyViewForward,
    &keyViewBack, &keyCockpitLabel
};

int joystickButtonCount = 4, buttonFunction0 = 1, buttonFunction1 = 0, buttonFunction2 = 8, buttonFunction3 = 9,
    buttonFunction4 = 33, buttonFunction5 = 34, buttonFunction6 = 20, buttonFunction7 = 19, brightRed = 160,
    brightGreen = 160, brightBlue = 160;

int
    throttleMax, penColor, joystickRudder, *shipModel, gameX1, gameX2, goalHeading, gameY1, gameY2, rudderDead,
    rudderMax, rudderMin, fireButton, weaponButton, throttleUpButton, throttleDownButton, joystickThrottle, skyKind,
    squareDistance, frameTime, lightX, lightY, lightZ, yStickMax, xStickMax, netGame, groundKills, scaleX, scaleY,
    centerX, centerY, joystickX, totalAir, worldTop, joystickY, greenKills, xStickMin, m00, throttleMin, m01, m02,
    m10, m11, m12, m20, m21, m22, xcenter, shieldTime, viewA, viewB, viewC, cameraBank, cameraHeading, cameraPitch,
    eyeX, eyeY, eyeZ, viewX, viewY, viewZ, freeMemory, textureU, viewLeft, viewRight, viewTop, viewBottom,
    yStickMin, turnSpeedPitch, turnSpeedBank, turnSpeedHeading, *targetModel, rcenter, viewHeight, viewWidth,
    flatColor, ycenter, tunnelVisits, totalGround, rudderActive, shield, totalGreen, textureV, joystickButtons,
    lowestThrottle, faceLight, airKills;
char
    cdRomPath[256], startupPodName[80], webPageLocation[256], gamePodName[80], keys[256], missionTitle[40],
    missionFile[40];
void (*lineFunction)();
BODY prey, ship;
VERTEX vertices[2500];
unsigned char *texturePage, currentPalette[256][3], *frameBuffer;
VEC velocity;
