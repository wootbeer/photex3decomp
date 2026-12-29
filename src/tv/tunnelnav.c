#include "game.h"
#include "double.h"

/* declared by address */
extern VEC velocity;
extern int tunnelCount, tunnelSquareCount, ceilingFlag, tunnelVisits, cameraBank, cameraHeading, cameraPitch;
void loadEnemy();
void loadEnemyState();
void popMatrix();
void readLevel();
void loadPowerUp();
void readTextureAnim();
void readTunnel();
void saveEnemy();
void saveEnemyState();
void resetControls();
void setShipMatrix();
void setAmbientLight();
void drawSkyAt();
void setCameraMatrix();
void pushTurnedMatrix();
void resetObject();
void moveShipToTunnelStart();
void drawGround();
int groundHeight();
void leaveTunnelGoal();
void enterTunnelGoal();

typedef struct { char name[28]; int counts[2]; } NAMES;
extern int shipPitch, shipBank, shipHeading, levelKind, currentGoal, lightZ, lightY, lightX, tunnelLength;
VEC turnToTunnelAxes(VEC *, VEC *);

void moveShipIntoTunnel(), enterTunnel(), checkTunnelMouths(), moveShipOutOfTunnel();
#include "level.h"
LEVEL outsideLevel;
int tunnelNumber;
extern LEVEL currentLevel;
extern int tunnelsFound[10];
typedef struct { int startOfSection[11], radiusX1, radiusY1; } MOUTH;
typedef struct {
    char name[48];
    VEC at, exit;
    int nameFiles[16];
    MOUTH mouth;
    char sections[5752];
    int hasExit, ceiling; } TUNNEL;
extern TUNNEL tunnelFiles[];
extern struct { VEC at; int kind, restOfGoal[37]; } goals[];

VEC groundNormal(int, int), unitVectorFloat(VEC *);

typedef struct { int x, y, x2, y2, restOfSection[141]; } SECTION;
extern SECTION tunnelSections[];

/* The way from a tunnel's mouth to a place near it, as the tunnel sees it */
VEC turnToTunnelAxes(VEC *from, VEC *to)
{
    int m7, cosP, m3;
    VEC normal, offset;
    int heading, cosB, m2, sinH, pitch, m0, sinP, m4, m6, sinB, m1, m8, cosH;
    VEC out;
    int m5;
    float len;

    normal = groundNormal(to->z, to->x);
    normal.z = -normal.z;
    normal.x = -normal.x;
    len = sqrt((float)normal.z * (float)normal.z + (float)normal.x * (float)normal.x);
    heading = atan2(normal.x, normal.z) / PI * 32768.0;
    normal.y = -normal.y;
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

    from.x = ship.x;
    from.y = ship.y;
    from.z = ship.z;
    to.x = tunnelFiles[tunnelNumber].at.x;
    to.y = tunnelFiles[tunnelNumber].at.y;
    to.z = tunnelFiles[tunnelNumber].at.z;
    move = turnToTunnelAxes(&from, &to);
    moveShipToTunnelStart();
    ship.x += move.x;
    ship.y += move.y;
    ship.z += move.z;
    shipHeading = 0;
    shipBank = 0;
    shipPitch = 0;
    setShipMatrix();
}

/* Flies into a tunnel: what is outside is kept in a file */
void enterTunnel(int tunnel)
{
    LEVEL level;

    tunnelNumber = tunnel;
    levelKind = 1;
    tunnelVisits++;
    tunnelsFound[tunnel] = 1;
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
    ceilingFlag = tunnelFiles[tunnel].ceiling;
}

/* Whether the player flies against the slope a tunnel's mouth is in, and not along it */
int facesTunnel(int tunnel)
{
    VEC at, slope, move;
    int facing;

    at.x = tunnelFiles[tunnel].at.x;
    at.y = tunnelFiles[tunnel].at.y;
    at.z = tunnelFiles[tunnel].at.z;
    slope = groundNormal(at.z, at.x);
    move = unitVectorFloat(&velocity);
    facing = fixMul(slope.x, move.x) + fixMul(slope.y, move.y) + fixMul(slope.z, move.z);
    if (facing < -46333)
        return 1;
    return 0;
}

/* Into the tunnel whose mouth the player flies through, unless there is something else to do first */
void checkTunnelMouths(void)
{
    VEC to, at;
    MOUTH *opening;
    int i;
    VEC offset;

    if (goals[currentGoal].kind == GOAL_BOSS)
        return;
    at.x = ship.x;
    at.y = ship.y;
    at.z = ship.z;
    for (i = 0; i < tunnelCount; i++) {
        opening = &tunnelFiles[i].mouth;
        to.x = tunnelFiles[i].at.x;
        to.y = tunnelFiles[i].at.y;
        to.z = tunnelFiles[i].at.z;
        offset = turnToTunnelAxes(&at, &to);
        offset.x /= 256;
        offset.y /= 256;
        offset.z /= 256;
        if (0 >= offset.z && offset.z > -256 && abs(offset.x) < fixMul(opening->radiusX1, 46333) && abs(offset.y) < fixMul(opening->radiusY1, 46333)) {
            if (facesTunnel(i))
                enterTunnel(i);
            break;
        }
    }
}

/* Puts the player outside, at the tunnel's other mouth */
void moveShipOutOfTunnel(void)
{
    SECTION *section;
    int sinH, cosH, sinP, cosP, sinB, cosB;
    int m8, m7, m6, m5, m4, m3, m2, m1, m0;
    VEC normal;
    int pitch, heading;
    float len;
    VEC mouth;
    VEC offset;

    mouth.x = tunnelFiles[tunnelNumber].exit.x;
    mouth.z = tunnelFiles[tunnelNumber].exit.z;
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
    offset.x = (section->x2 << 8) - ship.x;
    offset.y = (section->y2 << 8) - ship.y;
    offset.z = (tunnelLength << 20) - ship.z;
    ship.x = mouth.x - fixMul(offset.x, m0) - fixMul(offset.y, m1) - fixMul(offset.z, m2);
    ship.y = mouth.y - fixMul(offset.x, m3) - fixMul(offset.y, m4) - fixMul(offset.z, m5);
    ship.z = mouth.z - fixMul(offset.x, m6) - fixMul(offset.y, m7) - fixMul(offset.z, m8);
    shipPitch += pitch;
    shipHeading += heading;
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
    if (ship.z / 0x100000 >= tunnelLength) {
        leaveTunnel();
        leaveTunnelGoal();
    }
}

void checkTunnelStuff(void)
{
    if (levelKind == 1) {
        if (ship.z / 0x100000 >= tunnelLength) {
            leaveTunnel();
            leaveTunnelGoal();
        }
    } else
        checkTunnelMouths();
}

/* Draws what is seen of the ground through the tunnel's mouth */
void drawTunnelExit(void)
{
    int m8, m7, oldY, m5, m4, m3, m2, m1, m0, oldX, m6, oldZ;
    VEC normal, offset;
    int heading, pitch;
    VEC mouth;
    SECTION *section;
    int cosP, sinP, sinH, cosH, cosB, sinB;
    float len;

    mouth.x = tunnelFiles[tunnelNumber].exit.x;
    mouth.z = tunnelFiles[tunnelNumber].exit.z;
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
    offset.x = (section->x2 << 8) - ship.x;
    offset.y = (section->y2 << 8) - ship.y;
    offset.z = (tunnelLength << 20) - ship.z;
    oldX = eyeX;
    oldY = eyeY;
    oldZ = eyeZ;
    eyeX = mouth.x - fixMul(offset.x, m0) - fixMul(offset.y, m1) - fixMul(offset.z, m2);
    eyeY = mouth.y - fixMul(offset.x, m3) - fixMul(offset.y, m4) - fixMul(offset.z, m5);
    eyeZ = mouth.z - fixMul(offset.x, m6) - fixMul(offset.y, m7) - fixMul(offset.z, m8);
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
