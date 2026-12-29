#include "game.h"
#include "double.h"
int downHeld;

/* declared by address */
extern VEC velocity;
extern int viewPitch, viewHeading, chaseView, developerFlag, crossHairFlag, levelKind, lookPitch, lookHeading, deadTime,
    invisibleTime, invincibleTime, skyHeight, playerCount, shipPitch, shipBank, shipHeading;
extern int shipForwardX, shipForwardY, shipForwardZ, netGame;
int unusedShip3[2], rightHeld, shipFalling, upHeld;
extern int shieldTime, shield, faceColor, cameraHeading, cameraPitch, throttle, lowestThrottle, finishing, mouseLimitX,
    mouseLimitY, mouseX, mouseY, mouseButtons, joystickX, joystickY, joystickThrottle, throttleDownButton, throttleUpButton,
    typingMessage, hoverCheat, burnCheat, currentWeapon, turnSpeedPitch, turnSpeedBank, turnSpeedHeading, shipRightX,
    shipRightY, shipRightZ, shipUpX, shipUpY, shipUpZ, ceilingFlag;
extern char keys[128];
void playExplosionSound();
void popMatrix();
int setTex();
int setPlace();
int subModel();
int resize();
int drawMixedFace();
void drawModel();
void bigExplosion();
void setCameraMatrix();
void pushTurnedMatrix();
void addShadow();
void addColorFlash();
int groundHeight();
void resetWeapons();
void freeModel();
void sendExplosion();
void worldToView();
void readJoystick(), setMousePosition(), playSFX(), countSuicide();
int ceilingHeight(), hitEnemies(), keepShipInTunnel();
VEC mouseMickeys(void);
void hitShip(int damage);
void setShipMatrix(void);

typedef struct { int kind; float m[9]; } TEN;
char debugText[80];
TEN shipMatrix;
int leftHeld, rollLeftHeld;
extern int *shipModel, *targetModel;
TEN anglesToMatrix(int, int, int);

TEN matrixMult(TEN, TEN);
char *buttonKeys[6];
int rollRightHeld;

#ifndef PI
#define PI 3.1415926535
#endif

typedef struct { VEC at; int pitch, bank, heading, model, m[9]; } BODY;

typedef struct { int command; VEC at; } CAMERA;
/* A command that draws another model, turned: its address is relative to the command */
typedef struct { int command, offset, pitch, bank, heading, x, y, z; } PIECE;
typedef struct { int command, scale; } SCALE;
/* What the functions that draw a face take: its corners are at vertex + v[] */
typedef struct { int command, count, normalX, normalY, normalZ, distance, v[4]; } FACE;
extern VERTEX vertices[];
void drawShipShield(void);

int speedRight = 0, speedUp = 0, speedForward = 0, turnPitch = 0, turnBank = 0, turnHeading = 0, shieldHitTime = -1,
    unusedShip1 = 0, shipBlink = 0, crossWave = 32, crossWaveStep = 1, unusedShip2 = 0;

/* A matrix out of three angles */
TEN anglesToMatrix(int pitch, int bank, int heading)
{
    float sinA, sinB, cosB, cosA, sinC, cosC;
    TEN out;

    sinA = sin(pitch / 32768.0 * PI);
    cosA = cos(pitch / 32768.0 * PI);
    sinB = sin(bank / 32768.0 * PI);
    cosB = cos(bank / 32768.0 * PI);
    sinC = sin(heading / 32768.0 * PI);
    cosC = cos(heading / 32768.0 * PI);
    out.kind = 0;
    out.m[0] = sinC * sinA * sinB + cosC * cosB;
    out.m[1] = sinC * sinA * cosB + -cosC * sinB;
    out.m[2] = sinC * cosA;
    out.m[3] = sinB * cosA;
    out.m[4] = cosB * cosA;
    out.m[5] = -sinA;
    out.m[6] = cosC * sinA * sinB + -sinC * cosB;
    out.m[7] = cosC * sinA * cosB + sinB * sinC;
    out.m[8] = cosC * cosA;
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
    throttle = 32768;
    if (mouseControl)
        setMousePosition(screenWidth / 2, screenHeight / 2);
}

/* The three angles of a matrix */
VEC matrixToAngle(TEN *matrix)
{
    float pitch, cosP, cosB, sinB, sinH, bank, cosH, sinP;
    VEC out;
    int angle;
    float heading;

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
    int bank;
    VEC mouse;
    TEN turn;
    VEC angles;
    int heading, pitch, x, y, roll, pitched, banked, headed, dx, dy, dz, level, tilt, turned, n;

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
        turnBank = 0;
        turnHeading = 0;
    } else {
        heading = fixMul(0x2492, rightHeld) - fixMul(0x2492, leftHeld);
        pitch = fixMul(0x2492, upHeld) - fixMul(0x2492, downHeld);
        bank = fixMul(0x2492, rollRightHeld) - fixMul(0x2492, rollLeftHeld);
        if (mouseControl) {
            mouse = mouseMickeys();
            if (!mouseMotion) {
                x = mouseX - mouseLimitX / 2;
                y = mouseY - mouseLimitY / 2;
            } else {
                x = mouse.x << 16 >> 16;
                y = mouse.y << 16 >> 16;
            }
            if (mouseFlip)
                y = -y;
            x <<= 16;
            x /= mouseLimitX / 2;
            heading += fixMul(0x2492, x);
            y <<= 16;
            pitch -= fixMul(0x2492, y / (mouseLimitY / 2));
            buttonKeys[0] = &keys[fireKey];
            buttonKeys[1] = &keys[weaponKey];
            buttonKeys[2] = &keys[throttleUpKey];
            buttonKeys[3] = &keys[throttleDownKey];
            buttonKeys[4] = &keys[rollLeftKey];
            buttonKeys[5] = &keys[rollRightKey];
            if (mouseButtons & 1)
                *buttonKeys[mouseLeftButton] = 1;
            else if (*buttonKeys[mouseLeftButton])
                *buttonKeys[mouseLeftButton] = 0;
            if (mouseButtons & 2)
                *buttonKeys[mouseRightButton] = 1;
            else if (*buttonKeys[mouseRightButton])
                *buttonKeys[mouseRightButton] = 0;
        }
        if (joystickActive > 1) {
            readJoystick();
            n = joystickX - xcenter << 16;
            if (joystickX < xcenter)
                heading += fixMul(0x2492, n / (xcenter - xStickMin));
            else
                heading += fixMul(0x2492, n / (xStickMax - xcenter));
            n = joystickY - ycenter << 16;
            if (joystickY < ycenter)
                pitch -= fixMul(0x2492, n / (ycenter - yStickMin));
            else
                pitch -= fixMul(0x2492, n / (yStickMax - ycenter));
        }
        turnHeading += heading;
        turnPitch += pitch;
        turnBank = turnBank - fixMul(heading, 48000) - bank;
        if (autoLevel) {                /* the less, the steeper the ship flies */
            level = sine(shipPitch);
            level = 65536 - fixMul(level, level);
            tilt = shipBank << 16 >> 16;
            if (tilt > -0x4000 && tilt < 0x4000) {
                roll = mulDiv(tilt, 0x2492, frameTime);
                if (roll > 0xc30)
                    roll = 0xc30;
                if (roll < -0xc30)
                    roll = -0xc30;
                turnBank -= fixMul(roll, level);
            } else {
                roll = mulDiv(shipBank - 0x8000, 0x2492, frameTime);
                if (roll > 0xc30)
                    roll = 0xc30;
                if (roll < -0xc30)
                    roll = -0xc30;
                turnBank -= fixMul(roll, level);
            }
        }
        if (joystickActive < 3) {
            if (!typingMessage) {
                if (keys[throttleDownKey] || throttleDownButton == 1)
                    throttle -= frameTime;
                if (keys[throttleUpKey] || throttleUpButton == 1)
                    throttle += frameTime;
            }
            lowestThrottle = 0x4000;
        } else {
            lowestThrottle = 0x4000;
            throttle = mulDiv(joystickThrottle - throttleMin, 0xc000, throttleMax - throttleMin) + lowestThrottle;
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
    if (playerCount > 1)
        n *= 2;
    if (n > 2)
        speedForward += n << 19;
    else
        speedForward += fixMul(n << 19, throttle);
    turnSpeedPitch = turnPitch;
    turnSpeedBank = turnBank;
    turnSpeedHeading = turnHeading;
    pitched = fixMul(turnPitch, frameTime);
    banked = fixMul(turnBank, frameTime);
    headed = fixMul(turnHeading, frameTime);
    turn = anglesToMatrix(pitched, banked, headed);
    turn.kind = shipMatrix.kind;
    shipMatrix = matrixMult(shipMatrix, turn);
    shipMatrix.kind = turn.kind;
    angles = matrixToAngle(&shipMatrix);
    shipPitch = angles.x;
    shipBank = angles.y;
    shipHeading = angles.z;
    setObjectMatrix(&ship);
    velocity.x = fixMul(speedRight, shipRightX) + fixMul(speedUp, shipUpX) + fixMul(speedForward, shipForwardX);
    velocity.y = fixMul(speedRight, shipRightY) + fixMul(speedUp, shipUpY) + fixMul(speedForward, shipForwardY);
    velocity.z = fixMul(speedRight, shipRightZ) + fixMul(speedUp, shipUpZ) + fixMul(speedForward, shipForwardZ);
    dx = fixMul(velocity.x, frameTime);
    dy = fixMul(velocity.y, frameTime);
    dz = fixMul(velocity.z, frameTime);
    ship.x += dx;
    ship.y += dy;
    ship.z += dz;
    if (levelKind == 1) {
        turned = shipHeading << 16 >> 16;
        if (shipPitch < -10000)
            shipPitch = -10000;
        if (shipPitch > 10000)
            shipPitch = 10000;
        if (turned < -10000)
            shipHeading = 65536 - 10000;
        if (turned > 10000)
            shipHeading = 10000;
        setShipMatrix();
    }
}

void setShipMatrix(void)
{
    shipMatrix = anglesToMatrix(shipPitch, shipBank, shipHeading);
    setObjectMatrix(&ship);
}

void blowUpShip(void)
{
    bigExplosion(&ship, 65536);
    resetWeapons(1);
}

/* The ship that was hit falls, until it is on the ground */
void crashShip(void)
{
    int moved, y;

    velocity.x = 0;
    velocity.y = 0;
    velocity.z = 0;
    shipPitch += frameTime / 4;
    if (shipPitch > 0x1fff)
        shipPitch = 0x1fff;
    shipBank += frameTime / 4;
    viewPitch = shipPitch;
    setObjectMatrix(&ship);
    moved = fixMul(500000, frameTime);
    ship.x += fixMul(moved, shipForwardX);
    ship.y += fixMul(moved, shipForwardY);
    ship.z += fixMul(moved, shipForwardZ);
    y = groundHeight(ship.z, ship.x) + 65536;
    if (y > ship.y) {
        ship.y = y;
        shipFalling = 0;
        blowUpShip();
        deadTime = 65536;
    } else
        addShadow(&ship, 65536, shipModel);
}

/* A step of the ship: the keys, the ground, the walls and the enemies it runs into */
void flyShip(void)
{
    int passed, height;
    int y, low, n;
    VEC at;
    int step;

    if (keys[29] && (keys[47] || keys[46]) && developerFlag) {
        developerFlag = 0;
        hitShip(0x1ffff);
    }
    if (shield <= 0) {
        chaseView = 2;
        if (shipFalling)
            crashShip();
        else
            deadTime += frameTime;
        return;
    }
    if (keys[leftKey]) {
        step = frameTime * 2;
        leftHeld += step;
        if (leftHeld > 65536)
            leftHeld = 65536;
    } else {
        step = frameTime * 4;
        leftHeld -= step;
        if (leftHeld < 0)
            leftHeld = 0;
    }
    if (keys[rightKey]) {
        step = frameTime * 2;
        rightHeld += step;
        if (rightHeld > 65536)
            rightHeld = 65536;
    } else {
        step = frameTime * 4;
        rightHeld -= step;
        if (rightHeld < 0)
            rightHeld = 0;
    }
    if (keys[upKey]) {
        step = frameTime * 2;
        upHeld += step;
        if (upHeld > 65536)
            upHeld = 65536;
    } else {
        step = frameTime * 4;
        upHeld -= step;
        if (upHeld < 0)
            upHeld = 0;
    }
    if (keys[downKey]) {
        step = frameTime * 2;
        downHeld += step;
        if (downHeld > 65536)
            downHeld = 65536;
    } else {
        step = frameTime * 4;
        downHeld -= step;
        if (downHeld < 0)
            downHeld = 0;
    }
    if (keys[rollLeftKey]) {
        step = frameTime * 2;
        rollLeftHeld += step;
        if (rollLeftHeld > 65536)
            rollLeftHeld = 65536;
    } else {
        step = frameTime * 4;
        rollLeftHeld -= step;
        if (rollLeftHeld < 0)
            rollLeftHeld = 0;
    }
    if (keys[rollRightKey]) {
        step = frameTime * 2;
        rollRightHeld += step;
        if (rollRightHeld > 65536)
            rollRightHeld = 65536;
    } else {
        step = frameTime * 4;
        rollRightHeld -= step;
        if (rollRightHeld < 0)
            rollRightHeld = 0;
    }
    passed = frameTime;
    shieldTime -= passed;
    if (shieldTime < 0)
        shieldTime = 0;
    steerShip();
    if (levelKind != 1) {
        y = groundHeight(ship.z, ship.x);
        if (ceilingFlag && y == 0x7f8000) {     /* the ground meets the ceiling: turn back */
            shipHeading = shipHeading + 0x8000 & 0xffff;
            setShipMatrix();
            playSFX("ground.wav");
            hitShip(0x800);
            if (shield <= 0)
                countSuicide();
        }
        low = y + 0x1000;
        if (low > ship.y) {
            ship.y = low;
            if (!shieldTime) {
                playSFX("ground.wav");
                hitShip(0x800);
                if (shield <= 0)
                    countSuicide();
            }
            if (shipPitch > 0) {
                shipPitch = -shipPitch;
                setShipMatrix();
            } else {
                shipPitch *= 2;
                if (shipPitch < -0x3fff)
                    shipPitch = -0x3fff;
                setShipMatrix();
            }
        }
        if (!ceilingFlag) {
            if (!finishing && ship.y > skyHeight * 2)
                ship.y = skyHeight * 2;
        } else {
            y = ceilingHeight(ship.z, ship.x) - 1;
            if (y < ship.y) {
                ship.y = y;
                playSFX("ground.wav");
                hitShip(0x800);
                if (shipPitch < 0)
                    shipPitch = -shipPitch;
                else {
                    shipPitch *= 2;
                    if (shipPitch > 0x3fff)
                        shipPitch = 0x3fff;
                }
                setShipMatrix();
            }
        }
    }
    ship.x = ship.x << 4 >> 4;
    height = ship.y << 4 >> 4;
    ship.y = height;
    ship.z = ship.z << 4 >> 4;
    if (levelKind == 1 && keepShipInTunnel() && !shieldTime) {
        playSFX("scrape.wav");
        hitShip(0x800);
    }
    n = fixMul(0x2000, frameTime);
    at.x = ship.x;
    height = ship.y;
    at.y = height;
    at.z = ship.z;
    if (hitEnemies(&at, n) && !shieldTime)
        hitShip(0x1000);
    if (invisibleTime) {
        velocity.x = 0;
        velocity.y = 0;
        velocity.z = 0;
        passed = frameTime;
        invisibleTime -= passed;
        if (invisibleTime < 0)
            invisibleTime = 0;
    }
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
            camera.at.x = ship.x;
            camera.at.y = ship.y;
            camera.at.z = ship.z;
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
    PIECE node;

    if (deadTime > 65536)
        return;
    if (shield <= 0 && !shipFalling)
        return;
    camera.at.x = ship.x;
    camera.at.y = ship.y;
    camera.at.z = ship.z;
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
        faceColor = crossWave;
        faceColor = -faceColor;
        if (!chaseView && !lookHeading && !lookPitch) {
            pushTurnedMatrix(0, 0, 0, 0, 0, 0);
            setCameraMatrix(0, 0, 0);
            setPlace(&camera);
            drawModel(targetModel);
            popMatrix();
        } else {
            node.offset = (char *)targetModel - (char *)&node;
            node.pitch = shipPitch;
            node.bank = shipBank;
            node.heading = shipHeading;
            node.x = 0;
            node.y = 0;
            node.z = 0;
            subModel(&node);
        }
    }
    if (shieldTime)
        shipBlink = 1 - shipBlink;
    if (playerCount <= 1) {
        if (chaseView && (!shieldTime || !shipBlink)) {
            node.offset = (char *)shipModel - (char *)&node;
            node.pitch = shipPitch;
            node.bank = shipBank;
            node.heading = shipHeading;
            node.x = 0;
            node.y = 0;
            node.z = 0;
            subModel(&node);
        }
        drawShipShield();
    }
}

/* The player was hit */
void hitShip(int damage)
{
    VEC at;
    int height, headingPush, pitchPush, bankPush;

    if (!invincibleTime && !invisibleTime) {
        addColorFlash(0);
        if (!difficulty)
            damage = damage / 2 + 1;
        shieldHitTime = 0;
        if (!developerFlag) {
            at.x = ship.x;
            at.y = ship.y;
            at.z = ship.z;
            playExplosionSound(&at);
            shield -= damage;
            if (shield <= 0) {
                shield = 0;
                deadTime = 0;
                height = ship.y - groundHeight(ship.z, ship.x);
                if (levelKind != 1 && rand() > 16384 && height < skyHeight / 2 && !netGame) {
                    shipFalling = 1;
                    return;
                }
                shipFalling = 0;
                viewPitch = 0;
                viewHeading = 0;
                bigExplosion(&ship, 65536);
                resetWeapons(1);
                if (netGame)
                    sendExplosion();
            }
            shieldTime = 65536;
            headingPush = rand() * 2 - 32768;
            pitchPush = rand() * 2 - 32768;
            bankPush = rand() * 2 - 32768;
            turnPitch += mulDiv(pitchPush, 8192, frameTime + 1);
            turnBank += mulDiv(bankPush, 8192, frameTime + 1);
            turnHeading += mulDiv(headingPush, 8192, frameTime + 1);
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
    if (DISTANCE(ship.x, at->x) < 65536 && DISTANCE(ship.y, at->y) < 65536 && DISTANCE(ship.z, at->z) < 65536) {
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
    if (shield > 0)
        addShadow(&ship, 65536, shipModel);
}
