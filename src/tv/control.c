#include "game.h"
int cheatPossible[28];

/* declared by address */
extern VEC velocity;
extern int throttle, deadTime, speedRight, speedUp, speedForward, turnPitch, turnBank, turnHeading, rollRightHeld,
    leftHeld, rollLeftHeld, rightHeld, upHeld, downHeld, shipPitch, shipBank, shipHeading, levelKind, playerCount, shield,
    invincibleCheat, hoverCheat, showSoundFlag, burnCheat, showFrameRate, levelFinished, levelNumber, shipFlies, developerFlag,
    crossHairFlag, typingMessage, joystickX, joystickY, joystickDead, briefing, zoom, cockpitMode, netGame, chaseView,
    viewHeading, viewPitch, longRangeRadar, songAt, songRow;
extern char keys[128];
void setMousePosition(), setShipMatrix(), displayMessage(), playSFX(), giveWeapon(), askClear(), flyShip(), startMusic(), stopMusic(), resizeWindow();
int groundHeight(), keepShipInTunnel();
void readJoystick();
int getKey(), keyPressed();

int cheatLength = 0;
char *cheatCodes[28] = {
    "TRIGODS", "TRISHLD", "TRINEXT", "TRIHOVR", "MANIACS", "TRSCOPE", "TRIBURN", "TRFRAME", "3DREALM", "TRWARP1",
    "TRWARP2", "TRWARP3", "TRWARP4", "TRWARP5", "TRWARP6", "TRWARP7", "TRWARP8", "TRWARP9", "TRIFIR1", "TRIFIR2",
    "TRIFIR3", "TRIFIR4", "TRIFIR5", "TRIFIR6", "TRIFIR7", "TRIFIR8", "TRIFIR9", "TRIFIR0"
};
int developerStep = 0;

/* Moves the ship freely, by the keys and without the laws of flight: for the developers */
void moveFreely(void)
{
    float s;
    int forwardX, forwardZ;
    float turnCos;
    int rightZ, rightX, speed, y;

    speed = 8;
    if (keys[42] || keys[54])
        speed = 64;
    s = sin(shipHeading * PI / 32768.0);
    turnCos = cos(shipHeading * PI / 32768.0);
    forwardX = s * 32767.0f;
    forwardZ = turnCos * 32767.0f;
    forwardX = fixMul(forwardX, frameTime);
    forwardZ = fixMul(forwardZ, frameTime);
    s = sin((shipHeading + 0x4000) * PI / 32768.0);
    turnCos = cos((shipHeading + 0x4000) * PI / 32768.0);
    rightX = s * 32767.0f;
    rightZ = turnCos * 32767.0f;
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
    if (levelKind == 1)
        keepShipInTunnel();
    else {
        y = groundHeight(ship.z, ship.x) + 0x1000;
        if (y > ship.y)
            ship.y = y;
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
        displayMessage("Shield", 65536);
        playSFX("power-1.wav");
        shield = 65535;
        break;
    case 2:                             /* TRINEXT */
        levelFinished = 1;
        break;
    case 3:                             /* TRIHOVR */
        displayMessage("Hover Pad!", 65536);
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
            displayMessage("Oscilliscope!", 65536);
            playSFX("power-1.wav");
        } else
            askClear();
        break;
    case 6:                             /* TRIBURN */
        burnCheat = 1 - burnCheat;
        if (burnCheat) {
            displayMessage("Terminal Velocity!", 65536);
            playSFX("power-1.wav");
        }
        break;
    case 7:                             /* TRFRAME */
        showFrameRate = 1 - showFrameRate;
        if (showFrameRate) {
            displayMessage("Frame Counter!", 65536);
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
        displayMessage("Smokin'!", 65536);
        break;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 16: case 17:     /* TRWARP1 to 9 */
        levelNumber = cheat - 10;
        levelFinished = 1;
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
    if (playerCount <= 1) {             /* typing NACHOS makes a developer of the player */
        if (keys[49])
            developerStep = 1;
        if (keys[30] && developerStep == 1)
            developerStep = 2;
        if (keys[46] && developerStep == 2)
            developerStep = 3;
        if (keys[35] && developerStep == 3)
            developerStep = 4;
        if (keys[24] && developerStep == 4)
            developerStep = 5;
        if (keys[31] && developerStep == 5) {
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
        keys[77] = xcenter + joystickDead < joystickX;
        keys[75] = xcenter - joystickDead > joystickX;
        keys[80] = ycenter + joystickDead < joystickY;
        if (ycenter - joystickDead > joystickY)
            keys[72] = 1;
        else
            keys[72] = 0;
    }
    if (!briefing && keys[21] && developerFlag) {
        keys[21] = 0;
        shipFlies = 1 - shipFlies;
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
    } else {
        if (keys[12] && !typingMessage) {
            if (!cockpitMode) {
                boomZoom -= 0x1000;
                if (boomZoom < 0x8000)
                    boomZoom = 0x8000;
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
    }
    if (keys[46] && !typingMessage) {
        cockpitMode++;
        if (cockpitMode > 2)
            cockpitMode = 0;
        keys[46] = 0;
        if (cockpitMode)
            askClear();
    }
    if (keys[48] && !netGame) {
        keys[48] = 0;
        chaseView++;
        if (chaseView >= 3)
            chaseView = 0;
    }
    if (chaseView == 2) {
        if (keys[26]) {
            viewHeading += frameTime / 4;
            viewHeading &= 0xffff;
        }
        if (keys[27]) {
            viewHeading -= frameTime / 4;
            viewHeading &= 0xffff;
        }
        if (keys[74]) {
            viewPitch += frameTime / 4;
            if (viewPitch > 0x3fff)
                viewPitch = 0x3fff;
        }
        if (keys[78]) {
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
        songAt++;
        keys[20] = 0;
    }
}
