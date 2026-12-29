#include "game.h"

extern int speedRight, speedUp, speedForward, turnPitch, turnBank, turnHeading, rollRightHeld, leftHeld, rollLeftHeld,
    rightHeld, upHeld, downHeld;
extern int chosenCockpitMode, cockpitLabels, unusedCheat;
int cheatPossible[31];

int cheatLength = 0, cheatsReadable = 0;

/* Moves the ship freely, by the keys and without the laws of flight: for the developers */
void moveFreely(void)
{
    float s;
    int forwardX, forwardZ;
    float turnCos;
    int rightX, rightZ, speed;

    speed = 8;
    if (keys[56])
        speed = 1;
    if (keys[42] || keys[54])
        speed = 64;
    s = sin(ship.heading * PI / 32768.0);
    turnCos = cos(ship.heading * PI / 32768.0);
    forwardX = s * 32767.0f;
    forwardZ = turnCos * 32767.0f;
    forwardX = fixMul(forwardX, frameTime);
    forwardZ = fixMul(forwardZ, frameTime);
    s = sin((ship.heading + 0x4000) * PI / 32768.0);
    turnCos = cos((ship.heading + 0x4000) * PI / 32768.0);
    rightX = s * 32767.0f;
    rightZ = turnCos * 32767.0f;
    rightX = fixMul(rightX, frameTime);
    rightZ = fixMul(rightZ, frameTime);
    if (keys[72]) {
        ship.at.x += forwardX * speed;
        ship.at.z += forwardZ * speed;
    }
    if (keys[80]) {
        ship.at.x -= forwardX * speed;
        ship.at.z -= forwardZ * speed;
    }
    if (keys[75]) {
        ship.at.x -= rightX * speed;
        ship.at.z -= rightZ * speed;
    }
    if (keys[77]) {
        ship.at.x += rightX * speed;
        ship.at.z += rightZ * speed;
    }
    if (keys[79]) {
        if (keys[42]) {
            ship.heading -= 0x400;
            ship.heading &= 0xfc00;
        } else if (keys[56])
            ship.heading -= fixMul(0x400, frameTime);
        else
            ship.heading -= fixMul(0x4000, frameTime);
    }
    if (keys[81]) {
        if (keys[42]) {
            ship.heading += 0x400;
            ship.heading &= 0xfc00;
        } else if (keys[56])
            ship.heading += fixMul(0x400, frameTime);
        else
            ship.heading += fixMul(0x4000, frameTime);
    }
    if (keys[71]) {
        if (keys[56])
            ship.bank -= fixMul(0x400, frameTime);
        else
            ship.bank -= fixMul(0x4000, frameTime);
    }
    if (keys[73]) {
        if (keys[56])
            ship.bank += fixMul(0x400, frameTime);
        else
            ship.bank += fixMul(0x4000, frameTime);
    }
    if (keys[66] && !briefing || keys[78] && briefing > 0) {
        if (keys[56])
            ship.pitch -= fixMul(0x400, frameTime);
        else
            ship.pitch -= fixMul(0x4000, frameTime);
    }
    if (keys[63] && !briefing || keys[74] && briefing > 0) {
        if (keys[56])
            ship.pitch += fixMul(0x400, frameTime);
        else
            ship.pitch += fixMul(0x4000, frameTime);
    }
    if (keys[16] && !keys[29])
        ship.at.y += fixMul(0x7fff, frameTime) * speed;
    if (keys[30])
        ship.at.y -= fixMul(0x7fff, frameTime) * speed;
    ship.at.x = ship.at.x << 6 >> 6;
    ship.at.y = ship.at.y << 6 >> 6;
    ship.at.z = ship.at.z << 6 >> 6;
    if (ship.pitch < -0x3fff)
        ship.pitch = -0x3fff;
    if (ship.pitch > 0x3fff)
        ship.pitch = 0x3fff;
    ship.heading &= 0xffff;
    ship.bank &= 0xffff;
    setShipMatrix();
}

/* The next level is the first one of a planet */
void goToPlanet(int planet)
{
    int i;

    for (i = 0; i < levelCount; i++)
        if (levelPlanets[i] == planet) {
            levelNumber = i - 1;
            levelFinished = 1;
            break;
        }
}

/* A cheat code was typed */
void processCheatCodes(int cheat)
{
    switch (cheat) {
    case 0:                             /* STEROID */
        invincibleCheat = 1 - invincibleCheat;
        if (invincibleCheat) {
            displayMessage("Invincible!", 65536);
            playSFX("power-1.wav");
            shield = 65535;
        } else {
            displayMessage("Invincible off!", 65536);
            playSFX("power-1.wav");
        }
        break;
    case 1:                             /* MAXMEUP */
        displayMessage("Shields Restored!", 65536);
        playSFX("power-1.wav");
        shield = 65535;
        break;
    case 2:                             /* IMSTUCK */
        levelFinished = 1;
        break;
    case 3: case 4: case 5: case 6:     /* STPNSHP, SSMOKIN, SCOPEIT, URDUSTD: not in this game */
        break;
    case 7:                             /* FRAMEIT */
        showFrameRate = 1 - showFrameRate;
        if (showFrameRate) {
            displayMessage("Frame Counter", 65536);
            playSFX("power-1.wav");
        }
        break;
    case 8:                             /* IMPUMPD */
        giveWeapon(1);
        giveWeapon(3);
        giveWeapon(4);
        giveWeapon(5);
        giveWeapon(6);
        giveWeapon(7);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(9);
        giveWeapon(10);
        displayMessage("Watusi!", 65536);
        break;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:      /* AUNTEM1 to 8 */
        goToPlanet(cheat - 8);
        waitNoKey();
        break;
    case 17:                            /* WORMIT9 */
        break;
    case 28:                            /* FREDJL5 */
        break;
    case 29:                            /* URAGONR */
        giveWeapon(99);
        break;
    case 30:                            /* TOTLPWR */
        giveWeapon(15);
        break;
    default:                            /* URDEAD1 to 0 */
        giveWeapon(cheat - 17);
    }
}

/* The first six letters are moved on, by the letter's place plus the code's number, until uncodeCheats is called */
char *cheatCodes[31] = {
    "SUGUSND", "NCAQJAP", "KPWYAJK", "VXUTZPP", "WXSVSRN", "XIVXNST", "AYLDCED", "MZJWPUT", "QVZFYCD", "JEYFRA1",
    "KFZGSB2", "LGAHTC3", "MHBIUD4", "NICJVE5", "OJDKWF6", "PKELXG7", "QLFMYH8", "NGKGDP9", "MKXZWA1", "NLYAXB2",
    "OMZBYC3", "PNACZD4", "QOBDAE5", "RPCEBF6", "SQDFCG7", "TREGDH8", "USFHEI9", "VTGIFJ0", "HUIIPS5", "XVFMVVR",
    "XTZSXFR"
};

/* Follows the keys that are typed: is it one of the cheat codes? */
void readCheatKeys(void)
{
    int c, i;
    int found;

    if (keys[keyMap] && keys[42] && keys[29]) {
        keys[keyMap] = 0;
        bigRadar = !bigRadar;
    }
    if (playerCount > 1)
        return;
    if (invincibleCheat)
        shield = 65535;
    if (!cheatLength)
        for (i = 0; i < 31; i++)
            cheatPossible[i] = 1;
    while (keyPressed()) {
        c = toupper(getKey());
        found = -1;
        for (i = 0; i < 31; i++)
            if (cheatCodes[i][cheatLength] == c && cheatPossible[i])
                found = i;
            else
                cheatPossible[i] = 0;
        if (found == -1)
            cheatLength = 0;
        else {
            cheatLength++;
            if (cheatLength >= 7) {
                processCheatCodes(found);
                cheatLength = 0;
            }
        }
    }
}

int developerStep = 0;

/* Moves the ship, and reads the keys that change the view */
void processPlayerShip(void)
{
    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    if (!shipFlies)
        moveFreely();
    else
        flyShip();
    if (!invisibleTime)
        prey = ship;
    chaseEscortedShip();
    if (keys[44] && developerFlag) {
        keys[44] = 0;
        developerFlag = 0;
        shipFlies = 1;
    }
    if (keyPressed()) {                 /* typing PICANTE makes a developer of the player */
        if (keys[25])
            developerStep = 1;
        else if (keys[23] && developerStep == 1)
            developerStep = 2;
        else if (keys[46] && developerStep == 2)
            developerStep = 3;
        else if (keys[30] && developerStep == 3)
            developerStep = 4;
        else if (keys[49] && developerStep == 4)
            developerStep = 5;
        else if (keys[20] && developerStep == 5)
            developerStep = 6;
        else if (keys[18] && developerStep == 6) {
            developerStep = 0;
            developerFlag = 1;
        } else
            developerStep = 0;
    }
    if (joystickActive == 1) {
        readJoystick();
        if (xcenter + joystickDead < joystickX)
            keys[rightKey] = 1;
        else
            keys[rightKey] = 0;
        if (xcenter - joystickDead > joystickX)
            keys[leftKey] = 1;
        else
            keys[leftKey] = 0;
        if (ycenter + joystickDead < joystickY)
            keys[downKey] = 1;
        else
            keys[downKey] = 0;
        if (ycenter - joystickDead > joystickY)
            keys[upKey] = 1;
        else
            keys[upKey] = 0;
    }
    if (!briefing) {
        if (keys[keyCrosshair] && !typingMessage) {
            keys[keyCrosshair] = 0;
            crossHairFlag = 1 - crossHairFlag;
        }
        if (keys[21] && developerFlag) {
            keys[21] = 0;
            shipFlies = 1 - shipFlies;
        }
    }
    if (briefing || developerFlag) {
        if (keys[13]) {
            zoom -= 0x1000;
            if (zoom < 0x1000)
                zoom = 0x1000;
            keys[13] = 0;
        }
        if (keys[12]) {
            zoom += 0x1000;
            if (zoom > 0x20000)
                zoom = 0x20000;
            keys[12] = 0;
        }
    }
    if (!briefing && !typingMessage) {
        if (keys[keyTransferWeapon]) {
            keys[keyTransferWeapon] = 0;
            moveEnergyToWeapon();
        }
        if (keys[keyTransferShields]) {
            keys[keyTransferShields] = 0;
            moveEnergyToShields();
        }
        if (keys[keyInstrument] && !typingMessage) {
            keys[keyInstrument] = 0;
            cockpitMode++;
            if (cockpitMode > 2)
                cockpitMode = 0;
            chosenCockpitMode = cockpitMode;
            setViewZoom();
        }
        if (keys[keyChangeViews] && !netGame) {
            keys[keyChangeViews] = 0;
            chaseView++;
            if (chaseView >= 3)
                chaseView = 0;
            setViewZoom();
        }
        if (keys[keyCockpitLabel]) {
            keys[keyCockpitLabel] = 0;
            cockpitLabels = !cockpitLabels;
            redrawCockpitPicture();
        }
    }
    if ((chaseView == 2 || briefing) && !typingMessage) {
        if ((keys[keyViewLeft] || joystickButtons == 3 || hatLeft) && chaseView == 2) {
            viewHeading += frameTime / 4;
            viewHeading &= 0xffff;
        }
        if ((keys[keyViewRight] || joystickButtons == 11 || hatRight) && chaseView == 2) {
            viewHeading -= frameTime / 4;
            viewHeading &= 0xffff;
        }
        if (keys[keyViewForward] || joystickButtons == 15 || hatUp) {
            viewPitch += frameTime / 4;
            if (viewPitch > 0x3fff)
                viewPitch = 0x3fff;
        }
        if (keys[keyViewBack] || joystickButtons == 7 || hatDown) {
            viewPitch -= frameTime / 4;
            if (viewPitch < -0x3fff)
                viewPitch = -0x3fff;
        }
    }
    if (!briefing && !typingMessage) {
        if (keys[keyMap] && !briefing && !keys[29]) {
            keys[keyMap] = 0;
            mapOn = 1 - mapOn;
        }
        if (keys[keyMapZoomIn]) {
            keys[keyMapZoomIn] = 0;
            mapRange /= 2;
            if (mapRange <= 32)
                mapRange = 32;
        }
        if (keys[keyMapZoomOut]) {
            keys[keyMapZoomOut] = 0;
            mapRange *= 2;
            if (mapRange >= 128)
                mapRange = 128;
        }
    }
    if (keys[35] && developerFlag) {
        keys[35] = 0;
        longRangeRadar = 1 - longRangeRadar;
    }
    if (keys[20] && developerFlag) {
        songRow = 0;
        songAt++;
        keys[20] = 0;
    }
}

/* Before a game: no cheats, and the codes made readable, once */
void resetCheats(void)
{
    int i, j;

    invincibleCheat = 0;
    hoverCheat = 0;
    unusedCheat = 0;
    showSoundFlag = 0;
    burnCheat = 0;
    showFrameRate = 0;
    developerFlag = 0;
    if (!cheatsReadable) {
        for (i = 0; i < 31; i++)
            for (j = 0; j < 6; j++) {
                cheatCodes[i][j] = cheatCodes[i][j] - j - i - 'A';
                for (; cheatCodes[i][j] < 0; cheatCodes[i][j] += 26)
                    ;
                cheatCodes[i][j] += 'A';
            }
        cheatsReadable = 1;
    }
}

void uncodeCheats(void)
{
    int i, j;

    for (i = 0; i < 31; i++)
        for (j = 0; j < 6; j++) {
            cheatCodes[i][j] = cheatCodes[i][j] - i - j - 'A';
            while (cheatCodes[i][j] < 0)
                cheatCodes[i][j] += 26;
            cheatCodes[i][j] += 'A';
        }
}
