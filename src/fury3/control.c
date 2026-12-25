#include "game.h"

/* declared by address */
extern int throttle, deadTime, speedRight, speedUp, speedForward, turnPitch, turnBank, turnHeading, rollRightHeld, leftHeld, rollLeftHeld, rightHeld,
    upHeld, downHeld, shipPitch, shipBank, shipHeading, inTunnel, playerCount, shield, invincibleCheat, hoverCheat, showSoundFlag, burnCheat,
    showFrameRate, levelFinished, levelNumber, cheatLength, cheatPossible[28], shipFlies, velocityX, velocityY, velocityZ, developerFlag,
    developerStep, crossHairFlag, typingMessage, joystickX, joystickY, joystickDead, briefing, zoom, cockpitMode, netGame, chaseView,
    viewHeading, viewPitch, longRangeRadar, songPosition, songRow, joystickButtons;
extern int hatUp, hatLeft, hatRight, hatDown;               /* the small stick on top */
extern char keys[128], *cheatCodes[28];
void waitNoKey();
void checkCheats(int n);
void moveMouse(), setShipMatrix(), showMessage(), playSound(), giveWeapon(), askClear(), flyShip(), startMusic(), stopMusic(), resizeWindow();
int groundHeight(), keepShipInTunnel();
int readKey(), keyWaiting();
void readJoystick();

/* Moves the ship freely, by the keys and without the laws of flight: for the developers */
void moveFreely(void)
{
    float s;
    int forwardX, forwardZ;
    float c;
    int rightZ, rightX, speed, y;

    speed = 8;
    if (keys[42] || keys[54])
        speed = 64;
    s = sin(shipHeading * PI / 32768.0);
    c = cos(shipHeading * PI / 32768.0);
    forwardX = s * 32767.0f;
    forwardZ = c * 32767.0f;
    forwardX = fixMul(forwardX, frameTime);
    forwardZ = fixMul(forwardZ, frameTime);
    s = sin((shipHeading + 0x4000) * PI / 32768.0);
    c = cos((shipHeading + 0x4000) * PI / 32768.0);
    rightX = s * 32767.0f;
    rightZ = c * 32767.0f;
    rightX = fixMul(rightX, frameTime);
    rightZ = fixMul(rightZ, frameTime);
    if (keys[72]) {
        ship.x += forwardX * speed;
        ship.z += forwardZ * speed;
    }
    if (keys[80]) {
        ship.x -= forwardX * speed;
        ship.z -= forwardZ * speed;
    }
    if (keys[75]) {
        ship.x -= rightX * speed;
        ship.z -= rightZ * speed;
    }
    if (keys[77]) {
        ship.x += rightX * speed;
        ship.z += rightZ * speed;
    }
    if (keys[79]) {
        if (keys[42]) {
            shipHeading -= 0x400;
            shipHeading &= 0xfc00;
        } else
            shipHeading -= fixMul(0x4000, frameTime);
    }
    if (keys[81]) {
        if (keys[42]) {
            shipHeading += 0x400;
            shipHeading &= 0xfc00;
        } else
            shipHeading += fixMul(0x4000, frameTime);
    }
    if (keys[71])
        shipBank -= fixMul(0x4000, frameTime);
    if (keys[73])
        shipBank += fixMul(0x4000, frameTime);
    if (keys[66])
        shipPitch -= fixMul(0x4000, frameTime);
    if (keys[63])
        shipPitch += fixMul(0x4000, frameTime);
    if (keys[16] && !keys[29])
        ship.y += fixMul(0x7fff, frameTime) * speed;
    if (keys[30])
        ship.y -= fixMul(0x7fff, frameTime) * speed;
    ship.x = ship.x << 4 >> 4;
    ship.y = ship.y << 4 >> 4;
    ship.z = ship.z << 4 >> 4;
    if (shipPitch < -0x3fff)
        shipPitch = -0x3fff;
    if (shipPitch > 0x3fff)
        shipPitch = 0x3fff;
    shipHeading &= 0xffff;
    shipBank &= 0xffff;
    if (inTunnel == 1)
        keepShipInTunnel();
    else {
        y = groundHeight(ship.z, ship.x) + 0x1000;
        if (y > ship.y)
            ship.y = y;
    }
    setShipMatrix();
}

/* A cheat code was typed */
void checkCheats(int n)
{
    switch (n) {
    case 0:                             /* TRIGODS */
        invincibleCheat = 1 - invincibleCheat;
        if (invincibleCheat) {
            showMessage("Invincible!", 65536);
            playSound("power-1.wav");
            shield = 65535;
        } else {
            showMessage("Invincible off!", 65536);
            playSound("power-1.wav");
        }
        break;
    case 1:                             /* TRISHLD */
        showMessage("Shields Restored!", 65536);
        playSound("power-1.wav");
        shield = 65535;
        break;
    case 2:                             /* TRINEXT */
        levelFinished = 1;
        break;
    case 3:                             /* TRIHOVR */
        showMessage("Hover!", 65536);
        playSound("power-1.wav");
        hoverCheat = 1;
        break;
    case 4:                             /* MANIACS */
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        break;
    case 5:                             /* TRSCOPE */
        showSoundFlag = 1 - showSoundFlag;
        if (showSoundFlag) {
            showMessage("Oscilliscope", 65536);
            playSound("power-1.wav");
        } else
            askClear();
        break;
    case 6:                             /* TRIBURN */
        burnCheat = 1 - burnCheat;
        if (burnCheat) {
            showMessage("Turbo-Fury!", 65536);
            playSound("power-1.wav");
        }
        break;
    case 7:                             /* TRFRAME */
        showFrameRate = 1 - showFrameRate;
        if (showFrameRate) {
            showMessage("Frame Counter", 65536);
            playSound("power-1.wav");
        }
        break;
    case 8:                             /* 3DREALM */
        giveWeapon(1);
        giveWeapon(2);
        giveWeapon(3);
        giveWeapon(4);
        giveWeapon(5);
        giveWeapon(6);
        giveWeapon(7);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        giveWeapon(8);
        showMessage("Watusi!", 65536);
        break;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        levelFinished = 1;
        levelNumber = (n - 9) * 3 - 1;
        waitNoKey();
        break;
    case 17:
        showMessage("Gotcha!", 65536);
        break;
    default:                            /* TRIFIR1 to 0 */
        giveWeapon(n - 17);
    }
}

/* Follows the keys that are typed: is it one of the cheat codes? */
void readCheatKeys(void)
{
    int i, c, found;

    if (playerCount > 1)
        return;
    if (invincibleCheat)
        shield = 65535;
    if (!cheatLength)
        for (i = 0; i < 28; i++)
            cheatPossible[i] = 1;
    while (keyWaiting()) {
        c = toupper(readKey());
        found = -1;
        for (i = 0; i < 28; i++)
            if (cheatCodes[i][cheatLength] == c && cheatPossible[i])
                found = i;
            else
                cheatPossible[i] = 0;
        if (found == -1)
            cheatLength = 0;
        else {
            cheatLength++;
            if (cheatLength >= 7) {
                checkCheats(found);
                cheatLength = 0;
            }
        }
    }
}

/* Moves the ship, and reads the keys that change the view */
void moveShip(void)
{
    velocityX = 0;
    velocityY = 0;
    velocityZ = 0;
    if (!shipFlies)
        moveFreely();
    else
        flyShip();
    if (keys[44] && developerFlag) {
        keys[44] = 0;
        developerFlag = 0;
        shipFlies = 1;
    }
    if (playerCount <= 1) {             /* typing MOSALSA makes a developer of the player */
        if (keys[50])
            developerStep = 1;
        if (keys[24] && developerStep == 1)
            developerStep = 2;
        if (keys[31] && developerStep == 2)
            developerStep = 3;
        if (keys[30] && developerStep == 3)
            developerStep = 4;
        if (keys[38] && developerStep == 4)
            developerStep = 5;
        if (keys[31] && developerStep == 5)
            developerStep = 6;
        if (keys[30] && developerStep == 6) {
            developerStep = 0;
            developerFlag = 1;
        }
    }
    if (keys[16] && keys[29]) {
        keys[16] = 0;
        soundFlag = musicFlag = 1 - musicFlag;
        if (soundFlag)
            startMusic();
        else
            stopMusic();
    }
    if (keys[45] && !typingMessage) {
        keys[45] = 0;
        crossHairFlag = 1 - crossHairFlag;
    }
    if (joystickActive == 1) {
        readJoystick();
        if (xcenter + joystickDead < joystickX)
            keys[77] = 1;
        else
            keys[77] = 0;
        if (xcenter - joystickDead > joystickX)
            keys[75] = 1;
        else
            keys[75] = 0;
        if (ycenter + joystickDead < joystickY)
            keys[80] = 1;
        else
            keys[80] = 0;
        if (ycenter - joystickDead > joystickY)
            keys[72] = 1;
        else
            keys[72] = 0;
    }
    if (!briefing && keys[21] && developerFlag) {
        keys[21] = 0;
        shipFlies = 1 - shipFlies;
    }
    if (!briefing && !developerFlag) {
        if (keys[12] && !typingMessage) {
            if (!cockpitMode) {
                boomZoom -= 0x1000;
                if (boomZoom < 0xf000)
                    boomZoom = 0xf000;
            } else
                cockpitMode = 0;
            keys[12] = 0;
            keys[26] = 0;
            resizeWindow();
        }
        if (keys[13] && !typingMessage) {
            boomZoom += 0x1000;
            if (boomZoom > 0x10000) {
                boomZoom = 0x10000;
                cockpitMode = 1;
            }
            keys[13] = 0;
            keys[27] = 0;
            resizeWindow();
        }
    } else {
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
    if (keys[46] && !typingMessage) {
        cockpitMode++;
        if (cockpitMode > 2)
            cockpitMode = 0;
        keys[46] = 0;
        if (cockpitMode)
            askClear();
        if (chaseView && cockpitMode == 1)
            cockpitMode = 2;
    }
    if (keys[48] && !netGame) {
        keys[48] = 0;
        chaseView++;
        if (chaseView >= 3)
            chaseView = 0;
    }
    if (chaseView == 2) {
        if ((keys[82] || joystickButtons == 3 || hatLeft) && chaseView == 2) {
            viewHeading += frameTime / 4;
            viewHeading &= 0xffff;
        }
        if ((keys[83] || joystickButtons == 11 || hatRight) && chaseView == 2) {
            viewHeading -= frameTime / 4;
            viewHeading &= 0xffff;
        }
        if (keys[52]) {
            keys[52] = 0;
            viewHeading = 0;
        }
        if (keys[74] || joystickButtons == 15 || hatUp) {
            viewPitch += frameTime / 4;
            if (viewPitch > 0x3fff)
                viewPitch = 0x3fff;
        }
        if (keys[78] || joystickButtons == 7 || hatDown) {
            viewPitch -= frameTime / 4;
            if (viewPitch < -0x3fff)
                viewPitch = -0x3fff;
        }
    }
    if (keys[15]) {
        keys[15] = 0;
        longRangeRadar = 1 - longRangeRadar;
    }
    if (keys[20] && developerFlag) {
        songRow = 0;
        songPosition++;
        keys[20] = 0;
    }
}

void resetControls(void)
{
    speedRight = 0;
    speedUp = 0;
    speedForward = 0;
    turnPitch = 0;
    turnBank = 0;
    turnHeading = 0;
    deadTime = 0;
    upHeld = 0;
    downHeld = 0;
    leftHeld = 0;
    rightHeld = 0;
    rollLeftHeld = 0;
    rollRightHeld = 0;
    if (mouseControl)
        moveMouse(screenWidth / 2, screenHeight / 2);
}
