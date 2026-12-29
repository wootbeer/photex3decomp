#include "game.h"

typedef struct { char name[28]; int counts[2]; } NAMES;

int tunnelNumber;
LEVEL outsideLevel;

/* The way from a tunnel's mouth to a place near it, as the tunnel sees it */
VEC turnToTunnelAxes(VEC *from, VEC *to)
{
    VEC offset, out;
    int sinP, cosP, sinB, cosB, sinH, cosH;
    int pitch, heading;
    int m0, m1, m2, m3, m4, m5, m6, m7, m8;
    float len;
    VEC normal;

    normal = groundNormal(to->z, to->x);
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
    len = sqrt((float)normal.z * (float)normal.z + (float)normal.x * (float)normal.x);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    pitch = -atan2(normal.y, len) / PI * 32768.0;
    sinP = sine(pitch);
    cosP = cosine(pitch);
    sinB = sine(0);
    cosB = cosine(0);
    sinH = sine(heading);
    cosH = cosine(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    offset.x = from->x - to->x;
    offset.y = from->y - to->y;
    offset.z = from->z - to->z;
    out.x = fixMul(offset.x, m0) + fixMul(offset.y, m3) + fixMul(offset.z, m6);
    out.y = fixMul(offset.x, m1) + fixMul(offset.y, m4) + fixMul(offset.z, m7);
    out.z = fixMul(offset.x, m2) + fixMul(offset.y, m5) + fixMul(offset.z, m8);
    return out;
}

void moveShipIntoTunnel(void)
{
    VEC from;
    VEC to;
    VEC move;

    from.x = ship.at.x;
    from.y = ship.at.y;
    from.z = ship.at.z;
    to.x = tunnelFiles[tunnelNumber].from.x;
    to.y = tunnelFiles[tunnelNumber].from.y;
    to.z = tunnelFiles[tunnelNumber].from.z;
    move = turnToTunnelAxes(&from, &to);
    moveShipToTunnelStart();
    ship.at.x += move.x;
    ship.at.y += move.y;
    ship.at.z += move.z;
    ship.heading = 0;
    ship.bank = 0;
    ship.pitch = 0;
    setShipMatrix();
}

/* Flies into a tunnel: what is outside is kept in a file */
void enterTunnel(int tunnel)
{
    LEVEL level;

    tunnelNumber = tunnel;
    levelKind = 1;
    tunnelsFound[tunnel] = 1;
    tunnelVisits++;
    moveShipIntoTunnel();
    outsideLevel = currentLevel;
    strcpy(outsideLevel.files[6], "enemy.sav");
    saveEnemy("enemy.sav");
    saveEnemyState();
    readLevel(tunnelFiles[tunnel].name, &level);
    readTunnel(level.files[0], level.files[3], 0);
    loadEnemy(level.files[6]);
    loadPowerUp(level.files[12]);
    readTextureAnim(level.files[13]);
    resetControls();
    resetObject();
    enterTunnelGoal(tunnelFiles[tunnelNumber].name);
    ceilingFlag = tunnelFiles[tunnel].toChamber;
}

/* Whether the player flies against the slope a tunnel's mouth is in, and not along it */
int facesTunnel(int tunnel)
{
    VEC at, slope, move;
    int facing;

    if (invisibleTime || invincibleTime)
        return 1;
    at.x = tunnelFiles[tunnel].from.x;
    at.y = tunnelFiles[tunnel].from.y;
    at.z = tunnelFiles[tunnel].from.z;
    slope = groundNormal(at.z, at.x);
    move = unitVectorFloat(&velocity.x);
    facing = fixMul(slope.x, move.x) + fixMul(slope.y, move.y) + fixMul(slope.z, move.z);
    if (facing < -46333)
        return 1;
    return 0;
}

/* Into the tunnel whose mouth the player flies through, unless there is something else to do first */
void checkTunnelMouths(void)
{
    VEC to, at;
    SECTION *section;
    int i;
    VEC offset;

    if (goals[currentGoal].kind == GOAL_BOSS)
        return;
    at.x = ship.at.x;
    at.y = ship.at.y;
    at.z = ship.at.z;
    for (i = 0; i < tunnelCount; i++) {
        section = &tunnelFiles[i].start[0];
        to.x = tunnelFiles[i].from.x;
        to.y = tunnelFiles[i].from.y;
        to.z = tunnelFiles[i].from.z;
        offset = turnToTunnelAxes(&at, &to);
        offset.x /= 256;
        offset.y /= 256;
        offset.z /= 256;
        if (0 >= offset.z && offset.z > -256 && abs(offset.x) < fixMul(section->radiusX1, 46333) && abs(offset.y) < fixMul(section->radiusY1, 46333)) {
            if (facesTunnel(i))
                enterTunnel(i);
            break;
        }
    }
}

/* Puts the player outside, at the tunnel's other mouth */
void moveShipOutOfTunnel(void)
{
    int pitch, heading;
    float len;
    VEC mouth, normal, offset;
    int sinP, cosP, sinB, cosB, sinH, cosH;
    int m0, m1, m2, m3, m4, m5, m6, m7, m8;
    SECTION *section;
    VEC *to = &mouth;

    mouth.x = tunnelFiles[tunnelNumber].to.x;
    mouth.z = tunnelFiles[tunnelNumber].to.z;
    mouth.y = groundHeight(mouth.z, mouth.x);
    normal = groundNormal(mouth.z, mouth.x);
    len = sqrt((float)normal.z * (float)normal.z + (float)normal.x * (float)normal.x);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    pitch = -atan2(normal.y, len) / PI * 32768.0;
    sinP = sine(pitch);
    cosP = cosine(pitch);
    sinB = sine(0);
    cosB = cosine(0);
    sinH = sine(heading);
    cosH = cosine(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    section = &tunnelSections[tunnelLength - 1];
    offset.x = (section->x2 << 8) - ship.at.x;
    offset.y = (section->y2 << 8) - ship.at.y;
    offset.z = (tunnelLength << 20) - ship.at.z;
    ship.at.x = to->x - fixMul(offset.x, m0) - fixMul(offset.y, m1) - fixMul(offset.z, m2);
    ship.at.y = to->y - fixMul(offset.x, m3) - fixMul(offset.y, m4) - fixMul(offset.z, m5);
    ship.at.z = to->z - fixMul(offset.x, m6) - fixMul(offset.y, m7) - fixMul(offset.z, m8);
    ship.pitch += pitch;
    ship.heading += heading;
    setShipMatrix();
}

/* Out of the tunnel: the ground's enemies and power-ups come back */
void leaveTunnel(void)
{
    int target = currentGoal;

    levelKind = 4;
    currentLevel = outsideLevel;
    loadEnemy("enemy.sav");
    loadEnemyState();
    loadPowerUp(currentLevel.files[12]);
    readTextureAnim(currentLevel.files[13]);
    resetControls();
    resetObject();
    currentGoal = target;
    moveShipOutOfTunnel();
    lightX = currentLevel.lightVector.x;
    lightY = currentLevel.lightVector.y;
    lightZ = currentLevel.lightVector.z;
    setAmbientLight(currentLevel.ambientLight);
}

void checkTunnelEnd(void)
{
    if (ship.at.z / 0x100000 >= tunnelLength) {
        leaveTunnel();
        leaveTunnelGoal();
    }
}

void checkTunnelStuff(void)
{
    if (levelKind == 1)
        checkTunnelEnd();
    else
        checkTunnelMouths();
}

/* Draws what is seen of the ground through the tunnel's mouth */
void drawTunnelExit(void)
{
    int m3;
    SECTION *section;
    int m4;
    VEC offset;
    int m8, sinP;
    float len;
    int cosP, sinB, m6, oldY, m2, m7, oldZ, m1, sinH;
    VEC mouth;
    int pitch, m0;
    VEC *to;
    int oldX;
    VEC normal;
    int cosH, m5, heading, cosB;

    to = &mouth;
    mouth.x = tunnelFiles[tunnelNumber].to.x;
    mouth.z = tunnelFiles[tunnelNumber].to.z;
    mouth.y = groundHeight(mouth.z, mouth.x);
    normal = groundNormal(mouth.z, mouth.x);
    len = sqrt((float)normal.z * (float)normal.z + (float)normal.x * (float)normal.x);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    pitch = -atan2(normal.y, len) / PI * 32768.0;
    sinP = sine(pitch);
    cosP = cosine(pitch);
    sinB = sine(0);
    cosB = cosine(0);
    sinH = sine(heading);
    cosH = cosine(heading);
    m0 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
    m1 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
    m2 = fixMul(sinH, cosP);
    m3 = fixMul(sinB, cosP);
    m4 = fixMul(cosB, cosP);
    m5 = -sinP;
    m6 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
    m7 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
    m8 = fixMul(cosH, cosP);
    section = &tunnelSections[tunnelLength - 1];
    offset.x = (section->x2 << 8) - ship.at.x;
    offset.y = (section->y2 << 8) - ship.at.y;
    offset.z = (tunnelLength << 20) - ship.at.z;
    oldX = eyeX;
    oldY = eyeY;
    oldZ = eyeZ;
    eyeX = to->x - fixMul(offset.x, m0) - fixMul(offset.y, m1) - fixMul(offset.z, m2);
    eyeY = to->y - fixMul(offset.x, m3) - fixMul(offset.y, m4) - fixMul(offset.z, m5);
    eyeZ = to->z - fixMul(offset.x, m6) - fixMul(offset.y, m7) - fixMul(offset.z, m8);
    pushTurnedMatrix(0, 0, 0, 0, 0, 0);
    setCameraMatrix(pitch + cameraPitch, cameraBank, heading + cameraHeading);
    tunnelSquareCount = 0;
    drawSkyAt();
    drawGround();
    popMatrix();
    eyeX = oldX;
    eyeY = oldY;
    eyeZ = oldZ;
}
