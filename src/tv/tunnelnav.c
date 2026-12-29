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
extern struct { VEC at; int kind, unknown10[37]; } goals[];

VEC groundNormal(int, int), unitVectorFloat(VEC *);

typedef struct { int unknown[2], x, y, unknown2[141]; } SECTION;
extern SECTION tunnelSections[];

/* The way from a tunnel's mouth to a place near it, as the tunnel sees it */
VEC turnToTunnelAxes(VEC *from, VEC *to)
{
    int m7, cosP, m3;
    VEC d, a;
    int heading, cosB, m2, sinH, pitch, m0, sinP, m4, m6, sinB, m1, m8, cosH;
    VEC out;
    int m5;
    float len;

    d = groundNormal(to->z, to->x);
    d.z = -d.z;
    d.x = -d.x;
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    d.y = -d.y;
    pitch = -atan2(d.y, len) / PI * 32768.0;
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
    a.x = from->x - to->x;
    a.y = from->y - to->y;
    a.z = from->z - to->z;
    out.x = fixMul(a.x, m0) + fixMul(a.y, m3) + fixMul(a.z, m6);
    out.y = fixMul(a.x, m1) + fixMul(a.y, m4) + fixMul(a.z, m7);
    out.z = fixMul(a.x, m2) + fixMul(a.y, m5) + fixMul(a.z, m8);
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
    int d;

    at.x = tunnelFiles[tunnel].at.x;
    at.y = tunnelFiles[tunnel].at.y;
    at.z = tunnelFiles[tunnel].at.z;
    slope = groundNormal(at.z, at.x);
    move = unitVectorFloat(&velocity);
    d = fixMul(slope.x, move.x) + fixMul(slope.y, move.y) + fixMul(slope.z, move.z);
    if (d < -46333)
        return 1;
    return 0;
}

/* Into the tunnel whose mouth the player flies through, unless there is something else to do first */
void checkTunnelMouths(void)
{
    VEC to, at;
    MOUTH *m;
    int i;
    VEC d;

    if (goals[currentGoal].kind == GOAL_BOSS)
        return;
    at.x = ship.x;
    at.y = ship.y;
    at.z = ship.z;
    for (i = 0; i < tunnelCount; i++) {
        m = &tunnelFiles[i].mouth;
        to.x = tunnelFiles[i].at.x;
        to.y = tunnelFiles[i].at.y;
        to.z = tunnelFiles[i].at.z;
        d = turnToTunnelAxes(&at, &to);
        d.x /= 256;
        d.y /= 256;
        d.z /= 256;
        if (0 >= d.z && d.z > -256 && abs(d.x) < fixMul(m->radiusX1, 46333) && abs(d.y) < fixMul(m->radiusY1, 46333)) {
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
    VEC d;
    int pitch, heading;
    float len;
    VEC v;
    VEC a;

    v.x = tunnelFiles[tunnelNumber].exit.x;
    v.z = tunnelFiles[tunnelNumber].exit.z;
    v.y = groundHeight(v.z, v.x);
    d = groundNormal(v.z, v.x);
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    pitch = -atan2(d.y, len) / PI * 32768.0;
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
    a.x = (section->x << 8) - ship.x;
    a.y = (section->y << 8) - ship.y;
    a.z = (tunnelLength << 20) - ship.z;
    ship.x = v.x - fixMul(a.x, m0) - fixMul(a.y, m1) - fixMul(a.z, m2);
    ship.y = v.y - fixMul(a.x, m3) - fixMul(a.y, m4) - fixMul(a.z, m5);
    ship.z = v.z - fixMul(a.x, m6) - fixMul(a.y, m7) - fixMul(a.z, m8);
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
    VEC d, a;
    int heading, pitch;
    VEC v;
    SECTION *section;
    int cosP, sinP, sinH, cosH, cosB, sinB;
    float len;

    v.x = tunnelFiles[tunnelNumber].exit.x;
    v.z = tunnelFiles[tunnelNumber].exit.z;
    v.y = groundHeight(v.z, v.x);
    d = groundNormal(v.z, v.x);
    len = sqrt((float)d.z * (float)d.z + (float)d.x * (float)d.x);
    heading = atan2(d.x, d.z) / PI * 32768.0;
    pitch = -atan2(d.y, len) / PI * 32768.0;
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
    a.x = (section->x << 8) - ship.x;
    a.y = (section->y << 8) - ship.y;
    a.z = (tunnelLength << 20) - ship.z;
    oldX = eyeX;
    oldY = eyeY;
    oldZ = eyeZ;
    eyeX = v.x - fixMul(a.x, m0) - fixMul(a.y, m1) - fixMul(a.z, m2);
    eyeY = v.y - fixMul(a.x, m3) - fixMul(a.y, m4) - fixMul(a.z, m5);
    eyeZ = v.z - fixMul(a.x, m6) - fixMul(a.y, m7) - fixMul(a.z, m8);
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
