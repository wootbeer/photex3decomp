/* Fury3's control.c. Changed in the editor: processPlayerShip has keys to keep the ship's place in a file, and Z also turns the
   developer's keys on */
#include "game.h"

extern int speedRight, speedUp, speedForward, turnPitch, turnBank, turnHeading, rollRightHeld, leftHeld, rollLeftHeld,
    rightHeld, upHeld, downHeld;
int cheatPossible[28];

int cheatLength = 0;
char *cheatCodes[28] = {
    "TRYMEON", "TUFENUF", "JUMPNIT", "STPNSHP", "SSMOKIN", "SCOPEIT", "URDUSTD", "FRAMEIT", "GIVITUP", "WORMIT1",
    "WORMIT2", "WORMIT3", "WORMIT4", "WORMIT5", "WORMIT6", "WORMIT7", "WORMIT8", "WORMIT9", "PACKIN1", "PACKIN2",
    "PACKIN3", "PACKIN4", "PACKIN5", "PACKIN6", "PACKIN7", "LIVITUP", "ICUNOMO", "IMTUFFF"
};
int developerStep = 0;

/* Moves the ship freely, by the keys and without the laws of flight: for the developers */
void moveFreely(void)
{
    int forwardX, forwardZ;
    float s;
    int rightX, speed, y;
    float turnCos;
    int rightZ;

    speed = 8;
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
        } else
            ship.heading -= fixMul(0x4000, frameTime);
    }
    if (keys[81]) {
        if (keys[42]) {
            ship.heading += 0x400;
            ship.heading &= 0xfc00;
        } else
            ship.heading += fixMul(0x4000, frameTime);
    }
    if (keys[71])
        ship.bank -= fixMul(0x4000, frameTime);
    if (keys[73])
        ship.bank += fixMul(0x4000, frameTime);
    if (keys[66])
        ship.pitch -= fixMul(0x4000, frameTime);
    if (keys[63])
        ship.pitch += fixMul(0x4000, frameTime);
    if (keys[16] && !keys[29])
        ship.at.y += fixMul(0x7fff, frameTime) * speed;
    if (keys[30])
        ship.at.y -= fixMul(0x7fff, frameTime) * speed;
    ship.at.x = ship.at.x << 4 >> 4;
    ship.at.y = ship.at.y << 4 >> 4;
    ship.at.z = ship.at.z << 4 >> 4;
    if (ship.pitch < -0x3fff)
        ship.pitch = -0x3fff;
    if (ship.pitch > 0x3fff)
        ship.pitch = 0x3fff;
    ship.heading &= 0xffff;
    ship.bank &= 0xffff;
    if (levelKind == 1)
        keepShipInTunnel();
    else {
        y = groundHeight(ship.at.z, ship.at.x) + 0x1000;
        if (y > ship.at.y)
            ship.at.y = y;
    }
    setShipMatrix();
}

/* A cheat code was typed */
void processCheatCodes(int cheat)
{
    switch (cheat) {
    case 0:                             /* TRIGODS */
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
    case 1:                             /* TRISHLD */
        displayMessage("Shields Restored!", 65536);
        playSFX("power-1.wav");
        shield = 65535;
        break;
    case 2:                             /* TRINEXT */
        levelFinished = 1;
        break;
    case 3:                             /* TRIHOVR */
        displayMessage("Hover!", 65536);
        playSFX("power-1.wav");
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
            displayMessage("Oscilliscope", 65536);
            playSFX("power-1.wav");
        } else
            askClear();
        break;
    case 6:                             /* TRIBURN */
        burnCheat = 1 - burnCheat;
        if (burnCheat) {
            displayMessage("Turbo-Fury!", 65536);
            playSFX("power-1.wav");
        }
        break;
    case 7:                             /* TRFRAME */
        showFrameRate = 1 - showFrameRate;
        if (showFrameRate) {
            displayMessage("Frame Counter", 65536);
            playSFX("power-1.wav");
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
        displayMessage("Watusi!", 65536);
        break;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16:
        levelFinished = 1;
        levelNumber = (cheat - 9) * 3 - 1;
        waitNoKey();
        break;
    case 17:
        displayMessage("Gotcha!", 65536);
        break;
    default:                            /* TRIFIR1 to 0 */
        giveWeapon(cheat - 17);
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
    while (keyPressed()) {
        c = toupper(getKey());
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
                processCheatCodes(found);
                cheatLength = 0;
            }
        }
    }
}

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
        if (joystickX > xcenter + joystickDead)
            keys[77] = 1;
        else
            keys[77] = 0;
        if (xcenter - joystickDead > joystickX)
            keys[75] = 1;
        else
            keys[75] = 0;
        if (joystickY > ycenter + joystickDead)
            keys[80] = 1;
        else
            keys[80] = 0;
        if (ycenter - joystickDead > joystickY)
            keys[72] = 1;
        else
            keys[72] = 0;
    }
    if (!briefing) {
        if (keys[21] && developerFlag) {
            keys[21] = 0;
            shipFlies = 1 - shipFlies;
        }
        if (keys[38]) {                     /* L: the ship as it was */
            FILE *f;

            keys[38] = 0;
            f = fopen("mrgl.mod", "rb");
            fread(&ship, 1, 64, f);
            fclose(f);
            setShipMatrix();
        }
        if (keys[31]) {                     /* S: keep it */
            FILE *f;

            keys[31] = 0;
            f = fopen("mrgl.mod", "wb");
            fwrite(&ship, 1, 64, f);
            fclose(f);
        }
    }
    if (!briefing && !developerFlag) {
        if (keys[26] && !typingMessage) {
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
        if (keys[27] && !typingMessage) {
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
    if (keys[47] && !netGame) {
        keys[47] = 0;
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
            viewPitch = 0;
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
    if (keys[44]) {
        keys[44] = 0;
        developerFlag = 1 - developerFlag;
    }
    if (keys[20] && developerFlag) {
        songRow = 0;
        songAt++;
        keys[20] = 0;
    }
}
