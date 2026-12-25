#include "game.h"

/* declared by address */
extern int viewDistance, viewPitch, viewHeading, chaseView, inTunnel, lookPitch, lookBank, lookHeading, shipPitch, shipBank, shipHeading, shipForwardX,
    shipUpY, shipForwardY, shipForwardZ, lightZ, lightY, lightX, cameraBank, cameraHeading, cameraPitch;
void setCameraMatrix();
int groundHeight();

extern struct { int kind, id; char name[16]; } skyTexture;

extern int m00, m01, m02, m10, m11, m12, m20, m21, m22;
VEC outsideWalls(VEC *), tunnelPush(VEC *, int);

void setCockpitView(void)
{
    eyeX = ship.x;
    eyeY = ship.y;
    eyeZ = ship.z;
    cameraPitch = shipPitch;
    cameraBank = shipBank;
    cameraHeading = shipHeading;
}

/* The camera, viewDistance away from the player */
void setOutsideView(void)
{
    int sinUp = fixSin(viewPitch), cosUp = fixCos(viewPitch);
    int sinTurn = fixSin(shipHeading + viewHeading), cosTurn = fixCos(shipHeading + viewHeading);

    eyeX = ship.x - fixMul(fixMul(sinTurn, viewDistance), cosUp);
    eyeY = ship.y + fixMul(sinUp, viewDistance);
    eyeZ = ship.z - fixMul(fixMul(cosTurn, viewDistance), cosUp);
    cameraPitch = viewPitch;
    cameraBank = 0;
    cameraHeading = shipHeading + viewHeading;
}

/* The camera behind the player, turned as the ship is; in a tunnel it is kept inside the walls */
void setChaseView(void)
{
    VEC d, p;

    eyeX = ship.x - fixMul(shipForwardX, viewDistance / 2);
    eyeY = ship.y - fixMul(shipForwardY, viewDistance / 2) + fixMul(shipUpY, viewDistance / 2);
    eyeZ = ship.z - fixMul(shipForwardZ, viewDistance / 2);
    eyeX = ship.x - fixMul(shipForwardX, viewDistance);
    eyeY = ship.y - fixMul(shipForwardY, viewDistance) + fixMul(shipUpY, viewDistance / 2);
    eyeZ = ship.z - fixMul(shipForwardZ, viewDistance);
    cameraPitch = shipPitch;
    cameraBank = shipBank;
    cameraHeading = shipHeading;
    if (inTunnel == 1) {
        p.x = eyeX - 47000;
        p.y = eyeY - 47000;
        p.z = eyeZ;
        d = outsideWalls(&p);
        eyeX += d.x;
        eyeY += d.y;
        eyeZ += d.z;
        p.x = eyeX + 47000;
        p.y = eyeY - 47000;
        p.z = eyeZ;
        d = outsideWalls(&p);
        eyeX += d.x;
        eyeY += d.y;
        eyeZ += d.z;
        p.x = eyeX + 47000;
        p.y = eyeY + 47000;
        p.z = eyeZ;
        d = outsideWalls(&p);
        eyeX += d.x;
        eyeY += d.y;
        eyeZ += d.z;
        p.x = eyeX - 47000;
        p.y = eyeY + 47000;
        p.z = eyeZ;
        d = outsideWalls(&p);
        eyeX += d.x;
        eyeY += d.y;
        eyeZ += d.z;
    }
}

/* Puts the camera where the chosen view has it */
void setCamera(void)
{
    VEC p;
    int sinP, cosP, sinB, cosB, sinH, cosH;
    int r00, r01, r02, r10, r11, r12, r20, r21, r22;
    int a00, a01, a10, a11, a20, a21;

    viewA = lightX;
    viewB = lightY;
    viewC = lightZ;
    switch (chaseView) {
    case 0:
        setCockpitView();
        break;
    case 2:
        setOutsideView();
        break;
    case 1:
        setChaseView();
        break;
    case 3:
        fatalError("No target view");
        break;
    case 4:
        fatalError("No missile view");
        break;
    }
    if (inTunnel != 1 && groundHeight(eyeZ, eyeX) + 4096 > eyeY)
        eyeY = groundHeight(eyeZ, eyeX) + 4096;
    if (inTunnel == 1) {
        p.x = eyeX;
        p.y = eyeY;
        p.z = eyeZ;
        p = tunnelPush(&p, 0);
        eyeX += p.x;
        eyeY += p.y;
        eyeZ += p.z;
    }
    eyeX = eyeX << 4 >> 4;
    eyeZ = eyeZ << 4 >> 4;
    setCameraMatrix(cameraPitch, cameraBank, cameraHeading);
    if (chaseView == 0 && (lookPitch || lookHeading)) {
        sinP = fixSin(lookPitch);
        cosP = fixCos(lookPitch);
        sinB = fixSin(0);
        cosB = fixCos(0);
        sinH = fixSin(-lookHeading);
        cosH = fixCos(-lookHeading);
        r00 = fixMul(cosH, cosB) + fixMul(sinH, fixMul(sinP, sinB));
        r01 = fixMul(-cosH, sinB) + fixMul(sinH, fixMul(sinP, cosB));
        r02 = fixMul(sinH, cosP);
        r10 = fixMul(sinB, cosP);
        r11 = fixMul(cosB, cosP);
        r12 = -sinP;
        r20 = fixMul(-sinH, cosB) + fixMul(cosH, fixMul(sinP, sinB));
        r21 = fixMul(sinB, sinH) + fixMul(cosH, fixMul(sinP, cosB));
        r22 = fixMul(cosH, cosP);
        a00 = m00;
        a01 = m01;
        a10 = m10;
        a11 = m11;
        a20 = m20;
        a21 = m21;
        m00 = fixMul(a00, r00) + fixMul(m01, r01) + fixMul(m02, r02);
        m01 = fixMul(a00, r10) + fixMul(m01, r11) + fixMul(m02, r12);
        m02 = fixMul(a00, r20) + fixMul(a01, r21) + fixMul(m02, r22);
        m10 = fixMul(a10, r00) + fixMul(m11, r01) + fixMul(m12, r02);
        m11 = fixMul(a10, r10) + fixMul(m11, r11) + fixMul(m12, r12);
        m12 = fixMul(a10, r20) + fixMul(a11, r21) + fixMul(m12, r22);
        m20 = fixMul(a20, r00) + fixMul(m21, r01) + fixMul(m22, r02);
        m21 = fixMul(a20, r10) + fixMul(m21, r11) + fixMul(m22, r12);
        m22 = fixMul(a20, r20) + fixMul(a21, r21) + fixMul(m22, r22);
    }
}
