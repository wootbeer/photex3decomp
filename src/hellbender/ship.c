#include "game.h"
#ifndef PI
#define PI 3.1415926535
#endif

typedef struct { int kind; double m[9]; } TEN;

extern int rollRightHeld, leftHeld, rollLeftHeld, rightHeld, upHeld, downHeld, mouseLimitX, mouseLimitY, mouseX,
    mouseY, mouseButtons, turnSpeedPitch, turnSpeedBank, turnSpeedHeading;
VEC mouseMickeys(void);
TEN shipMatrix;
extern int *targetModel;
TEN anglesToMatrix(int, int, int);
TEN matrixMult(TEN, TEN);

char *mouseKeys[6];

int shipStepX, shipStepY, shipStepZ, headlightOn;
int downHeld, rollRightHeld, rollLeftHeld, leftHeld, upHeld, rightHeld, shipFalling;
extern char debugText[80];

/* What is called unused has its place in the program, but nothing uses it */
int speedRight = 0, speedUp = 0, speedForward = 0, turnPitch = 0, turnBank = 0, turnHeading = 0, shieldHitTime = -1,
    quietTime = 0, unusedShip = 0, shipBlink = 0, crossWave = 32, crossWaveStep = 1;

int superWeaponPieces, shipEnergy, weaponEnergy, shieldEnergy, spareEnergy;
char lastTextureText[80];
static BODY lastShip;

/* A matrix out of three angles */
TEN anglesToMatrix(int pitch, int bank, int heading)
{
    double sinA, cosA, sinB, cosB, sinC, cosC;
    TEN out;

    sinA = sin(pitch * (PI / 32768.0));
    cosA = cos(pitch * (PI / 32768.0));
    sinB = sin(bank * (PI / 32768.0));
    cosB = cos(bank * (PI / 32768.0));
    sinC = sin(heading * (PI / 32768.0));
    cosC = cos(heading * (PI / 32768.0));
    out.m[0] = sinA * sinB * sinC + cosB * cosC;
    out.m[1] = sinA * cosB * sinC - sinB * cosC;
    out.m[2] = sinC * cosA;
    out.m[3] = sinB * cosA;
    out.m[4] = cosB * cosA;
    out.m[5] = -sinA;
    out.m[6] = sinA * sinB * cosC - cosB * sinC;
    out.m[7] = sinA * cosB * cosC + sinB * sinC;
    out.m[8] = cosC * cosA;
    out.kind = 0;
    return out;
}

TEN matrixMult(TEN a, TEN b)
{
    TEN out;

    out.m[0] = a.m[0] * b.m[0] + a.m[1] * b.m[3] + a.m[2] * b.m[6];
    out.m[1] = a.m[0] * b.m[1] + a.m[1] * b.m[4] + a.m[2] * b.m[7];
    out.m[2] = a.m[0] * b.m[2] + a.m[1] * b.m[5] + a.m[2] * b.m[8];
    out.m[3] = a.m[3] * b.m[0] + a.m[4] * b.m[3] + a.m[5] * b.m[6];
    out.m[4] = a.m[3] * b.m[1] + a.m[4] * b.m[4] + a.m[5] * b.m[7];
    out.m[5] = a.m[3] * b.m[2] + a.m[4] * b.m[5] + a.m[5] * b.m[8];
    out.m[6] = a.m[6] * b.m[0] + a.m[7] * b.m[3] + a.m[8] * b.m[6];
    out.m[7] = a.m[6] * b.m[1] + a.m[7] * b.m[4] + a.m[8] * b.m[7];
    out.m[8] = a.m[6] * b.m[2] + a.m[7] * b.m[5] + a.m[8] * b.m[8];
    return out;
}

void initShip(void)
{
    speedRight = 0;
    speedUp = 0;
    speedForward = 0;
    turnPitch = 0;
    turnBank = 0;
    turnHeading = 0;
    shipModel = loadModel("ship.bin");
    targetModel = loadModel("target.bin");
}

void freeShipModel(void)
{
    freeModel(shipModel);
    freeModel(targetModel);
}

/* The three angles of a matrix */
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
        setMousePosition(screenWidth / 2, screenHeight / 2);
}

VEC matrixToAngle(TEN *matrix)
{
    double pitch, cosP, cosB, sinB, sinH, bank, cosH, sinP;
    VEC out;
    int angle;
    double heading;

    sinP = -matrix->m[5];
    cosP = sqrt(1.0 - sinP * sinP);
    if (sinP > -1.0 && sinP < 1.0)
        pitch = asin(sinP);
    else if (sinP <= -1.0)
        pitch = -16383.0;
    else
        pitch = 16383.0;
    sinH = matrix->m[2] / cosP;
    cosH = matrix->m[8] / cosP;
    if (cosH > 1.0)
        cosH = 1.0;
    if (cosH < -1.0)
        cosH = -1.0;
    if (sinH < 0.707 && sinH > -0.707) {
        heading = asin(sinH);
        if (cosH < 0)
            heading = PI - heading;
    } else {
        heading = acos(cosH);
        if (sinH < 0)
            heading = -heading;
    }
    sinB = matrix->m[3] / cosP;
    cosB = matrix->m[4] / cosP;
    if (cosB > 1.0)
        cosB = 1.0;
    if (cosB < -1.0)
        cosB = -1.0;
    if (sinB < 0.707 && sinB > -0.707) {
        bank = asin(sinB);
        if (cosB < 0)
            bank = PI - bank;
    } else {
        bank = acos(cosB);
        if (sinB < 0)
            bank = -bank;
    }
    angle = pitch / PI * 32768.0;
    out.x = angle & 65535;
    out.x = out.x << 16 >> 16;
    out.y = (int)(bank / PI * 32768.0) & 65535;
    angle = heading / PI * 32767.0;
    out.z = angle & 65535;
    return out;
}

/* The matrix of an object's angles */
void setObjectMatrix(BODY *body)
{
    int sinP = sine(body->pitch), cosP = cosine(body->pitch);
    int sinB = sine(body->bank), cosB = cosine(body->bank);
    int sinH = sine(body->heading), cosH = cosine(body->heading);

    body->m[0] = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    body->m[1] = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    body->m[2] = fixMul(sinH, cosP);
    body->m[3] = fixMul(sinB, cosP);
    body->m[4] = fixMul(cosB, cosP);
    body->m[5] = -sinP;
    body->m[6] = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    body->m[7] = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    body->m[8] = fixMul(cosH, cosP);
}

/* Turns and moves the ship by the keys, the mouse and the joystick */
void steerShip(void)
{
    VEC mickeys, angles;
    TEN turn;
    int pitch, bank, heading, x, y, roll, byPitch, byBank, byHeading, dx, dy, dz, level, tilt, n, dead, deadTurn;

    if (!frameTime)
        return;
    speedRight >>= 1;
    speedUp >>= 1;
    speedForward >>= 1;
    turnPitch >>= 1;
    turnBank >>= 1;
    turnHeading >>= 1;
    if (finishing) {
        speedRight = 0;
        speedUp = 0;
        turnPitch = 0;
        turnBank = turnHeading = 0;
    } else {
        heading = fixMul(0x2492, rightHeld) - fixMul(0x2492, leftHeld);
        pitch = fixMul(0x2492, upHeld) - fixMul(0x2492, downHeld);
        bank = fixMul(0x2492, rollRightHeld) - fixMul(0x2492, rollLeftHeld);
        if (mouseControl) {
            mickeys = mouseMickeys();
            if (!mouseMotion) {
                x = mouseX - mouseLimitX / 2;
                y = mouseY - mouseLimitY / 2;
            } else {
                x = mickeys.x << 16 >> 16;
                y = mickeys.y << 16 >> 16;
            }
            if (mouseFlip)
                y = -y;
            x <<= 16;
            x /= mouseLimitX / 2;
            heading += fixMul(0x2492, x);
            y <<= 16;
            pitch -= fixMul(0x2492, y / (mouseLimitY / 2));
            mouseKeys[0] = &keys[fireKey];
            mouseKeys[1] = &keys[weaponKey];
            mouseKeys[2] = &keys[throttleUpKey];
            mouseKeys[3] = &keys[throttleDownKey];
            mouseKeys[4] = &keys[rollLeftKey];
            mouseKeys[5] = &keys[rollRightKey];
            if (mouseButtons & 1)
                *mouseKeys[mouseLeftButton] = 1;
            else if (*mouseKeys[mouseLeftButton])
                *mouseKeys[mouseLeftButton] = 0;
            if (mouseButtons & 2)
                *mouseKeys[mouseRightButton] = 1;
            else if (*mouseKeys[mouseRightButton])
                *mouseKeys[mouseRightButton] = 0;
        }
        if (joystickActive > 1) {
            readJoystick();
            if (useJoystickDeadZone) {
                dead = fixMul(joystickDeadZonePercent, joystickDead);
                deadTurn = fixMul(joystickDeadZonePercent, rudderDead);
            } else {
                dead = 0;
                deadTurn = 0;
            }
            if (xcenter - dead > joystickX)
                heading += fixMul(0x2492, mulDiv(0x10000, joystickX - xcenter, xcenter - xStickMin));
            else if (xcenter + dead < joystickX)
                heading += fixMul(0x2492, mulDiv(0x10000, joystickX - xcenter, xStickMax - xcenter));
            if (ycenter - dead > joystickY)
                pitch -= fixMul(0x2492, mulDiv(0x10000, joystickY - ycenter, ycenter - yStickMin));
            else if (ycenter + dead < joystickY)
                pitch -= fixMul(0x2492, mulDiv(0x10000, joystickY - ycenter, yStickMax - ycenter));
            if (rudderActive) {
                bank = -heading;
                if (rcenter - deadTurn > joystickRudder)
                    heading = fixMul(0x2492, mulDiv(0x10000, joystickRudder - rcenter, rcenter - rudderMin));
                else if (rcenter + deadTurn < joystickRudder)
                    heading = fixMul(0x2492, mulDiv(0x10000, joystickRudder - rcenter, rudderMax - rcenter));
                else
                    heading = 0;
            }
        }
        if (!rudderActive)
            moveHand(heading * 256 / 0x2492, pitch * 256 / 0x2492);
        else
            moveHand(bank * 256 / -0x2492, pitch * 256 / 0x2492);
        turnHeading += heading;
        turnPitch += pitch;
        if (rudderActive)
            turnBank += bank;
        else
            turnBank = turnBank - (fixMul(heading, 48000) + bank);
        if (autoLevel) {                /* the less, the steeper the ship flies */
            level = sine(ship.pitch);
            level = 65536 - fixMul(level, level);
            tilt = ship.bank << 16 >> 16;
            if (tilt > -0x4000 && tilt < 0x4000) {
                roll = mulDiv(tilt, 0x2492, frameTime);
                if (roll > 0xc30)
                    roll = 0xc30;
                if (roll < -0xc30)
                    roll = -0xc30;
                roll = fixMul(roll, level);
                turnBank -= roll;
            } else {
                roll = mulDiv(ship.bank - 0x8000, 0x2492, frameTime);
                if (roll > 0xc30)
                    roll = 0xc30;
                if (roll < -0xc30)
                    roll = -0xc30;
                roll = fixMul(roll, level);
                turnBank -= roll;
            }
        }
        if (joystickActive < 3) {
            if (!typingMessage) {
                if (keys[throttleDownKey] || throttleDownButton == 1)
                    throttle -= frameTime;
                if (keys[throttleUpKey] || throttleUpButton == 1)
                    throttle += frameTime;
            }
            lowestThrottle = 0;
        } else {
            lowestThrottle = 0;
            throttle = mulDiv(joystickThrottle - throttleMin, 0x10000, throttleMax - throttleMin);
        }
        if (throttle > 0xffff)
            throttle = 0xffff;
        if (throttle < lowestThrottle)
            throttle = lowestThrottle;
        if (developerFlag && keys[29])
            throttle = 0;
        if (hoverCheat && keys[29])
            throttle = 0;
        if (throttle > 65536)
            throttle = 65536;
        if (throttle < 0)
            throttle = 0;
    }
    n = 1;
    if (currentWeapon == 22 && !finishing) {    /* the afterburner */
        n = 3;
        if (burnCheat)
            n = 9;
    }
    if (n > 2)
        speedForward += n << 19;
    else
        speedForward += fixMul(n << 19, throttle);
    turnSpeedPitch = turnPitch;
    turnSpeedBank = turnBank;
    turnSpeedHeading = turnHeading;
    byPitch = fixMul(turnPitch, frameTime);
    byBank = fixMul(turnBank, frameTime);
    byHeading = fixMul(turnHeading, frameTime);
    turn = anglesToMatrix(byPitch, byBank, byHeading);
    turn.kind = shipMatrix.kind;
    shipMatrix = matrixMult(shipMatrix, turn);
    shipMatrix.kind = turn.kind;
    angles = matrixToAngle(&shipMatrix);
    ship.pitch = angles.x;
    ship.bank = angles.y;
    ship.heading = angles.z;
    setObjectMatrix(&ship);
    velocity.x = fixMul(speedRight, ship.m[0]) + fixMul(speedUp, ship.m[1]) + fixMul(speedForward, ship.m[2]);
    velocity.y = fixMul(speedRight, ship.m[3]) + fixMul(speedUp, ship.m[4]) + fixMul(speedForward, ship.m[5]);
    velocity.z = fixMul(speedRight, ship.m[6]) + fixMul(speedUp, ship.m[7]) + fixMul(speedForward, ship.m[8]);
    dx = fixMul(velocity.x, frameTime);
    dy = fixMul(velocity.y, frameTime);
    dz = fixMul(velocity.z, frameTime);
    ship.at.x += dx;
    ship.at.y += dy;
    ship.at.z += dz;
}

void setShipMatrix(void)
{
    shipMatrix = anglesToMatrix(ship.pitch, ship.bank, ship.heading);
    setObjectMatrix(&ship);
}

void blowUpShip(void)
{
    bigExplosion(&ship.at, 0x20000);
    resetWeapons(1);
}

/* The ship that was hit falls, until it is on the ground */
void crashShip(void)
{
    int step, y;

    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    ship.pitch += frameTime / 4;
    if (ship.pitch > 0x1fff)
        ship.pitch = 0x1fff;
    ship.bank += frameTime / 4;
    viewPitch = ship.pitch;
    setObjectMatrix(&ship);
    step = fixMul(500000, frameTime);
    ship.at.x += fixMul(step, ship.m[2]);
    ship.at.y += fixMul(step, ship.m[5]);
    ship.at.z += fixMul(step, ship.m[8]);
    y = heightBelow(ship.at.z, ship.at.x, ship.at.y) + 0x20000;
    if (y > ship.at.y) {
        ship.at.y = y;
        shipFalling = 0;
        blowUpShip();
        deadTime = 65536;
    } else
        addShadow(&ship.at, 0x20000, shipModel);
}

/* A step of the ship: the keys, the ground, the walls and the enemies it runs into */
void flyShip(void)
{
    int n;

    if (keys[29] && (keys[47] || keys[46]) && developerFlag) {
        developerFlag = 0;
        hitShip(0x1ffff);
    }
    if (shield <= 0) {
        chaseView = 2;
        cockpitMode = 0;
        setViewZoom();
        redrawCockpit();
        if (shipFalling) {
            if (!isNyxDuel())
                crashShip();
        }
        else
            deadTime += frameTime;
        return;
    }
    if (!typingMessage) {
        if (keys[leftKey]) {
            leftHeld += frameTime * 2;
            if (leftHeld > 65536)
                leftHeld = 65536;
        } else {
            leftHeld -= frameTime * 4;
            if (leftHeld < 0)
                leftHeld = 0;
        }
        if (keys[rightKey]) {
            rightHeld += frameTime * 2;
            if (rightHeld > 65536)
                rightHeld = 65536;
        } else {
            rightHeld -= frameTime * 4;
            if (rightHeld < 0)
                rightHeld = 0;
        }
        if (keys[upKey]) {
            upHeld += frameTime * 2;
            if (upHeld > 65536)
                upHeld = 65536;
        } else {
            upHeld -= frameTime * 4;
            if (upHeld < 0)
                upHeld = 0;
        }
        if (keys[downKey]) {
            downHeld += frameTime * 2;
            if (downHeld > 65536)
                downHeld = 65536;
        } else {
            downHeld -= frameTime * 4;
            if (downHeld < 0)
                downHeld = 0;
        }
        if (keys[rollLeftKey]) {
            rollLeftHeld += frameTime * 2;
            if (rollLeftHeld > 65536)
                rollLeftHeld = 65536;
        } else {
            rollLeftHeld -= frameTime * 4;
            if (rollLeftHeld < 0)
                rollLeftHeld = 0;
        }
        if (keys[rollRightKey]) {
            rollRightHeld += frameTime * 2;
            if (rollRightHeld > 65536)
                rollRightHeld = 65536;
        } else {
            rollRightHeld -= frameTime * 4;
            if (rollRightHeld < 0)
                rollRightHeld = 0;
        }
    }
    shieldTime -= frameTime;
    if (shieldTime < 0)
        shieldTime = 0;
    lastShip = ship;
    steerShip();
    keepOutOfWalls(&ship.at, &lastShip.at);
    shipStepX = DELTA(ship.at.x, lastShip.at.x);
    shipStepY = DELTA(ship.at.y, lastShip.at.y);
    shipStepZ = DELTA(ship.at.z, lastShip.at.z);
    addShipEnergy(fixMul(72, frameTime));
    shield += fixMul(72, frameTime);
    if (shield > 65536)
        shield = 65536;
    if (!weapons[22].ammo) {               /* the afterburner's fuel comes back, but not at once */
        quietTime += frameTime;
        if (quietTime > 0x50000)
            weapons[22].ammo = 0x800;
    } else {
        if (weapons[22].ammo >= 0xffff)
            weapons[22].ammo = 0xffff;
        else if (weaponEnergy > 0) {
            weapons[22].ammo += fixMul(0x800, frameTime);
            addWeaponEnergy(-fixMul(218, frameTime));
        }
        quietTime = 0;
    }
    ship.at.x = ship.at.x << 6 >> 6;
    ship.at.y = ship.at.y << 6 >> 6;
    ship.at.z = ship.at.z << 6 >> 6;
    if (chaseView)
        addShipFlame(&ship, speedForward);
    if (levelKind == 1 && keepShipInTunnel() && !shieldTime) {
        playSFX("scrape.wav");
        hitShip(0x800);
    }
    n = fixMul(0x2000, frameTime);
    hitEnemiesWithShip(&ship.at, n, 0x1000);
    if (netGame)
        hitPlayers(&ship.at, n * 4);
    runCloak();
    if (invincibleTime) {
        invincibleTime -= frameTime;
        if (invincibleTime < 0)
            invincibleTime = 0;
    }
}

/* The shield, seen for a moment after a hit */
void drawShipShield(void)
{
    struct { int kind, loaded; char name[16]; } texture;
    CAMERA camera;
    SCALE scale;
    VEC corner;
    FACE f;
    int n;

    if (shieldHitTime != -1 && shield > 0) {
        n = shieldHitTime / 4096;
        if (n > 3)
            shieldHitTime = -1;
        else if (chaseView) {
            shieldHitTime += frameTime;
            texture.loaded = 0;
            switch ((unsigned)n) {
            case 0:
                strcpy(texture.name, "sheild0.raw");
                break;
            case 1:
                strcpy(texture.name, "sheild1.raw");
                break;
            case 2:
                strcpy(texture.name, "sheild2.raw");
                break;
            case 3:
                strcpy(texture.name, "sheild3.raw");
                break;
            }
            setTex(&texture);
            camera.at.x = ship.at.x;
            camera.at.y = ship.at.y;
            camera.at.z = ship.at.z;
            setPlace(&camera);
            vertices[0].texture[0] = 0x40000;
            vertices[0].texture[1] = 0x40000;
            vertices[1].texture[0] = 0xfb0000;
            vertices[1].texture[1] = 0x40000;
            vertices[2].texture[0] = 0xfb0000;
            vertices[2].texture[1] = 0xfb0000;
            vertices[3].texture[0] = 0x40000;
            vertices[3].texture[1] = 0xfb0000;
            scale.scale = 256;
            resize(&scale);
            pushTurnedMatrix(cameraPitch, 0, cameraHeading, 0, 0, 0);
            corner.x = -256;
            corner.y = -256;
            corner.z = 0;
            worldToView(0, &corner);
            corner.x = 256;
            corner.y = -256;
            worldToView(1, &corner);
            corner.x = 256;
            corner.y = 256;
            worldToView(2, &corner);
            corner.x = -256;
            corner.y = 256;
            worldToView(3, &corner);
            f.count = 4;
            f.normalX = 0;
            f.normalY = 0;
            f.normalZ = 0xffff0001;
            f.distance = 0;
            f.v[0] = 0;
            f.v[1] = 1;
            f.v[2] = 2;
            f.v[3] = 3;
            drawMixedFace(&f);
            popMatrix();
        }
    }
}

/* Draws the player's ship and its shadow */
void drawShip(void)
{
    CAMERA camera;
    NODE node;

    if (deadTime > 65536)
        return;
    if (shield <= 0 && !shipFalling)
        return;
    camera.at.x = ship.at.x;
    camera.at.y = ship.at.y;
    camera.at.z = ship.at.z;
    setPlace(&camera);
    if (crossHairFlag) {
        crossWave += crossWaveStep;
        if (crossWave > 63) {
            crossWaveStep = -1;
            crossWave += crossWaveStep;
        }
        if (crossWave < 32) {
            crossWaveStep = 1;
            crossWave += crossWaveStep;
        }
        flatColor = crossWave;
        flatColor = -flatColor;
        if (!chaseView && !lookHeading && !lookPitch) {
            pushTurnedMatrix(0, 0, 0, 0, 0, 0);
            setCameraMatrix(0, 0, 0);
            setPlace(&camera);
            drawModel(targetModel);
            popMatrix();
        } else {
            node.model = (char *)targetModel - (char *)&node;
            node.pitch = ship.pitch;
            node.bank = ship.bank;
            node.heading = ship.heading;
            node.at.x = 0;
            node.at.y = 0;
            node.at.z = 0;
            subModel(&node);
        }
    }
    if (shieldTime)
        shipBlink = 1 - shipBlink;
    if (playerCount <= 1) {
        if (chaseView && (!shieldTime || !shipBlink)) {
            node.model = (char *)shipModel - (char *)&node;
            node.pitch = ship.pitch;
            node.bank = ship.bank;
            node.heading = ship.heading;
            node.at.x = 0;
            node.at.y = 0;
            node.at.z = 0;
            subModel(&node);
        }
        drawShipShield();
    }
}

/* The player was hit */
void hitShip(int damage)
{
    VEC at;
    int height, byHeading, byPitch, byBank;

    if (!invincibleTime) {
        addColorFlash(0);
        if (!difficulty)
            damage = damage / 2 + 1;
        damage = fixMul(65536 - shieldEnergy / 2, damage);
        shieldHitTime = 0;
        if (!developerFlag) {
            at.x = ship.at.x;
            at.y = ship.at.y;
            at.z = ship.at.z;
            playExplosionSound(&at);
            if (shield - damage < 0x1999 && shield > 0x1999) {
                if (shield % 2)
                    sayPhrase(82, 0);
                else
                    sayPhrase(81, 0);
            }
            addShieldEnergy(-0x800);
            shield -= damage;
            if (shield <= 0) {
                shield = 0;
                deadTime = 0;
                height = ship.at.y - heightBelow(ship.at.z, ship.at.x, ship.at.y);
                if (levelKind != 1 && rand() > 16384 && height < skyHeight / 2 && !netGame) {
                    shipFalling = 1;
                    return;
                }
                shipFalling = 0;
                viewPitch = 0;
                viewHeading = 0;
                blowUpShip();
                if (netGame)
                    sendExplosion();
            }
            shieldTime = 65536;
            byHeading = rand() * 2 - 32768;
            byPitch = rand() * 2 - 32768;
            byBank = rand() * 2 - 32768;
            turnPitch += mulDiv(byPitch, 8192, frameTime + 1);
            turnBank += mulDiv(byBank, 8192, frameTime + 1);
            turnHeading += mulDiv(byHeading, 8192, frameTime + 1);
        }
    }
}

/* Is something so near the ship that it hits? */
int shipHitBy(VEC *at, int hit)
{
    if (shieldTime)
        return 0;
    if (deadTime)
        return 0;
    if (developerFlag)
        return 0;
    if (DISTANCE(ship.at.x, at->x) < 0x20000 && DISTANCE(ship.at.y, at->y) < 0x20000 && DISTANCE(ship.at.z, at->z) < 0x20000) {
        hitShip(hit);
        return 1;
    }
    return 0;
}

/* Turns the ship */
void rotateShip(int pitch, int bank, int heading)
{
    TEN turn = anglesToMatrix(pitch, bank, heading);
    int first = shipMatrix.kind;

    shipMatrix = matrixMult(shipMatrix, turn);
    shipMatrix.kind = first;
}

void setShipTurn(TEN *matrix)
{
    int kind = shipMatrix.kind;

    shipMatrix = *matrix;
    shipMatrix.kind = kind;
}

void drawShipShadow(void)
{
    if (shield > 0 && ship.at.y > 0)
        addShadow(&ship.at, 0x20000, shipModel);
}

void drawShipNow(int unused)
{
    drawShip();
}

/* The ship among the things to draw, and its lights if it has them on */
void addShipDrawing(void)
{
    VEC at, way;

    at.x = ship.at.x;
    at.y = ship.at.y;
    at.z = ship.at.z;
    addDrawing(drawShipNow, 0, &at, 0x20000);
    if (headlightOn) {
        way.x = ship.m[2];
        way.y = ship.m[5];
        way.z = ship.m[8];
        at.x += fixMul(0x20000, way.x);
        at.y += fixMul(0x20000, way.y);
        at.z += fixMul(0x20000, way.z);
        addSpotLight(&at, 0x60000, 0xbfff, &way);
    }
}

/* Adds to one of the ship's stores, which hold no more than 65536; returns what was too much or too little */
int addToStore(int *store, int amount)
{
    int rest;

    rest = 0;
    *store += amount;
    if (*store > 65536) {
        rest = *store - 65536;
        *store = 65536;
    }
    if (*store < 0) {
        rest = *store;
        *store = 0;
    }
    return rest;
}

int addWeaponEnergy(int amount)
{
    if (weaponEnergy + amount < 0x199a && weaponEnergy > 0x199a)
        sayPhrase(79, 0);
    return addToStore(&weaponEnergy, amount);
}

int addShieldEnergy(int amount)
{
    if (shieldEnergy + amount < 0x199a && shieldEnergy > 0x199a)
        sayPhrase(80, 0);
    return addToStore(&shieldEnergy, amount);
}

int addShipEnergy(int amount)
{
    if (shipEnergy + amount > 65536 && shipEnergy < 65536)
        sayPhrase(76, 0);
    return addToStore(&shipEnergy, amount);
}

/* Empty in the program, and nothing calls it; the name is ours */
void emptyEnergy(int amount)
{
}

/* The ship's energy into the shields, and below into the weapons; what does not fit goes back */
void moveEnergyToShields(void)
{
    addShipEnergy(addShieldEnergy(0x2000 + addShipEnergy(-0x2000)));
}

void moveEnergyToWeapon(void)
{
    addShipEnergy(addWeaponEnergy(0x2000 + addShipEnergy(-0x2000)));
}
